# Target Mode: Security Configuration (PMBus 1.5)

This guide explains how to configure the security features of PMBus Specification 1.5 in a PMBus target: Security Level 0 and Security Level 1 of the Secure Device Application Profile. It lists every supported feature, the configuration that the feature needs, and examples that you can copy into your project.

> **Note:** All security features are configured manually. The Solution Personality, the Device Configurator and the PMBus Configurator will support the security features in the Security Level 2 (SL2) release of the middleware.

## How to use this guide

1. Create the project with the [Target Mode Quick Start Guide](target_mode_quick_start.md). The examples use its names: the instance `qsg_pmbus_inst`, the configuration `pmbus_cfg` and the command table `cmd_table`. Rename them if your project uses other names.
2. Move the commands of the Quick Start Guide to free command codes before you add the security commands. `PMBUS_TEST_CMD_1_CODE` is `0x10`, the code of WRITE_PROTECT, and `PMBUS_TEST_CMD_2_CODE` is `0x11`, the code of STORE_DEFAULT_ALL. Two entries with one code do not work, and the middleware does not report it. `mtb_pmbus_sec_apply_default_acl_isr()` permanently blocks the commands `0x11` to `0x18` (STORE_* and RESTORE_*). Change both defines in Step 3 of the Quick Start Guide to codes of the manufacturer specific range, for example `0xD0` and `0xD1`, and use the new codes in [Verify Target Mode Workability](verify_target_mode.md). The security feature uses the codes `0x0D` to `0x10` and `0x70` to `0x72`; do not use them and `0x11` to `0x18` for your own commands.
3. Read "Common configuration" and then the chapter of the level that you need. Each chapter starts with a configuration checklist: follow its steps from top to bottom, and use the sections of the chapter for the details of each step. Security Level 1 includes Level 0: its checklist and its template contain the Level 0 steps and code.
4. Each chapter explains every feature with small examples and ends with a complete template that you can copy as it is and adapt. The templates use the command codes of the specification and test values for the sizes. A comment that starts with `TODO` marks code that only your product can provide: access to non-volatile memory, random numbers and cryptography. The templates compile without it and fail safe: a missing nonce, a missing cryptographic function or an unknown PSK0 state never grants access.
5. The middleware reports events and keeps the protocol state. It never sets `STATUS_BYTE` or `STATUS_CML` and never writes to non-volatile memory. The templates show where your application does it.

## Supported features

| Feature | PMBus Specification 1.5 | Level | Described in |
|---|---|---|---|
| PASSKEY (`0x0E`) | Part II 19.3 | 0 | Security Level 0, PASSKEY |
| ACCESS_CONTROL (`0x0F`) | Part II 19.2 | 0 | Security Level 0, ACCESS_CONTROL |
| WRITE_PROTECT (`0x10`) | Part II 11.1, Table 6 | 0 | Security Level 0, WRITE_PROTECT |
| Default access control | Profile 10.1, Tables 9-1 to 9-3 | 0 and 1 | Security Level 0, Default access control |
| READ_NONCE (`0x0D`), optional | Part II 19.4 | 1 | Security Level 1, READ_NONCE |
| Dynamic PASSKEY, optional | Part II 19.3.10 | 1 | Security Level 1, Dynamic PASSKEYs |
| SECURITY_BYTE (`0x70`), SECURITY_BLOCK (`0x71`), SECURITY_AUTOINCREMENT (`0x72`) | Part II 19.5 to 19.7 | 1 | Security Level 1, Command callbacks |
| Security Memory Map, profile, version and capability registers | Part IV 6 and 12 | 1 | Security Level 1, Profile, version and capability registers |
| Security Actions: attestation (`0x00`), PSK0 provisioning (`0x05`), output-off power-on reset (`0x07`), manufacturer actions (`0x60` to `0x7E`) | Part IV 7, 8 and 10.4.2; Profile Table 1-2 | 1 | Security Level 1, Running Security Actions |

### Features that are not supported

- **Firmware update.** The firmware update (Security Action `0x01`) is not implemented. The Profile does not require it at Level 0 or Level 1 (Profile Table 1-2). The Profile marks the actions `0x02` and `0x03` as prohibited at Level 1: a device may support them, but they must be disabled for compliance. The middleware implements none of these actions and ends such a request with `MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED`, so there is nothing to disable.
- **Security Level 2 and 3.** `MTB_PMBUS_SEC_LEVEL` accepts 0 and 1 only. The Level 2 actions PSK iteration (`0x04`) and PSK lock (`0x06`) end with `MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED`.
- **Manufacturer specific WRITE_PROTECT levels** `0x01` to `0x03`: they are rejected as invalid data.

## Sharing the work between the middleware and your application

The middleware takes care of the PMBus protocol and of the values that the PMBus specification defines, so that you do not have to implement them. Your application provides what only your product knows: its data, its keys and its policies. Wherever the middleware needs this knowledge, it asks your application through a callback.

| | The middleware takes care of | Your application provides |
|---|---|---|
| Protocol | Command framing, PEC, the order of the Security Action registers, the PASSKEY state machine, the Security Action status | The command table and the command callbacks, and `STATUS_BYTE` and `STATUS_CML`: the middleware reports the cause through `errors_callback`, and your application decides how to present it |
| Values defined by the specification | The WRITE_PROTECT values of Part II Table 6, the ACCESS_CONTROL targets and bits, read-only and undefined addresses of the Security Memory Map, the block size limits | The manufacturer specific Security Actions (`0x60` to `0x7E`, `act_mfr_cb`), the manufacturer area of the Security Memory Map (`sec_mem_mfr_cb`) and the value of the passkey |
| Data | Nonce validity and the READ_NONCE answer, the window and the cursor of the Security Memory Map | The storage of the buffer regions (`region_cb`), the non-volatile memory (access control bytes, PSK0) and the random numbers of `nonce_cb` |
| Cryptography and keys | The middleware contains no cryptographic algorithm, does not derive a key and keeps no long-term key. With dynamic passkeys it holds only the one-time unlock value of `dyn_passkey_cb` until the nonce is used, so your product keeps full control of its keys | PSK0, the attestation calculation (`attest_cb`) and erasing the key material after use |

## Common configuration

### Compile-time options

The options apply to the whole build and to all instances. Set them in `mtb_pmbus_conf.h` (step 1 of the Quick Start Guide), which the middleware uses when the Makefile defines `MTB_PMBUS_MANUAL_CONFIG`.

| Option | Value | Meaning |
|---|---|---|
| `MTB_PMBUS_SUPPORT_SECURITY` | `1U` | Enables the security feature. The default is `0U`. It requires `MTB_PMBUS_SUPPORT_PEC` (default `1U`), otherwise the build fails. |
| `MTB_PMBUS_SEC_LEVEL` | `0U` or `1U` | The Security Level. The default is `0U`. A value above 1 stops the build. |
| `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` | 1 to 15 | Failed PASSKEY attempts before the state LockedOut. The default is 14. |
| `MTB_PMBUS_BLOCK_WRITE_SIZE_MIN`, `MTB_PMBUS_BLOCK_WRITE_SIZE_MAX`, `MTB_PMBUS_BLOCK_READ_SIZE_MIN`, `MTB_PMBUS_BLOCK_READ_SIZE_MAX` | 1 to 255 | Block sizes of the security commands, Level 1. The defaults are 1 and 32. |
| `MTB_PMBUS_NONCE_SIZE` | bytes | Size of the READ_NONCE value, Level 1. The default is 32. |
| `MTB_PMBUS_SUPPORT_DYN_PASSKEY` | `1U` | Enables dynamic passkeys, Level 1. The default is `0U`. |
| `MTB_PMBUS_DYN_PASSKEY_SIZE` | 2 to 255 | Size of the dynamic passkey, Level 1. The default is 8. |
| `MTB_PMBUS_SUPPORT_EXT_CMD` | `1U` | Needed only when your product has extended commands. Their access control bytes are kept in `mtb_pmbus_stc_config_t::ext_acl_table`. |

Add the lines for Security Level 0 to your `mtb_pmbus_conf.h`, inside the `MTB_PMBUS_MANUAL_CONFIG` guard, next to the options of the Quick Start Guide (`MTB_PMBUS_LOG_LEVEL`, `MTB_PMBUS_ENABLE_TIMEOUT`). Do not replace the file:

```c
#ifdef MTB_PMBUS_MANUAL_CONFIG

#ifndef MTB_PMBUS_CONF_H
#define MTB_PMBUS_CONF_H

#include "mtb_pmbus_log_level.h"

/* The options of the Quick Start Guide stay here, for example MTB_PMBUS_LOG_LEVEL and MTB_PMBUS_ENABLE_TIMEOUT */

#define MTB_PMBUS_SUPPORT_SECURITY              (1U)
#define MTB_PMBUS_SEC_LEVEL                     (0U)

#endif /* MTB_PMBUS_CONF_H */

#endif /* MTB_PMBUS_MANUAL_CONFIG */
```

### Instance configuration

These members of `mtb_pmbus_stc_config_t` configure the security of one instance:

| Member | Value | Meaning |
|---|---|---|
| `enable_pmbus` | `true` | Security needs the PMBus mode. |
| `enable_pec` | `true` | The middleware enforces PEC on PASSKEY writes and on the commands with `MTB_PMBUS_CMD_CAP_PEC_MANDATORY` only when PEC is enabled. At Level 1 it is required for the security commands. |
| `enable_security` | `true` | The instance follows the security requirements. See "Security per instance". |
| `passkey_match_cb` | function | Compares a PASSKEY value with the stored key. See "PASSKEY". |
| `sec_hal` | pointer | The security HAL object, Level 1. See "Security HAL". |
| `revision` | `MTB_PMBUS_REVISION_1_5` | The PMBus revision that the device reports. |
| `errors_callback_ext` | function | Receives the 64-bit error set. See "Reporting errors". |
| `cmd_table`, `cmd_num` | table | The security commands are entries of the command table of the instance. |

### Security per instance

`MTB_PMBUS_SUPPORT_SECURITY` is a compile time option and applies to the whole build. `mtb_pmbus_stc_config_t::enable_security` selects the instances that follow the security requirements, in the same way as `enable_zone` or `enable_pec` select the instances that use zones or PEC:

- With `enable_security` set to `true`, `mtb_pmbus_init()` checks that the mandatory commands are registered and, at Security Level 1 and above, validates the security HAL.
- With `enable_security` set to `false`, these checks are skipped for the instance, for example for an SMBus-only instance. The Security Level 0 commands that you register on the instance and the helper functions keep working. At Security Level 1 and above, `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` when SECURITY_BYTE, SECURITY_BLOCK, SECURITY_AUTOINCREMENT or READ_NONCE is registered on such an instance.
- `enable_security` requires `enable_pmbus` to be `true`. Otherwise `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` when the configuration check is enabled.

### Reporting errors

