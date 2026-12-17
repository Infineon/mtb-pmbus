#!/usr/bin/env python3
"""Example PMBus host (PRoT) side for provisioning a mtb-pmbus target.

Commands:
  psk0      Generate PSK0 and program it with the Security Action 0x05 (PMBus Part IV Section 8.1.3, Table 13).
  passkey   Generate a PASSKEY value and lock the target with it (PMBus Part II Section 19.3.4).
  selftest  Run the flows against a built-in model of a target. No hardware is needed.

The script is an example, not a production tool. A production flow runs in a secure, controlled environment, keeps the
keys in a key store of the manufacturer or the system integrator, and locks the provisioning permanently afterwards
(Secure Device Application Profile Section 8.2.1). See the mtb-pmbus guide "PSK0 provisioning".

Only the Python standard library is needed. The default transport uses the optional package smbus2 (Linux I2C
adapters); other adapters use a class that implements Transport (option --transport module:Class).
"""
from __future__ import annotations

import argparse
import contextlib
import datetime
import importlib
import io
import json
import os
import secrets
import sys
import tempfile
import time

# PMBus commands
CMD_PASSKEY = 0x0E
CMD_SECURITY_BYTE = 0x70
CMD_SECURITY_AUTOINC = 0x72

# Security Memory Map (PMBus Part IV Table 3)
REG_BLOCK_WR_MAX = 0x10
REG_BLOCK_WR_MIN = 0x11
REG_BLOCK_RD_MAX = 0x12
REG_BLOCK_RD_MIN = 0x13
REG_WINDOW_WIDTH = 0x14
REG_ACTION_STATUS = 0x15
REG_ACTION_DETAILS_0 = 0x17
REG_ACTION_DETAILS_1 = 0x18
REG_ACTION_REQUEST = 0x19
REG_READ_ADDR_PTR = 0x1A
REG_READ_LENGTH = 0x1B
REG_BUFFER_REGION = 0x1C
REG_WINDOW_IDX = (0x1D, 0x1E, 0x1F)  # Window Low Byte Index [2], [1], [0]: most significant byte first (Part IV Table 4)

ACTION_START = 0x80
ACTION_PSK0 = 0x05
PSK0_REGION = 1

# Security Action status (PMBus Part IV Table 12)
STATUS_IDLE = 0x00
STATUS_SUCCEEDED = 0x01
STATUS_FAILED = 0xF0
STATUS_NOT_SUPPORTED = 0xF6
STATUS_UNSUPPORTED_DETAILS = 0xF7
STATUS_WATCHDOG = 0xFC
STATUS_ORDERING_NOT_MET = 0xFD
STATUS_BLOCKED = 0xFE
STATUS_IN_PROGRESS = 0xFF
STATUS_TEXT = {
    STATUS_IDLE: "Idle: the request did not start",
    STATUS_SUCCEEDED: "Succeeded",
    STATUS_FAILED: "Failed",
    STATUS_NOT_SUPPORTED: "Operation not supported",
    STATUS_UNSUPPORTED_DETAILS: "Unsupported details",
    0xFB: "Insufficient NVM",
    STATUS_WATCHDOG: "Watchdog timeout",
    STATUS_ORDERING_NOT_MET: "Ordering not met, or the PSK0 length is not accepted",
    STATUS_BLOCKED: "Blocked: PSK0 was provisioned before",
    STATUS_IN_PROGRESS: "In progress",
}

# PASSKEY state byte read (PMBus Part II Section 19.3.6): 0x00 Unlocked or Set But Not Yet Locked, 0x10 + failed attempts, 0x1F LockedOut
PASSKEY_UNLOCKED = 0x00
PASSKEY_LOCKED_BASE = 0x10
PASSKEY_LOCKED_OUT = 0x1F

DEFAULT_ADDRESS = 0x18
DEFAULT_PSK0_LENGTH = 32
DEFAULT_PASSKEY_LENGTH = 8
PSK0_LENGTHS = (16, 32)  # Keyed Hash B sets 1 and 5 use 16 bytes, the other sets 32 bytes (Part IV Table 23)
EXIT_OK = 0
EXIT_FAILED = 1
EXIT_USAGE = 2  # invalid command line: argparse exits with it, nothing is sent to the target
EXIT_UNKNOWN = 3  # the target may have taken the key: do not discard it


class TransferError(Exception):
    """A transfer was not acknowledged, was corrupted, or the adapter reported an error."""


class ProvisionError(Exception):
    """The flow cannot continue."""


class OutcomeUnknownError(ProvisionError):
    """The request that can lock the target was sent, but the result is not known."""


class Transport:
    """What the script needs from a PMBus host adapter. Addresses are 7-bit."""

    def write(self, address: int, data: bytes) -> None:
        """Send data in one write transfer (START, address, data, STOP). Raise TransferError on a NACK."""
        raise NotImplementedError

    def write_read(self, address: int, data: bytes, read_len: int) -> bytes:
        """Send data, repeated START, read read_len bytes, STOP. Raise TransferError on a NACK."""
        raise NotImplementedError

    def close(self) -> None:
        pass


class Smbus2Transport(Transport):
    """Linux I2C adapter (/dev/i2c-N) through the package smbus2. Raw I2C messages: the script adds the PEC itself."""

    def __init__(self, bus: int = 1) -> None:
        try:
            import smbus2
        except ImportError as exc:
            raise ProvisionError("the package smbus2 is not installed (pip install smbus2)") from exc
        self._smbus2 = smbus2
        self._bus = smbus2.SMBus(int(bus))

    def write(self, address: int, data: bytes) -> None:
        try:
            self._bus.i2c_rdwr(self._smbus2.i2c_msg.write(address, list(data)))
        except OSError as exc:
            raise TransferError(str(exc)) from exc

    def write_read(self, address: int, data: bytes, read_len: int) -> bytes:
        read = self._smbus2.i2c_msg.read(address, read_len)
        try:
            self._bus.i2c_rdwr(self._smbus2.i2c_msg.write(address, list(data)), read)
        except OSError as exc:
            raise TransferError(str(exc)) from exc
        return bytes(read)

    def close(self) -> None:
        self._bus.close()


def crc8(data: bytes) -> int:
    """CRC-8 of the PMBus PEC: polynomial 0x07, initial value 0x00."""
    crc = 0
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = ((crc << 1) ^ 0x07) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
    return crc


class Limits:
    """Transfer limits of the target (Part IV Table 3). The block counts of SECURITY_AUTOINCREMENT are data bytes."""

    def __init__(self, wr_max: int, wr_min: int, rd_max: int, rd_min: int, width: int) -> None:
        self.wr_max, self.wr_min, self.rd_max, self.rd_min, self.width = wr_max, wr_min, rd_max, rd_min, width