The middleware reports every rejected access as an `MTB_PMBUS_ERR_*` event through `errors_callback_ext`. Setting `STATUS_CML` is the task of the application. The table "Error Event Classification" in [Design Considerations: Protocols and Features](design_considerations_protocols_and_features.md#error-event-classification) tells which events belong to which `STATUS_CML` bit. The templates in this guide report only the security events in `STATUS_CML` bit 6 (Invalid or Unsupported Data): the access control faults, `MTB_PMBUS_ERR_INVALID_DATA` and, at Level 1, the faults of the Security Memory Map. Report the other events, for example the bus, PEC and protocol faults, as the table tells.

## Security Level 0

### What Level 0 provides

Security Level 0 of the PMBus Secure Device Application Profile protects a device against unwanted changes. It does not use cryptography. It adds three commands:

| Command | Code | Transaction | Purpose |
|---|---|---|---|
| PASSKEY | `0x0E` | Block Write / Block Read | Locks and unlocks the device with a passkey. A read returns the lock state. |
| ACCESS_CONTROL | `0x0F` | Write Word / Process Call | Sets the access control byte of a command: whether the command can be written, read, or changed again. A read returns the access control byte, the bits that can be set or the bits that can be stored. |
| WRITE_PROTECT | `0x10` | Write Byte / Read Byte | Disables writes to commands by protection level (PMBus Part II Table 6). WRITE_PROTECT itself always stays writable. |

The middleware implements the rules: the PASSKEY state machine, the enforcement of the access control bytes and the write protection. The application registers the three commands in `mtb_pmbus_stc_config_t::cmd_table`, calls one helper function from each command callback, and keeps the persistent data (the passkey and the access control bytes) in its own non-volatile memory. The middleware never reads or writes non-volatile memory.

### Level 0 configuration checklist

Follow the steps from top to bottom. A complete template that implements all steps is at the end of this chapter.

1. **Compile-time options.** Set `MTB_PMBUS_SUPPORT_SECURITY` to `1U`. Leave `MTB_PMBUS_SEC_LEVEL` at its default `0U`. `MTB_PMBUS_SUPPORT_PEC` must also be enabled (it is by default), otherwise the build fails.
2. **Instance configuration.** In `pmbus_cfg` set `enable_pmbus` and `enable_pec` to `true` (without `enable_pec` the middleware does not enforce PEC on PASSKEY writes), `enable_security` to `true` for every instance that has to follow the security requirements (see "Security per instance") and `revision` to `MTB_PMBUS_REVISION_1_5`. Set `errors_callback_ext` to the function of step 8 and `passkey_match_cb` to the function of step 4. Without `passkey_match_cb` the middleware cannot NACK an invalid value in the state SetNotLocked (see "PASSKEY states").
3. **Commands.** Register PASSKEY (Block Write / Block Read), ACCESS_CONTROL (Write Word and Process Call) and WRITE_PROTECT (Write Byte / Read Byte) in `cmd_table`, each with its buffer. If one of them is missing, `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_L0_CMDS_MISSING`.
4. **Callbacks.** Implement the three command callbacks and the PASSKEY match callback as described in "Callbacks".
5. **Persistent data.** Provide non-volatile storage for the passkey and the access control bytes. The interrupt only sets a flag, the main loop writes the data.
6. **Start-up.** The middleware starts every instance Unlocked, without write protection and with all access control bytes cleared. Restore the saved state in this order, before the PMBus interrupt is enabled:
   1. `mtb_pmbus_init()`.
   2. `mtb_pmbus_set_acl_from_nvm()`: it replaces the access control bytes.
   3. `mtb_pmbus_sec_apply_default_acl_isr()`: it only adds bits, so it comes after the restore.
   4. If a confirmed passkey is stored, `mtb_pmbus_passkey_force_locked_isr()`: the device starts Locked.
   5. `mtb_pmbus_enable()`.

   The functions with the suffix `_isr` are for the PMBus interrupt and for the time before it is enabled. After that, use the variants without the suffix where they exist.
7. **Main loop.** Write changed data to non-volatile memory (`app_sec_process()` in the template).
8. **Errors.** Report the error events in `STATUS_CML` as described in "Reporting errors at Level 0".

### Compile-time options and instance configuration

Use the compile-time options of the example above (`MTB_PMBUS_SEC_LEVEL` 0). The configuration of the instance sets the members of "Instance configuration". `cmd_num` is calculated from the table, so it follows when you add commands.

```c
static mtb_pmbus_stc_config_t pmbus_cfg =
{
    /* Kept from the Quick Start Guide: use the values of your project */
    .hw_config = &pmbus_hw_cfg,
    .address = PMBUS_DEVICE_ADDRESS,
    .enable_smbalert = false,
    .enable_pmbus = true,
    .num_pages = PMBUS_TOTAL_NUM_PAGES,
    .num_phases = 0U,
    .enable_zone = false,
    .impl_cmd_mask = MTB_PMBUS_IMPL_CMD_PAGE_EN,
    .cmd_table = cmd_table,
    .cmd_num = (uint8_t)(sizeof(cmd_table) / sizeof(cmd_table[0U])),
    .enable_gen_call_addr = false,
    .gen_callback = pmbus_gen_callback,
    .speed = MTB_PMBUS_SPEED_100,
    .enable_ieee_format = false,

    /* Security: set or changed for the Quick Start Guide configuration */
    /* Enforces PEC on PASSKEY writes and on the commands with MTB_PMBUS_CMD_CAP_PEC_MANDATORY */
    .enable_pec = true,
    .errors_callback = NULL,
    /* Receives the 64-bit error set; replaces errors_callback */
    .errors_callback_ext = app_error_callback,
    /* The instance follows the security requirements */
    .enable_security = true,
    .passkey_match_cb = app_passkey_match_callback,
    .revision = MTB_PMBUS_REVISION_1_5,
};
```

Hints:
- The first group of members is kept from the Quick Start Guide: the template shows its values (`PMBUS_DEVICE_ADDRESS`, `PMBUS_TOTAL_NUM_PAGES`, `MTB_PMBUS_IMPL_CMD_PAGE_EN`), so use the values of your project. If your commands use pages, keep `num_pages` and `impl_cmd_mask`. The second group is set or changed for security: `enable_pec` (`false` in the Quick Start Guide), `errors_callback_ext`, `enable_security`, `passkey_match_cb` and `revision` (`MTB_PMBUS_REVISION_1_4` in the Quick Start Guide).
- `enable_security` is `false` by default. With the default the middleware skips the checks of the mandatory commands, and your device does not follow the security requirements.
- `errors_callback` and `errors_callback_ext` exclude each other: the extended callback replaces the legacy one when it is set.
- The `revision` of a secured device is `MTB_PMBUS_REVISION_1_5`. An older revision reports a PMBus version that does not match the features of the device.

### Commands, buffers and command table entries

The three Level 0 commands have fixed command codes. The buffer of a block command (`MTB_PMBUS_CMD_CAP_BLOCK`) is one byte larger than its `data_size`, because the block count is stored in it: a buffer of `data_size` + 1 bytes. PASSKEY is a block command, so its buffer is one byte larger than the key.

The templates use the default command callback type `mtb_pmbus_handle_cmd_events_t`. With `MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV` defined the type is `mtb_pmbus_handle_cmd_events_ext_t`, which has the additional parameter `idx`: adapt the signatures of the callbacks.

```c
/* Command codes of the Security Level 0 commands */
#define APP_CMD_PASSKEY                 (0x0EU)
#define APP_CMD_ACCESS_CONTROL          (0x0FU)
#define APP_CMD_WRITE_PROTECT           (0x10U)

/* Data sizes. PASSKEY accepts keys of 2 to 8 bytes; a larger size accepts longer keys */
#define APP_PASSKEY_SIZE                (8U)
#define APP_ACCESS_CONTROL_SIZE         (2U)
#define APP_WRITE_PROTECT_SIZE          (1U)

/* The access control bytes are indexed by command code */
#define APP_ACL_NVM_SIZE                (256U)

/* Selects the optional default groups of mtb_pmbus_sec_apply_default_acl_isr(). 0 = mandatory defaults only */
#define APP_ACL_DEFAULT_POLICY          (0U)
```

```c
/* The PASSKEY buffer has one extra byte for the block count */
static uint8_t app_passkey_buffer[APP_PASSKEY_SIZE + 1U];
static uint8_t app_access_control_buffer[APP_ACCESS_CONTROL_SIZE];
static uint8_t app_write_protect_buffer[APP_WRITE_PROTECT_SIZE];
```

Add the entries to the command table of the instance. `MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM` says that the data is not a number: the middleware does not convert it.

```c
    {
        .cmd_code   = APP_CMD_PASSKEY,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD |
                      MTB_PMBUS_CMD_CAP_BLOCK | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_passkey_buffer,
        .callback   = app_passkey_callback,
        .data_size  = APP_PASSKEY_SIZE,
    },
    {
        .cmd_code   = APP_CMD_ACCESS_CONTROL,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL |
                      MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_access_control_buffer,
        .callback   = app_access_control_callback,
        .data_size  = APP_ACCESS_CONTROL_SIZE,
    },
    {
        .cmd_code   = APP_CMD_WRITE_PROTECT,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD |
                      MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_write_protect_buffer,
        .callback   = app_write_protect_callback,
        .data_size  = APP_WRITE_PROTECT_SIZE,
    },
```

Hints:
- If one of the three commands is missing, `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_L0_CMDS_MISSING`. `mtb_pmbus_sec_check_l0_cmds()` returns the commands that are missing in a bit mask (`MTB_PMBUS_L0_MISSING_PASSKEY`, `MTB_PMBUS_L0_MISSING_ACCESS_CONTROL` and `MTB_PMBUS_L0_MISSING_WRITE_PROTECT`).
- The capabilities must match: PASSKEY Write, Read and Block; ACCESS_CONTROL Write and Process Call; WRITE_PROTECT Write and Read. A command with other capabilities does not work as the specification requires.
- A `data_size` of 8 accepts keys of 2 to 8 bytes. Use a larger size for longer keys; the key length is part of your device literature (see "PASSKEY states").

### Callbacks

| Command | Event | What to do |
|---|---|---|
| PASSKEY match callback (`passkey_match_cb`) | called by the middleware | Called at the last data byte of a PASSKEY write while the state is `MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED`. Return `true` if the received value equals the stored key, `false` otherwise (also when no key is stored). The value is passed with its block count, so a prefix of the stored key is not a match. The callback runs in the PMBus interrupt: keep a copy of the key in RAM and return quickly. The middleware does not know the key. |
| PASSKEY | `MTB_PMBUS_CMD_WRITE_DONE` | Store a new key when the state is Unlocked. Then call `mtb_pmbus_passkey_transition_isr` with the result of the comparison and whether the key is all zeros. |
| PASSKEY | `MTB_PMBUS_CMD_READ_REQ` | Queue the byte from `mtb_pmbus_get_passkey_read_byte_isr`. |
| ACCESS_CONTROL | `MTB_PMBUS_CMD_WRITE_DONE` | Call `mtb_pmbus_cmd_process_call_wr_done`. For a write, pass the received command code and access control byte to `mtb_pmbus_set_acl_isr`. A Process Call (a read) carries the command code and the read option in the same two bytes, so do not apply them. |
| ACCESS_CONTROL | `MTB_PMBUS_CMD_READ_REQ` | Read the command code and the read option from the command buffer, call `mtb_pmbus_acl_read_isr` and queue its two response bytes with `mtb_pmbus_cmd_update_data_isr`. Queue the response in every case: for a reserved read option the function sets both bytes to `FFh`, and for an unsupported command the value byte is `FFh` with the read option `00h` and `00h` with the read options `02h` and `80h`. When the function does not return `MTB_PMBUS_STATUS_SUCCESS`, report the fault in `STATUS_CML` bit 6 (Invalid or Unsupported Data). |
| WRITE_PROTECT | `MTB_PMBUS_CMD_WRITE_DONE` | Pass the received value to `mtb_pmbus_set_write_protect_isr`. |
| WRITE_PROTECT | `MTB_PMBUS_CMD_READ_REQ` | Queue `mtb_pmbus_stc_t::write_protect_val` with `mtb_pmbus_cmd_update_data_isr`. It is the value in effect, also after `mtb_pmbus_set_write_protect()` or `mtb_pmbus_apply_write_protect()`; the command buffer changes only with a bus write. |

### PASSKEY

The key is kept in RAM by the template and written to non-volatile memory from the main loop. The template persists the key when it locks the device (the state Locked) and forgets it when the device is Unlocked again. So a key that was set but not confirmed, and a key after a complete unlock, do not lock the device after a reset. The match callback runs in the PMBus interrupt and must return quickly, so it never reads the key from non-volatile memory.

```c
/* PASSKEY match callback (mtb_pmbus_stc_config_t::passkey_match_cb). The middleware calls it at the
 * last data byte of a PASSKEY write in the state SetNotLocked and NACKs that byte when it returns false. */
static bool app_passkey_match_callback(mtb_pmbus_stc_t *inst, const uint8_t *value, uint8_t len)
{
    (void)inst;

    return (len == app_passkey_len) && (memcmp(value, app_passkey, len) == 0);
}

/* PASSKEY (0x0E) callback. A Block Write sets, confirms or presents the passkey; a Block Read
 * returns the state byte. The middleware runs the state machine, the application stores the key. */
static bool app_passkey_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t count = 0U;
        uint8_t rx_data[APP_PASSKEY_SIZE];
        bool is_zero_key = true;

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, &count);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, rx_data, count);

        for (uint8_t index = 0U; index < count; index++)
        {
            if (rx_data[index] != 0U)
            {
                is_zero_key = false;
                break;
            }
        }

        bool key_matched = (count == app_passkey_len) && (memcmp(rx_data, app_passkey, count) == 0);

        /* A new key is kept in RAM while the state is Unlocked; it is persisted when it locks the device */
        if ((mtb_pmbus_get_passkey_state_isr(&qsg_pmbus_inst) == MTB_PMBUS_PASSKEY_ST_UNLOCKED) && !is_zero_key)
        {
            (void)memcpy(app_passkey, rx_data, count);
            app_passkey_len = count;
        }
        /* The middleware moves to the next state: Unlocked, SetNotLocked, Locked or LockedOut */
        mtb_pmbus_passkey_transition_isr(&qsg_pmbus_inst, key_matched, is_zero_key);

        /* Persist the key when it locks the device; forget it when the device is Unlocked again */
        mtb_pmbus_passkey_state_t state = mtb_pmbus_get_passkey_state_isr(&qsg_pmbus_inst);

        if ((state == MTB_PMBUS_PASSKEY_ST_LOCKED) && !app_passkey_stored)
        {
            app_passkey_stored = true;
            app_nvm_dirty = true;
        }
        else if (state == MTB_PMBUS_PASSKEY_ST_UNLOCKED)
        {
            (void)memset(app_passkey, 0, sizeof(app_passkey));
            app_passkey_len = 0U;
            if (app_passkey_stored)
            {
                app_passkey_stored = false;
                app_nvm_dirty = true;
            }
        }
        else
        {
            /* SetNotLocked and LockedOut: nothing to persist */
        }
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        /* 0x00, 0x10 + number of failed attempts when Locked, or 0x1F when LockedOut */
        uint8_t state_byte = mtb_pmbus_get_passkey_read_byte_isr(&qsg_pmbus_inst);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, &state_byte, 1U);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}
```

**PASSKEY states**

- To lock the device, write a non-zero key twice. The first write moves the state from Unlocked to SetNotLocked, the second, identical write moves it to Locked.
- To unlock it, write the key (Locked to SetNotLocked), then write all zeros (SetNotLocked to Unlocked).
- An example host script that sets a passkey is described under "Example host script for provisioning" in the chapter Security Level 1.
- In the state SetNotLocked the device accepts only an all-zero value (of any length) and the key that was written before (PMBus Specification Part II Section 19.3.4, items 1 to 3). With `passkey_match_cb` the middleware decides at the last data byte: it accepts an all-zero value without calling the callback, and NACKs the last data byte of any other value for which the callback returns `false`. That includes a prefix of the key, for example `[A, B, C]` when `[A, B, C, D]` is stored. The middleware reports `MTB_PMBUS_ERR_INVALID_DATA`, does not deliver `MTB_PMBUS_CMD_WRITE_DONE` and keeps the state, so the application sets STATUS_CML bit 6 (Invalid or Unsupported Data) in the extended error callback. A legacy `errors_callback` receives `MTB_PMBUS_ERR_APP_NACK_BYTE` instead. The middleware ignores the return value of the PASSKEY callback for that byte and the arguments of `mtb_pmbus_passkey_transition_isr` in this state. Without `passkey_match_cb` (an application written for 1.4.0) the middleware does not compare. The application then has to return `false` from `MTB_PMBUS_CMD_WRITE_BYTE`, but it cannot identify the last data byte of a value that is shorter than the stored key, so such a value is accepted. Set `passkey_match_cb`.
- A wrong key in the Locked state is not rejected on the bus, but the middleware counts it. After `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` failed attempts the state is LockedOut and PASSKEY is ignored until the next power cycle. The default is 14; define `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` with a value from 1 to 15 in `mtb_pmbus_conf.h` to change it. PMBus Specification Part II Section 19.3.7 recommends fewer failed attempts than the number of bytes of the supported key length, for example at most 3 for a 4-byte key.
- A PASSKEY read returns `0x00` when Unlocked or SetNotLocked, `0x10` plus the number of failed attempts when Locked (`0x10` to `0x1D` with the default limit), and `0x1F` when LockedOut.
- Block counts follow PMBus Specification Part II Section 19.3.9 in every state: a count of 0 or 1 is NACKed, and counts from 2 up to the larger of 8 and the `data_size` of PASSKEY are accepted. A longer count is NACKed and `MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG` is reported (Section 10.8.5); in the Locked state it is also counted as a failed attempt. In the LockedOut state every count of 2 or more is ACKed without an error event and the state does not change, because Section 19.3.7 requires all attempts to be ACKed. The command callback events (`MTB_PMBUS_CMD_WRITE_BYTE`, `MTB_PMBUS_CMD_WRITE_DONE`) are still delivered, but `mtb_pmbus_passkey_transition_isr()` changes nothing in this state. If `data_size` is less than 8, a key longer than `data_size` is stored truncated to `data_size`, and the remaining bytes are only passed to `MTB_PMBUS_CMD_WRITE_BYTE`: a device that supports shorter keys must turn longer ones into a key it accepts there (Section 19.3.9). State the supported key lengths in the product documentation (Section 19.3.8): the minimum is 2 bytes, the maximum is the larger of 8 and `data_size`, and a length of at least 4 bytes is recommended. The key itself is compared by the application, so it also normalizes keys of other lengths and makes sure that different keys do not collide, for example `[A, B]` and `[A, B, 0, 0]`.
- While PASSKEY is Locked or LockedOut the controller must get no indication of a failed attempt (Section 19.3.5, 19.3.7). Therefore the middleware does not report `MTB_PMBUS_ERR_WR_LESS_BYTES` for a truncated write (it is not counted as a failed attempt and gives no `MTB_PMBUS_CMD_WRITE_DONE` event), and it ignores a `false` returned for `MTB_PMBUS_CMD_WRITE_BYTE`: no NACK and no `MTB_PMBUS_ERR_APP_NACK_BYTE`. A NACK in the SetNotLocked state stays (Section 19.3.4). `MTB_PMBUS_ERR_PASSKEY_LOCKED_OUT` is for the application only, for example to store the counter; never report it to the controller. The one event that can be reported is `MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG` for a count above the maximum in the Locked state (see the Error Event Classification in [Design Considerations: Protocols and Features](design_considerations_protocols_and_features.md#error-event-classification)).
- While the device is Locked, ACCESS_CONTROL writes are discarded and the access control byte can still be read.
- WRITE_PROTECT protects PASSKEY and ACCESS_CONTROL like any other command, only WRITE_PROTECT itself stays writable at every level (PMBus Part II Table 6 and 19.1). While WRITE_PROTECT is not `0x00`, a PASSKEY write is NACKed and reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`, and an ACCESS_CONTROL write is discarded at the STOP condition with the same error. A protected device that is Locked therefore needs WRITE_PROTECT `0x00` first, then the key.

### ACCESS_CONTROL

**What you do**

- Set the access control byte of a command with the ACCESS_CONTROL command, with `mtb_pmbus_set_acl()` or, at start-up, with `mtb_pmbus_set_acl_from_nvm()`.
- The bits [4] (`MTB_PMBUS_ACL_BIT_NVM_STORE`) and [3] (`MTB_PMBUS_ACL_BIT_NVM_RESTORE`) are bits of the access control byte of the commands whose values a store or restore handles. The middleware only stores them. If your product stores or restores command values, for example in a STORE_* or RESTORE_* callback or in a manufacturer specific command, skip every command with bit [4] set when you store and every command with bit [3] set when you restore (Part II 19.2.6.4 and 19.2.6.5). Read the byte with `mtb_pmbus_get_acl()`.
- The profile requires the commands that store to or restore from non-volatile memory to be blocked permanently. Set bit [0] (`MTB_PMBUS_ACL_BIT_NEVER_AGAIN`) for them at start-up, or use the default access control (see "Default access control").
- Commit data in the `MTB_PMBUS_CMD_WRITE_DONE` event only. Your callback also receives `MTB_PMBUS_CMD_WRITE_BYTE` for the bytes of a write that is discarded, but not `MTB_PMBUS_CMD_WRITE_DONE`. If the callback must not see these bytes, switch the `MTB_PMBUS_CMD_WRITE_BYTE` event of the command off with `mtb_pmbus_cmd_wr_byte_event_enable_disable()`.

**How the middleware behaves**

- It enforces bit [7] (write access), bit [6] (read access), bit [2] (write once), bit [1] (no more changes) and bit [0] (never again), see the `MTB_PMBUS_ACL_BIT_*` macros.
- A change of an access control byte that is not allowed is discarded and reported through `errors_callback` as `MTB_PMBUS_ERR_ACL_WR_REJECTED`.
- Bit [2] allows one write. Only a write consumes it: a read, including the read use of a Process Call such as SMBALERT_MASK, leaves it set.
- A write is rejected while WRITE_PROTECT or bit [7] restricts the command. Clearing bit [7] does not lift an active WRITE_PROTECT, and writing WRITE_PROTECT `0x00` does not lift bit [7].
- This applies to the commands of your command table, to extended commands and to the pre-implemented commands such as PAGE and PHASE. Bits [6] and [2] also apply to the pre-implemented and extended commands. The access control bytes of extended commands are in `mtb_pmbus_stc_config_t::ext_acl_table`.
- Write protection never blocks a read. Bit [6] also applies to the Zone Read protocol: a ZONE_READ of a command with bit [6] set returns `0xFF` and is reported as `MTB_PMBUS_ERR_RD_FROM_PROT_CMD`.

**Details**

- WRITE_PROTECT never protects the pre-implemented QUERY, PAGE_PLUS_WRITE and P2_PLUS_WRITE commands: QUERY only reads, and the command embedded in PAGE_PLUS_WRITE or P2_PLUS_WRITE is checked on its own.
- A command without a write direction is not protected.
- A command that supports both Write and Process Call (ACCESS_CONTROL, SMBALERT_MASK, SECURITY_BYTE, SECURITY_BLOCK and such commands in your table) ACKs the write phase. The Process Call read works, and a write that ends with STOP is discarded and reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`.
- A write that ends with STOP to a command that supports Process Call without Write (a Process Call-only command, or Read and Process Call) is rejected and reported as `MTB_PMBUS_ERR_REQ_WR_FOR_PC_ONLY`, whether the command is protected or not.
- A write that ends with STOP without a data byte, such as a Send Byte command, is discarded for a write-protected command and reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`, because there is no data byte to NACK (Part II 19.2.6.1).
- The middleware NACKs the command code of a ZONE_READ for an unsupported command and for a command that cannot be read, such as a Send Byte command or a Process Call command without Read.

```c
/* ACCESS_CONTROL (0x0F) callback. A Write Word carries [command code][access control byte]. A Process Call
 * carries [command code][read option] and returns [command code][value]; its write phase has the same two
 * bytes, so it must not be applied as a write. */
static bool app_access_control_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    uint8_t acl_data[APP_ACCESS_CONTROL_SIZE];

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        bool is_process_call = false;

        (void)mtb_pmbus_cmd_process_call_wr_done(&qsg_pmbus_inst, &is_process_call);
        if (!is_process_call)
        {
            mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, acl_data, APP_ACCESS_CONTROL_SIZE);
            mtb_pmbus_set_acl_isr(&qsg_pmbus_inst, (uint32_t)acl_data[0U], acl_data[1U]);
            /* Keep what the middleware accepted: a discarded write leaves the byte unchanged */
            app_acl_nvm[acl_data[0U]] = mtb_pmbus_get_acl(&qsg_pmbus_inst, (uint32_t)acl_data[0U]);
            app_nvm_dirty = true;
        }
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[MTB_PMBUS_ACL_READ_RESP_SIZE];

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, acl_data, APP_ACCESS_CONTROL_SIZE);
        mtb_pmbus_status_t acl_status = mtb_pmbus_acl_read_isr(&qsg_pmbus_inst, acl_data[0U], acl_data[1U], resp);

        /* resp is valid in every case: [command code][value], or FFh FFh for a reserved read option */
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, resp, MTB_PMBUS_ACL_READ_RESP_SIZE);
        if (acl_status != MTB_PMBUS_STATUS_SUCCESS)
        {
            /* Unsupported command or reserved read option */
            app_report_invalid_data();
        }
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}
```

The template keeps what the middleware accepted in `app_acl_nvm`, indexed by the command code, and sets a flag. Writing the byte of a protected command to non-volatile memory is not done in the interrupt.

### WRITE_PROTECT

The middleware accepts only the WRITE_PROTECT values `0x00`, `0x20`, `0x40` and `0x80` on the bus (PMBus Part II Table 6). Every other value is invalid data and is NACKed on the data byte: an undefined value, and also the manufacturer specified `0x01` to `0x03`, because the middleware defines no manufacturer specific level. The NACK is reported as `MTB_PMBUS_ERR_INVALID_DATA`; the legacy callback cannot receive this bit and receives `MTB_PMBUS_ERR_APP_NACK_BYTE` instead, so configure `errors_callback_ext` to tell the two causes apart. In both cases the application reports the fault in `STATUS_CML` bit 6 (PMBus Part II 10.9.3). The middleware does not deliver `MTB_PMBUS_CMD_WRITE_DONE`. This applies to every PMBus instance (`enable_pmbus`) of a build with `MTB_PMBUS_SUPPORT_SECURITY`, whether or not `enable_security` is set.

```c
/* WRITE_PROTECT (0x10) callback. The middleware has already NACKed every value that is not 00h, 20h, 40h or
 * 80h, so the callback receives valid values only. A read returns the value in effect. */
static bool app_write_protect_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t value;

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_WRITE_PROTECT, &value, APP_WRITE_PROTECT_SIZE);
        (void)mtb_pmbus_set_write_protect_isr(&qsg_pmbus_inst, value);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        /* The value in effect, also after mtb_pmbus_set_write_protect() */
        uint8_t value = qsg_pmbus_inst.write_protect_val;

        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_WRITE_PROTECT, &value, APP_WRITE_PROTECT_SIZE);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}
```

### Persistent data and start-up

At power-up the middleware starts Unlocked, without write protection and with all access control bytes cleared. The application keeps the passkey and the access control bytes in non-volatile memory and restores them after `mtb_pmbus_init()`, before the PMBus interrupt is enabled. WRITE_PROTECT is not persistent.

```c
/* RAM copy of the persistent data. The PMBus interrupt works on the copy and sets app_nvm_dirty;
 * app_sec_process() writes the copy to non-volatile memory from the main loop. */
static uint8_t app_passkey[APP_PASSKEY_SIZE];
static uint8_t app_passkey_len = 0U;
/* true while a passkey is confirmed (the device is Locked or was locked); a key that was only set is not stored */
static bool app_passkey_stored = false;
static uint8_t app_acl_nvm[APP_ACL_NVM_SIZE];
static volatile bool app_nvm_dirty = false;

/* TODO: read app_passkey, app_passkey_len, app_passkey_stored and app_acl_nvm from your non-volatile memory.
 * Leave the zero values when the memory is empty. */
static void app_nvm_load(void)
{
}

/* TODO: write app_passkey, app_passkey_len, app_passkey_stored and app_acl_nvm to your non-volatile memory */
static void app_nvm_store(void)
{
}

/* Call in the main loop */
static void app_sec_process(void)
{
    if (app_nvm_dirty)
    {
        /* Clear the flag first: a change during the write sets it again and the next call repeats the write */
        app_nvm_dirty = false;
        app_nvm_store();
    }
}
```

```c
/* Call after mtb_pmbus_init() and before mtb_pmbus_enable(): the middleware starts Unlocked, without
 * write protection and with all access control bytes cleared. */
static mtb_pmbus_status_t app_sec_l0_restore(void)
{
    app_nvm_load();

    /* 1. Restore the access control bytes. The restore replaces a byte */
    mtb_pmbus_set_acl_from_nvm(&qsg_pmbus_inst, app_acl_nvm, APP_ACL_NVM_SIZE);

    /* 2. Apply the Profile default access control. It only sets bits, so it comes after the restore */
    mtb_pmbus_status_t status = mtb_pmbus_sec_apply_default_acl_isr(&qsg_pmbus_inst, APP_ACL_DEFAULT_POLICY);

    /* 3. A confirmed passkey: the device starts Locked */
    if ((status == MTB_PMBUS_STATUS_SUCCESS) && app_passkey_stored)
    {
        mtb_pmbus_passkey_force_locked_isr(&qsg_pmbus_inst, 0U);
    }

    return status;
}
```

Call the functions in the order of step 6 of the Level 0 checklist. Change Step 18 of the Quick Start Guide as shown below, where the new lines are marked `New`, and call `app_sec_process()` in the main loop of your application:

```c
    status = mtb_pmbus_init(&qsg_pmbus_inst, &pmbus_cfg);

    if (MTB_PMBUS_STATUS_SUCCESS != status)
    {
        /* Handle the error status */
    }
    else
    {
        /* New: restore the saved security state before the PMBus interrupt is enabled */
        status = app_sec_l0_restore();

        if (MTB_PMBUS_STATUS_SUCCESS == status)
        {
            status = mtb_pmbus_enable(&qsg_pmbus_inst);
        }

        if (MTB_PMBUS_STATUS_SUCCESS != status)
        {
            /* Handle the error status */
        }
    }
```

```c
    /* New: in the main loop of your application */
    app_sec_process();
```

### Default access control

**What you do**

- Call `mtb_pmbus_sec_apply_default_acl()` (or `mtb_pmbus_sec_apply_default_acl_isr()` before the PMBus interrupt is enabled) after `mtb_pmbus_init()` and after you restore the access control bytes with `mtb_pmbus_set_acl_from_nvm()`. Call it again after every init or reset.
- Pass the policy: 0 applies the required defaults only. The flags add the defaults that the profile only recommends:
  - `MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS`: write access disabled and No More for the commands that change the output voltage.
  - `MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES`: write access disabled for the commands that report device attributes, such as MFR_ID and MFR_MODEL.
  - `MTB_PMBUS_ACL_DEFAULT_PROTECT_LOCKS`: write access disabled and No More for PASSKEY, ACCESS_CONTROL and WRITE_PROTECT, so the device cannot be reconfigured until the next reset.
- Set the access control bytes of the SMB Alert Mask Lock group (SMBALERT_MASK) and of the Fault Configuration group (voltage, current and temperature limits and fault responses) yourself with `mtb_pmbus_set_acl()` or `mtb_pmbus_set_acl_from_nvm()`: the profile gives no default for them, so there is no flag.
- A device that does not call the function keeps the default `0x00` for all commands.

**How the middleware behaves**

- The Secure Device Application Profile requires bits [5], [4] and [3] to be set for every command in a system without Security Level 3, and the STORE_* and RESTORE_* commands to be blocked permanently. The function sets bits [5], [4] and [3] for every command of your table, for the enabled pre-implemented commands and for the extended commands (these need `mtb_pmbus_stc_config_t::ext_acl_table`). The command codes `0x11` to `0x18` (STORE_* and RESTORE_*) get `0xBB`: write access and secure access disabled, NVM store and restore disabled, No More and Never Again set.
- The function needs `enable_security` and returns `MTB_PMBUS_STATUS_BAD_PARAM` on an instance without it. It walks the commands of the instance configuration.
- It only sets bits. The restore with `mtb_pmbus_set_acl_from_nvm()` replaces a byte and keeps only the mandatory bits, so the group bits applied before it would be lost. `mtb_pmbus_init()` clears the result.
- A second call with another policy adds the bits of that policy and never removes any: the protection can be raised, not lowered, until the next `mtb_pmbus_init()`.
- Afterwards bits [5], [4] and [3] cannot be cleared: an ACCESS_CONTROL write that clears them is accepted without a fault and a read still returns them set, and `mtb_pmbus_set_acl_from_nvm` sets them as well.

**Details**

- Extended commands get bits [5], [4] and [3] only, as the profile assigns its groups to standard command codes.
- The Device Attributes flag does not set No More, so an ACCESS_CONTROL write with an unlocked PASSKEY can still clear write access for these commands.

Hints:
- `APP_ACL_DEFAULT_POLICY` of the template is 0: only the defaults that the Profile requires are applied. `MTB_PMBUS_ACL_DEFAULT_PROTECT_LOCKS` disables write access to PASSKEY, ACCESS_CONTROL and WRITE_PROTECT permanently (No More), so the device cannot be reconfigured until the next reset. Use it only for a device that is configured completely before it starts.
- The function sets the bits [4] and [3] for all commands, so a store or restore that follows these bits skips every command (see "ACCESS_CONTROL"). The STORE_* and RESTORE_* commands themselves (`0x11` to `0x18`) get `0xBB`: bit [7] blocks their writes, so the middleware rejects them and their callbacks never run. The bits [4] and [3] therefore matter for your own store and restore code, not for these callbacks.

### Reporting errors at Level 0

The template maps the security events to `STATUS_CML` bit 6 (Invalid or Unsupported Data). Replace `app_report_invalid_data()` with the code that sets the bit in your status registers, and add the other events of the classification that your product reports.

```c
/* Security events that Part II requires to be reported in STATUS_CML bit 6 (Invalid Or Unsupported Data).
 * Add the other events of the Error Event Classification that your product reports. */