def plan_chunks(total: int, minimum: int, maximum: int) -> list:
    """Split total bytes in block writes of minimum..maximum bytes each."""
    if minimum < 1 or maximum < minimum:
        raise ProvisionError("the target publishes unusable block limits (min %d, max %d)" % (minimum, maximum))
    if total < minimum:
        raise ProvisionError("%d bytes are less than the minimum block size %d of the target" % (total, minimum))
    chunks_needed = -(-total // maximum)
    if chunks_needed * minimum > total:
        raise ProvisionError("%d bytes cannot be split into blocks of %d to %d bytes" % (total, minimum, maximum))
    # Full blocks first; the shortfall of the last blocks is taken from the end, never below the minimum.
    chunks = [maximum] * chunks_needed
    excess = chunks_needed * maximum - total
    for index in reversed(range(chunks_needed)):
        cut = min(excess, maximum - minimum)
        chunks[index] -= cut
        excess -= cut
    return chunks


class SecurityClient:
    """SECURITY_BYTE and SECURITY_AUTOINCREMENT access of a PMBus Security Level 1 target. PEC is mandatory for both."""

    def __init__(self, transport: Transport, address: int) -> None:
        self.transport = transport
        self.address = address
        self._w = (address << 1) & 0xFF
        self._r = self._w | 1

    def byte_write(self, reg: int, value: int) -> None:
        frame = bytes([CMD_SECURITY_BYTE, reg, value])
        self.transport.write(self.address, frame + bytes([crc8(bytes([self._w]) + frame)]))

    def byte_read(self, reg: int) -> int:
        request = bytes([CMD_SECURITY_BYTE, REG_READ_ADDR_PTR, reg])
        resp = self.transport.write_read(self.address, request, 3)
        if len(resp) != 3:
            raise TransferError("short SECURITY_BYTE response")
        if crc8(bytes([self._w]) + request + bytes([self._r]) + resp[:2]) != resp[2]:
            raise TransferError("PEC error in the SECURITY_BYTE response")
        if resp[0] != reg:
            raise TransferError("the target answered the address 0x%02X, not 0x%02X" % (resp[0], reg))
        return resp[1]

    def autoinc_write(self, data: bytes) -> None:
        frame = bytes([CMD_SECURITY_AUTOINC, len(data)]) + bytes(data)
        self.transport.write(self.address, frame + bytes([crc8(bytes([self._w]) + frame)]))

    def autoinc_read(self, length: int) -> bytes:
        request = bytes([CMD_SECURITY_AUTOINC])
        resp = self.transport.write_read(self.address, request, length + 2)
        if len(resp) != length + 2 or resp[0] != length:
            raise TransferError("unexpected SECURITY_AUTOINCREMENT response")
        if crc8(bytes([self._w]) + request + bytes([self._r]) + resp[:-1]) != resp[-1]:
            raise TransferError("PEC error in the SECURITY_AUTOINCREMENT response")
        return bytes(resp[1:-1])

    def set_cursor(self, index: int) -> None:
        for reg, shift in zip(REG_WINDOW_IDX, (16, 8, 0)):
            self.byte_write(reg, (index >> shift) & 0xFF)

    def select_region(self, region: int) -> None:
        self.byte_write(REG_BUFFER_REGION, region)

    def read_limits(self) -> Limits:
        return Limits(self.byte_read(REG_BLOCK_WR_MAX), self.byte_read(REG_BLOCK_WR_MIN),
                      self.byte_read(REG_BLOCK_RD_MAX), self.byte_read(REG_BLOCK_RD_MIN),
                      self.byte_read(REG_WINDOW_WIDTH))


def wait_for_status(client: SecurityClient, timeout_s: float, poll_s: float = 0.01) -> int:
    """Poll the Security Action status until it is not In Progress. Returns In Progress after the timeout."""
    deadline = time.monotonic() + timeout_s
    while True:
        status = client.byte_read(REG_ACTION_STATUS)
        if status != STATUS_IN_PROGRESS or time.monotonic() >= deadline:
            return status
        time.sleep(poll_s)


class Psk0Result:
    """Outcome of a PSK0 request. executed is True once the Execute write was sent."""

    def __init__(self, status: int, executed: bool) -> None:
        self.status = status
        self.executed = executed


def provision_psk0(client: SecurityClient, key: bytes, timeout_s: float = 2.0, log=print) -> Psk0Result:
    """Part IV Table 13: Start, details, PSK0 to the buffer region 1 from address 0, Execute, poll the status."""
    limits = client.read_limits()
    chunks = plan_chunks(len(key), limits.wr_min, min(limits.wr_max, limits.width))
    if client.byte_read(REG_ACTION_STATUS) == STATUS_IN_PROGRESS:
        raise ProvisionError("another Security Action is in progress")
    log("start request 0x%02X" % (ACTION_START | ACTION_PSK0))
    client.byte_write(REG_ACTION_REQUEST, ACTION_START | ACTION_PSK0)
    client.byte_write(REG_ACTION_DETAILS_0, 0x00)
    client.byte_write(REG_ACTION_DETAILS_1, 0x00)
    client.select_region(PSK0_REGION)
    offset = 0
    for size in chunks:
        client.set_cursor(offset)
        client.autoinc_write(key[offset:offset + size])
        offset += size
    log("%d bytes written to the buffer region %d in %d block(s)" % (len(key), PSK0_REGION, len(chunks)))
    try:
        client.byte_write(REG_ACTION_REQUEST, ACTION_PSK0)
    except TransferError:
        return Psk0Result(STATUS_IN_PROGRESS, True)
    try:
        return Psk0Result(wait_for_status(client, timeout_s), True)
    except TransferError:
        return Psk0Result(STATUS_IN_PROGRESS, True)


def region_exposes_key(client: SecurityClient, key: bytes, log=print) -> bool:
    """Part IV Section 8.1: the PSK must not be readable. Reads all len(key) bytes of the buffer region 1 back in blocks."""
    limits = client.read_limits()
    try:
        chunks = plan_chunks(len(key), max(limits.rd_min, 1), min(limits.rd_max, limits.width))
    except ProvisionError:
        log("the region 1 cannot be read back with the block limits of the target: not checked")
        return False
    client.select_region(PSK0_REGION)
    offset = 0
    for size in chunks:
        client.set_cursor(offset)
        client.byte_write(REG_READ_LENGTH, size)
        if client.autoinc_read(size) == key[offset:offset + size]:
            return True
        offset += size
    return False


def passkey_state(transport: Transport, address: int) -> int:
    w = (address << 1) & 0xFF
    request = bytes([CMD_PASSKEY])
    resp = transport.write_read(address, request, 3)
    if len(resp) != 3 or resp[0] != 1:
        raise TransferError("the PASSKEY read does not return a single state byte")
    if crc8(bytes([w]) + request + bytes([w | 1]) + resp[:2]) != resp[2]:
        raise TransferError("PEC error in the PASSKEY response")
    return resp[1]


def passkey_write(transport: Transport, address: int, value: bytes) -> None:
    frame = bytes([CMD_PASSKEY, len(value)]) + value
    transport.write(address, frame + bytes([crc8(bytes([(address << 1) & 0xFF]) + frame)]))


def provision_passkey(transport: Transport, address: int, value: bytes, log=print) -> int:
    """Part II 19.3.4: a non-zero value written twice locks the device. Returns the state byte read afterwards."""
    state = passkey_state(transport, address)
    if state != PASSKEY_UNLOCKED:
        raise ProvisionError("the state byte is 0x%02X, not Unlocked (0x00): a write would count as a failed attempt" % state)
    passkey_write(transport, address, value)
    log("passkey written, state Set But Not Yet Locked")
    try:
        passkey_write(transport, address, value)
        state = passkey_state(transport, address)
    except TransferError as exc:
        raise OutcomeUnknownError(str(exc)) from exc
    log("state byte 0x%02X" % state)
    return state


def zeroize(data: bytearray) -> None:
    # Best effort: Python can keep other copies of the value.
    for index in range(len(data)):
        data[index] = 0


class KeyOutput:
    """The key leaves the script through a file (created before the provisioning, so that it is never lost) and/or stdout."""

    def __init__(self, path, print_key: bool, label: str) -> None:
        self.path, self.print_key, self.label = path, print_key, label
        self.created = False

    def reserve(self, kind: str, address: int, key: bytes) -> None:
        if not self.path:
            return
        record = {
            "kind": kind,
            "label": self.label,
            "target_address": "0x%02X" % address,
            "created_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"),
            "length": len(key),
            "key_hex": key.hex(),
        }
        flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0)
        try:
            fd = os.open(self.path, flags, 0o600)  # not readable by others on POSIX; Windows uses the ACL of the folder
        except FileExistsError as exc:
            raise ProvisionError("%s exists: a key file is never overwritten" % self.path) from exc
        except OSError as exc:
            raise ProvisionError("cannot create the key file: %s" % exc) from exc
        with os.fdopen(fd, "w") as out:
            json.dump(record, out)
            out.write("\n")
        self.created = True

    def discard(self) -> None:
        if self.created:
            os.remove(self.path)
            self.created = False

    def publish(self, key: bytes) -> None:
        if self.print_key:
            print(key.hex())


def make_transport(args) -> Transport:
    if args.transport == "simulate":
        return SimulatedTarget(address=args.address)
    if args.transport == "smbus2":
        return Smbus2Transport(args.bus)
    module_name, _, class_name = args.transport.partition(":")
    if not class_name:
        raise ProvisionError("--transport is smbus2, simulate or module:Class")
    kwargs = {}
    for item in args.transport_arg or []:
        name, sep, value = item.partition("=")
        if not sep or not name:
            raise ProvisionError("--transport-arg %r is not NAME=VALUE" % item)
        kwargs[name] = value
    try:
        adapter = getattr(importlib.import_module(module_name), class_name)
    except (ImportError, AttributeError) as exc:
        raise ProvisionError("cannot load the transport %s: %s" % (args.transport, exc)) from exc
    return adapter(**kwargs)


def read_key_input(args, length: int) -> bytearray:
    if args.key_hex is not None and args.key_file is not None:
        raise ProvisionError("use --key-hex or --key-file, not both")
    text = args.key_hex
    if args.key_file is not None:
        try:
            with open(args.key_file, "r") as src:
                text = src.read()
        except (OSError, UnicodeDecodeError) as exc:
            raise ProvisionError("cannot read the key file: %s" % exc) from exc
    if text is not None:
        try:
            key = bytearray.fromhex("".join(text.split()))
        except ValueError as exc:
            raise ProvisionError("the key is not hexadecimal text") from exc
        if not key:
            raise ProvisionError("the key is empty")
        return key
    if not 1 <= length <= 255:
        raise ProvisionError("--length is 1 to 255 bytes")
    return bytearray(secrets.token_bytes(length))


def classify_psk0(result: Psk0Result) -> int:
    if result.status == STATUS_SUCCEEDED:
        return EXIT_OK
    if result.executed and result.status in (STATUS_IN_PROGRESS, STATUS_WATCHDOG):
        return EXIT_UNKNOWN
    return EXIT_FAILED


def cmd_psk0(args, transport: Transport) -> int:
    key = read_key_input(args, args.length)
    out = KeyOutput(args.out, args.print_key, args.label)
    try:
        if len(key) not in PSK0_LENGTHS:
            print("warning: %d bytes is not a PSK0 size of the standard attestation sets (%s)"
                  % (len(key), ", ".join(str(n) for n in PSK0_LENGTHS)), file=sys.stderr)
        client = SecurityClient(transport, args.address)
        out.reserve("psk0", args.address, bytes(key))
        try:
            result = provision_psk0(client, bytes(key), args.timeout)
        except (TransferError, ProvisionError) as exc:
            out.discard()  # the request was not executed: nothing was taken
            raise ProvisionError(str(exc)) from exc
        code = classify_psk0(result)
        text = STATUS_TEXT.get(result.status, "status 0x%02X" % result.status)
        print("Security Action status 0x%02X: %s" % (result.status, text))
        if code == EXIT_OK:
            if args.check_unreadable:
                try:
                    if region_exposes_key(client, bytes(key)):
                        print("ERROR: the buffer region 1 still returns the key: PSK0 is readable from outside "
                              "(Part IV Section 8.1)", file=sys.stderr)
                        code = EXIT_FAILED
                except TransferError as exc:
                    print("note: the region 1 could not be read back (%s)" % exc, file=sys.stderr)
            out.publish(bytes(key))
        elif code == EXIT_UNKNOWN:
            print("The outcome is unknown: the target may have stored the key. The key file is kept; check "
                  "the target before provisioning it again.", file=sys.stderr)
            out.publish(bytes(key))
        else:
            out.discard()
        return code
    finally:
        zeroize(key)