#if (MTB_PMBUS_SEC_LEVEL >= 1U)
/* Security Level 1 adds the faults of the Security Memory Map */
#define APP_ERR_INVALID_DATA_MASK   (MTB_PMBUS_ERR_INVALID_DATA | MTB_PMBUS_ERR_WR_TO_PROT_CMD | \
                                     MTB_PMBUS_ERR_RD_FROM_PROT_CMD | MTB_PMBUS_ERR_ACL_WR_REJECTED | \
                                     MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR | MTB_PMBUS_ERR_SEC_MEM_OOB | \
                                     MTB_PMBUS_ERR_SEC_BLOCK_SIZE | MTB_PMBUS_ERR_SEC_ACT_BUSY)
#else
#define APP_ERR_INVALID_DATA_MASK   (MTB_PMBUS_ERR_INVALID_DATA | MTB_PMBUS_ERR_WR_TO_PROT_CMD | \
                                     MTB_PMBUS_ERR_RD_FROM_PROT_CMD | MTB_PMBUS_ERR_ACL_WR_REJECTED)
#endif

/* TODO: set bit 6 (Invalid Or Unsupported Data) of your STATUS_CML register */
static void app_report_invalid_data(void)
{
}

/* Error events of the instance (mtb_pmbus_stc_config_t::errors_callback_ext). It runs in the PMBus interrupt */
static void app_error_callback(uint64_t events, uint8_t cmd_code, bool cmd_is_ext)
{
    (void)cmd_code;
    (void)cmd_is_ext;

    if ((events & APP_ERR_INVALID_DATA_MASK) != 0U)
    {
        app_report_invalid_data();
    }
}
```

### Other PMBus 1.5 changes at Level 0

- **Revision.** Set `revision` to `MTB_PMBUS_REVISION_1_5` and enable PEC on the instance.
- **Extended error callback.** `errors_callback_ext` receives the 64-bit error set, including `MTB_PMBUS_ERR_INVALID_DATA` (bit 32). A legacy `errors_callback` receives that error as `MTB_PMBUS_ERR_APP_NACK_BYTE`.
- **Read-only use of Process Call commands.** A Process Call command that has a write direction is not blocked for its read use: WRITE_PROTECT, bit [7] of the access control byte and a Locked PASSKEY ACK the write phase, and the decision is made at the repeated START (a read is allowed) or at the STOP (a write is discarded and reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`). A read is never blocked by WRITE_PROTECT, and the ACCESS_CONTROL read still works while PASSKEY is Locked.
- **Block count window of PASSKEY.** Counts of 2 to the larger of 8 and the PASSKEY `data_size` are accepted in every state. See "PASSKEY states".
- **WRITE_PROTECT.** Only `0x00`, `0x20`, `0x40` and `0x80` are valid values. See "WRITE_PROTECT".
- **Zone Read.** Bit [6] of the access control byte (read access) also applies to Zone Read. See "Default access control".
- **Number of failed attempts.** `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` sets the limit, 14 by default.

### Migrating from 1.4.0

Version 1.4.0 already supports Security Level 0. These changes need a decision in an existing application:

| Change in 1.5.0 | Action |
|---|---|
| PASSKEY and ACCESS_CONTROL are write-protected like any other command: while WRITE_PROTECT is not `0x00`, a PASSKEY write is NACKed (`MTB_PMBUS_ERR_WR_TO_PROT_CMD`) and an ACCESS_CONTROL write is discarded at the STOP with the same error (breaking change). | Write WRITE_PROTECT `0x00` first, then the passkey. Check the unlock sequence of your host tools. |
| WRITE_PROTECT validates the value (breaking change): every value other than `0x00`, `0x20`, `0x40` and `0x80` is NACKed and reported as `MTB_PMBUS_ERR_INVALID_DATA`. Up to 1.4.0 an unknown value was accepted and protected all commands. | Use `mtb_pmbus_set_write_protect_isr()` in the callback (it validates and returns a status). `mtb_pmbus_apply_write_protect()` keeps the old behaviour for values that do not come from the bus. Configure `errors_callback_ext` to receive the new error. |
| A Locked PASSKEY no longer reports `MTB_PMBUS_ERR_WR_LESS_BYTES` and no longer honours a NACK from the callback. A LockedOut PASSKEY ACKs counts above the maximum, and a Locked PASSKEY reports `MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG` for them. | No action. The error handling no longer reveals failed attempts to the controller. |
| `passkey_match_cb` is new. | Set it. Without it the middleware cannot NACK an invalid value in the state SetNotLocked, and a prefix of the stored key is accepted. |
| `mtb_pmbus_sec_apply_default_acl()` is new. | Call it after the restore of the access control bytes if your product needs the Profile default access control. |

### Complete Level 0 template

Put the template into the source file of the Quick Start Guide (`main.c`), after the definitions of `qsg_pmbus_inst`, `pmbus_hw_cfg`, `pmbus_gen_callback` and the callbacks of your own commands. Remove the `cmd_table` and `pmbus_cfg` of the Quick Start Guide: the template contains both, and its `cmd_table` has a place for the commands of your application. Copy the code as it is, or take the parts that you need. All functions of the template are `static`, so they need no prototypes. Then change Step 18 of the Quick Start Guide and the main loop of your application as shown in the last two blocks.

```c
/* Command codes of the Security Level 0 commands */
#define APP_CMD_PASSKEY                 (0x0EU)
#define APP_CMD_ACCESS_CONTROL          (0x0FU)
#define APP_CMD_WRITE_PROTECT           (0x10U)

/* Data sizes. PASSKEY accepts keys of 2 to 8 bytes; a larger size accepts longer keys */
#define APP_PASSKEY_SIZE                (8U)
#define APP_ACCESS_CONTROL_SIZE         (2U)
#define APP_WRITE_PROTECT_SIZE          (1U)

/* The access control bytes are indexed by command code */
#define APP_ACL_NVM_SIZE                (256U)

/* Selects the optional default groups of mtb_pmbus_sec_apply_default_acl_isr(). 0 = mandatory defaults only */
#define APP_ACL_DEFAULT_POLICY          (0U)

/* The PASSKEY buffer has one extra byte for the block count */
static uint8_t app_passkey_buffer[APP_PASSKEY_SIZE + 1U];
static uint8_t app_access_control_buffer[APP_ACCESS_CONTROL_SIZE];
static uint8_t app_write_protect_buffer[APP_WRITE_PROTECT_SIZE];

/* RAM copy of the persistent data. The PMBus interrupt works on the copy and sets app_nvm_dirty;
 * app_sec_process() writes the copy to non-volatile memory from the main loop. */
static uint8_t app_passkey[APP_PASSKEY_SIZE];
static uint8_t app_passkey_len = 0U;
/* true while a passkey is confirmed (the device is Locked or was locked); a key that was only set is not stored */
static bool app_passkey_stored = false;
static uint8_t app_acl_nvm[APP_ACL_NVM_SIZE];
static volatile bool app_nvm_dirty = false;

/* TODO: read app_passkey, app_passkey_len, app_passkey_stored and app_acl_nvm from your non-volatile memory.
 * Leave the zero values when the memory is empty. */
static void app_nvm_load(void)
{
}

/* TODO: write app_passkey, app_passkey_len, app_passkey_stored and app_acl_nvm to your non-volatile memory */
static void app_nvm_store(void)
{
}

/* Call in the main loop */
static void app_sec_process(void)
{
    if (app_nvm_dirty)
    {
        /* Clear the flag first: a change during the write sets it again and the next call repeats the write */
        app_nvm_dirty = false;
        app_nvm_store();
    }
}

/* Security events that Part II requires to be reported in STATUS_CML bit 6 (Invalid Or Unsupported Data).
 * Add the other events of the Error Event Classification that your product reports. */
#if (MTB_PMBUS_SEC_LEVEL >= 1U)
/* Security Level 1 adds the faults of the Security Memory Map */
#define APP_ERR_INVALID_DATA_MASK   (MTB_PMBUS_ERR_INVALID_DATA | MTB_PMBUS_ERR_WR_TO_PROT_CMD | \
                                     MTB_PMBUS_ERR_RD_FROM_PROT_CMD | MTB_PMBUS_ERR_ACL_WR_REJECTED | \
                                     MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR | MTB_PMBUS_ERR_SEC_MEM_OOB | \
                                     MTB_PMBUS_ERR_SEC_BLOCK_SIZE | MTB_PMBUS_ERR_SEC_ACT_BUSY)
#else
#define APP_ERR_INVALID_DATA_MASK   (MTB_PMBUS_ERR_INVALID_DATA | MTB_PMBUS_ERR_WR_TO_PROT_CMD | \
                                     MTB_PMBUS_ERR_RD_FROM_PROT_CMD | MTB_PMBUS_ERR_ACL_WR_REJECTED)
#endif

/* TODO: set bit 6 (Invalid Or Unsupported Data) of your STATUS_CML register */
static void app_report_invalid_data(void)
{
}

/* Error events of the instance (mtb_pmbus_stc_config_t::errors_callback_ext). It runs in the PMBus interrupt */
static void app_error_callback(uint64_t events, uint8_t cmd_code, bool cmd_is_ext)
{
    (void)cmd_code;
    (void)cmd_is_ext;

    if ((events & APP_ERR_INVALID_DATA_MASK) != 0U)
    {
        app_report_invalid_data();
    }
}

/* PASSKEY match callback (mtb_pmbus_stc_config_t::passkey_match_cb). The middleware calls it at the
 * last data byte of a PASSKEY write in the state SetNotLocked and NACKs that byte when it returns false. */
static bool app_passkey_match_callback(mtb_pmbus_stc_t *inst, const uint8_t *value, uint8_t len)
{
    (void)inst;

    return (len == app_passkey_len) && (memcmp(value, app_passkey, len) == 0);
}

/* PASSKEY (0x0E) callback. A Block Write sets, confirms or presents the passkey; a Block Read
 * returns the state byte. The middleware runs the state machine, the application stores the key. */
static bool app_passkey_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t count = 0U;
        uint8_t rx_data[APP_PASSKEY_SIZE];
        bool is_zero_key = true;

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, &count);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, rx_data, count);

        for (uint8_t index = 0U; index < count; index++)
        {
            if (rx_data[index] != 0U)
            {
                is_zero_key = false;
                break;
            }
        }

        bool key_matched = (count == app_passkey_len) && (memcmp(rx_data, app_passkey, count) == 0);

        /* A new key is kept in RAM while the state is Unlocked; it is persisted when it locks the device */
        if ((mtb_pmbus_get_passkey_state_isr(&qsg_pmbus_inst) == MTB_PMBUS_PASSKEY_ST_UNLOCKED) && !is_zero_key)
        {
            (void)memcpy(app_passkey, rx_data, count);
            app_passkey_len = count;
        }
        /* The middleware moves to the next state: Unlocked, SetNotLocked, Locked or LockedOut */
        mtb_pmbus_passkey_transition_isr(&qsg_pmbus_inst, key_matched, is_zero_key);

        /* Persist the key when it locks the device; forget it when the device is Unlocked again */
        mtb_pmbus_passkey_state_t state = mtb_pmbus_get_passkey_state_isr(&qsg_pmbus_inst);

        if ((state == MTB_PMBUS_PASSKEY_ST_LOCKED) && !app_passkey_stored)
        {
            app_passkey_stored = true;
            app_nvm_dirty = true;
        }
        else if (state == MTB_PMBUS_PASSKEY_ST_UNLOCKED)
        {
            (void)memset(app_passkey, 0, sizeof(app_passkey));
            app_passkey_len = 0U;
            if (app_passkey_stored)
            {
                app_passkey_stored = false;
                app_nvm_dirty = true;
            }
        }
        else
        {
            /* SetNotLocked and LockedOut: nothing to persist */
        }
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        /* 0x00, 0x10 + number of failed attempts when Locked, or 0x1F when LockedOut */
        uint8_t state_byte = mtb_pmbus_get_passkey_read_byte_isr(&qsg_pmbus_inst);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, &state_byte, 1U);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* ACCESS_CONTROL (0x0F) callback. A Write Word carries [command code][access control byte]. A Process Call
 * carries [command code][read option] and returns [command code][value]; its write phase has the same two
 * bytes, so it must not be applied as a write. */
static bool app_access_control_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    uint8_t acl_data[APP_ACCESS_CONTROL_SIZE];

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        bool is_process_call = false;

        (void)mtb_pmbus_cmd_process_call_wr_done(&qsg_pmbus_inst, &is_process_call);
        if (!is_process_call)
        {
            mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, acl_data, APP_ACCESS_CONTROL_SIZE);
            mtb_pmbus_set_acl_isr(&qsg_pmbus_inst, (uint32_t)acl_data[0U], acl_data[1U]);
            /* Keep what the middleware accepted: a discarded write leaves the byte unchanged */
            app_acl_nvm[acl_data[0U]] = mtb_pmbus_get_acl(&qsg_pmbus_inst, (uint32_t)acl_data[0U]);
            app_nvm_dirty = true;
        }
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[MTB_PMBUS_ACL_READ_RESP_SIZE];

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, acl_data, APP_ACCESS_CONTROL_SIZE);
        mtb_pmbus_status_t acl_status = mtb_pmbus_acl_read_isr(&qsg_pmbus_inst, acl_data[0U], acl_data[1U], resp);

        /* resp is valid in every case: [command code][value], or FFh FFh for a reserved read option */
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, resp, MTB_PMBUS_ACL_READ_RESP_SIZE);
        if (acl_status != MTB_PMBUS_STATUS_SUCCESS)
        {
            /* Unsupported command or reserved read option */
            app_report_invalid_data();
        }
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* WRITE_PROTECT (0x10) callback. The middleware has already NACKed every value that is not 00h, 20h, 40h or
 * 80h, so the callback receives valid values only. A read returns the value in effect. */
static bool app_write_protect_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t value;

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_WRITE_PROTECT, &value, APP_WRITE_PROTECT_SIZE);
        (void)mtb_pmbus_set_write_protect_isr(&qsg_pmbus_inst, value);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        /* The value in effect, also after mtb_pmbus_set_write_protect() */
        uint8_t value = qsg_pmbus_inst.write_protect_val;

        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_WRITE_PROTECT, &value, APP_WRITE_PROTECT_SIZE);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

static mtb_pmbus_stc_config_cmd_t cmd_table[] =
{
    /* Your own commands go here, for example the two commands of the Target Mode Quick Start Guide with new codes (not 0x0D to 0x18, 0x70 to 0x72) */

    {
        .cmd_code   = APP_CMD_PASSKEY,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD |
                      MTB_PMBUS_CMD_CAP_BLOCK | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_passkey_buffer,
        .callback   = app_passkey_callback,
        .data_size  = APP_PASSKEY_SIZE,
    },
    {
        .cmd_code   = APP_CMD_ACCESS_CONTROL,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL |
                      MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_access_control_buffer,
        .callback   = app_access_control_callback,
        .data_size  = APP_ACCESS_CONTROL_SIZE,
    },
    {
        .cmd_code   = APP_CMD_WRITE_PROTECT,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD |
                      MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_write_protect_buffer,
        .callback   = app_write_protect_callback,
        .data_size  = APP_WRITE_PROTECT_SIZE,
    },
};

static mtb_pmbus_stc_config_t pmbus_cfg =
{
    /* Kept from the Quick Start Guide: use the values of your project */
    .hw_config = &pmbus_hw_cfg,
    .address = PMBUS_DEVICE_ADDRESS,
    .enable_smbalert = false,
    .enable_pmbus = true,
    .num_pages = PMBUS_TOTAL_NUM_PAGES,
    .num_phases = 0U,
    .enable_zone = false,
    .impl_cmd_mask = MTB_PMBUS_IMPL_CMD_PAGE_EN,
    .cmd_table = cmd_table,
    .cmd_num = (uint8_t)(sizeof(cmd_table) / sizeof(cmd_table[0U])),
    .enable_gen_call_addr = false,
    .gen_callback = pmbus_gen_callback,
    .speed = MTB_PMBUS_SPEED_100,
    .enable_ieee_format = false,

    /* Security: set or changed for the Quick Start Guide configuration */
    /* Enforces PEC on PASSKEY writes and on the commands with MTB_PMBUS_CMD_CAP_PEC_MANDATORY */
    .enable_pec = true,
    .errors_callback = NULL,
    /* Receives the 64-bit error set; replaces errors_callback */
    .errors_callback_ext = app_error_callback,
    /* The instance follows the security requirements */
    .enable_security = true,
    .passkey_match_cb = app_passkey_match_callback,
    .revision = MTB_PMBUS_REVISION_1_5,
};/* [SEC_L0_CONFIG] */

/* Call after mtb_pmbus_init() and before mtb_pmbus_enable(): the middleware starts Unlocked, without
 * write protection and with all access control bytes cleared. */
static mtb_pmbus_status_t app_sec_l0_restore(void)
{
    app_nvm_load();

    /* 1. Restore the access control bytes. The restore replaces a byte */
    mtb_pmbus_set_acl_from_nvm(&qsg_pmbus_inst, app_acl_nvm, APP_ACL_NVM_SIZE);

    /* 2. Apply the Profile default access control. It only sets bits, so it comes after the restore */
    mtb_pmbus_status_t status = mtb_pmbus_sec_apply_default_acl_isr(&qsg_pmbus_inst, APP_ACL_DEFAULT_POLICY);

    /* 3. A confirmed passkey: the device starts Locked */
    if ((status == MTB_PMBUS_STATUS_SUCCESS) && app_passkey_stored)
    {
        mtb_pmbus_passkey_force_locked_isr(&qsg_pmbus_inst, 0U);
    }

    return status;
}
```

Step 18 of the Quick Start Guide, with the new lines:

```c
    status = mtb_pmbus_init(&qsg_pmbus_inst, &pmbus_cfg);

    if (MTB_PMBUS_STATUS_SUCCESS != status)
    {
        /* Handle the error status */
    }
    else
    {
        /* New: restore the saved security state before the PMBus interrupt is enabled */
        status = app_sec_l0_restore();

        if (MTB_PMBUS_STATUS_SUCCESS == status)
        {
            status = mtb_pmbus_enable(&qsg_pmbus_inst);
        }

        if (MTB_PMBUS_STATUS_SUCCESS != status)
        {
            /* Handle the error status */
        }
    }
```

In the main loop of your application:

```c
    /* New: in the main loop of your application */
    app_sec_process();
```

### Checking the configuration at Level 0

The checks need a host that sends block transactions and Process Calls with PEC. The package contains the example script `tools/pmbus_provision.py` (see "Example host script for provisioning" in the chapter Security Level 1). Its command `passkey` generates a PASSKEY value and locks the target with it (steps 2 and 3 below), and its command `selftest` runs the flow without hardware. The script uses a Linux I2C adapter through the `smbus2` package, or your own transport class. For the other transactions, for example the Process Call of ACCESS_CONTROL, use the controller mode of this middleware, which calculates the PEC (see the [Controller Mode Quick Start Guide](controller_mode_quick_start.md) and the protocols in [Design Considerations: Protocols and Features](design_considerations_protocols_and_features.md)), or another PMBus host tool.

PASSKEY writes need PEC. ACCESS_CONTROL and WRITE_PROTECT need it only if you add `MTB_PMBUS_CMD_CAP_PEC_MANDATORY` to their entries. The expected results follow from the rules in this chapter:

| Step | Transaction | Expected result |
|---|---|---|
| 1 | Block Read PASSKEY (`0x0E`) | The state byte `0x00` (Unlocked). |
| 2 | Block Write PASSKEY with a key of 4 bytes | ACK. A read still returns `0x00` (SetNotLocked). |
| 3 | Block Write PASSKEY with the same key | ACK. A read returns `0x10` (Locked). |
| 4 | Block Write PASSKEY with another key | ACK without an error indication. A read returns `0x11`: the number of failed attempts is added to `0x10`. |
| 5 | Process Call ACCESS_CONTROL (`0x0F`) with the command code of PASSKEY and the read option `0x00` | The response holds the command code and its access control byte. |
| 6 | Write Byte WRITE_PROTECT (`0x10`) with `0x80`, then Read Byte | The value `0x80`. A write to any other command is NACKed and reported as `MTB_PMBUS_ERR_WR_TO_PROT_CMD`. |
| 7 | Write Byte WRITE_PROTECT with `0x01` | NACK on the data byte; the callback of `errors_callback_ext` receives `MTB_PMBUS_ERR_INVALID_DATA`. |
| 8 | Write WRITE_PROTECT `0x00`, write the key, then write a key of zeros | The state returns to `0x00` (Unlocked). |

Repeat step 4 `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` times to see the state `0x1F` (LockedOut), and reset the device to leave it.

### Troubleshooting Level 0