def cmd_passkey(args, transport: Transport) -> int:
    value = read_key_input(args, args.length)
    out = KeyOutput(args.out, args.print_key, args.label)
    try:
        while args.key_hex is None and args.key_file is None and not any(value):
            value = bytearray(secrets.token_bytes(args.length))  # an all-zero value would cancel the passkey
        if len(value) < 2 or len(value) > 255 or not any(value):
            raise ProvisionError("a passkey has 2 to 255 bytes and is not all zero")
        if len(value) > 8:
            print("warning: more than 8 bytes: use it only if the device literature says that the device accepts it",
                  file=sys.stderr)
        out.reserve("passkey", args.address, bytes(value))
        try:
            state = provision_passkey(transport, args.address, bytes(value))
        except OutcomeUnknownError as exc:
            print("The outcome is unknown (%s): the target may be Locked with this passkey. The key file is kept; "
                  "read the PASSKEY state of the target before you write again." % exc, file=sys.stderr)
            out.publish(bytes(value))
            return EXIT_UNKNOWN
        except (TransferError, ProvisionError) as exc:
            out.discard()
            raise ProvisionError(str(exc)) from exc
        if state == PASSKEY_LOCKED_BASE:
            out.publish(bytes(value))
            print("The target is Locked.")
            return EXIT_OK
        out.discard()
        print("ERROR: the state byte is 0x%02X, not 0x%02X (Locked): the target did not take the passkey" % (
            state, PASSKEY_LOCKED_BASE), file=sys.stderr)
        return EXIT_FAILED
    finally:
        zeroize(value)