| Symptom | Cause |
|---|---|
| `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_L0_CMDS_MISSING` | One of PASSKEY, ACCESS_CONTROL or WRITE_PROTECT is not in `cmd_table`. Ask `mtb_pmbus_sec_check_l0_cmds()` for the missing commands. |
| `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` | `enable_security` is `true` and `enable_pmbus` is `false`, or the configuration check found another error. |
| The build stops with "MTB_PMBUS_SUPPORT_SECURITY requires MTB_PMBUS_SUPPORT_PEC" | PEC is disabled in `mtb_pmbus_conf.h`. |
| `mtb_pmbus_sec_apply_default_acl_isr()` returns `MTB_PMBUS_STATUS_BAD_PARAM` | The instance has `enable_security` set to `false`, the policy has an unknown bit, or the instance has extended commands and no `ext_acl_table`. |
| A PASSKEY write is NACKed | WRITE_PROTECT is not `0x00`, or the block count is 0 or 1 or above the maximum. In the state SetNotLocked, the value is neither all-zero nor the stored key. |
| A PASSKEY write is ACKed but the device stays Locked | The key is wrong. Failed attempts are counted and not reported to the controller. After `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` attempts the state is LockedOut until the next power cycle. |
| An ACCESS_CONTROL write has no effect | The device is Locked, WRITE_PROTECT is set, or the access control byte of the command has No More or Never Again set. The middleware reports `MTB_PMBUS_ERR_WR_TO_PROT_CMD` or `MTB_PMBUS_ERR_ACL_WR_REJECTED`. |
| Access control bytes are lost after a reset | The restore with `mtb_pmbus_set_acl_from_nvm()` is missing or runs after the PMBus interrupt is enabled, or `app_nvm_store()` is not called. |

## Security Level 1

### What Level 1 provides

Security Level 1 includes the three commands of Security Level 0 (see the chapter Security Level 0) and adds three more.

When `MTB_PMBUS_SUPPORT_SECURITY` is `1U` and `MTB_PMBUS_SEC_LEVEL` is `1U` or higher, the middleware keeps the Security Memory Map defined in the PMBus Specification Part IV: a 256-byte register space with a 32-byte data window (addresses 0x20-0x3F) into three buffer regions. The application registers the three security transport commands in `mtb_pmbus_stc_config_t::cmd_table` and calls the helper APIs from the command callbacks, in the same way as for any other command. All three commands require PEC: set `MTB_PMBUS_CMD_CAP_PEC_MANDATORY` in `cmd_cap` and `mtb_pmbus_stc_config_t::enable_pec` to true, otherwise `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_L1_CMDS_MISSING`.

- **SECURITY_BYTE (0x70)** - Write Word / Process Call. Reads and writes one Security Memory Map byte: `mtb_pmbus_sec_mem_read_isr`, `mtb_pmbus_sec_mem_write_isr`.
- **SECURITY_BLOCK (0x71)** - Block Write / Block Write-Block Read Process Call. Reads and writes consecutive Security Memory Map bytes starting at an address: `mtb_pmbus_sec_block_read_isr`, `mtb_pmbus_sec_block_write_isr`.
- **SECURITY_AUTOINCREMENT (0x72)** - Block Write / Block Read. Transfers bulk data through the data window to or from a buffer region, and moves the window after every block: `mtb_pmbus_sec_autoinc_write_isr`, `mtb_pmbus_sec_autoinc_read_isr`.

The buffer regions are stored by the application. Provide `mtb_pmbus_sec_hal_t::region_cb`, which the middleware calls once per byte of window access and once per byte of the attestation nonce and MAC (`len` is always 1). Return an error only for an undefined region or an address past the end of the region.

**Level 1 and the Profile.** Secure Device Application Profile Table 4-1 requires PASSKEY and SECURITY_BYTE at Level 1. It lists SECURITY_BLOCK and SECURITY_AUTOINCREMENT, with a minimum block length of 8 bytes, at Level 3, and ACCESS_CONTROL at Level 0. The middleware requires all of them at Level 1 and requires a block length of 8 within the configured block size ranges. This is stricter than the Profile. A device that follows the requirements of the middleware also meets the command requirements of the Profile.

### Level 1 configuration checklist

Follow the steps from top to bottom. A complete template that implements all steps and includes the Level 0 code is at the end of this chapter. Use it instead of the Level 0 template.

1. **Compile-time options.** Set `MTB_PMBUS_SUPPORT_SECURITY` to `1U` and `MTB_PMBUS_SEC_LEVEL` to `1U`. If needed, set the block sizes and the nonce size. Optional: `MTB_PMBUS_SUPPORT_DYN_PASSKEY` for dynamic passkeys.
2. **Instance configuration.** In `pmbus_cfg` set `enable_pmbus`, `enable_pec` and `enable_security` to `true`, `revision` to `MTB_PMBUS_REVISION_1_5`, `errors_callback_ext` to the function of step 9 and `passkey_match_cb` to the function of the Level 0 chapter. Set `sec_hal` to the security HAL object of step 5.
3. **Commands.** Register PASSKEY, ACCESS_CONTROL and WRITE_PROTECT as at Level 0. Register SECURITY_BYTE, SECURITY_BLOCK and SECURITY_AUTOINCREMENT with mandatory PEC, and READ_NONCE if the PRoT needs a nonce. Each has its buffer; a block command has `data_size` + 1 bytes.
4. **Callbacks.** Implement the Level 0 callbacks and the callbacks of the Level 1 commands.
5. **Security HAL.** Provide the buffer regions, the nonce source, the attestation, the PSK0 callbacks, the power-on reset and the output state in the security HAL object.
6. **Persistent data.** Provide non-volatile storage for the passkey, the access control bytes and the PASSKEY state for the Security Action `0x07` reset. PSK0 belongs in secure non-volatile memory.
7. **Start-up.** Restore the saved state in this order, before the PMBus interrupt is enabled:
   1. `mtb_pmbus_init()`.
   2. `mtb_pmbus_set_acl_from_nvm()`: it replaces the access control bytes.
   3. `mtb_pmbus_sec_apply_default_acl_isr()`: it only adds bits, so it comes after the restore.
   4. If a confirmed passkey is stored, `mtb_pmbus_passkey_force_locked_isr()`: the device starts Locked.
   5. `mtb_pmbus_sec_set_fw_version_isr()`: `mtb_pmbus_init()` sets the version to 0.
   6. `mtb_pmbus_passkey_restore_state_isr()` with the saved PASSKEY state, which keeps the failed attempts and LockedOut over a Security Action `0x07` reset.
   7. `mtb_pmbus_enable()`.

   The functions with the suffix `_isr` are for the PMBus interrupt and for the time before it is enabled. After that, use the variants without the suffix where they exist.
8. **Main loop.** Write changed data to non-volatile memory (`app_sec_process()` in the template). With dynamic passkeys also call `mtb_pmbus_passkey_dyn_process()`, and if you complete the attestation later, the function that does it.
9. **Errors.** Report the error events in `STATUS_CML` as described in "Reporting errors at Level 0". The template includes the faults of the Security Memory Map.

### Compile-time options and instance configuration

Add the lines for Security Level 1 to your `mtb_pmbus_conf.h`, inside the `MTB_PMBUS_MANUAL_CONFIG` guard, next to the options of the Quick Start Guide (`MTB_PMBUS_LOG_LEVEL`, `MTB_PMBUS_ENABLE_TIMEOUT`). Do not replace the file. The block size and nonce size options are shown with their default values and can be omitted. For dynamic passkeys also add `MTB_PMBUS_SUPPORT_DYN_PASSKEY` with the value `(1U)`:

```c
#ifdef MTB_PMBUS_MANUAL_CONFIG

#ifndef MTB_PMBUS_CONF_H
#define MTB_PMBUS_CONF_H

#include "mtb_pmbus_log_level.h"

/* The options of the Quick Start Guide stay here, for example MTB_PMBUS_LOG_LEVEL and MTB_PMBUS_ENABLE_TIMEOUT */

#define MTB_PMBUS_SUPPORT_SECURITY              (1U)
#define MTB_PMBUS_SEC_LEVEL                     (1U)

/* Optional: block sizes (SMBus block counts) of SECURITY_BLOCK and SECURITY_AUTOINCREMENT */
#define MTB_PMBUS_BLOCK_WRITE_SIZE_MIN          (1U)
#define MTB_PMBUS_BLOCK_WRITE_SIZE_MAX          (32U)
#define MTB_PMBUS_BLOCK_READ_SIZE_MIN           (1U)
#define MTB_PMBUS_BLOCK_READ_SIZE_MAX           (32U)
/* Optional: size of the READ_NONCE value */
#define MTB_PMBUS_NONCE_SIZE                    (32U)

#endif /* MTB_PMBUS_CONF_H */

#endif /* MTB_PMBUS_MANUAL_CONFIG */
```

Add the following line to `pmbus_cfg`, in addition to the settings of Level 0:

```c
    /* The security HAL object, see "Security HAL" */
    .sec_hal = &app_sec_hal,
```

Hints:
- The block length 8 must lie within both the write range and the read range, and both minimums must be at least 1. Otherwise the build stops with an `#error`.
- The sizes are SMBus block counts. For a SECURITY_BLOCK write the count includes the address byte, so a write carries at most `MTB_PMBUS_BLOCK_WRITE_SIZE_MAX` - 1 data bytes.
- The data window is 32 bytes wide: a block size above 32 cannot be used for SECURITY_AUTOINCREMENT.

### Commands, buffers and command table entries

```c
/* Command codes of the Security Level 1 commands, and of the optional READ_NONCE */
#define APP_CMD_READ_NONCE              (0x0DU)
#define APP_CMD_SECURITY_BYTE           (0x70U)
#define APP_CMD_SECURITY_BLOCK          (0x71U)
#define APP_CMD_SECURITY_AUTOINC        (0x72U)

/* SECURITY_BYTE carries [address][data]. The block commands carry up to the block size maximum
 * (32 by default) and cannot be wider than the 32-byte data window */
#define APP_SECURITY_BYTE_SIZE          (2U)
#define APP_SECURITY_BLOCK_SIZE         (32U)
#define APP_SECURITY_AUTOINC_SIZE       (32U)
#define APP_READ_NONCE_SIZE             (MTB_PMBUS_NONCE_SIZE)

/* Version of the firmware and the configuration (Security Memory Map 0x04 and 0x05) */
#define APP_SEC_FW_VERSION              (0x0001U)

/* Size of the PSK0 of the attestation set 0 (Keyed Hash A) */
#define APP_PSK0_SIZE                   (32U)
```

```c
static uint8_t app_security_byte_buffer[APP_SECURITY_BYTE_SIZE];
/* The buffers of the block commands have one extra byte for the block count */
static uint8_t app_security_block_buffer[APP_SECURITY_BLOCK_SIZE + 1U];
static uint8_t app_security_autoinc_buffer[APP_SECURITY_AUTOINC_SIZE + 1U];
static uint8_t app_read_nonce_buffer[APP_READ_NONCE_SIZE + 1U];
```

Add the entries to `cmd_table` of the instance. The three security commands need mandatory PEC (`MTB_PMBUS_CMD_CAP_PEC_MANDATORY`). The READ_NONCE entry is optional. SECURITY_BLOCK, SECURITY_AUTOINCREMENT and READ_NONCE are block commands: their buffers have `data_size` + 1 bytes, as in the Level 0 template. A buffer of `data_size` bytes is overrun by one byte for a full block.

```c
    {
        .cmd_code   = APP_CMD_SECURITY_BYTE,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL |
                      MTB_PMBUS_CMD_CAP_PEC_MANDATORY | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_security_byte_buffer,
        .callback   = app_security_byte_callback,
        .data_size  = APP_SECURITY_BYTE_SIZE,
    },
    {
        .cmd_code   = APP_CMD_SECURITY_BLOCK,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL | MTB_PMBUS_CMD_CAP_BLOCK |
                      MTB_PMBUS_CMD_CAP_PEC_MANDATORY | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_security_block_buffer,
        .callback   = app_security_block_callback,
        .data_size  = APP_SECURITY_BLOCK_SIZE,
    },
    {
        .cmd_code   = APP_CMD_SECURITY_AUTOINC,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_BLOCK |
                      MTB_PMBUS_CMD_CAP_PEC_MANDATORY | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_security_autoinc_buffer,
        .callback   = app_security_autoinc_callback,
        .data_size  = APP_SECURITY_AUTOINC_SIZE,
    },
    /* Optional: READ_NONCE. PEC is not mandatory for this command */
    {
        .cmd_code   = APP_CMD_READ_NONCE,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_BLOCK | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_read_nonce_buffer,
        .callback   = app_read_nonce_callback,
        .data_size  = APP_READ_NONCE_SIZE,
    },
```

Hints:
- If the entry of a security command is missing or has no mandatory PEC (or `enable_pec` is `false`), `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_L1_CMDS_MISSING`. `mtb_pmbus_sec_check_l1_cmds()` returns the missing commands in a bit mask (`MTB_PMBUS_L1_MISSING_*`).
- The `data_size` of SECURITY_BLOCK and SECURITY_AUTOINCREMENT is at least the larger of the write and read maximum (32 with the defaults), limited to the window width of 32 bytes. The middleware rejects a block count above `data_size`, although the Security Memory Map advertises the limit.
- SECURITY_BYTE, SECURITY_BLOCK, SECURITY_AUTOINCREMENT and READ_NONCE need the security HAL and the nonce state. `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` when one of them is registered on an instance with `enable_security` set to `false`.

### Command callbacks

SECURITY_BYTE accesses one byte of the Security Memory Map, SECURITY_BLOCK a range of bytes and SECURITY_AUTOINCREMENT the data window. The callbacks pass the transfers to the middleware, which implements the memory map.

```c
/* SECURITY_BYTE (0x70) callback. Write Word: [address][data] writes one byte of the Security Memory Map.
 * Process Call: the write phase sets the read address (register 0x1A) in the same way, and the read
 * returns [address][data at that address]. */
static bool app_security_byte_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t data[APP_SECURITY_BYTE_SIZE];

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BYTE, data, APP_SECURITY_BYTE_SIZE);
        (void)mtb_pmbus_sec_mem_write_isr(&qsg_pmbus_inst, data[0U], data[1U]);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[APP_SECURITY_BYTE_SIZE];

        resp[0U] = mtb_pmbus_sec_mem_read_isr(&qsg_pmbus_inst, MTB_PMBUS_SEC_MEM_READ_ADDR_PTR);
        resp[1U] = mtb_pmbus_sec_mem_read_isr(&qsg_pmbus_inst, resp[0U]);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BYTE, resp, APP_SECURITY_BYTE_SIZE);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}
```

```c
/* SECURITY_BLOCK (0x71) callback. Block Write: [address][data...] writes consecutive bytes. Block Write -
 * Block Read Process Call: the write phase is [0x1A][address][length] and queues the read response. A Block
 * Write to 0x1A with two data bytes has the same shape, so only mtb_pmbus_cmd_process_call_wr_done() tells them apart. */
static bool app_security_block_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t written_size = 0U;
        uint8_t data[APP_SECURITY_BLOCK_SIZE];
        bool is_process_call = false;

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BLOCK, &written_size);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BLOCK, data, written_size);
        (void)mtb_pmbus_cmd_process_call_wr_done(&qsg_pmbus_inst, &is_process_call);

        if (is_process_call)
        {
            uint8_t resp[APP_SECURITY_BLOCK_SIZE];

            if ((written_size == MTB_PMBUS_SEC_BLOCK_READ_SETUP_SIZE) &&
                (MTB_PMBUS_STATUS_SUCCESS == mtb_pmbus_sec_block_read_isr(&qsg_pmbus_inst, data[1U], data[2U], resp)))
            {
                mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BLOCK, resp, data[2U]);
            }
        }
        else if (written_size >= 1U)
        {
            (void)mtb_pmbus_sec_block_write_isr(&qsg_pmbus_inst, data[0U], (uint8_t)(written_size - 1U), &data[1U]);
        }
        else
        {
            /* An empty write has nothing to store */
        }
    }

    return true;
}
```

```c
/* SECURITY_AUTOINCREMENT (0x72) callback. Block Write: [N][data...] writes N bytes at the window and moves the
 * window. Block Read: N comes from READ_LENGTH (0x1B); the controller reads only FFh when N is not valid. */
static bool app_security_autoinc_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t written_size = 0U;
        uint8_t data[APP_SECURITY_AUTOINC_SIZE];

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_AUTOINC, &written_size);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_AUTOINC, data, written_size);
        (void)mtb_pmbus_sec_autoinc_write_isr(&qsg_pmbus_inst, written_size, data);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[APP_SECURITY_AUTOINC_SIZE];
        uint8_t resp_len = 0U;

        (void)mtb_pmbus_sec_autoinc_read_isr(&qsg_pmbus_inst, resp, &resp_len);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_AUTOINC, resp, resp_len);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}
```

### Profile, version and capability registers

The middleware publishes these read-only registers of the Security Memory Map (PMBus Part IV Section 12):
- 0x02 reports the security profile as the enumeration of Table 40, not as a bit mask: `MTB_PMBUS_SEC_PROFILE_LEVEL1_PASSWORD` (01h, Password/Checksum) at Security Level 1. It is independent of `mtb_pmbus_sec_get_level()`, which keeps returning the `MTB_PMBUS_SEC_LEVEL_ENCODED_*` values. 0x03 is reserved (00h).
- 0x04 and 0x05 hold the firmware and configuration version (Table 41), least significant byte first. They are 0 after `mtb_pmbus_init()`. Call `mtb_pmbus_sec_set_fw_version()` after every initialization with the version of your firmware and configuration; the meaning of the value and the rule that it does not decrease are yours.
- 0x06 is 00h at Security Level 1 (Table 43). Bit 7 (SMBALERT asserted when a security action completes) needs the Security Action 0Bh of Security Level 3, and the two gauges (bits [5:3] PSK iterations, bits [2:0] NVM updates) count features that the middleware does not provide, so the PRoT must poll the action status.

The version is published after every initialization:

```c
mtb_pmbus_sec_set_fw_version_isr(&qsg_pmbus_inst, APP_SEC_FW_VERSION);
```

### Transferring data with SECURITY_AUTOINCREMENT

1. Read the block size limits (0x10 write max, 0x11 write min, 0x12 read max, 0x13 read min) and the window width (0x14) with SECURITY_BYTE or SECURITY_BLOCK. The block size is bound by `MTB_PMBUS_BLOCK_WRITE_SIZE_MIN`/`MAX` for writes and `MTB_PMBUS_BLOCK_READ_SIZE_MIN`/`MAX` for reads, and cannot exceed the window width (32 bytes). The limits are SMBus block lengths: for SECURITY_BLOCK writes the block count includes the address byte, so a write carries at most `MTB_PMBUS_BLOCK_WRITE_SIZE_MAX` - 1 data bytes, while SECURITY_AUTOINCREMENT carries only data bytes. At Security Level 1 the configured write and read ranges must both include a block length of 8 (Secure Device Application Profile Table 4-1); the build fails otherwise.
2. Select the buffer region (`BUFFER_REGION_TARGET`, 0x1C) and set the 24-bit window low byte index (0x1D-0x1F, most significant byte first: 0x1D is Window Low Byte Index [2] and 0x1F is [0]) with SECURITY_BYTE writes. For reads, also program `READ_LENGTH` (0x1B) with the number of bytes N returned by each block read. A SECURITY_BLOCK read with Primary Read Length N stores N in `READ_LENGTH` too (PMBus Part II Section 19.6.2), so a SECURITY_AUTOINCREMENT read that follows it returns N bytes.
3. Transfer the blocks. Each block write is `[0x72][N][data bytes][PEC]` and each block read returns `[N][data bytes][PEC]`. N is the SMBus block count: the transfer always starts at the window, so there is no address byte. After every accepted block, the window low byte index advances by N.

The middleware handles the error cases as follows:
- A write block count outside the write size range, or wider than the window, is NACKed on the count byte and `MTB_PMBUS_ERR_SEC_BLOCK_SIZE` is set. A SECURITY_AUTOINCREMENT read while `READ_LENGTH` is not valid (it is 0 after start-up) returns no data: the controller reads `FFh` for every byte, including the byte count, and no valid PEC. Unlike READ_NONCE, the controller never sees a Block Size of 0. `mtb_pmbus_sec_autoinc_read_isr` reports `MTB_PMBUS_ERR_SEC_BLOCK_SIZE` and returns a length of 0, and the window low byte index does not change.
- `READ_LENGTH` accepts only a value within the read size range that is not wider than the window. A write of any other value (SECURITY_BYTE or SECURITY_BLOCK) is discarded and sets `MTB_PMBUS_ERR_SEC_BLOCK_SIZE`, and a SECURITY_BLOCK read with such a Primary Read Length is rejected and does not change it.
- PMBus Part IV Table 3 and Section 6.4.1 also require every rejected security access above (and a PEC failure) to be reported in `STATUS_CML`: bit 6 (Invalid or Unsupported Data) for an invalid size, address or region, and bit 5 (Packet Error Check Failed) for a PEC failure. The middleware only reports the cause through `errors_callback` (`MTB_PMBUS_ERR_SEC_BLOCK_SIZE`, `MTB_PMBUS_ERR_SEC_MEM_OOB`, `MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR`, `MTB_PMBUS_ERR_CORRUPTED_DATA`); setting the `STATUS_CML` bits is the application's responsibility.
- A write without a valid PEC is dropped: no data is stored and the window low byte index does not move.
- A write at an invalid window low byte index, or to an undefined region, stores nothing, sets `MTB_PMBUS_ERR_SEC_MEM_OOB` and leaves the index unchanged. A write that starts inside a region but runs past its end keeps the bytes that fit, silently discards the rest and sets no error (PMBus Part IV Section 6.4.3). A SECURITY_AUTOINCREMENT write still advances the index by N; a SECURITY_BLOCK window write never moves it.
- A SECURITY_BLOCK read whose address plus length runs past the end of the memory map (0xFF) returns the bytes up to 0xFF, then 0xFF for the rest, with a valid byte count and PEC (PMBus Part II Section 19.6.2), and sets `MTB_PMBUS_ERR_SEC_MEM_OOB`.
- A read byte that the region callback cannot provide reads as 0xFF. If the PRoT detects a PEC error in a read response, it must write the window low byte index again, because the middleware has already advanced it.
- A SECURITY_BYTE, SECURITY_BLOCK or SECURITY_AUTOINCREMENT read of a reserved address (0x40-0xCF), of a manufacturer address (0xD0-0xFF) that `sec_mem_mfr_cb` does not serve, or of a window byte of an undefined region or past the end of a region returns 0xFF (PMBus Part IV Table 3). `mtb_pmbus_sec_mem_read_isr`, `mtb_pmbus_sec_block_read_isr` and `mtb_pmbus_sec_autoinc_read_isr` report it with `MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR` or `MTB_PMBUS_ERR_SEC_MEM_OOB` through `errors_callback` at the end of the transfer, and the read response is still sent in full with its PEC. The error is stored in the instance, so call these functions only from the callbacks of the transfer being served.