class SimulatedTarget(Transport):
    """Illustrative model of the target side of both flows. It is used by selftest. The specification and the
    middleware are the reference, not this model."""

    def __init__(self, address: int = DEFAULT_ADDRESS, psk_sizes=PSK0_LENGTHS, wr_max: int = 32, wr_min: int = 1,
                 rd_max: int = 32, rd_min: int = 1, width: int = 32, corrupt_reads: bool = False) -> None:
        self.address = address
        self.psk_sizes = tuple(psk_sizes)
        self.regs = {REG_BLOCK_WR_MAX: wr_max, REG_BLOCK_WR_MIN: wr_min, REG_BLOCK_RD_MAX: rd_max,
                     REG_BLOCK_RD_MIN: rd_min, REG_WINDOW_WIDTH: width}
        self.status = STATUS_IDLE
        self.pending = None
        self.details = [0, 0]
        self.region = 0
        self.cursor = 0
        self.read_length = 0
        self.regions = {0: bytearray(64), 1: bytearray(64), 2: bytearray(64)}
        self.written = set()
        self.psk0 = None
        self.latched = False
        self.passkey = None
        self.passkey_state = "unlocked"
        self.corrupt_reads = corrupt_reads
        self.log = []

    @property
    def w(self) -> int:
        return (self.address << 1) & 0xFF

    def _check(self, address: int) -> None:
        if address != self.address:
            raise TransferError("no ACK from the address 0x%02X" % address)

    def _finish(self, status: int) -> None:
        for index in self.written:
            self.regions[1][index] = 0  # the middleware clears what the PRoT wrote to the region 1 (Part IV Section 8.1)
        self.written = set()
        self.status = status
        self.pending = None

    def _execute(self, opcode: int) -> None:
        if self.pending != opcode:
            self._finish(STATUS_ORDERING_NOT_MET)
        elif opcode != ACTION_PSK0:
            self._finish(STATUS_NOT_SUPPORTED)
        elif self.details != [0, 0]:
            self._finish(STATUS_UNSUPPORTED_DETAILS)
        elif not self.written or self.written != set(range(len(self.written))) or len(self.written) not in self.psk_sizes:
            self._finish(STATUS_ORDERING_NOT_MET)
        elif self.latched:
            self._finish(STATUS_BLOCKED)
        else:
            self.psk0 = bytes(self.regions[1][:len(self.written)])
            self.latched = True
            self._finish(STATUS_SUCCEEDED)

    def _reg_write(self, reg: int, value: int) -> None:
        if reg == REG_ACTION_REQUEST:
            if value & ACTION_START:
                if self.status == STATUS_IN_PROGRESS:
                    raise TransferError("busy")
                self.pending = value & 0x7F
                self.details = [0xFF, 0xFF]
                self.written = set()
            else:
                self._execute(value)
        elif reg in (REG_ACTION_DETAILS_0, REG_ACTION_DETAILS_1):
            self.details[reg - REG_ACTION_DETAILS_0] = value
        elif reg == REG_BUFFER_REGION:
            if value not in self.regions:
                raise TransferError("region")
            self.region = value
        elif reg in REG_WINDOW_IDX:
            shift = (16, 8, 0)[REG_WINDOW_IDX.index(reg)]
            self.cursor = (self.cursor & ~(0xFF << shift)) | (value << shift)
        elif reg == REG_READ_LENGTH:
            self.read_length = value
        else:
            raise TransferError("register 0x%02X is not writable" % reg)

    def _reg_read(self, reg: int) -> int:
        if reg == REG_ACTION_STATUS:
            return self.status
        if reg == REG_READ_LENGTH:
            return self.read_length
        return self.regs.get(reg, 0)

    def _read_response(self, data: bytes, resp: bytes) -> bytes:
        pec = crc8(bytes([self.w]) + data + bytes([self.w | 1]) + resp)
        if self.corrupt_reads:
            pec ^= 0x01
        return resp + bytes([pec])

    def write(self, address: int, data: bytes) -> None:
        self._check(address)
        cmd = data[0]
        if cmd not in (CMD_SECURITY_BYTE, CMD_SECURITY_AUTOINC, CMD_PASSKEY):
            raise TransferError("unsupported command")
        if crc8(bytes([self.w]) + data[:-1]) != data[-1]:
            raise TransferError("PEC error")
        if cmd == CMD_SECURITY_BYTE:
            self._reg_write(data[1], data[2])
        elif cmd == CMD_SECURITY_AUTOINC:
            count, payload = data[1], data[2:-1]
            if len(payload) != count or not (self.regs[REG_BLOCK_WR_MIN] <= count <= min(
                    self.regs[REG_BLOCK_WR_MAX], self.regs[REG_WINDOW_WIDTH])):
                raise TransferError("block size")
            if self.status == STATUS_IN_PROGRESS:
                raise TransferError("busy")
            for byte in payload:
                self.regions[self.region][self.cursor] = byte
                if self.region == PSK0_REGION and self.pending is not None:
                    self.written.add(self.cursor)
                self.cursor += 1
        else:
            value = bytes(data[2:-1])
            if len(value) != data[1] or len(value) < 2:
                raise TransferError("passkey length")
            self._passkey_write(value)

    def _passkey_write(self, value: bytes) -> None:
        if self.passkey_state == "unlocked":
            if any(value):
                self.passkey, self.passkey_state = value, "set"
        elif self.passkey_state == "set":
            if not any(value):
                self.passkey_state = "unlocked"
            elif value == self.passkey:
                self.passkey_state = "locked"
            else:
                raise TransferError("invalid data")

    def write_read(self, address: int, data: bytes, read_len: int) -> bytes:
        self._check(address)
        cmd = data[0]
        if cmd == CMD_SECURITY_BYTE and len(data) == 3 and data[1] == REG_READ_ADDR_PTR:
            resp = bytes([data[2], self._reg_read(data[2])])
        elif cmd == CMD_SECURITY_AUTOINC and len(data) == 1:
            count = self.read_length
            if not (self.regs[REG_BLOCK_RD_MIN] <= count <= min(self.regs[REG_BLOCK_RD_MAX], self.regs[REG_WINDOW_WIDTH])):
                raise TransferError("read length")
            resp = bytes([count]) + bytes(self.regions[self.region][self.cursor:self.cursor + count])
            self.cursor += count
        elif cmd == CMD_PASSKEY and len(data) == 1:
            resp = bytes([1, PASSKEY_LOCKED_BASE if self.passkey_state == "locked" else PASSKEY_UNLOCKED])
        else:
            raise TransferError("unsupported read")
        out = self._read_response(data, resp)
        if len(out) != read_len:
            raise TransferError("the controller reads %d bytes, the target sends %d" % (read_len, len(out)))
        return out


def selftest() -> int:
    results = []

    def check(name: str, condition: bool) -> None:
        results.append(condition)
        print("%s %s" % ("PASS" if condition else "FAIL", name))

    def quiet(_text: str) -> None:
        pass

    key = bytes(range(0xA0, 0xC0))
    check("chunk plan: 32 bytes in blocks of 32", plan_chunks(32, 1, 32) == [32])
    check("chunk plan: 32 bytes in blocks of at most 12 keep the minimum 4", plan_chunks(32, 4, 12) == [12, 12, 8])
    check("chunk plan: the last block borrows to reach the minimum", plan_chunks(26, 4, 12) == [12, 10, 4])
    try:
        plan_chunks(3, 4, 12)
        check("chunk plan: a key below the minimum is refused", False)
    except ProvisionError:
        check("chunk plan: a key below the minimum is refused", True)
    check("chunk plan: 20 bytes in blocks of 10 to 12 are split in two", plan_chunks(20, 10, 12) == [10, 10])
    check("chunk plan: the borrowing continues over several blocks", plan_chunks(15, 5, 7) == [5, 5, 5])
    try:
        plan_chunks(16, 10, 12)
        check("chunk plan: a key that cannot be split within the limits is refused", False)
    except ProvisionError:
        check("chunk plan: a key that cannot be split within the limits is refused", True)

    target = SimulatedTarget()
    client = SecurityClient(target, DEFAULT_ADDRESS)
    result = provision_psk0(client, key, log=quiet)
    check("PSK0 provisioning succeeds", result.status == STATUS_SUCCEEDED and target.psk0 == key)
    check("the region 1 does not return the key", not region_exposes_key(client, key, log=quiet))
    check("a second provisioning is blocked", provision_psk0(client, key, log=quiet).status == STATUS_BLOCKED)

    target = SimulatedTarget(wr_max=8, wr_min=4, width=8, rd_max=8, rd_min=2)
    client = SecurityClient(target, DEFAULT_ADDRESS)
    check("PSK0 in blocks of 8 bytes",
          provision_psk0(client, key, log=quiet).status == STATUS_SUCCEEDED and target.psk0 == key)
    check("the region 1 does not return the key in blocks of 8 bytes", not region_exposes_key(client, key, log=quiet))
    target.regions[PSK0_REGION][24:32] = key[24:32]
    check("a key tail beyond the first read block is detected", region_exposes_key(client, key, log=quiet))

    target = SimulatedTarget()
    client = SecurityClient(target, DEFAULT_ADDRESS)
    result = provision_psk0(client, key[:24], log=quiet)
    check("a wrong length is refused and not stored", result.status == STATUS_ORDERING_NOT_MET and target.psk0 is None)
    check("the region 1 is cleared after a refused request", not any(target.regions[1]))

    target = SimulatedTarget(psk_sizes=(16,))
    client = SecurityClient(target, DEFAULT_ADDRESS)
    check("a 16 byte PSK0 for Keyed Hash B",
          provision_psk0(client, key[:16], log=quiet).status == STATUS_SUCCEEDED and target.psk0 == key[:16])

    try:
        provision_psk0(SecurityClient(SimulatedTarget(corrupt_reads=True), DEFAULT_ADDRESS), key, log=quiet)
        check("a corrupted response (PEC) is detected", False)
    except TransferError:
        check("a corrupted response (PEC) is detected", True)

    target = SimulatedTarget()
    value = bytes([0x11, 0x22, 0x33, 0x44])
    check("PASSKEY: two writes lock the target",
          provision_passkey(target, DEFAULT_ADDRESS, value, log=quiet) == PASSKEY_LOCKED_BASE)
    try:
        provision_passkey(target, DEFAULT_ADDRESS, value, log=quiet)
        check("PASSKEY: a Locked target is not written again", False)
    except ProvisionError:
        check("PASSKEY: a Locked target is not written again", True)

    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, "key.json")
        args = argparse.Namespace(address=DEFAULT_ADDRESS, length=32, key_hex=None, key_file=None, out=path,
                                  print_key=False, label="unit-1", timeout=1.0, check_unreadable=True)
        target = SimulatedTarget()
        check("psk0 command: exit code OK", cmd_psk0(args, target) == EXIT_OK)
        with open(path) as src:
            record = json.load(src)
        check("psk0 command: the key file holds the stored key", bytes.fromhex(record["key_hex"]) == target.psk0)
        check("psk0 command: an existing key file is not overwritten",
              _raises(lambda: cmd_psk0(args, SimulatedTarget()), ProvisionError))
        os.remove(path)
        check("psk0 command: a blocked request discards the key file",
              cmd_psk0(args, _blocked_target()) == EXIT_FAILED and not os.path.exists(path))

        pk_args = argparse.Namespace(address=DEFAULT_ADDRESS, length=8, key_hex=None, key_file=None, out=path,
                                     print_key=False, label="unit-2")
        for step, name in ((2, "the second write"), (3, "the final state read")):
            if os.path.exists(path):
                os.remove(path)
            target = _FailingPasskeyTarget(step)
            check("passkey command: a transfer error at %s gives exit code 3 and keeps the key file" % name,
                  cmd_passkey(pk_args, target) == EXIT_UNKNOWN and os.path.exists(path))
            with open(path) as src:
                record = json.load(src)
            check("passkey command: the kept key file holds the written value",
                  bytes.fromhex(record["key_hex"]) == target.passkey)
        os.remove(path)
        check("passkey command: a transfer error at the first write discards the key file",
              _raises(lambda: cmd_passkey(pk_args, _FailingPasskeyTarget(1)), ProvisionError)
              and not os.path.exists(path))

        def cli(*options) -> int:
            with contextlib.redirect_stderr(io.StringIO()):
                try:
                    return main(list(options))
                except SystemExit as exc:
                    return exc.code

        missing = os.path.join(folder, "missing")
        check("cli: an empty --key-hex is refused, not replaced by a random key",
              cli("passkey", "--transport", "simulate", "--print-key", "--key-hex", "") == EXIT_FAILED)
        check("cli: --transport-arg without = is refused",
              cli("psk0", "--transport", "pmbus_provision:SimulatedTarget", "--transport-arg", "address",
                  "--print-key") == EXIT_FAILED)
        check("cli: an unknown transport module is refused",
              cli("psk0", "--transport", "no_such_module:Adapter", "--print-key") == EXIT_FAILED)
        check("cli: an unknown transport class is refused",
              cli("psk0", "--transport", "pmbus_provision:NoSuchClass", "--print-key") == EXIT_FAILED)
        check("cli: a missing --key-file is refused",
              cli("psk0", "--transport", "simulate", "--print-key", "--key-file", missing) == EXIT_FAILED)
        check("cli: an --out folder that does not exist is refused",
              cli("psk0", "--transport", "simulate", "--out", os.path.join(missing, "key.json")) == EXIT_FAILED)
        check("cli: neither --out nor --print-key gives exit code 2",
              cli("psk0", "--transport", "simulate") == EXIT_USAGE)
        check("cli: an unknown option gives exit code 2",
              cli("psk0", "--transport", "simulate", "--print-key", "--no_such_option") == EXIT_USAGE)

    failed = results.count(False)
    print("%s, %d of %d checks failed" % ("ALL PASS" if not failed else "FAILED", failed, len(results)))
    return EXIT_OK if not failed else EXIT_FAILED