### Providing the READ_NONCE command (optional)

READ_NONCE (0x0D) returns a pseudo-random number that the PRoT uses for dynamic PASSKEYs or for manufacturer specific commands (PMBus Specification Part II, Section 19.4). The command is optional and does not depend on the Security Action requests. The middleware nonce support (the nonce storage, `MTB_PMBUS_READ_NONCE_CMD_CODE`, `mtb_pmbus_get_nonce_isr()` and `mtb_pmbus_nonce_consume_isr()`) is available at Security Level 1 and above (`MTB_PMBUS_SEC_LEVEL` is `1U` or higher). There the middleware generates and stores the nonce, and the application registers the command and answers the read with the stored value. At Security Level 0 the application can still register 0x0D as an ordinary read-only Block Read command, but it has to generate and store the nonce itself.

- The middleware calls `mtb_pmbus_sec_hal_t::nonce_cb` in `mtb_pmbus_init()` and again each time the nonce has been used. The application provides the random source: the nonce needs at least 2^(N-2) entropy, with N the bit length, otherwise the device literature must state the actual value (Section 19.4.7). The nonce size is `MTB_PMBUS_NONCE_SIZE` (32 bytes by default). READ_NONCE is a plain Block Read and is not limited by the read block size published at 0x12 of the Security Memory Map (that limit covers the read portion of block process calls, Part IV Table 8); keep the nonce size within the published limits (and within 32 bytes for a Linux PMBus driver) if the PRoT must be able to read it.
- A nonce of all 0x00 or all FFh is invalid (Section 19.4.5). The middleware discards it and makes the nonce unavailable until the next attempt: in the interrupt it does not call `nonce_cb` again in the same event; `mtb_pmbus_init()` tries up to 3 times.
- Register the command as a read-only Block Read command: `MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_BLOCK` and a `data_size` of `MTB_PMBUS_NONCE_SIZE`. PEC is not mandatory for this command. A write to READ_NONCE is NACKed at the first data byte (the command code itself must be ACKed, because a read starts the same way) and the middleware raises `MTB_PMBUS_ERR_UNSUPPORTED_CMD`, not `MTB_PMBUS_ERR_REQ_WR_FOR_RD_ONLY`. Map it to `STATUS_CML` bit 7, "Invalid Or Unsupported Command Received" (Section 19.4.1 refers to Section 10.9.2). Section 10.9.3 would make a write to a read-only command an invalid data fault (bit 6); the command-specific rule of Section 19.4.1 is applied here.
- In the `MTB_PMBUS_CMD_READ_REQ` event, call `mtb_pmbus_get_nonce_isr()` and queue the result with `mtb_pmbus_cmd_update_data_isr()`, using the returned length also when it is 0. If `nonce_cb` could not provide a valid nonce, the length is 0 and the controller reads a Block Size of 0x00, which is one of the "Invalid NONCE" responses of Section 19.4.6. The next read makes one new attempt to generate the nonce.
- `nonce_cb` runs in the PMBus interrupt while SCL can be stretched: once per `mtb_pmbus_nonce_consume_isr()` and once per `mtb_pmbus_get_nonce_isr()` that finds no valid nonce (in `mtb_pmbus_init()` up to 3 times, before the interrupt is enabled). It must return well within the SMBus clock-low timeout (25 ms minimum). A slow TRNG or DRBG must serve a value generated in advance, for example from a pool that the application refills outside the interrupt. Call `mtb_pmbus_nonce_consume_isr()` when a command has used it, for example a manufacturer specific command (Section 19.4.3). With dynamic PASSKEYs the middleware does it itself for every PASSKEY comparison and generates the nonce in `mtb_pmbus_passkey_dyn_process()` instead of the interrupt, see **Providing dynamic PASSKEYs (optional)**. The middleware then erases the old nonce and generates a new one. A command callback gets the value to hash with `mtb_pmbus_get_nonce_isr()`. The hash function and the data source of a dynamic PASSKEY must be listed in the device literature (Section 19.3.10).

Callback of the command (the entry is in the command table above):

```c
/* READ_NONCE (0x0D) callback: read-only Block Read. The middleware generates the nonce; while no valid
 * nonce is available the size is 0 and the controller reads a Block Size of 00h. */
static bool app_read_nonce_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t nonce[APP_READ_NONCE_SIZE];
        uint8_t nonce_len = mtb_pmbus_get_nonce_isr(&qsg_pmbus_inst, nonce);

        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_READ_NONCE, nonce, nonce_len);
    }

    return true;
}
```

A command callback that uses the nonce, for example a manufacturer specific command, ends with:

```c
mtb_pmbus_nonce_consume_isr(&qsg_pmbus_inst);
```

### Providing dynamic PASSKEYs (optional)

A device may let the PRoT unlock it with a dynamic passkey: the PRoT writes a hash of the stored passkey and a nonce to PASSKEY instead of the stored passkey (PMBus Specification Part II, Section 19.3.10). A recorded value is useless, because every comparison uses the nonce up. The feature is optional at every Security Level. The middleware supports it from Security Level 1, because it needs the nonce support described above. The middleware contains no cryptography: the application defines the hash function and the additional data source, and the device literature must list them (Section 19.3.10).

How the PRoT uses it:

1. The PRoT reads the nonce with READ_NONCE and calculates the dynamic passkey with the hash function of the device.
2. A Locked device takes the dynamic passkey instead of the stored passkey and changes to the state SetNotLocked (Section 19.3.5, first step). The comparison used the nonce up, so the PRoT reads the next nonce.
3. The dynamic passkey of the new nonce changes the state from SetNotLocked to Unlocked. The all-zero value still changes it to Unlocked as well (Section 19.3.4, item 1).
4. A new passkey is set while the device is Unlocked and stays a static value written twice (Section 19.3.4): there is no stored passkey to calculate a hash from.

Rules of the middleware:

- While Locked, the stored (static) passkey no longer unlocks the device. The write is ACKed and no status bit is set (Section 19.3.5), and it counts as a failed attempt (Section 19.3.7), like any value that does not match.
- In the state SetNotLocked that follows an unlock step, a value that is neither all-zero nor the dynamic passkey of the current nonce is NACKed on its last data byte as an Invalid Data Fault (Section 19.3.4, item 2). The middleware makes this decision itself and ignores the return value of the callback for that byte.
- Every comparison in the state Locked and in the state SetNotLocked after an unlock step uses the nonce (Section 19.4.3): the middleware erases it and the dynamic passkey, whatever the result. The Unlocked state and a LockedOut device do not compare, so they keep the nonce.
- A new passkey (SetNotLocked to Locked), `mtb_pmbus_passkey_force_locked_isr()` and `mtb_pmbus_passkey_force_locked()` also erase them, because the dynamic passkey has to be calculated again from the stored passkey.
- A value is a dynamic passkey only when it has the size that `dyn_passkey_cb` returned. A PASSKEY write in the Locked state while no nonce is published cannot match and counts as a failed attempt, so the PRoT waits for a nonce first.

The nonce and the dynamic passkey are prepared outside of the PMBus interrupt, so that a slow hash or random number generator does not stretch SCL:

- `mtb_pmbus_passkey_dyn_process()` runs in the main loop. When a new nonce is needed (after `mtb_pmbus_init()`, after a use of the nonce and after a change of the passkey), it calls `mtb_pmbus_sec_hal_t::nonce_cb` for the nonce and `mtb_pmbus_sec_hal_t::dyn_passkey_cb` for the dynamic passkey, and then publishes both. It does nothing while nothing is needed. The interrupt is disabled only while the two values are copied. If a command used the nonce while the callbacks were running, the result is discarded and calculated again at the next call.
- The PMBus interrupt compares the received value with the published dynamic passkey and nothing else. `nonce_cb` is not called in the interrupt of an instance with `dyn_passkey_cb`; `mtb_pmbus_get_nonce_isr()` returns 0 until the nonce is published and the controller reads a Block Size of 0x00 ("Nonce Not Ready", Section 19.4.6). The PRoT repeats the read.
- `dyn_passkey_cb` returns the dynamic passkey for a given nonce. It must use the passkey that is stored at that moment, and it returns the size 0 while no passkey is set. The middleware rejects a size that is not 0 and not between 2 and `MTB_PMBUS_DYN_PASSKEY_SIZE`, and calls the callback again at the next `mtb_pmbus_passkey_dyn_process()`.

To support dynamic passkeys:

1. Define `MTB_PMBUS_SUPPORT_DYN_PASSKEY` as `1U` (the default is `0U`) and, if the dynamic passkey is not 8 bytes long, `MTB_PMBUS_DYN_PASSKEY_SIZE` (2 to 255). The options need `MTB_PMBUS_SUPPORT_SECURITY` and `MTB_PMBUS_SEC_LEVEL` 1 or higher; the compiler reports an error otherwise. `MTB_PMBUS_DYN_PASSKEY_SIZE` must not exceed the longest PASSKEY block, the larger of 8 and the PASSKEY `data_size`; otherwise `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM`.
2. Register READ_NONCE and PASSKEY as described above and set `mtb_pmbus_sec_hal_t::dyn_passkey_cb`. An instance with `dyn_passkey_cb` set to NULL keeps the static passkey and generates the nonce in the interrupt as before.
3. Keep the stored passkey where `dyn_passkey_cb` can read it. The PASSKEY callback stays the one of Security Level 0 (see "PASSKEY" in the chapter Security Level 0): it stores a new passkey while Unlocked and calls `mtb_pmbus_passkey_transition_isr()`. In the states that compare dynamically, the middleware takes the result of its own comparison and ignores the argument `key_matched`.
4. Call `mtb_pmbus_passkey_dyn_process()` in the main loop. It returns `true` when the nonce and the dynamic passkey are published, and `false` when a callback failed or the result was outdated.
5. After a restart, restore the stored passkey and call `mtb_pmbus_passkey_force_locked_isr()` as for the static passkey.

The example uses the first bytes of HMAC-SHA-256 with the stored passkey as the key and the nonce as the message. It is a test implementation: the hash function of a product is the decision of the manufacturer. `app_hmac_sha256()` is provided by the application, and `app_passkey` and `app_passkey_len` are the variables of the Level 0 template. Compile with `MTB_PMBUS_SUPPORT_DYN_PASSKEY` set to `1U`.

```c
/* Dynamic passkey (Part II Section 19.3.10): the value the host writes to PASSKEY is HMAC-SHA-256 with the
 * stored passkey as the key and the READ_NONCE value as the message, cut to MTB_PMBUS_DYN_PASSKEY_SIZE bytes.
 * The middleware calls this function from mtb_pmbus_passkey_dyn_process(), never in the PMBus interrupt. */
static cy_rslt_t app_sec_dyn_passkey_cb(mtb_pmbus_stc_t *inst, const uint8_t *nonce, uint32_t nonce_len,
                                        uint8_t *key, uint32_t *key_len)
{
    uint8_t mac[32U];
    cy_rslt_t result = CY_RSLT_SUCCESS;

    (void)inst;

    if (app_passkey_len == 0U)
    {
        /* No passkey is set: there is nothing to compare */
        *key_len = 0U;
    }
    else if (app_hmac_sha256(app_passkey, app_passkey_len, nonce, nonce_len, mac))
    {
        (void)memcpy(key, mac, MTB_PMBUS_DYN_PASSKEY_SIZE);
        *key_len = MTB_PMBUS_DYN_PASSKEY_SIZE;
    }
    else
    {
        result = (cy_rslt_t)1U;
    }

    (void)memset(mac, 0, sizeof(mac));

    return result;
}
```

Use this object instead of `app_sec_hal`, and call the function in the main loop:

```c
const mtb_pmbus_sec_hal_t app_sec_hal_dyn =
{
    .nonce_cb          = app_sec_nonce_cb,
    .attest_cb         = app_sec_attest_cb,
    .attest_algo_sets  = MTB_PMBUS_ATTEST_SET_0,
    .psk0_state_cb     = app_sec_psk0_state_cb,
    .psk0_provision_cb = app_sec_psk0_provision_cb,
    .region_cb         = app_sec_region_cb,
    .por_cb            = app_sec_por_cb,
    .output_on_cb      = app_sec_output_on_cb,
    .dyn_passkey_cb    = app_sec_dyn_passkey_cb,
};
```

```c
(void)mtb_pmbus_passkey_dyn_process(&qsg_pmbus_inst);
```

### Security HAL

The security HAL is a constant object with the callbacks that only your product can provide. `mtb_pmbus_init()` checks it when `enable_security` is `true`. Each secured instance has its own `sec_hal` pointer.

| Member | Required | Called | Template block |
|---|---|---|---|
| `nonce_cb` | yes | To generate the READ_NONCE value | Nonce |
| `attest_cb`, `attest_algo_sets` | yes | At Execute of the attestation. `attest_algo_sets` must not be 0 | Attestation |
| `psk0_state_cb`, `psk0_provision_cb` | yes | At Execute of the PSK0 provisioning | PSK0 provisioning |
| `region_cb` | yes | For every byte of the buffer regions | Buffer regions |
| `por_cb`, `output_on_cb` | yes | For the output-off power-on reset (Security Action `0x07`) | Power-on reset |
| `sec_mem_mfr_cb` | no | For the manufacturer area `0xD0` to `0xFF` of the Security Memory Map | |
| `act_state_cb` | no | When a Security Action starts or ends, for the watchdog | |
| `act_mfr_cb` | no | For manufacturer Security Actions `0x60` to `0x7E` | |
| `dyn_passkey_cb` | no | For dynamic passkeys, with `MTB_PMBUS_SUPPORT_DYN_PASSKEY` | Dynamic PASSKEYs |

Hints:
- `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` when `sec_hal` is NULL, a required callback is NULL, or `attest_algo_sets` is 0 or has bits other than the `MTB_PMBUS_ATTEST_SET_*` values.
- The object must stay valid for the lifetime of the instance. Define it as a `const` global.
- Callbacks run in the PMBus interrupt while SCL can be stretched. The exceptions are the callbacks of an instance with dynamic passkeys: `mtb_pmbus_passkey_dyn_process()` calls `nonce_cb` and `dyn_passkey_cb` from your main loop. Without dynamic passkeys `nonce_cb` is called during `mtb_pmbus_init()` and can also run in the PMBus interrupt; only that call is subject to the SCL stretching limit. Keep the callbacks short and move slow work (hashing, non-volatile memory) to the main loop.

**Secure and non-secure images (TrustZone)**

The middleware contains no cryptography and keeps no long-term key (with dynamic passkeys it holds only the one-time unlock value of `dyn_passkey_cb` until the nonce is used), so it can run in the non-secure image while the keys and the algorithms stay in the secure image. Implement the callbacks as wrappers that call secure services through non-secure callable (NSC) entry functions of your secure image:
- `attest_cb`: pass `req->set`, `req->prefix` and `req->nonce` to the secure service. PSK0, the measurement key and the hash calculation stay in the secure image, and only the MAC returns to `mtb_pmbus_sec_attest_complete` or `mtb_pmbus_sec_attest_complete_isr`. Copy the request first when the call completes later: it is valid during the callback only.
- `psk0_state_cb` and `psk0_provision_cb`: read the state from the secure image and let it store PSK0 and lock the write path.
- `region_cb`: it decides where the bytes of the buffer regions are stored, so it can forward them to the secure image.
- `dyn_passkey_cb` (optional): calculate the hash of the stored passkey and the nonce in the secure service, so that the stored passkey stays in the secure image like PSK0. Only the one-time dynamic passkey value, the result of the hash, returns to the middleware. The middleware calls it from `mtb_pmbus_passkey_dyn_process()` in your main loop, never in the PMBus interrupt, so the SCL stretching limit below does not apply to it.
- `nonce_cb`: call a secure random number generator service if your TRNG is one. An instance without `dyn_passkey_cb` calls `nonce_cb` during `mtb_pmbus_init()` and can also call it in the PMBus interrupt, so the limit below applies to the interrupt call and a slow source serves a value generated in advance. An instance with `dyn_passkey_cb` calls it from `mtb_pmbus_passkey_dyn_process()`, so the limit does not apply.