def _raises(call, exception) -> bool:
    try:
        call()
    except exception:
        return True
    return False


def _blocked_target() -> SimulatedTarget:
    target = SimulatedTarget()
    target.latched = True
    return target


class _FailingPasskeyTarget(SimulatedTarget):
    """Reports a transfer error at the given PASSKEY access (1 first write, 2 second write, 3 final state read).
    A write is stored before the error, like a target that took the value but whose acknowledge was lost."""

    def __init__(self, fail_step: int) -> None:
        super().__init__()
        self.fail_step = fail_step
        self.step = 0

    def write(self, address: int, data: bytes) -> None:
        super().write(address, data)
        if data[0] == CMD_PASSKEY:
            self.step += 1
            if self.step == self.fail_step:
                raise TransferError("simulated error")

    def write_read(self, address: int, data: bytes, read_len: int) -> bytes:
        if data[0] == CMD_PASSKEY and self.fail_step == 3 and self.step == 2:
            raise TransferError("simulated error")
        return super().write_read(address, data, read_len)


def address_value(text: str) -> int:
    value = int(text, 0)
    if not 0x08 <= value <= 0x77:
        raise argparse.ArgumentTypeError("a 7-bit target address (0x08 to 0x77) is expected")
    return value


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Provisioning example for mtb-pmbus targets (PSK0 and PASSKEY).")
    sub = parser.add_subparsers(dest="command", required=True)

    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--transport", default="smbus2", help="smbus2, simulate, or module:Class (default smbus2)")
    common.add_argument("--bus", type=int, default=1, help="I2C bus number of the smbus2 transport (default 1)")
    common.add_argument("--transport-arg", action="append", metavar="NAME=VALUE",
                        help="keyword argument of a module:Class transport, can be repeated")
    common.add_argument("--address", type=address_value, default=DEFAULT_ADDRESS,
                        help="7-bit target address (default 0x18)")
    common.add_argument("--label", default="", help="free text stored in the key file, for example a serial number")
    common.add_argument("--out", help="key file, created with exclusive access before the provisioning")
    common.add_argument("--print-key", action="store_true", help="print the key as hexadecimal text after the success")
    common.add_argument("--key-hex", help="use this key instead of a generated one")
    common.add_argument("--key-file", help="read the key as hexadecimal text from this file")

    psk0 = sub.add_parser("psk0", parents=[common], help="program PSK0 (Security Action 0x05)")
    psk0.add_argument("--length", type=int, default=DEFAULT_PSK0_LENGTH,
                      help="PSK0 size in bytes: 16 for Keyed Hash B, 32 for the others (default 32)")
    psk0.add_argument("--timeout", type=float, default=2.0, help="seconds to wait for the action status (default 2)")
    psk0.add_argument("--no-unreadable-check", dest="check_unreadable", action="store_false",
                      help="do not read the buffer region 1 back after the success")

    passkey = sub.add_parser("passkey", parents=[common], help="lock the target with a PASSKEY value")
    passkey.add_argument("--length", type=int, default=DEFAULT_PASSKEY_LENGTH,
                         help="passkey size in bytes, at least 4 recommended (default 8)")

    sub.add_parser("selftest", help="run the flows against a built-in target model")
    return parser


def main(argv=None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.command == "selftest":
        return selftest()
    if not args.out and not args.print_key:
        parser.error("use --out or --print-key: otherwise the key would be lost")
    try:
        transport = make_transport(args)
        try:
            return cmd_psk0(args, transport) if args.command == "psk0" else cmd_passkey(args, transport)
        finally:
            transport.close()
    except (ProvisionError, TransferError, OSError) as exc:
        print("error: %s" % exc, file=sys.stderr)
        return EXIT_FAILED


if __name__ == "__main__":
    sys.exit(main())