Limits:
- The callbacks run in the PMBus interrupt while SCL is stretched, except `dyn_passkey_cb` and the `nonce_cb` of an instance with `dyn_passkey_cb`. A secure call adds its latency there, and the secure stack must be large enough for the secure service. The SMBus clock-low limits apply (see the chapter Timeout Handling in [Design Considerations: Protocols and Features](design_considerations_protocols_and_features.md#timeout-handling)). The Profile requires the whole attestation calculation to complete within 10 ms (Profile 8.3.3). The middleware does not enforce this time: it is the budget of the calculation, not a timeout of the callback. A slow secure call can return and complete later, as long as the calculation as a whole meets the budget. A successful attestation ends with `mtb_pmbus_sec_attest_complete` and the MAC, and the PSK0 provisioning ends with `mtb_pmbus_sec_act_complete` (the `_isr` variants inside a PMBus interrupt context). A success status that you pass to `mtb_pmbus_sec_act_complete` for an attestation returns `MTB_PMBUS_STATUS_BAD_PARAM` and leaves the request in progress: only a failure status ends an attestation with it.
- During the PSK0 provisioning the PRoT sends PSK0 over the bus. The bytes pass through the non-secure PMBus interrupt before `region_cb` and `psk0_provision_cb` hand them over, so the non-secure image sees PSK0 once. The middleware does not store it.
- With dynamic passkeys the bus carries a hash instead of the stored passkey, but the host still sets the stored passkey with a PASSKEY write in the state Unlocked. That value passes through the non-secure PASSKEY callback before your code hands it to the secure image.

**Buffer regions**

```c
/* Buffer regions of the Security Memory Map (Part IV Table 13). Region 0 returns the MAC of the
 * attestation, region 1 receives the nonce of the attestation and PSK0. Region 2 is for firmware
 * updates, which the middleware does not provide: it is undefined here. */
static uint8_t app_region0[MTB_PMBUS_ATTEST_MAC_MAX_SIZE];
static uint8_t app_region1[MTB_PMBUS_ATTEST_NONCE_SIZE];

/* The middleware calls it once per byte (len is always 1). Return an error only for an undefined region or
 * an address past the end of the region. */
static cy_rslt_t app_sec_region_cb(uint8_t region, uint32_t addr, uint32_t len, uint8_t *buf, bool write)
{
    uint8_t *backing = NULL;
    uint32_t backing_size = 0U;
    cy_rslt_t result = CY_RSLT_SUCCESS;

    if (region == 0U)
    {
        backing = app_region0;
        backing_size = sizeof(app_region0);
    }
    else if (region == 1U)
    {
        backing = app_region1;
        backing_size = sizeof(app_region1);
    }
    else
    {
        /* Undefined region */
    }

    if ((backing == NULL) || ((addr + len) > backing_size))
    {
        result = (cy_rslt_t)1U;
    }
    else if (write)
    {
        (void)memcpy(&backing[addr], buf, len);
    }
    else
    {
        (void)memcpy(buf, &backing[addr], len);
    }

    return result;
}
```

**Nonce**

```c
/* TODO: fill out with len random bytes from your true random number generator. Return false when no random
 * number is available: the nonce is then not ready and READ_NONCE returns a Block Size of 0. */
static bool app_random_bytes(uint8_t *out, uint32_t len)
{
    (void)out;
    (void)len;

    return false;
}

/* The middleware calls it in mtb_pmbus_init() and each time the nonce has been used. It runs in the PMBus
 * interrupt while SCL can be stretched, so it must return well within 25 ms. A slow generator serves a
 * value from a pool that the main loop refills. */
static cy_rslt_t app_sec_nonce_cb(uint32_t requested_len, uint8_t *out, uint32_t *actual_len)
{
    cy_rslt_t result = (cy_rslt_t)1U;

    if (app_random_bytes(out, requested_len))
    {
        *actual_len = requested_len;
        result = CY_RSLT_SUCCESS;
    }

    return result;
}
```

**Power-on reset and output state**

```c
/* TODO: keep the PASSKEY state over the reset, for example in a retention register or in non-volatile memory */
static void app_nvm_save_passkey_state(uint8_t state_byte)
{
    (void)state_byte;
}

static uint8_t app_nvm_load_passkey_state(void)
{
    return 0U;
}

/* Output-off power-on reset (Security Action 0x07). The reset must not clear the PASSKEY failed-attempt
 * counter, also not in the state LockedOut. Save the state byte, app_sec_l1_restore() restores it. */
static cy_rslt_t app_sec_por_cb(void)
{
    app_nvm_save_passkey_state(mtb_pmbus_get_passkey_read_byte_isr(&qsg_pmbus_inst));
    NVIC_SystemReset();

    return CY_RSLT_SUCCESS;
}

/* TODO: return true when any output of the device is enabled; the reset is refused then */
static bool app_sec_output_on_cb(void)
{
    return false;
}
```

**The HAL object**

```c
static const mtb_pmbus_sec_hal_t app_sec_hal =
{
    .nonce_cb          = app_sec_nonce_cb,
    .attest_cb         = app_sec_attest_cb,
    /* The attestation sets that app_sec_attest_cb() implements */
    .attest_algo_sets  = MTB_PMBUS_ATTEST_SET_0,
    .psk0_state_cb     = app_sec_psk0_state_cb,
    .psk0_provision_cb = app_sec_psk0_provision_cb,
    .region_cb         = app_sec_region_cb,
    .por_cb            = app_sec_por_cb,
    .output_on_cb      = app_sec_output_on_cb,
    /* Optional callbacks: NULL leaves the feature out */
    .sec_mem_mfr_cb    = NULL,
    .act_state_cb      = NULL,
    .act_mfr_cb        = NULL,
};
```

### Running Security Actions

The Security Action request engine of the PMBus Specification Part IV Section 7 is part of `mtb_pmbus_sec_mem_write_isr`, `mtb_pmbus_sec_block_write_isr` and `mtb_pmbus_sec_autoinc_write_isr`, so the command callbacks need no additional code. The PRoT requests an action with this sequence:

1. Start: write `0x80` OR the opcode to the Security Action request register (0x19).
2. Write Security Action details [0] (0x17) and then details [1] (0x18). Both are mandatory, also for an action that defines no details. Writing the most recent details register again is accepted, so the PRoT may repeat it after a PEC error (Part IV Section 7.4); writing details [0] after details [1] is not.
3. Write the data of the action to the buffer regions: region 2 first, then region 1, then region 0, with strictly increasing addresses inside a region. Skip a region that the action does not use. A buffer write cannot be repeated: after a PEC error the PRoT restarts the request from step 1.
4. Execute: write the opcode (bit 7 clear) to 0x19.
5. Poll the action status (0x15).

Writes to other registers (for example the buffer region target and the window low byte index) and reads are not part of the order check. The action status changes only when Execute is written:

| Condition at Execute | Action status (0x15) |
|---|---|
| No Start pending, a step missing, repeated or out of order, or the opcode differs from the one in Start | `MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET` (0xFD) |
| The opcode is not supported | `MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED` (0xF6) |
| Otherwise | `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS` (0xFF), then the result of the action |

A Start that arrives before Execute aborts the pending request. A write to a buffer region while no request is pending sets the action status to `MTB_PMBUS_SEC_ACT_STATUS_IDLE` (0x00), whatever it was, because the PRoT can no longer tell whether a result that it reads from the regions was altered by something other than the target (Part IV Section 7.1). The PRoT reads the status of a failed action before it writes to a region outside of a request. `mtb_pmbus_sec_act_get_status` returns the status.

The following actions are available. Provide the callbacks in `mtb_pmbus_sec_hal_t`:

- **Output-off power-on reset (0x07)**, PMBus Specification Part IV Section 10.4.2. Both details registers must be `MTB_PMBUS_SEC_ACT_POR_DETAILS` (0xFF), otherwise the status is `MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS` (0xF7). The middleware calls `mtb_pmbus_sec_hal_t::output_on_cb` and, if an output is enabled, ends with `MTB_PMBUS_SEC_ACT_STATUS_BLOCKED` (0xFE). Otherwise it calls `mtb_pmbus_sec_hal_t::por_cb`, which resets the device and does not return. After the reset the status and the details registers are 0x00. A power-on reset request must not clear the PASSKEY failed-attempt counter, also not in the state LockedOut (Part IV 10.4.2, Part II 19.3.7): in `por_cb`, save the PASSKEY state byte (`mtb_pmbus_get_passkey_read_byte_isr`) to non-volatile memory, and restore it after `mtb_pmbus_init()` with `mtb_pmbus_passkey_restore_state_isr`. `mtb_pmbus_passkey_force_locked_isr` cannot restore LockedOut, because it limits the count to `MTB_PMBUS_PASSKEY_MAX_FAIL_CNT` - 1. A power cycle may reset the counter; state it in the device literature (Part II 19.3.7).
- **Manufacturer actions (0x60-0x7E)**, reserved for the manufacturer by the specification. Provide `mtb_pmbus_sec_hal_t::act_mfr_cb`; it receives the opcode and the two details and returns the final status: `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED`, a manufacturer defined code (`MTB_PMBUS_SEC_ACT_STATUS_MFR_FIRST` to `MTB_PMBUS_SEC_ACT_STATUS_MFR_LAST`) or a failure code of PMBus Specification Part IV Table 12. Any other value is replaced by `MTB_PMBUS_SEC_ACT_STATUS_FAILED` (0xF0). Without the callback these opcodes end with 0xF6.
- **Device attestation (0x00)**, PMBus Specification Part IV Section 8.3 and 8.4. The middleware runs the request and the application calculates the MAC in `mtb_pmbus_sec_hal_t::attest_cb`. See **Attestation of the target** below.
- **PSK0 provisioning (0x05)**, PMBus Specification Part IV Section 8.1.3. The middleware runs the request and the application stores the key in `mtb_pmbus_sec_hal_t::psk0_provision_cb`. See **PSK0 provisioning** below.
- Every other opcode, including the Security Level 2 actions PSK iteration (0x04) and PSK lock (0x06), ends with `MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED`.

**Actions that finish later**

A manufacturer action that returns `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS` keeps running. The application ends it with `mtb_pmbus_sec_act_complete` (or `mtb_pmbus_sec_act_complete_isr` inside a PMBus callback) and the final status. The attestation always runs this way and has its own completion functions; the generic ones accept only failure statuses (for example the watchdog status) for an attestation. The PSK0 provisioning also always runs this way and ends with the generic ones. While an action is in progress:

- A write to the details (0x17, 0x18), the request (0x19) or the data window (0x20-0x3F), with any of the three commands, is discarded and `MTB_PMBUS_ERR_SEC_ACT_BUSY` is set. PMBus Specification Part IV Section 7.3 requires the application to report it in `STATUS_CML` bit 6 (Invalid or Unsupported Data), in the same way as the other errors of the security commands. A SECURITY_BLOCK write that reaches one of these addresses is rejected as a whole.
- Reads and the writes to the registers 0x1A-0x1F still work, so the PRoT can poll the status.

The middleware has no timer: the application provides the watchdog that the specification requires for an action that may freeze (PMBus Specification Part IV Section 7.3). Provide `mtb_pmbus_sec_hal_t::act_state_cb`: it is called with `in_progress` true when an action starts running and with false when it ends. Start the timer in the first case and stop it in the second. When the timer expires, stop the work of the action and call `mtb_pmbus_sec_act_complete` with `MTB_PMBUS_SEC_ACT_STATUS_WATCHDOG_TIMEOUT` (0xFC). The status becomes 0xFC and the next request is accepted. Do not complete an action twice: after the watchdog fired, the handler of the old action must not report a result.

### Attestation of the target (Security Action 0x00)

The attestation proves to the PRoT that the target runs the expected firmware and configuration and knows the PSK (PMBus Specification Part IV Section 8.3 and 8.4, Secure Device Application Profile Section 5.1). It is required from Security Level 1. The middleware checks the request and hands it to the application. The application keeps the firmware image, the PSK and the cryptographic hardware, so it performs the calculation; the middleware contains no cryptographic code.

The PRoT sends the request as described in *Running Security Actions*:

1. Start: write `0x80` to 0x19.
2. Details [0] (0x17) = the number of the attestation algorithm set (Part IV Table 21): `0x00` to `0x07` are the sets 0 to 7, `0x14` to `0x17` the manufacturer defined sets 20 to 23. Details [1] (0x18) = `0x00` (reserved).
3. The nonce (`MTB_PMBUS_ATTEST_NONCE_SIZE` = 32 bytes) to the buffer region 1, from address 0.
4. Execute: write `0x00` to 0x19.
5. Poll the action status (0x15) until it is not `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS`. On `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED` read the MAC from the buffer region 0, from address 0. The result stays valid until a buffer region is written (Part IV Section 7.6).

The action status at Execute:

| Condition | Action status (0x15) |
|---|---|
| Details [0] is not one of the sets that the application declared, or details [1] is not 0x00 | `MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS` (0xF7) |
| The nonce was not written completely (32 bytes without a gap from address 0 of the region 1) in this request | `MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET` (0xFD) |
| Otherwise | `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS` (0xFF) and `attest_cb` is called |

The application declares the sets it implements in `mtb_pmbus_sec_hal_t::attest_algo_sets`, a bitwise OR of `MTB_PMBUS_ATTEST_SET_0` to `MTB_PMBUS_ATTEST_SET_7` and `MTB_PMBUS_ATTEST_SET_20` to `MTB_PMBUS_ATTEST_SET_23`. `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` if the value is 0 or has other bits set: the sets 8 to 11 of Table 21 cannot be declared, because the support byte 0x0B is reserved (Part IV Table 25). The middleware publishes the value at 0x0A-0x0C of the Security Memory Map. The algorithms of the sets (Part IV Tables 22 to 24):

| Set | Measurement hash | Keyed hash for the key `mk` and the MAC | MAC size |
|---|---|---|---|
| 0 | Hash A: SHA-384 | A: KDF in counter mode with HMAC-SHA-256, HMAC-SHA-256 | 32 bytes |
| 1 | Hash A | B: KMAC128 (not recommended beyond 2030) | 16 bytes |
| 2 | Hash A | C: KMAC128 | 32 bytes |
| 3 | Hash A | D: KMAC256 | 32 bytes |
| 4 to 7 | Hash B: SHA3-256 (not recommended beyond 2030) | A, B, C, D | as the sets 0 to 3 |
| 20 to 23 | Manufacturer defined | Manufacturer defined | up to `MTB_PMBUS_ATTEST_MAC_MAX_SIZE` |

The application implements the callback `mtb_pmbus_sec_hal_t::attest_cb`. It runs in the PMBus interrupt and receives the instance that runs the attestation, so that an application with several secured instances completes the right one, and a `mtb_pmbus_sec_attest_req_t` that is valid during the call only: the set, the nonce and the `prefix`, the first bytes of the measurement input (Part IV Table 27): the 7-bit address shifted left by one, details [0], details [1] and the value of the request register (`0x00`, the opcode of the Execute write, not the `0x80` flagged value of the Start write; Table 27 does not name the value, so the PRoT must use `0x00` as well). The application calculates:

- `meas` = Hash(`prefix`, firmware, active configuration) with the hash of the set. The data after the prefix and the byte order of multi-byte values are defined by the device literature, and the PRoT must calculate the expected measurement in the same way.
- `mk` = the KDF of the set with the PSK and the nonce. For the sets 0 and 4, `mk` = HMAC-SHA-256 with the PSK as the key over the input X that `mtb_pmbus_sec_attest_kdf_input_a()` writes (`MTB_PMBUS_ATTEST_KDF_INPUT_A_SIZE` bytes: the counter 0001h, the label "VR security protocol", 00h, the nonce and the length 0100h, Part IV Table 23).
- `mac` = the MAC of the set with the key `mk` over the whole `meas` (Table 24).

The callback does not have to finish the calculation. It can return and complete the attestation later from the main loop or from a hardware engine, which is the right choice when the hash of the firmware image takes long: the PMBus interrupt stretches SCL, while the PRoT only polls the status. The Profile expects the result within 10 ms. The application ends the attestation with `mtb_pmbus_sec_attest_complete` (or `mtb_pmbus_sec_attest_complete_isr` inside the callback or another PMBus interrupt context):

- With `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED`, the MAC and its length. The middleware writes the MAC to the buffer region 0 and sets the status. The length must match the set (16 bytes for the Keyed Hash B sets, otherwise 32 bytes; at most `MTB_PMBUS_ATTEST_MAC_MAX_SIZE` for the manufacturer defined sets). Otherwise the attestation ends with `MTB_PMBUS_SEC_ACT_STATUS_FAILED` and the function returns `MTB_PMBUS_STATUS_BAD_PARAM`.
- With a failure status of Part IV Table 12 and no MAC. Use `MTB_PMBUS_SEC_ACT_STATUS_BLOCKED` (0xFE) when the PSK is not set, and `MTB_PMBUS_SEC_ACT_STATUS_FAILED` (0xF0) for a failure of the cryptography.

The application zeroizes the PSK and `mk` after use. The callback returns `void`, so a callback that cannot start the calculation must end the attestation with a failure status itself; otherwise the status stays `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS` until the watchdog ends it. The application also keeps the watchdog described above: `act_state_cb` reports the start and the end of the attestation, and `mtb_pmbus_sec_act_complete` with `MTB_PMBUS_SEC_ACT_STATUS_WATCHDOG_TIMEOUT` ends an attestation that hangs. The Part IV Section 9.2 requires the random number generator of a target to be seeded from the nonce of the first device attestation; the nonce in the request is meant for this, and the middleware does not enforce the rule.

The template calculates the attestation for the set 0. It runs in the callback and fails safe until you provide the cryptographic functions.

```c
/* TODO: provide these functions with your cryptographic library or hardware. They return false on failure. */
static bool app_sha384_measurement(const uint8_t *prefix, uint32_t prefix_len, uint8_t *meas)
{
    /* SHA-384 over prefix, firmware image and active configuration; meas has 48 bytes */
    (void)prefix;
    (void)prefix_len;
    (void)meas;

    return false;
}

static bool app_hmac_sha256(const uint8_t *key, uint32_t key_len, const uint8_t *msg, uint32_t msg_len,
                            uint8_t *mac)
{
    /* HMAC-SHA-256; mac has 32 bytes */
    (void)key;
    (void)key_len;
    (void)msg;
    (void)msg_len;
    (void)mac;

    return false;
}

/* TODO: HMAC-SHA-256 with the PSK of your secure storage as the key; the key never leaves the function */
static bool app_hmac_sha256_with_psk(const uint8_t *msg, uint32_t msg_len, uint8_t *mac)
{
    (void)msg;
    (void)msg_len;
    (void)mac;

    return false;
}

/* Attestation (Security Action 0x00) of the attestation set 0. The middleware has checked the request;
 * the callback runs in the PMBus interrupt. */
static void app_sec_attest_cb(mtb_pmbus_stc_t *inst, const mtb_pmbus_sec_attest_req_t *req)
{
    uint8_t x[MTB_PMBUS_ATTEST_KDF_INPUT_A_SIZE];
    uint8_t meas[48U];
    uint8_t mk[32U];
    uint8_t mac[32U];
    uint8_t status = MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED;

    mtb_pmbus_sec_attest_kdf_input_a(req->nonce, x);

    if (!app_sha384_measurement(req->prefix, sizeof(req->prefix), meas) ||
        !app_hmac_sha256_with_psk(x, sizeof(x), mk) ||
        !app_hmac_sha256(mk, sizeof(mk), meas, sizeof(meas), mac))
    {
        /* Also the result while the cryptography is not provided: the PRoT sees a failed attestation */
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }

    /* Zeroize the key material */
    (void)memset(mk, 0, sizeof(mk));
    (void)memset(x, 0, sizeof(x));
    (void)mtb_pmbus_sec_attest_complete_isr(inst, status, mac, (uint8_t)sizeof(mac));
}
```

For a slow hash, complete the attestation from the main loop. The variant below is not part of the complete template: add it to your code, set `.attest_cb` of the HAL object to `app_sec_attest_later_cb` and call `app_sec_attest_process()` in the main loop:

```c
/* Variant for a slow hash: the callback only stores the request, the main loop calculates and completes.
 * Use app_sec_attest_later_cb instead of app_sec_attest_cb and call app_sec_attest_process() in the main loop. */
static volatile bool app_attest_pending = false;
static mtb_pmbus_stc_t *app_attest_inst = NULL;
static mtb_pmbus_sec_attest_req_t app_attest_req;

static void app_sec_attest_later_cb(mtb_pmbus_stc_t *inst, const mtb_pmbus_sec_attest_req_t *req)
{
    app_attest_inst = inst;
    app_attest_req = *req;
    app_attest_pending = true;
}

static void app_sec_attest_process(void)
{
    if (app_attest_pending)
    {
        app_attest_pending = false;
        /* Same calculation as app_sec_attest_cb(); complete with mtb_pmbus_sec_attest_complete(), the
         * variant for the main loop, instead of mtb_pmbus_sec_attest_complete_isr() */
        (void)mtb_pmbus_sec_attest_complete(app_attest_inst, MTB_PMBUS_SEC_ACT_STATUS_FAILED, NULL, 0U);
    }
}
```

### PSK0 provisioning (Security Action 0x05)

PSK0 is the initial pre-shared key of the target (PMBus Specification Part IV Section 8.1, Secure Device Application Profile Section 8.2.1). The attestation uses it, and the Profile requires the provisioning at Security Level 1. The middleware never reads the key, never interprets a stored value and does not know the kind of memory behind it. The application stores PSK0 in secure non-volatile memory, decides when PSK0 counts as provisioned and locks the write path in hardware.

The manufacturing tool sends the request as described in *Running Security Actions* (Part IV Table 13):

1. Start: write `0x85` to 0x19.
2. Details [0] (0x17) and details [1] (0x18) = `0x00` (reserved).
3. PSK0 to the buffer region 1, from address 0. The length is the PSK size of the attestation algorithm (Part IV Table 23, Secure Device Application Profile Table 8-2): 16 bytes for Keyed Hash B (the sets 1 and 5), 32 bytes for the other keyed hashes.
4. Execute: write `0x05` to 0x19.
5. Poll the action status (0x15) until it is not `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS`. `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED` means that PSK0 is stored. `MTB_PMBUS_SEC_ACT_STATUS_BLOCKED` (0xFE) means that PSK0 was provisioned before and is not changed.

The middleware checks the request at Execute in this order:

| Condition | Action status (0x15) |
|---|---|
| Details [0] or details [1] is not 0x00 | `MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS` (0xF7) |
| The region 1 was not written from address 0 without a gap in this request | `MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET` (0xFD) |
| The number of bytes written to the region 1 is not the PSK size of the standard sets in `attest_algo_sets` (16 bytes for Keyed Hash B, 32 bytes for the others; either one when both occur). A manufacturer defined set (20 to 23) has an unknown PSK size, so the middleware does not check the length then | `MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET` (0xFD) |
| A PSK0 provisioning succeeded since the last `mtb_pmbus_init` | `MTB_PMBUS_SEC_ACT_STATUS_BLOCKED` (0xFE) |
| `psk0_state_cb` returns an error | `MTB_PMBUS_SEC_ACT_STATUS_FAILED` (0xF0) |
| `psk0_state_cb` reports that PSK0 is provisioned | `MTB_PMBUS_SEC_ACT_STATUS_BLOCKED` (0xFE) |
| Otherwise | `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS` (0xFF) and `psk0_provision_cb` is called |

The application provides two callbacks in `mtb_pmbus_sec_hal_t`, both with the instance as the first parameter:

- `psk0_state_cb(inst, &provisioned)` reports whether PSK0 is provisioned. What this means (a flag, a fuse, a key slot) is the application's decision. A callback that cannot find out returns an error: the request then ends with `MTB_PMBUS_SEC_ACT_STATUS_FAILED`, so a doubt never allows a second provisioning. After a reset the callback must report the stored state, because the middleware keeps its own record only in RAM.
- `psk0_provision_cb(inst, psk_len)` takes PSK0 from the buffer region 1 with the own storage of the region (the storage behind `region_cb`). `psk_len` is the number of bytes that the PRoT wrote to the region 1 in this request; the bytes behind it are old data, for example the nonce of an attestation. With a manufacturer defined set in `attest_algo_sets` the middleware does not know the PSK size, so the callback compares `psk_len` with the size of its PSK and otherwise ends the request with a failure status, for example `MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET`. The callback stores the key and locks the write path permanently, also over a power cycle (Profile Section 8.2.1). It ends the request with `mtb_pmbus_sec_act_complete` (or `mtb_pmbus_sec_act_complete_isr` inside a PMBus interrupt context) and `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED`, or with a failure status of Part IV Table 12, for example `MTB_PMBUS_SEC_ACT_STATUS_FAILED` or `MTB_PMBUS_SEC_ACT_STATUS_INSUFFICIENT_NVM`. It does not have to finish in the callback: it can return and complete from the main loop while the PRoT polls the status. The callback returns `void`, so a callback that cannot start the work must end the request with a failure status itself; otherwise the status stays `MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS` until the watchdog described above ends it. The completion functions accept `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED` or a failure status for this action, and no manufacturer success code.

After `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED` the middleware ends every further request with `MTB_PMBUS_SEC_ACT_STATUS_BLOCKED` until the next `mtb_pmbus_init`, even if `psk0_state_cb` has not caught up yet. This record is in RAM and is not the lock that the Profile requires: PSK0 provisioning must be locked out permanently, "regardless of power cycle" (Profile Section 8.2.1). The lock belongs to the application: `psk0_provision_cb` makes it permanent and `psk0_state_cb` reports it after every reset and every `mtb_pmbus_init`. A failure does not set this record, so the tool can repeat the request.

The PSK must not be readable from outside (Part IV Section 8.1), but the buffer region 1 is readable through SECURITY_BLOCK and SECURITY_AUTOINCREMENT. The middleware therefore writes 0x00 over the bytes that the PRoT wrote to the region 1 (through `region_cb`, one byte per call, up to the highest address written) when the request ends, before it publishes the final status. This holds for every ending: `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED`, a failure status of the application, the watchdog status, a request that the middleware rejects before it calls `psk0_provision_cb` (for example blocked, wrong length, unsupported details), an Execute out of order, and a new Start that aborts the pending request. While the request is in progress the key is in the region 1, so the application should clear it itself as soon as it has taken the key. A request that is started and then left without another write to the request register is not cleared. Do not log the key.

```c
/* TODO: report whether PSK0 is provisioned (a flag, a fuse or a key slot of your secure memory).
 * Return an error when the state is unknown: the request then fails and a doubt never allows a second provisioning. */
static cy_rslt_t app_sec_psk0_state_cb(mtb_pmbus_stc_t *inst, bool *provisioned)
{
    (void)inst;
    (void)provisioned;

    return (cy_rslt_t)1U;
}

/* TODO: store PSK0 in your secure memory and lock the write path permanently, also over a power cycle */
static bool app_psk0_store_and_lock(const uint8_t *psk, uint32_t len)
{
    (void)psk;
    (void)len;

    return false;
}

/* The middleware has checked the request: PSK0 is not provisioned and psk_len bytes are in region 1 */
static void app_sec_psk0_provision_cb(mtb_pmbus_stc_t *inst, uint32_t psk_len)
{
    uint8_t status = MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED;

    if (psk_len != APP_PSK0_SIZE)
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET;
    }
    else if (!app_psk0_store_and_lock(app_region1, APP_PSK0_SIZE))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }
    else
    {
        /* PSK0 is stored */
    }

    /* The key must not stay readable through the data window */
    (void)memset(app_region1, 0, sizeof(app_region1));
    (void)mtb_pmbus_sec_act_complete_isr(inst, status);
}
```

### Example host script for provisioning

The package contains `tools/pmbus_provision.py`, an example of the host side (the PRoT or a manufacturing tool) of the two provisioning flows of this guide: PSK0 (Part IV Section 8.1.3, described above) and the passkey (Part II Section 19.3.4, see "PASSKEY" in the chapter Security Level 0). It needs Python 3.8 or newer and only the standard library. It is an example, not a production tool: see "What the script does not do" below.

Run it from the root of the package:

```
python tools/pmbus_provision.py selftest
python tools/pmbus_provision.py psk0 --bus 1 --address 0x18 --label unit-0042 --out psk0_unit-0042.json
python tools/pmbus_provision.py passkey --bus 1 --address 0x18 --label unit-0042 --out passkey_unit-0042.json
```

`selftest` runs both flows against a built-in model of a target, so you can try the script without hardware. The option `--transport simulate` uses the same model in a normal run.

| Command | What it does |
|---|---|
| `psk0` | Generates PSK0 with the Python module `secrets` (or takes `--key-hex` or `--key-file`), reads the block limits of the target (0x10 to 0x14) and sends the request as described above: Start (0x85), details [0] and [1] = 0x00, the key to the buffer region 1 in blocks of the allowed size, Execute (0x05). It polls the action status until it is not In Progress and prints it. After a success it reads the buffer region 1 back and reports an error if the key is readable (Part IV Section 8.1); `--no-unreadable-check` skips this. `--length` is the PSK size of the attestation sets of the target: 32 (default) or 16 bytes. |
| `passkey` | Generates a passkey (`--length`, default 8, never all zeros), checks that the state byte is Unlocked, writes the value twice and checks that the state byte is Locked (0x10). Use a length that the device literature lists as supported; at least 4 bytes are recommended. |

Common options: `--bus` (I2C bus of the default adapter), `--address` (7-bit target address, default 0x18), `--label`, `--out` and `--print-key`. One of `--out` and `--print-key` is required, because the key would be lost otherwise.

Prerequisites on the target: Security Level 1 with the commands and callbacks of the chapter Security Level 1, and PEC enabled. The script sends and checks PEC on every transfer (SECURITY_BYTE and SECURITY_AUTOINCREMENT require it). For `passkey` the target needs the PASSKEY command of Security Level 0. A PSK0 length that the middleware does not accept ends with the status 0xFD.

**Keys and exit codes**

- The script prints a key only with `--print-key`. Pass a key you supply with `--key-file` instead of `--key-hex`: command line arguments are visible in the process list and in the shell history.
- With `--out` the script writes a JSON record with the key to a file. It creates the file before the provisioning, with exclusive access (mode 0600 on POSIX; on Windows the access rights of the folder apply), and never overwrites an existing file. A key is therefore never lost after the target took it.
- Exit code 0: the target took the key. Exit code 1: it did not (the request was refused, blocked or failed; the key file is deleted), or the check after the success found the key readable (the key file is kept, because the target holds the key). Exit code 3: the outcome is unknown, for example a communication error after the Execute write of PSK0 or after the second PASSKEY write, or the status stays In Progress after `--timeout`; the key file is kept. Check the target before you provision it again.
- Exit code 2: the command line is invalid, for example neither `--out` nor `--print-key`; nothing was sent to the target.
- At the end the script overwrites its copy of the key as far as Python allows. Python can keep other copies, so run the script only on a machine that you trust for this purpose.

**Adapters**

The default adapter uses the package `smbus2` (`pip install smbus2`) with a Linux I2C bus (`/dev/i2c-N`, option `--bus`). For another host adapter, write a class derived from `Transport` with two methods and name it with `--transport module:Class`. Keyword arguments for its constructor come from `--transport-arg name=value`. Put the folder of the module in `PYTHONPATH`.

```python
from pmbus_provision import Transport, TransferError

class MyAdapter(Transport):
    def __init__(self, port):                      # --transport-arg port=COM3
        ...

    def write(self, address, data):                # START, 7-bit address with W, data, STOP
        ...                                        # raise TransferError when the target does not ACK

    def write_read(self, address, data, read_len): # write, repeated START, read read_len bytes, STOP
        ...
```

The adapter sends the bytes unchanged and returns the bytes it reads. Do not enable a hardware PEC of the adapter: the script adds and checks the PEC itself, so the adapter would add a second one. All `--transport-arg` values arrive as `str`: convert numbers in the constructor, for example `int(port)`. If the adapter holds an open handle, override `close()`: the script calls it once at the end, also after an error.

**What the script does not do**

- It does not keep keys. A production flow generates PSK0 with a DRBG in a secure, controlled environment, keeps the key in a key store of the manufacturer or the system integrator, and delivers it to the PRoT through a secure channel (Part IV Section 8.1.3, Profile Section 8.2.1). Move the key file to that channel and delete it.
- It does not make a key unique per unit. Run it once per unit and give each run its own `--label` and `--out`; a shell loop can do a batch.
- It does not lock PSK0. The permanent lock, also over a power cycle, is the job of the application (`psk0_provision_cb` and `psk0_state_cb`).
- It does not know what the application does with the key. It reads only the action status; it cannot prove that the application stored the key.
- The built-in model of the target is an illustration of the flows, not a conformance reference. The specification and the middleware are the reference.

### Start-up at Level 1

The Level 1 template has `app_sec_l1_restore()` instead of `app_sec_l0_restore()`. It performs the sub-steps 2 to 6 of step 7 of the Level 1 checklist: the Level 0 restore, the firmware version and the PASSKEY state after a Security Action `0x07` reset (the number of failed attempts or LockedOut):

```c
/* Call after mtb_pmbus_init() and before mtb_pmbus_enable(): the middleware starts Unlocked, without
 * write protection and with all access control bytes cleared. */
static mtb_pmbus_status_t app_sec_l1_restore(void)
{
    app_nvm_load();

    /* 1. Restore the access control bytes. The restore replaces a byte */
    mtb_pmbus_set_acl_from_nvm(&qsg_pmbus_inst, app_acl_nvm, APP_ACL_NVM_SIZE);

    /* 2. Apply the Profile default access control. It only sets bits, so it comes after the restore */
    mtb_pmbus_status_t status = mtb_pmbus_sec_apply_default_acl_isr(&qsg_pmbus_inst, APP_ACL_DEFAULT_POLICY);

    /* 3. A confirmed passkey: the device starts Locked */
    if ((status == MTB_PMBUS_STATUS_SUCCESS) && app_passkey_stored)
    {
        mtb_pmbus_passkey_force_locked_isr(&qsg_pmbus_inst, 0U);
    }

    /* 4. Publish the version at 0x04 and 0x05; mtb_pmbus_init() sets it to 0 */
    mtb_pmbus_sec_set_fw_version_isr(&qsg_pmbus_inst, APP_SEC_FW_VERSION);

    /* 5. After a Security Action 0x07 reset, continue with the saved PASSKEY state: the number of failed
     * attempts or LockedOut. The state is used once, so that a power cycle starts without it. */
    mtb_pmbus_passkey_restore_state_isr(&qsg_pmbus_inst, app_nvm_load_passkey_state());
    app_nvm_save_passkey_state(0U);

    return status;
}
```

### Other PMBus 1.5 changes at Level 1

- **Security Memory Map registers.** The profile register `0x02` is `MTB_PMBUS_SEC_PROFILE_LEVEL1_PASSWORD` (`0x01`), the version registers `0x04` and `0x05` are set with `mtb_pmbus_sec_set_fw_version_isr()`, and the register `0x06` is `0x00`. The block size limits `0x10` to `0x13` and the window width `0x14` come from the compile-time options.
- **Attestation sets.** `attest_algo_sets` is published at `0x0A` to `0x0C`. The sets 8 to 11 cannot be declared.
- **READ_LENGTH.** A SECURITY_BLOCK read stores its Primary Read Length in `READ_LENGTH` (`0x1B`), and an invalid value is rejected. See "Transferring data with SECURITY_AUTOINCREMENT".
- **Window low byte index.** The three bytes `0x1D` to `0x1F` are written most significant byte first.
- **Error events.** The faults of the Security Memory Map are `MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR`, `MTB_PMBUS_ERR_SEC_MEM_OOB`, `MTB_PMBUS_ERR_SEC_BLOCK_SIZE` and `MTB_PMBUS_ERR_SEC_ACT_BUSY`. The templates report them in `STATUS_CML` bit 6 (the Level 0 template does it when `MTB_PMBUS_SEC_LEVEL` is 1).
- **Prohibited actions.** The middleware implements none of the Security Actions `0x01` to `0x03` and `0x04` and `0x06` and ends them with `MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED`.

### Migrating to Level 1

Security Level 1 is new in 1.5.0. To move an application from Level 0 to Level 1:

1. Set `MTB_PMBUS_SEC_LEVEL` to `1U`.
2. Use the Level 1 template instead of the Level 0 template. It contains the Level 0 code and adds the entries of SECURITY_BYTE, SECURITY_BLOCK, SECURITY_AUTOINCREMENT and READ_NONCE in `cmd_table`, `.sec_hal` in `pmbus_cfg`, the security HAL object and `app_sec_l1_restore()`.
3. Move your own commands, your non-volatile memory code and your changes of the Level 0 code into the new template.
4. Call `app_sec_l1_restore()` instead of `app_sec_l0_restore()`.
5. Re-test the PEC handling of your host tools: the three security commands require PEC.

### Complete Level 1 template

The template contains the Level 0 code and the Level 1 code. Use it instead of the Level 0 template, not in addition to it: the definitions are in the order that the compiler needs, and `cmd_table`, `pmbus_cfg` and the restore function are complete. Put it into the source file of the Quick Start Guide (`main.c`), after the definitions of `qsg_pmbus_inst`, `pmbus_hw_cfg`, `pmbus_gen_callback` and the callbacks of your own commands. Remove the `cmd_table` and `pmbus_cfg` of the Quick Start Guide: the template contains both, and its `cmd_table` has a place for the commands of your application. Copy the code as it is, or take the parts that you need. All functions of the template are `static`, so they need no prototypes. Set `MTB_PMBUS_SEC_LEVEL` to `1U`, then change Step 18 of the Quick Start Guide and the main loop of your application as shown in the last two blocks.

```c
/* Command codes of the Security Level 0 commands */
#define APP_CMD_PASSKEY                 (0x0EU)
#define APP_CMD_ACCESS_CONTROL          (0x0FU)
#define APP_CMD_WRITE_PROTECT           (0x10U)

/* Data sizes. PASSKEY accepts keys of 2 to 8 bytes; a larger size accepts longer keys */
#define APP_PASSKEY_SIZE                (8U)
#define APP_ACCESS_CONTROL_SIZE         (2U)
#define APP_WRITE_PROTECT_SIZE          (1U)

/* The access control bytes are indexed by command code */
#define APP_ACL_NVM_SIZE                (256U)

/* Selects the optional default groups of mtb_pmbus_sec_apply_default_acl_isr(). 0 = mandatory defaults only */
#define APP_ACL_DEFAULT_POLICY          (0U)

/* Command codes of the Security Level 1 commands, and of the optional READ_NONCE */
#define APP_CMD_READ_NONCE              (0x0DU)
#define APP_CMD_SECURITY_BYTE           (0x70U)
#define APP_CMD_SECURITY_BLOCK          (0x71U)
#define APP_CMD_SECURITY_AUTOINC        (0x72U)

/* SECURITY_BYTE carries [address][data]. The block commands carry up to the block size maximum
 * (32 by default) and cannot be wider than the 32-byte data window */
#define APP_SECURITY_BYTE_SIZE          (2U)
#define APP_SECURITY_BLOCK_SIZE         (32U)
#define APP_SECURITY_AUTOINC_SIZE       (32U)
#define APP_READ_NONCE_SIZE             (MTB_PMBUS_NONCE_SIZE)

/* Version of the firmware and the configuration (Security Memory Map 0x04 and 0x05) */
#define APP_SEC_FW_VERSION              (0x0001U)

/* Size of the PSK0 of the attestation set 0 (Keyed Hash A) */
#define APP_PSK0_SIZE                   (32U)

/* The PASSKEY buffer has one extra byte for the block count */
static uint8_t app_passkey_buffer[APP_PASSKEY_SIZE + 1U];
static uint8_t app_access_control_buffer[APP_ACCESS_CONTROL_SIZE];
static uint8_t app_write_protect_buffer[APP_WRITE_PROTECT_SIZE];

static uint8_t app_security_byte_buffer[APP_SECURITY_BYTE_SIZE];
/* The buffers of the block commands have one extra byte for the block count */
static uint8_t app_security_block_buffer[APP_SECURITY_BLOCK_SIZE + 1U];
static uint8_t app_security_autoinc_buffer[APP_SECURITY_AUTOINC_SIZE + 1U];
static uint8_t app_read_nonce_buffer[APP_READ_NONCE_SIZE + 1U];

/* RAM copy of the persistent data. The PMBus interrupt works on the copy and sets app_nvm_dirty;
 * app_sec_process() writes the copy to non-volatile memory from the main loop. */
static uint8_t app_passkey[APP_PASSKEY_SIZE];
static uint8_t app_passkey_len = 0U;
/* true while a passkey is confirmed (the device is Locked or was locked); a key that was only set is not stored */
static bool app_passkey_stored = false;
static uint8_t app_acl_nvm[APP_ACL_NVM_SIZE];
static volatile bool app_nvm_dirty = false;

/* TODO: read app_passkey, app_passkey_len, app_passkey_stored and app_acl_nvm from your non-volatile memory.
 * Leave the zero values when the memory is empty. */
static void app_nvm_load(void)
{
}

/* TODO: write app_passkey, app_passkey_len, app_passkey_stored and app_acl_nvm to your non-volatile memory */
static void app_nvm_store(void)
{
}

/* Call in the main loop */
static void app_sec_process(void)
{
    if (app_nvm_dirty)
    {
        /* Clear the flag first: a change during the write sets it again and the next call repeats the write */
        app_nvm_dirty = false;
        app_nvm_store();
    }
}

/* Security events that Part II requires to be reported in STATUS_CML bit 6 (Invalid Or Unsupported Data).
 * Add the other events of the Error Event Classification that your product reports. */
#define APP_ERR_INVALID_DATA_MASK   (MTB_PMBUS_ERR_INVALID_DATA | MTB_PMBUS_ERR_WR_TO_PROT_CMD | \
                                     MTB_PMBUS_ERR_RD_FROM_PROT_CMD | MTB_PMBUS_ERR_ACL_WR_REJECTED | \
                                     MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR | MTB_PMBUS_ERR_SEC_MEM_OOB | \
                                     MTB_PMBUS_ERR_SEC_BLOCK_SIZE | MTB_PMBUS_ERR_SEC_ACT_BUSY)

/* TODO: set bit 6 (Invalid Or Unsupported Data) of your STATUS_CML register */
static void app_report_invalid_data(void)
{
}

/* Error events of the instance (mtb_pmbus_stc_config_t::errors_callback_ext). It runs in the PMBus interrupt */
static void app_error_callback(uint64_t events, uint8_t cmd_code, bool cmd_is_ext)
{
    (void)cmd_code;
    (void)cmd_is_ext;

    if ((events & APP_ERR_INVALID_DATA_MASK) != 0U)
    {
        app_report_invalid_data();
    }
}
/* PASSKEY match callback (mtb_pmbus_stc_config_t::passkey_match_cb). The middleware calls it at the
 * last data byte of a PASSKEY write in the state SetNotLocked and NACKs that byte when it returns false. */
static bool app_passkey_match_callback(mtb_pmbus_stc_t *inst, const uint8_t *value, uint8_t len)
{
    (void)inst;

    return (len == app_passkey_len) && (memcmp(value, app_passkey, len) == 0);
}

/* PASSKEY (0x0E) callback. A Block Write sets, confirms or presents the passkey; a Block Read
 * returns the state byte. The middleware runs the state machine, the application stores the key. */
static bool app_passkey_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t count = 0U;
        uint8_t rx_data[APP_PASSKEY_SIZE];
        bool is_zero_key = true;

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, &count);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, rx_data, count);

        for (uint8_t index = 0U; index < count; index++)
        {
            if (rx_data[index] != 0U)
            {
                is_zero_key = false;
                break;
            }
        }

        bool key_matched = (count == app_passkey_len) && (memcmp(rx_data, app_passkey, count) == 0);

        /* A new key is kept in RAM while the state is Unlocked; it is persisted when it locks the device */
        if ((mtb_pmbus_get_passkey_state_isr(&qsg_pmbus_inst) == MTB_PMBUS_PASSKEY_ST_UNLOCKED) && !is_zero_key)
        {
            (void)memcpy(app_passkey, rx_data, count);
            app_passkey_len = count;
        }
        /* The middleware moves to the next state: Unlocked, SetNotLocked, Locked or LockedOut */
        mtb_pmbus_passkey_transition_isr(&qsg_pmbus_inst, key_matched, is_zero_key);

        /* Persist the key when it locks the device; forget it when the device is Unlocked again */
        mtb_pmbus_passkey_state_t state = mtb_pmbus_get_passkey_state_isr(&qsg_pmbus_inst);

        if ((state == MTB_PMBUS_PASSKEY_ST_LOCKED) && !app_passkey_stored)
        {
            app_passkey_stored = true;
            app_nvm_dirty = true;
        }
        else if (state == MTB_PMBUS_PASSKEY_ST_UNLOCKED)
        {
            (void)memset(app_passkey, 0, sizeof(app_passkey));
            app_passkey_len = 0U;
            if (app_passkey_stored)
            {
                app_passkey_stored = false;
                app_nvm_dirty = true;
            }
        }
        else
        {
            /* SetNotLocked and LockedOut: nothing to persist */
        }
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        /* 0x00, 0x10 + number of failed attempts when Locked, or 0x1F when LockedOut */
        uint8_t state_byte = mtb_pmbus_get_passkey_read_byte_isr(&qsg_pmbus_inst);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_PASSKEY, &state_byte, 1U);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* ACCESS_CONTROL (0x0F) callback. A Write Word carries [command code][access control byte]. A Process Call
 * carries [command code][read option] and returns [command code][value]; its write phase has the same two
 * bytes, so it must not be applied as a write. */
static bool app_access_control_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    uint8_t acl_data[APP_ACCESS_CONTROL_SIZE];

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        bool is_process_call = false;

        (void)mtb_pmbus_cmd_process_call_wr_done(&qsg_pmbus_inst, &is_process_call);
        if (!is_process_call)
        {
            mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, acl_data, APP_ACCESS_CONTROL_SIZE);
            mtb_pmbus_set_acl_isr(&qsg_pmbus_inst, (uint32_t)acl_data[0U], acl_data[1U]);
            /* Keep what the middleware accepted: a discarded write leaves the byte unchanged */
            app_acl_nvm[acl_data[0U]] = mtb_pmbus_get_acl(&qsg_pmbus_inst, (uint32_t)acl_data[0U]);
            app_nvm_dirty = true;
        }
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[MTB_PMBUS_ACL_READ_RESP_SIZE];

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, acl_data, APP_ACCESS_CONTROL_SIZE);
        mtb_pmbus_status_t acl_status = mtb_pmbus_acl_read_isr(&qsg_pmbus_inst, acl_data[0U], acl_data[1U], resp);

        /* resp is valid in every case: [command code][value], or FFh FFh for a reserved read option */
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_ACCESS_CONTROL, resp, MTB_PMBUS_ACL_READ_RESP_SIZE);
        if (acl_status != MTB_PMBUS_STATUS_SUCCESS)
        {
            /* Unsupported command or reserved read option */
            app_report_invalid_data();
        }
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* WRITE_PROTECT (0x10) callback. The middleware has already NACKed every value that is not 00h, 20h, 40h or
 * 80h, so the callback receives valid values only. A read returns the value in effect. */
static bool app_write_protect_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t value;

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_WRITE_PROTECT, &value, APP_WRITE_PROTECT_SIZE);
        (void)mtb_pmbus_set_write_protect_isr(&qsg_pmbus_inst, value);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        /* The value in effect, also after mtb_pmbus_set_write_protect() */
        uint8_t value = qsg_pmbus_inst.write_protect_val;

        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_WRITE_PROTECT, &value, APP_WRITE_PROTECT_SIZE);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* SECURITY_BYTE (0x70) callback. Write Word: [address][data] writes one byte of the Security Memory Map.
 * Process Call: the write phase sets the read address (register 0x1A) in the same way, and the read
 * returns [address][data at that address]. */
static bool app_security_byte_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t data[APP_SECURITY_BYTE_SIZE];

        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BYTE, data, APP_SECURITY_BYTE_SIZE);
        (void)mtb_pmbus_sec_mem_write_isr(&qsg_pmbus_inst, data[0U], data[1U]);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[APP_SECURITY_BYTE_SIZE];

        resp[0U] = mtb_pmbus_sec_mem_read_isr(&qsg_pmbus_inst, MTB_PMBUS_SEC_MEM_READ_ADDR_PTR);
        resp[1U] = mtb_pmbus_sec_mem_read_isr(&qsg_pmbus_inst, resp[0U]);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BYTE, resp, APP_SECURITY_BYTE_SIZE);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* SECURITY_BLOCK (0x71) callback. Block Write: [address][data...] writes consecutive bytes. Block Write -
 * Block Read Process Call: the write phase is [0x1A][address][length] and queues the read response. A Block
 * Write to 0x1A with two data bytes has the same shape, so only mtb_pmbus_cmd_process_call_wr_done() tells them apart. */
static bool app_security_block_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t written_size = 0U;
        uint8_t data[APP_SECURITY_BLOCK_SIZE];
        bool is_process_call = false;

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BLOCK, &written_size);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BLOCK, data, written_size);
        (void)mtb_pmbus_cmd_process_call_wr_done(&qsg_pmbus_inst, &is_process_call);

        if (is_process_call)
        {
            uint8_t resp[APP_SECURITY_BLOCK_SIZE];

            if ((written_size == MTB_PMBUS_SEC_BLOCK_READ_SETUP_SIZE) &&
                (MTB_PMBUS_STATUS_SUCCESS == mtb_pmbus_sec_block_read_isr(&qsg_pmbus_inst, data[1U], data[2U], resp)))
            {
                mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_BLOCK, resp, data[2U]);
            }
        }
        else if (written_size >= 1U)
        {
            (void)mtb_pmbus_sec_block_write_isr(&qsg_pmbus_inst, data[0U], (uint8_t)(written_size - 1U), &data[1U]);
        }
        else
        {
            /* An empty write has nothing to store */
        }
    }

    return true;
}

/* SECURITY_AUTOINCREMENT (0x72) callback. Block Write: [N][data...] writes N bytes at the window and moves the
 * window. Block Read: N comes from READ_LENGTH (0x1B); the controller reads only FFh when N is not valid. */
static bool app_security_autoinc_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_WRITE_DONE)
    {
        uint8_t written_size = 0U;
        uint8_t data[APP_SECURITY_AUTOINC_SIZE];

        mtb_pmbus_cmd_get_transfer_size_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_AUTOINC, &written_size);
        mtb_pmbus_cmd_read_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_AUTOINC, data, written_size);
        (void)mtb_pmbus_sec_autoinc_write_isr(&qsg_pmbus_inst, written_size, data);
    }
    else if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t resp[APP_SECURITY_AUTOINC_SIZE];
        uint8_t resp_len = 0U;

        (void)mtb_pmbus_sec_autoinc_read_isr(&qsg_pmbus_inst, resp, &resp_len);
        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_SECURITY_AUTOINC, resp, resp_len);
    }
    else
    {
        /* Other events need no action */
    }

    return true;
}

/* READ_NONCE (0x0D) callback: read-only Block Read. The middleware generates the nonce; while no valid
 * nonce is available the size is 0 and the controller reads a Block Size of 00h. */
static bool app_read_nonce_callback(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte)
{
    (void)page;
    (void)phase;
    (void)byte;

    if (event == MTB_PMBUS_CMD_READ_REQ)
    {
        uint8_t nonce[APP_READ_NONCE_SIZE];
        uint8_t nonce_len = mtb_pmbus_get_nonce_isr(&qsg_pmbus_inst, nonce);

        mtb_pmbus_cmd_update_data_isr(&qsg_pmbus_inst, APP_CMD_READ_NONCE, nonce, nonce_len);
    }

    return true;
}

/* Buffer regions of the Security Memory Map (Part IV Table 13). Region 0 returns the MAC of the
 * attestation, region 1 receives the nonce of the attestation and PSK0. Region 2 is for firmware
 * updates, which the middleware does not provide: it is undefined here. */
static uint8_t app_region0[MTB_PMBUS_ATTEST_MAC_MAX_SIZE];
static uint8_t app_region1[MTB_PMBUS_ATTEST_NONCE_SIZE];

/* The middleware calls it once per byte (len is always 1). Return an error only for an undefined region or
 * an address past the end of the region. */
static cy_rslt_t app_sec_region_cb(uint8_t region, uint32_t addr, uint32_t len, uint8_t *buf, bool write)
{
    uint8_t *backing = NULL;
    uint32_t backing_size = 0U;
    cy_rslt_t result = CY_RSLT_SUCCESS;

    if (region == 0U)
    {
        backing = app_region0;
        backing_size = sizeof(app_region0);
    }
    else if (region == 1U)
    {
        backing = app_region1;
        backing_size = sizeof(app_region1);
    }
    else
    {
        /* Undefined region */
    }

    if ((backing == NULL) || ((addr + len) > backing_size))
    {
        result = (cy_rslt_t)1U;
    }
    else if (write)
    {
        (void)memcpy(&backing[addr], buf, len);
    }
    else
    {
        (void)memcpy(buf, &backing[addr], len);
    }

    return result;
}

/* TODO: fill out with len random bytes from your true random number generator. Return false when no random
 * number is available: the nonce is then not ready and READ_NONCE returns a Block Size of 0. */
static bool app_random_bytes(uint8_t *out, uint32_t len)
{
    (void)out;
    (void)len;

    return false;
}

/* The middleware calls it in mtb_pmbus_init() and each time the nonce has been used. It runs in the PMBus
 * interrupt while SCL can be stretched, so it must return well within 25 ms. A slow generator serves a
 * value from a pool that the main loop refills. */
static cy_rslt_t app_sec_nonce_cb(uint32_t requested_len, uint8_t *out, uint32_t *actual_len)
{
    cy_rslt_t result = (cy_rslt_t)1U;

    if (app_random_bytes(out, requested_len))
    {
        *actual_len = requested_len;
        result = CY_RSLT_SUCCESS;
    }

    return result;
}

/* TODO: provide these functions with your cryptographic library or hardware. They return false on failure. */
static bool app_sha384_measurement(const uint8_t *prefix, uint32_t prefix_len, uint8_t *meas)
{
    /* SHA-384 over prefix, firmware image and active configuration; meas has 48 bytes */
    (void)prefix;
    (void)prefix_len;
    (void)meas;

    return false;
}

static bool app_hmac_sha256(const uint8_t *key, uint32_t key_len, const uint8_t *msg, uint32_t msg_len,
                            uint8_t *mac)
{
    /* HMAC-SHA-256; mac has 32 bytes */
    (void)key;
    (void)key_len;
    (void)msg;
    (void)msg_len;
    (void)mac;

    return false;
}

/* TODO: HMAC-SHA-256 with the PSK of your secure storage as the key; the key never leaves the function */
static bool app_hmac_sha256_with_psk(const uint8_t *msg, uint32_t msg_len, uint8_t *mac)
{
    (void)msg;
    (void)msg_len;
    (void)mac;

    return false;
}

/* Attestation (Security Action 0x00) of the attestation set 0. The middleware has checked the request;
 * the callback runs in the PMBus interrupt. */
static void app_sec_attest_cb(mtb_pmbus_stc_t *inst, const mtb_pmbus_sec_attest_req_t *req)
{
    uint8_t x[MTB_PMBUS_ATTEST_KDF_INPUT_A_SIZE];
    uint8_t meas[48U];
    uint8_t mk[32U];
    uint8_t mac[32U];
    uint8_t status = MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED;

    mtb_pmbus_sec_attest_kdf_input_a(req->nonce, x);

    if (!app_sha384_measurement(req->prefix, sizeof(req->prefix), meas) ||
        !app_hmac_sha256_with_psk(x, sizeof(x), mk) ||
        !app_hmac_sha256(mk, sizeof(mk), meas, sizeof(meas), mac))
    {
        /* Also the result while the cryptography is not provided: the PRoT sees a failed attestation */
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }

    /* Zeroize the key material */
    (void)memset(mk, 0, sizeof(mk));
    (void)memset(x, 0, sizeof(x));
    (void)mtb_pmbus_sec_attest_complete_isr(inst, status, mac, (uint8_t)sizeof(mac));
}

/* TODO: report whether PSK0 is provisioned (a flag, a fuse or a key slot of your secure memory).
 * Return an error when the state is unknown: the request then fails and a doubt never allows a second provisioning. */
static cy_rslt_t app_sec_psk0_state_cb(mtb_pmbus_stc_t *inst, bool *provisioned)
{
    (void)inst;
    (void)provisioned;

    return (cy_rslt_t)1U;
}

/* TODO: store PSK0 in your secure memory and lock the write path permanently, also over a power cycle */
static bool app_psk0_store_and_lock(const uint8_t *psk, uint32_t len)
{
    (void)psk;
    (void)len;

    return false;
}

/* The middleware has checked the request: PSK0 is not provisioned and psk_len bytes are in region 1 */
static void app_sec_psk0_provision_cb(mtb_pmbus_stc_t *inst, uint32_t psk_len)
{
    uint8_t status = MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED;

    if (psk_len != APP_PSK0_SIZE)
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET;
    }
    else if (!app_psk0_store_and_lock(app_region1, APP_PSK0_SIZE))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }
    else
    {
        /* PSK0 is stored */
    }

    /* The key must not stay readable through the data window */
    (void)memset(app_region1, 0, sizeof(app_region1));
    (void)mtb_pmbus_sec_act_complete_isr(inst, status);
}

/* TODO: keep the PASSKEY state over the reset, for example in a retention register or in non-volatile memory */
static void app_nvm_save_passkey_state(uint8_t state_byte)
{
    (void)state_byte;
}

static uint8_t app_nvm_load_passkey_state(void)
{
    return 0U;
}

/* Output-off power-on reset (Security Action 0x07). The reset must not clear the PASSKEY failed-attempt
 * counter, also not in the state LockedOut. Save the state byte, app_sec_l1_restore() restores it. */
static cy_rslt_t app_sec_por_cb(void)
{
    app_nvm_save_passkey_state(mtb_pmbus_get_passkey_read_byte_isr(&qsg_pmbus_inst));
    NVIC_SystemReset();

    return CY_RSLT_SUCCESS;
}

/* TODO: return true when any output of the device is enabled; the reset is refused then */
static bool app_sec_output_on_cb(void)
{
    return false;
}

static const mtb_pmbus_sec_hal_t app_sec_hal =
{
    .nonce_cb          = app_sec_nonce_cb,
    .attest_cb         = app_sec_attest_cb,
    /* The attestation sets that app_sec_attest_cb() implements */
    .attest_algo_sets  = MTB_PMBUS_ATTEST_SET_0,
    .psk0_state_cb     = app_sec_psk0_state_cb,
    .psk0_provision_cb = app_sec_psk0_provision_cb,
    .region_cb         = app_sec_region_cb,
    .por_cb            = app_sec_por_cb,
    .output_on_cb      = app_sec_output_on_cb,
    /* Optional callbacks: NULL leaves the feature out */
    .sec_mem_mfr_cb    = NULL,
    .act_state_cb      = NULL,
    .act_mfr_cb        = NULL,
};

static mtb_pmbus_stc_config_cmd_t cmd_table[] =
{
    /* Your own commands go here, for example the two commands of the Target Mode Quick Start Guide with new codes (not 0x0D to 0x18, 0x70 to 0x72) */

    {
        .cmd_code   = APP_CMD_PASSKEY,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD |
                      MTB_PMBUS_CMD_CAP_BLOCK | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_passkey_buffer,
        .callback   = app_passkey_callback,
        .data_size  = APP_PASSKEY_SIZE,
    },
    {
        .cmd_code   = APP_CMD_ACCESS_CONTROL,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL |
                      MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_access_control_buffer,
        .callback   = app_access_control_callback,
        .data_size  = APP_ACCESS_CONTROL_SIZE,
    },
    {
        .cmd_code   = APP_CMD_WRITE_PROTECT,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD |
                      MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_write_protect_buffer,
        .callback   = app_write_protect_callback,
        .data_size  = APP_WRITE_PROTECT_SIZE,
    },

    {
        .cmd_code   = APP_CMD_SECURITY_BYTE,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL |
                      MTB_PMBUS_CMD_CAP_PEC_MANDATORY | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_security_byte_buffer,
        .callback   = app_security_byte_callback,
        .data_size  = APP_SECURITY_BYTE_SIZE,
    },
    {
        .cmd_code   = APP_CMD_SECURITY_BLOCK,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL | MTB_PMBUS_CMD_CAP_BLOCK |
                      MTB_PMBUS_CMD_CAP_PEC_MANDATORY | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_security_block_buffer,
        .callback   = app_security_block_callback,
        .data_size  = APP_SECURITY_BLOCK_SIZE,
    },
    {
        .cmd_code   = APP_CMD_SECURITY_AUTOINC,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_BLOCK |
                      MTB_PMBUS_CMD_CAP_PEC_MANDATORY | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_security_autoinc_buffer,
        .callback   = app_security_autoinc_callback,
        .data_size  = APP_SECURITY_AUTOINC_SIZE,
    },
    /* Optional: READ_NONCE. PEC is not mandatory for this command */
    {
        .cmd_code   = APP_CMD_READ_NONCE,
        .cmd_cap    = MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_BLOCK | MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM,
        .data_buf   = app_read_nonce_buffer,
        .callback   = app_read_nonce_callback,
        .data_size  = APP_READ_NONCE_SIZE,
    },
};

static mtb_pmbus_stc_config_t pmbus_cfg =
{
    /* Kept from the Quick Start Guide: use the values of your project */
    .hw_config = &pmbus_hw_cfg,
    .address = PMBUS_DEVICE_ADDRESS,
    .enable_smbalert = false,
    .enable_pmbus = true,
    .num_pages = PMBUS_TOTAL_NUM_PAGES,
    .num_phases = 0U,
    .enable_zone = false,
    .impl_cmd_mask = MTB_PMBUS_IMPL_CMD_PAGE_EN,
    .cmd_table = cmd_table,
    .cmd_num = (uint8_t)(sizeof(cmd_table) / sizeof(cmd_table[0U])),
    .enable_gen_call_addr = false,
    .gen_callback = pmbus_gen_callback,
    .speed = MTB_PMBUS_SPEED_100,
    .enable_ieee_format = false,

    /* Security: set or changed for the Quick Start Guide configuration */
    /* Enforces PEC on PASSKEY writes and on the commands with MTB_PMBUS_CMD_CAP_PEC_MANDATORY */
    .enable_pec = true,
    .errors_callback = NULL,
    /* Receives the 64-bit error set; replaces errors_callback */
    .errors_callback_ext = app_error_callback,
    /* The instance follows the security requirements */
    .enable_security = true,
    .passkey_match_cb = app_passkey_match_callback,
    /* The security HAL object */
    .sec_hal = &app_sec_hal,
    .revision = MTB_PMBUS_REVISION_1_5,
};
/* Call after mtb_pmbus_init() and before mtb_pmbus_enable(): the middleware starts Unlocked, without
 * write protection and with all access control bytes cleared. */
static mtb_pmbus_status_t app_sec_l1_restore(void)
{
    app_nvm_load();

    /* 1. Restore the access control bytes. The restore replaces a byte */
    mtb_pmbus_set_acl_from_nvm(&qsg_pmbus_inst, app_acl_nvm, APP_ACL_NVM_SIZE);

    /* 2. Apply the Profile default access control. It only sets bits, so it comes after the restore */
    mtb_pmbus_status_t status = mtb_pmbus_sec_apply_default_acl_isr(&qsg_pmbus_inst, APP_ACL_DEFAULT_POLICY);

    /* 3. A confirmed passkey: the device starts Locked */
    if ((status == MTB_PMBUS_STATUS_SUCCESS) && app_passkey_stored)
    {
        mtb_pmbus_passkey_force_locked_isr(&qsg_pmbus_inst, 0U);
    }

    /* 4. Publish the version at 0x04 and 0x05; mtb_pmbus_init() sets it to 0 */
    mtb_pmbus_sec_set_fw_version_isr(&qsg_pmbus_inst, APP_SEC_FW_VERSION);

    /* 5. After a Security Action 0x07 reset, continue with the saved PASSKEY state: the number of failed
     * attempts or LockedOut. The state is used once, so that a power cycle starts without it. */
    mtb_pmbus_passkey_restore_state_isr(&qsg_pmbus_inst, app_nvm_load_passkey_state());
    app_nvm_save_passkey_state(0U);

    return status;
}
```

Step 18 of the Quick Start Guide, with the new lines:

```c
    status = mtb_pmbus_init(&qsg_pmbus_inst, &pmbus_cfg);

    if (MTB_PMBUS_STATUS_SUCCESS != status)
    {
        /* Handle the error status */
    }
    else
    {
        /* New: restore the saved security state before the PMBus interrupt is enabled */
        status = app_sec_l1_restore();

        if (MTB_PMBUS_STATUS_SUCCESS == status)
        {
            status = mtb_pmbus_enable(&qsg_pmbus_inst);
        }

        if (MTB_PMBUS_STATUS_SUCCESS != status)
        {
            /* Handle the error status */
        }
    }
```

In the main loop of your application:

```c
    /* New: in the main loop of your application */
    app_sec_process();
    /* With dynamic passkeys also: (void)mtb_pmbus_passkey_dyn_process(&qsg_pmbus_inst); */
```

### Checking the configuration at Level 1

The Process Call of SECURITY_BYTE (`0x70`) writes the read address register (`0x1A`) and returns the address and its value. All Level 1 security commands need PEC.

The example script `tools/pmbus_provision.py` provisions PSK0 with its command `psk0` (Security Action `0x05`, see "PSK0 provisioning" and "Example host script for provisioning"); `selftest` runs the flow without hardware. For the transactions of the table, use the controller mode of this middleware, which calculates the PEC and supports the Process Calls (see the [Controller Mode Quick Start Guide](controller_mode_quick_start.md) and the protocols in [Design Considerations: Protocols and Features](design_considerations_protocols_and_features.md)), or another PMBus host tool with PEC.

**What to expect from the unmodified template.** The product-specific functions of the template are stubs that fail safe. Steps 1 to 4 work as written. Implement the random number source first: READ_NONCE returns the size 0 until `app_random_bytes()` provides random numbers. The PDL of the PSC3 devices has a true random number generator in the Cryptolite block: `Cy_Cryptolite_Trng()` returns a 32-bit random number (see the Cryptolite driver of the PDL for the initialization of the block). Check that its entropy meets the needs of your nonce (see "Providing the READ_NONCE command (optional)"). The attestation and the PSK0 provisioning end with the status `0xF0` until you implement the cryptographic functions and the PSK0 storage. The template defines the buffer regions 0 and 1 only: region 2 is undefined, so a read of it returns `FFh` and a write is discarded with `MTB_PMBUS_ERR_SEC_MEM_OOB`.

| Step | Transaction | Expected result | Unmodified template |
|---|---|---|---|
| 1 | Process Call SECURITY_BYTE with `[0x1A, 0x02]` | The response `[0x02, 0x01]`: the profile register. | As expected. |
| 2 | The same with the address `0x04` and `0x05` | The version that the application passed to `mtb_pmbus_sec_set_fw_version_isr()`, least significant byte first. | The version `APP_SEC_FW_VERSION`. |
| 3 | The same with the address `0x10` to `0x13` and `0x14` | The block size limits (`MTB_PMBUS_BLOCK_WRITE_SIZE_MAX`, `MTB_PMBUS_BLOCK_WRITE_SIZE_MIN`, `MTB_PMBUS_BLOCK_READ_SIZE_MAX`, `MTB_PMBUS_BLOCK_READ_SIZE_MIN`) and the window width. | As expected. |
| 4 | The same with the address `0x0A` to `0x0C` | The attestation sets of `attest_algo_sets`. | The set 0. |
| 5 | Block Read READ_NONCE (`0x0D`) | The nonce with its size. | The size 0 (nonce not ready): `app_random_bytes()` returns `false`. |
| 6 | Request the attestation as described in "Attestation of the target" and read the action status (`0x15`) | `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED` (`0x01`) and the MAC in the region 0. | `0xF0`: the cryptographic functions return `false`. |
| 7 | Request the PSK0 provisioning as described in "PSK0 provisioning" and read the action status | `MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED` (`0x01`). | `0xF0`: `app_sec_psk0_state_cb()` reports an error, so a doubt never allows the provisioning. |
| 8 | SECURITY_AUTOINCREMENT access to the region 2 (select it with the register `0x1C`) | Depends on your regions. | Undefined region: reads return `FFh`, writes are discarded. |

### Troubleshooting Level 1

| Symptom | Cause |
|---|---|
| `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_L1_CMDS_MISSING` | PASSKEY, ACCESS_CONTROL, WRITE_PROTECT, SECURITY_BYTE, SECURITY_BLOCK or SECURITY_AUTOINCREMENT is missing, or one of the last three has no `MTB_PMBUS_CMD_CAP_PEC_MANDATORY`, or `enable_pec` is `false`. Ask `mtb_pmbus_sec_check_l1_cmds()`. |
| `mtb_pmbus_init()` returns `MTB_PMBUS_STATUS_BAD_PARAM` | `sec_hal` or a required callback is NULL, `attest_algo_sets` is 0 or invalid, a security command or READ_NONCE is registered while `enable_security` is `false`, or `MTB_PMBUS_DYN_PASSKEY_SIZE` exceeds the longest PASSKEY block. |
| The build stops with "Security Level 1 requires a block length of 8" | The block length 8 is outside of a block size range. |
| READ_NONCE returns a Block Size of 0 | `nonce_cb` failed (`app_random_bytes()` is not implemented), or, with dynamic passkeys, the nonce is not published yet because `mtb_pmbus_passkey_dyn_process()` did not run. The controller repeats the read. With logging enabled, `mtb_pmbus_init()` also logs a warning that the security HAL did not provide a valid nonce. |
| The attestation ends with status `0xF0` | `attest_cb` completed with a failure: a cryptographic function of the template is not implemented. |
| The attestation ends with status `0xFD` | The nonce was not written completely to the region 1, or the request steps were out of order. |
| The attestation ends with status `0xF7` | Details [0] is not a set in `attest_algo_sets`, or details [1] is not `0x00`. |
| PSK0 provisioning ends with status `0xF0` or `0xFE` | `psk0_state_cb` failed or reports PSK0 as provisioned (`0xFE`), or `psk0_provision_cb` failed. A request after a successful provisioning always ends with `0xFE` until the next `mtb_pmbus_init()`. |
| A SECURITY_AUTOINCREMENT read returns only `FFh` (byte count `FFh`, PEC error) | `READ_LENGTH` (`0x1B`) is not valid. Write it first, or use a SECURITY_BLOCK read. |
| A write to the data window is discarded | A Security Action is in progress (`MTB_PMBUS_ERR_SEC_ACT_BUSY`), the window index or the region is invalid, or the PEC is wrong. |
