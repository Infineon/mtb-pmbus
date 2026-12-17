/***************************************************************************//**
* \file mtb_pmbus_trgt.h
* \version 1.0
*
* Provides API declarations for the PMBus Target Middleware.
*
********************************************************************************
* \copyright
* (c) (2026), Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG.  All rights reserved.
********************************************************************************
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

#ifndef MTB_PMBUS_TRGT_H
#define MTB_PMBUS_TRGT_H

#include "mtb_pmbus_conf_def.h"
#include "mtb_pmbus_log.h"
#include "mtb_pmbus_trgt_hal.h"
#include "mtb_pmbus_pec.h"

#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Internal */
#define MTB_PMBUS_CMD_MAX_NUM                   (256U)
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
/** The PASSKEY command code */
#define MTB_PMBUS_PASSKEY_CMD_CODE              (0x0EU)
/** The ACCESS_CONTROL command code */
#define MTB_PMBUS_ACCESS_CONTROL_CMD_CODE       (0x0FU)
/** The WRITE_PROTECT command code */
#define MTB_PMBUS_WRITE_PROTECT_CMD_CODE        (0x10U)
#if (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
/** The SECURITY_BYTE command code */
#define MTB_PMBUS_SECURITY_BYTE_CMD_CODE        (0x70U)
/** The SECURITY_BLOCK command code */
#define MTB_PMBUS_SECURITY_BLOCK_CMD_CODE       (0x71U)
/** The SECURITY_AUTOINCREMENT command code */
#define MTB_PMBUS_SECURITY_AUTOINC_CMD_CODE     (0x72U)
/** The READ_NONCE command code (optional, Part II Section 19.4). The application registers it in
 *  its command table as a read-only Block Read command; see \ref mtb_pmbus_get_nonce_isr. */
#define MTB_PMBUS_READ_NONCE_CMD_CODE           (0x0DU)
/** Fixed byte count of the SECURITY_BLOCK Block Write-Block Read Process Call
 *  read-setup write phase: [READ_ADDR_PTR][address][length]. Not subject to
 *  \ref MTB_PMBUS_BLOCK_WRITE_SIZE_MIN / \ref MTB_PMBUS_BLOCK_WRITE_SIZE_MAX. */
#define MTB_PMBUS_SEC_BLOCK_READ_SETUP_SIZE     (3U)
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */

/* Command codes referenced by WRITE_PROTECT protection levels */
/** PAGE command code: writable at PROTECT_IMMEDIATE and PROTECT_VOLATILE */
#define MTB_PMBUS_PAGE_CMD_CODE                 (0x00U)
/** OPERATION command code: writable at PROTECT_IMMEDIATE and above */
#define MTB_PMBUS_OPERATION_CMD_CODE            (0x01U)
/** ON_OFF_CONFIG command code: writable at PROTECT_VOLATILE */
#define MTB_PMBUS_ON_OFF_CONFIG_CMD_CODE        (0x02U)
/** VOUT_COMMAND command code: writable at PROTECT_VOLATILE */
#define MTB_PMBUS_VOUT_COMMAND_CMD_CODE         (0x21U)
/** First command code of the VOUT_* family (not used by the middleware) */
#define MTB_PMBUS_VOUT_FIRST_CMD_CODE           (0x20U)
/** Last command code of the VOUT_* family */
#define MTB_PMBUS_VOUT_LAST_CMD_CODE            (0x29U)
/** First command code of the VOUT_TRANSITION/DROOP group (not used by the middleware) */
#define MTB_PMBUS_VOUT_TRANS_FIRST_CMD_CODE     (0x37U)
/** Last command code of the VOUT_TRANSITION/DROOP group */
#define MTB_PMBUS_VOUT_TRANS_LAST_CMD_CODE      (0x3AU)

/** WRITE_PROTECT value: disable all writes except to WRITE_PROTECT itself */
#define MTB_PMBUS_WP_VAL_PROTECT_ALL            (0x80U)
/** WRITE_PROTECT value: disable all writes except to WRITE_PROTECT, OPERATION and PAGE
 *  (\c MTB_PMBUS_OPERATION_CMD_CODE, \c MTB_PMBUS_PAGE_CMD_CODE) */
#define MTB_PMBUS_WP_VAL_PROTECT_IMMEDIATE      (0x40U)
/** WRITE_PROTECT value: disable all writes except to WRITE_PROTECT,
*  \c MTB_PMBUS_OPERATION_CMD_CODE, \c MTB_PMBUS_PAGE_CMD_CODE, \c MTB_PMBUS_ON_OFF_CONFIG_CMD_CODE
*  and \c MTB_PMBUS_VOUT_COMMAND_CMD_CODE (PMBus Part II Table 6) */
#define MTB_PMBUS_WP_VAL_PROTECT_VOLATILE       (0x20U)
/** WRITE_PROTECT value: enable all writes (no protection) */
#define MTB_PMBUS_WP_VAL_NO_PROTECTION          (0x00U)

/** Minimum PASSKEY block count; smaller counts are NACKed in every state (PMBus Part II 19.3.9).
 * \ingroup group_pmbus_access_control_macro
 */
#define MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN       (2U)
/** PASSKEY block count that is always accepted (PMBus Part II 19.3.9).
 *  Counts from \c MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN to the larger of this value and the PASSKEY
 *  \c data_size are ACKed in every state. A longer count is NACKed and reported as
 *  \ref MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG; while Locked it also counts as a failed attempt, while
 *  LockedOut it is ACKed without an error event and the state does not change (19.3.7); the
 *  command callback events are still delivered. A value longer than
 *  \c data_size is stored truncated to \c data_size.
 * \ingroup group_pmbus_access_control_macro
 */
#define MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN       (8U)
#ifndef MTB_PMBUS_PASSKEY_MAX_FAIL_CNT
/** Maximum number of non-matching unlock attempts before lockout, 1 to 15 (default 14).
 *  Define it in \c mtb_pmbus_conf.h to override it. Locked PASSKEY reads return
 *  \c MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE plus the attempt count (`0x10` to `0x1D` by
 *  default) and `0x1F` once locked out. PMBus Part II 19.3.7 recommends fewer attempts than the
 *  supported passkey length in bytes (at most 3 for a 4-byte passkey). */
#define MTB_PMBUS_PASSKEY_MAX_FAIL_CNT          (14U)
#endif /* #ifndef MTB_PMBUS_PASSKEY_MAX_FAIL_CNT */
#if (MTB_PMBUS_PASSKEY_MAX_FAIL_CNT < 1U) || (MTB_PMBUS_PASSKEY_MAX_FAIL_CNT > 15U)
#error "MTB_PMBUS_PASSKEY_MAX_FAIL_CNT must be in the range 1 to 15"
#endif

/** PASSKEY read-response state byte: base value for Locked state (OR'd with fail_cnt) */
#define MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE    (0x10U)
/** PASSKEY read-response state byte: mask to extract the fail counter (bits [3:0]) */
#define MTB_PMBUS_PASSKEY_FAIL_CNT_MASK             (0x0FU)
/** PASSKEY read-response state byte: fixed value when LockedOut */
#define MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_OUT     (0x1FU)

/**
 * \addtogroup group_pmbus_access_control_macro Access Control (0x0F) Bit Macros
 * \{
 */
/** Access Control Byte bit [7]: block write access to the target command */
#define MTB_PMBUS_ACL_BIT_WRITE_ACCESS          (0x80U)
/** Access Control Byte bit [6]: block read access to the target command */
#define MTB_PMBUS_ACL_BIT_READ_ACCESS           (0x40U)
/** Access Control Byte bit [5]: disable authenticated write (security action request) */
#define MTB_PMBUS_ACL_BIT_AUTH_WRITE            (0x20U)
/** Access Control Byte bit [4]: block NVM STORE for the target command */
#define MTB_PMBUS_ACL_BIT_NVM_STORE             (0x10U)
/** Access Control Byte bit [3]: block NVM RESTORE for the target command */
#define MTB_PMBUS_ACL_BIT_NVM_RESTORE           (0x08U)
/** Access Control Byte bit [2]: allow one write only, then block subsequent writes.
 *  A read, including the read use of a Process Call, does not consume it. */
#define MTB_PMBUS_ACL_BIT_WRITE_ONCE            (0x04U)
/** Access Control Byte bit [1]: ACL byte not alterable even when PASSKEY is unlocked */
#define MTB_PMBUS_ACL_BIT_NO_MORE               (0x02U)
/** Access Control Byte bit [0]: ACL byte permanently locked (set at POR) */
#define MTB_PMBUS_ACL_BIT_NEVER_AGAIN           (0x01U)
/** Read option 00h of an ACCESS_CONTROL read: the current Access Control Byte */
#define MTB_PMBUS_ACL_READ_OPT_CURRENT          (0x00U)
/** Read option 02h of an ACCESS_CONTROL read: the bits of the Access Control Byte that can be set
 */
#define MTB_PMBUS_ACL_READ_OPT_SETTABLE         (0x02U)
/** Read option 80h of an ACCESS_CONTROL read: the bits of the Access Control Byte that can be
 *  stored to the application's non-volatile memory */
#define MTB_PMBUS_ACL_READ_OPT_STORABLE         (0x80U)
/** Value reported for the Access Control Byte of an unsupported command (read option 00h) */
#define MTB_PMBUS_ACL_UNSUPPORTED_CMD_VAL       (0xFFU)
/** Value of both response bytes of an ACCESS_CONTROL read with a reserved read option
 * (PMBus Part II Section 10.9.3: a read of invalid data returns all ones) */
#define MTB_PMBUS_ACL_INVALID_READ_VAL          (0xFFU)
/** Mask of all Access Control Byte bits, reported for read options 02h and 80h */
#define MTB_PMBUS_ACL_ALL_BITS                  (0xFFU)
/** Size of the ACCESS_CONTROL read response: command code (low byte), value (high byte) */
#define MTB_PMBUS_ACL_READ_RESP_SIZE            (2U)
/** Policy flag of \ref mtb_pmbus_sec_apply_default_acl_isr(): Voltage Dynamics group (Profile Table
   9-3
 *  group 2): write access disabled and No More set. Profile 10.1 recommends it (not a requirement)
 *  when the output voltage is controlled by a bus other than PMBus VOUT_COMMAND. */
#define MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  (0x01U)
/** Policy flag of \ref mtb_pmbus_sec_apply_default_acl_isr(): Device Attributes group (group 5):
 *  write access disabled (Profile Table 9-2, recommendation) */
#define MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES (0x02U)
/** Policy flag of \ref mtb_pmbus_sec_apply_default_acl_isr(): Protect Locks group (group 0:
   PASSKEY,
 *  ACCESS_CONTROL, WRITE_PROTECT): write access disabled and No More set (Profile Table 9-2,
 *  recommendation). Applied together with the write protection rules, the device keeps these
 *  commands and their access control bytes unchanged until the next reset. */
#define MTB_PMBUS_ACL_DEFAULT_PROTECT_LOCKS     (0x04U)
/** \} group_pmbus_access_control_macro */
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
/**
 * \addtogroup group_pmbus_sec_mem_macro Security Memory Map Offsets
 * \{
 */
/** 0x00 - Basic transfer capabilities (RO). See PMBus Part IV Table 5.
 *  Bit 0: SECURITY_BLOCK supported (\ref MTB_PMBUS_SEC_BASIC_CAPS_BLOCK).
 *  Bit 1: SECURITY_AUTOINCREMENT supported (\ref MTB_PMBUS_SEC_BASIC_CAPS_AUTOINC).
 *  Bit 2: SMBus block size of 3 for writes supported (\ref MTB_PMBUS_SEC_BASIC_CAPS_BLK3_WR).
 *  Bit 3: SMBus block size of 4 for reads and writes supported
 *  (\ref MTB_PMBUS_SEC_BASIC_CAPS_BLK4). */
#define MTB_PMBUS_SEC_MEM_BASIC_CAPS            (0x00U)
/** Basic capabilities bit 0: the SECURITY_BLOCK command is supported. */
#define MTB_PMBUS_SEC_BASIC_CAPS_BLOCK          (0x01U)
/** Basic capabilities bit 1: the SECURITY_AUTOINCREMENT command is supported. */
#define MTB_PMBUS_SEC_BASIC_CAPS_AUTOINC        (0x02U)
/** Basic capabilities bit 2: SMBus block size of 3 for writes is supported.
 *  Set when an SMBus block count of 3 (3-byte SECURITY_AUTOINCREMENT writes, 2-data-byte
 *  SECURITY_BLOCK writes) fits the configured write size range. */
#define MTB_PMBUS_SEC_BASIC_CAPS_BLK3_WR        (0x04U)
/** Basic capabilities bit 3: SMBus block size of 4 for reads and writes is supported.
 *  Set when an SMBus block count of 4 (4-byte SECURITY_AUTOINCREMENT transfers, 3-data-byte
 *  SECURITY_BLOCK writes) fits the configured write and read size ranges. */
#define MTB_PMBUS_SEC_BASIC_CAPS_BLK4           (0x08U)
/** SMBus block size advertised by \ref MTB_PMBUS_SEC_BASIC_CAPS_BLK3_WR. */
#define MTB_PMBUS_SEC_BLK3_SIZE                 (3U)
/** SMBus block size advertised by \ref MTB_PMBUS_SEC_BASIC_CAPS_BLK4. */
#define MTB_PMBUS_SEC_BLK4_SIZE                 (4U)
/** 0x02 – Security profile [0] (RO).
 *  Enumeration of PMBus Part IV Table 40, not a bit mask: one of the \c MTB_PMBUS_SEC_PROFILE_*
 *  values. A Security Level 1 build reports \ref MTB_PMBUS_SEC_PROFILE_LEVEL1_PASSWORD.
 *  \ref MTB_PMBUS_SEC_PROFILE_LEVEL2_ATTEST is not reported: it tells a host to use the
 * attestation-based
 *  authentication of the firmware update, which the Middleware does not implement (the attestation
 *  Security Action only answers a measurement request).
 *  Independent of \ref mtb_pmbus_sec_get_level and \c MTB_PMBUS_SEC_LEVEL_ENCODED_*. */
#define MTB_PMBUS_SEC_MEM_SEC_PROFILE_0         (0x02U)
/** Security profile (Part IV Table 40): no security profile supported. */
#define MTB_PMBUS_SEC_PROFILE_NONE              (0x00U)
/** Security profile (Part IV Table 40): level 1, Password/Checksum. */
#define MTB_PMBUS_SEC_PROFILE_LEVEL1_PASSWORD   (0x01U)
/** Security profile (Part IV Table 40): level 2, Attestation-based Authentication. */
#define MTB_PMBUS_SEC_PROFILE_LEVEL2_ATTEST     (0x02U)
/** Security profile (Part IV Table 40): level 3, Signature Verification. */
#define MTB_PMBUS_SEC_PROFILE_LEVEL3_SIGNATURE  (0x03U)
/** 0x03 – Security profile [1] (RO).
 *  Reserved, always 0x00 (Part IV Table 40). */
#define MTB_PMBUS_SEC_MEM_SEC_PROFILE_1         (0x03U)
/** 0x04 – Firmware and configuration version [0], the least significant byte (RO).
 *  Set with \ref mtb_pmbus_sec_set_fw_version_isr; 0 until then (Part IV Table 41). */
#define MTB_PMBUS_SEC_MEM_FW_VERSION_LO         (0x04U)
/** 0x05 – Firmware and configuration version [1], the most significant byte (RO). */
#define MTB_PMBUS_SEC_MEM_FW_VERSION_HI         (0x05U)
/** 0x06 – Non-volatile and alert capability (RO), Part IV Table 43.
 *  Bit 7: the target asserts SMBALERT when a security action request completes.
 *  Bits [5:3]: remaining PSK iterations gauge. Bits [2:0]: remaining NVM update gauge.
 *  The Middleware reports 0x00: completion alerts need Security Action 0x0B (Security Level 3),
 *  and PSK iteration and authenticated updates are not provided. */
#define MTB_PMBUS_SEC_MEM_NVM_ALERT_CAP         (0x06U)
/** NVM / alert capability byte, bit 7: SMBALERT asserted for security action completions. */
#define MTB_PMBUS_SEC_NVM_ALERT_CAP_SMBALERT    (0x80U)
/** NVM / alert capability byte, bits [5:3]: remaining PSK iterations gauge. */
#define MTB_PMBUS_SEC_NVM_ALERT_CAP_PSK_GAUGE_MASK (0x38U)
/** NVM / alert capability byte, bits [2:0]: remaining NVM update gauge. */
#define MTB_PMBUS_SEC_NVM_ALERT_CAP_NVM_GAUGE_MASK (0x07U)
/** 0x07-0x09 – PSK iteration algorithm support bitmask (RO).
 *  Zero until PSK iteration (Security Level 2) is implemented. */
#define MTB_PMBUS_SEC_MEM_PSK_ITER_ALGO_BASE    (0x07U)
/** 0x0A-0x0C – Attestation algorithm support bitmask (RO).
 *  Bit n of the 24-bit value is the attestation algorithm set n of Part IV Table 21 (Table 25).
 *  Published from \ref mtb_pmbus_sec_hal_t::attest_algo_sets at \ref mtb_pmbus_init(). */
#define MTB_PMBUS_SEC_MEM_ATTEST_ALGO_BASE      (0x0AU)
/** Number of bytes of the attestation algorithm support bitmask (0x0A-0x0C). */
#define MTB_PMBUS_SEC_MEM_ATTEST_ALGO_SIZE      (3U)
/** 0x10 – SECURITY_BLOCK maximum write transfer size in bytes (RO). */
#define MTB_PMBUS_SEC_MEM_BLOCK_WR_MAX           (0x10U)
/** 0x11 – SECURITY_BLOCK minimum write transfer size in bytes (RO). */
#define MTB_PMBUS_SEC_MEM_BLOCK_WR_MIN           (0x11U)
/** 0x12 – SECURITY_BLOCK maximum read transfer size in bytes (RO). */
#define MTB_PMBUS_SEC_MEM_BLOCK_RD_MAX           (0x12U)
/** 0x13 – SECURITY_BLOCK minimum read transfer size in bytes (RO). */
#define MTB_PMBUS_SEC_MEM_BLOCK_RD_MIN           (0x13U)
/** 0x14 – Window width: number of data bytes per window register access (RO). */
#define MTB_PMBUS_SEC_MEM_WINDOW_WIDTH           (0x14U)
/** 0x15 – Action status (RO from the PRoT's perspective; written only by the Security Action
 *  engine, see \ref group_pmbus_sec_act_macro). */
#define MTB_PMBUS_SEC_MEM_ACTION_STATUS          (0x15U)
/** 0x16 – Last address of the read-only Security Memory Map header area (RO).
 *  Used by \c mtb_pmbus_int_sec_mem_addr_is_ro() as the upper bound of the
 *  0x00-0x16 read-only range. */
#define MTB_PMBUS_SEC_MEM_RO_AREA_END            (0x16U)
/** 0x17 – Action details byte 0 (RW). Handled by the Security Action engine. */
#define MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0       (0x17U)
/** 0x18 – Action details byte 1 (RW). Handled by the Security Action engine. */
#define MTB_PMBUS_SEC_MEM_ACTION_DETAILS_1       (0x18U)
/** 0x19 – Action request (RW).
 *  Bit 7 = 1: Start phase;
 *  bit 7 = 0: Execute phase.
 *  Handled by the Security Action engine. */
#define MTB_PMBUS_SEC_MEM_ACTION_REQUEST         (0x19U)
/** 0x1A – Read address pointer (RW).
 *  Fixed first byte of the SECURITY_BYTE / SECURITY_BLOCK Process Call write phase. */
#define MTB_PMBUS_SEC_MEM_READ_ADDR_PTR          (0x1AU)
/** 0x1B – Read length (RW).
 *  Number of data bytes N returned by each SECURITY_AUTOINCREMENT block read; it must be
 *  within \ref MTB_PMBUS_SEC_MEM_BLOCK_RD_MIN / \ref MTB_PMBUS_SEC_MEM_BLOCK_RD_MAX and not wider
 *  than \ref MTB_PMBUS_SEC_MEM_WINDOW_WIDTH. The PRoT programs it with a write, or implicitly with
 *  the Primary Read Length of an accepted SECURITY_BLOCK read
 *  (\ref mtb_pmbus_sec_block_read_isr). A write of an unsupported value is rejected. */
#define MTB_PMBUS_SEC_MEM_READ_LENGTH             (0x1BU)
/** 0x1C – Buffer region target (RW).
 *  Selects region 0, 1, or 2 for window I/O. */
#define MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET    (0x1CU)
/** 0x1D – Window low byte index base (RW);
 *  spans 0x1D-0x1F (24-bit cursor, most significant byte first: 0x1D = Window Low Byte Index [2],
 *  0x1E = [1], 0x1F = [0]; reversed compared to other fields, Part IV Table 4). Each successful
 *  SECURITY_AUTOINCREMENT transfer advances it by the number of bytes transferred. */
#define MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE      (0x1DU)
/** Number of bytes of the window low byte index (0x1D-0x1F). */
#define MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_SIZE      (3U)
/** Mask of the 24-bit window low byte index value. */
#define MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_MASK      (0x00FFFFFFU)
/** 0x20 – Start of the 32-byte data window (RW).
 *  Routed through the Security HAL region callback (\c mtb_pmbus_sec_region_cb_t)
 *  for buffer I/O. */
#define MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE        (0x20U)
/** 0x3F – Last byte of the 32-byte data window (RW). */
#define MTB_PMBUS_SEC_MEM_WINDOW_DATA_END         (0x3FU)
/** 0x40 – Start of the reserved area (RO) preceding the manufacturer area.
 *  Used by \c mtb_pmbus_int_sec_mem_addr_is_ro() as the lower bound of the
 *  0x40-0xCF reserved range. */
#define MTB_PMBUS_SEC_MEM_RESERVED_BASE            (0x40U)
/** 0xD0 – Start of the manufacturer area (RW; delegated to the application). */
#define MTB_PMBUS_SEC_MEM_MFR_BASE                (0xD0U)
/** Total size, in bytes, of the Security Memory Map address space (0x00-0xFF). */
#define MTB_PMBUS_SEC_MEM_MAP_SIZE                (256U)
/** Value read from a Security Memory Map byte that cannot be read (PMBus Part IV Table 3). */
#define MTB_PMBUS_SEC_MEM_UNREADABLE_VAL          (0xFFU)
/** \} group_pmbus_sec_mem_macro */

/**
 * \addtogroup group_pmbus_sec_act_macro Security Action Request Engine Macros
 *
 * The Security Action request engine runs inside \ref mtb_pmbus_sec_mem_write_isr,
 * \ref mtb_pmbus_sec_block_write_isr and \ref mtb_pmbus_sec_autoinc_write_isr. A request sequence
 * is:
 * Start (write 0x80 | opcode to 0x19), details [0] (0x17), details [1] (0x18), the data for buffer
 * regions 2, 1 and 0 in this order with increasing addresses, Execute (write the opcode to 0x19)
 * (PMBus Part IV Section 7.2, Appendix I). Action status (0x15) is not changed before the Execute
 * write. Execute sets \ref MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET if the sequence was violated
 * or the opcode differs from the Start write, \ref MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED for an
 * opcode that is not supported, otherwise the action runs. A write to the buffer regions outside
 * of a sequence sets the status to \ref MTB_PMBUS_SEC_ACT_STATUS_IDLE, whatever it was (Part IV
 * Section 7.1).
 *
 * Supported opcodes: \ref MTB_PMBUS_SEC_ACT_OP_ATTEST, \ref MTB_PMBUS_SEC_ACT_OP_PSK0,
 * \ref MTB_PMBUS_SEC_ACT_OP_POR_OUTPUT_OFF and, through \ref mtb_pmbus_sec_act_mfr_cb_t, the
 * manufacturer opcodes.
 * \{
 */
/** Security Action request register (0x19) bit [7]: set on the Start write, clear on the
 *  Execute write (PMBus Part IV Section 7.2). */
#define MTB_PMBUS_SEC_ACT_REQ_START               (0x80U)
/** Security Action request register (0x19) bits [6:0]: the opcode (Part IV Table 10). */
#define MTB_PMBUS_SEC_ACT_OPCODE_MASK             (0x7FU)
/** Opcode 0x00: Device attestation (Part IV Section 8.4, Table 10). */
#define MTB_PMBUS_SEC_ACT_OP_ATTEST               (0x00U)
/** Opcode 0x05: PSK0 (initial PSK) one-time write (Part IV Section 8.1.3, Table 13). */
#define MTB_PMBUS_SEC_ACT_OP_PSK0                 (0x05U)
/** Opcode 0x07: Power-On Reset while the output is off (Part IV Section 10.4.2). */
#define MTB_PMBUS_SEC_ACT_OP_POR_OUTPUT_OFF       (0x07U)
/** First opcode reserved for manufacturer-defined Security Actions (Part IV Table 10). */
#define MTB_PMBUS_SEC_ACT_OP_MFR_FIRST            (0x60U)
/** Last opcode reserved for manufacturer-defined Security Actions (Part IV Table 10). */
#define MTB_PMBUS_SEC_ACT_OP_MFR_LAST             (0x7EU)
/** Required value of both Security Action details registers for opcode 0x07 (Part IV
 *  Table 34). */
#define MTB_PMBUS_SEC_ACT_POR_DETAILS             (0xFFU)

/** Action status 0x00: Idle (Part IV Table 12). */
#define MTB_PMBUS_SEC_ACT_STATUS_IDLE             (0x00U)
/** Action status 0x01: Succeeded, operation complete. */
#define MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED        (0x01U)
/** Action status 0x60-0x9F: manufacturer defined codes, first (0x60-0x7F succeeded, 0x80-0x9F
 *  failed). */
#define MTB_PMBUS_SEC_ACT_STATUS_MFR_FIRST        (0x60U)
/** Action status 0x60-0x9F: manufacturer defined codes, last. */
#define MTB_PMBUS_SEC_ACT_STATUS_MFR_LAST         (0x9FU)
/** Action status 0xF0: Failed, cause unspecified. */
#define MTB_PMBUS_SEC_ACT_STATUS_FAILED           (0xF0U)
/** Action status 0xF6: Failed, operation not supported. */
#define MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED    (0xF6U)
/** Action status 0xF7: Failed, unsupported security action details. */
#define MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS   (0xF7U)
/** Action status 0xF8: Failed, unable to attest the PMBus host (nonce invalid or absent). */
#define MTB_PMBUS_SEC_ACT_STATUS_UNABLE_ATTEST_HOST (0xF8U)
/** Action status 0xF9: Failed, unable to attest the PMBus host (MAC mismatch). */
#define MTB_PMBUS_SEC_ACT_STATUS_MAC_MISMATCH     (0xF9U)
/** Action status 0xFA: Failed, update to an invalidated version prohibited. */
#define MTB_PMBUS_SEC_ACT_STATUS_DOWNGRADE_PROHIB (0xFAU)
/** Action status 0xFB: Failed, not enough free NVM space. */
#define MTB_PMBUS_SEC_ACT_STATUS_INSUFFICIENT_NVM (0xFBU)
/** Action status 0xFC: Failed, watchdog timeout. */
#define MTB_PMBUS_SEC_ACT_STATUS_WATCHDOG_TIMEOUT (0xFCU)
/** Action status 0xFD: Failed, ordering requirements not met. */
#define MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET (0xFDU)
/** Action status 0xFE: Failed, operation is blocked. */
#define MTB_PMBUS_SEC_ACT_STATUS_BLOCKED          (0xFEU)
/** Action status 0xFF: Operation in progress. */
#define MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS      (0xFFU)
/** \} group_pmbus_sec_act_macro */

/**
 * \addtogroup group_pmbus_sec_attest_macro Attestation Macros
 *
 * Constants of the device attestation (Security Action 0x00, PMBus Part IV Section 8.3 and 8.4).
 * \{
 */
/** Attestation algorithm set 0 of Part IV Table 21 (Hash A, Keyed Hash A) as a bit of
 *  \ref mtb_pmbus_sec_hal_t::attest_algo_sets. Bit n is the set n (Table 25). */
#define MTB_PMBUS_ATTEST_SET_0                    (0x00000001UL)
/** Attestation algorithm set 1 (Hash A, Keyed Hash B). */
#define MTB_PMBUS_ATTEST_SET_1                    (0x00000002UL)
/** Attestation algorithm set 2 (Hash A, Keyed Hash C). */
#define MTB_PMBUS_ATTEST_SET_2                    (0x00000004UL)
/** Attestation algorithm set 3 (Hash A, Keyed Hash D). */
#define MTB_PMBUS_ATTEST_SET_3                    (0x00000008UL)
/** Attestation algorithm set 4 (Hash B, Keyed Hash A). */
#define MTB_PMBUS_ATTEST_SET_4                    (0x00000010UL)
/** Attestation algorithm set 5 (Hash B, Keyed Hash B). */
#define MTB_PMBUS_ATTEST_SET_5                    (0x00000020UL)
/** Attestation algorithm set 6 (Hash B, Keyed Hash C). */
#define MTB_PMBUS_ATTEST_SET_6                    (0x00000040UL)
/** Attestation algorithm set 7 (Hash B, Keyed Hash D). */
#define MTB_PMBUS_ATTEST_SET_7                    (0x00000080UL)
/** Manufacturer defined attestation algorithm set 20. */
#define MTB_PMBUS_ATTEST_SET_20                   (0x00100000UL)
/** Manufacturer defined attestation algorithm set 21. */
#define MTB_PMBUS_ATTEST_SET_21                   (0x00200000UL)
/** Manufacturer defined attestation algorithm set 22. */
#define MTB_PMBUS_ATTEST_SET_22                   (0x00400000UL)
/** Manufacturer defined attestation algorithm set 23. */
#define MTB_PMBUS_ATTEST_SET_23                   (0x00800000UL)
/** Sets that can be advertised: 0 to 7 and 20 to 23. Byte 0x0B is reserved (Part IV Table 25),
 *  so the sets 8 to 11 of Table 21 cannot be advertised. */
#define MTB_PMBUS_ATTEST_SETS_VALID_MASK          (0x00F000FFUL)
/** Size of the nonce in buffer region 1, in bytes: 256 bit (Part IV Table 23). */
#define MTB_PMBUS_ATTEST_NONCE_SIZE               (32U)
/** Size of the measurement prefix, in bytes: the 7-bit address shifted left by one, details [0],
 *  details [1] and the Security Action request (00h, the Execute value; Part IV Table 27). */
#define MTB_PMBUS_ATTEST_PREFIX_SIZE              (4U)
/** Maximum size of the MAC that \ref mtb_pmbus_sec_attest_complete_isr accepts, in bytes. */
#define MTB_PMBUS_ATTEST_MAC_MAX_SIZE             (64U)
/** Label of the key derivation functions, ASCII without terminator (Part IV Table 23). */
#define MTB_PMBUS_ATTEST_KDF_LABEL                "VR security protocol"
/** Length of \ref MTB_PMBUS_ATTEST_KDF_LABEL in bytes. */
#define MTB_PMBUS_ATTEST_KDF_LABEL_LEN            (20U)
/** Size of the input X of Keyed Hash A, in bytes: 2 + label + 1 + nonce + 2 (Part IV Table 23). */
#define MTB_PMBUS_ATTEST_KDF_INPUT_A_SIZE         (2U + MTB_PMBUS_ATTEST_KDF_LABEL_LEN + 1U + \
                                                   MTB_PMBUS_ATTEST_NONCE_SIZE + 2U)
/** \} group_pmbus_sec_attest_macro */
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */

#define MTB_PMBUS_CMD_CAP_FORMAT_POS            (6U)
/** Mask for the three command capability format bits. */
#define MTB_PMBUS_CMD_CAP_FORMAT_MASK           (0x7U)
/** Size of the SMBus Block Count byte.
 * \ingroup group_pmbus_trgt_macro
 */
#define MTB_PMBUS_BLOCK_COUNT_BYTE_SIZE         (1U)
/** Zone Read Page status payload size.
 * \ingroup group_pmbus_trgt_macro
 */
#define MTB_PMBUS_ZONE_READ_PAGE_STATUS_SIZE    (2U)
/** SMBus Host Notify address.
 * \ingroup group_pmbus_trgt_macro
 */
#define MTB_PMBUS_HOST_NOTIFY_ADDR              (0x08U)

/**
 * \addtogroup group_pmbus_trgt_macro
 * \{
 */
/** Use this macro for \ref mtb_pmbus_cmd_update_data_ext, \ref mtb_pmbus_cmd_read_data_ext,
 * \ref mtb_pmbus_cmd_get_transfer_size_ext as input parameters for page or phase fields in case
 * if command is not paged or/and not phased.
 */
#define MTB_PMBUS_NO_PAGE_PHASE                 (-1)

/** The maximum command size in bytes */
#define MTB_PMBUS_CMD_MAX_SIZE                  (255U)

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Macro to convert command code to extended command format.
 *
 * \note This macro is only available when \ref MTB_PMBUS_SUPPORT_EXT_CMD is enabled at compile time
 * options.
 */
#define MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT(code)      ((code << 0x08) | 0xFE)
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */

/**
 * \defgroup group_pmbus_macro_cmd_cap Command capabilities macro
 * Command Capabilities setting rules:
 * - The \ref MTB_PMBUS_CMD_CAP_DIR_WR, \ref MTB_PMBUS_CMD_CAP_DIR_RD,
 * \ref MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL, and \ref MTB_PMBUS_CMD_CAP_BLOCK
 * are bitwise macros, and a few of them can be applied to one command.
 * However, it is forbidden to combine \ref MTB_PMBUS_CMD_CAP_DIR_WR,
 * \ref MTB_PMBUS_CMD_CAP_DIR_RD, and \ref MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL
 * together. Only two of them can be selected for one command.
 * - Additionally, each command must have one of the formats selected.
 * The formats cannot be combined. The selected format only impacts the
 * response of implemented QUERY command if the QUERY command is enabled.
 *
 * Valid combinations of capabilities:
 * - MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_FORMAT_16_BIT
 * - MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL | MTB_PMBUS_CMD_CAP_BLOCK |
 * MTB_PMBUS_CMD_CAP_FORMAT_DIR_MODE
 * - MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL | MTB_PMBUS_CMD_CAP_FORMAT_8_BIT
 *
 * Not valid combination of capabilities:
 * - MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL |
 * MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM: \ref MTB_PMBUS_CMD_CAP_DIR_WR, \ref MTB_PMBUS_CMD_CAP_DIR_RD and
 * \ref MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL can not be selected for one command
 * - MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_RD: At least one numeric format must be
 * selected
 *
 * \note Known limitation: `cmd_cap` assigns a single, fixed capability value to a command
 * in the general command table (\ref mtb_pmbus_stc_config_t::cmd_table), so it cannot express a
 * command whose write and read directions use two different wire protocols (for example,
 * Write Word for the write direction combined with Block Write-Block Read Process Call for
 * the read direction). Within the PMBus Specification (revisions 1.4 and 1.5), SMBALERT_MASK
 * (0x1B) is the only standard command with this write/read protocol asymmetry. Because of
 * this, SMBALERT_MASK cannot be added to the general command table; it is instead handled by
 * the dedicated pre-implemented command. See \ref MTB_PMBUS_IMPL_CMD_SMBALERT_MASK_EN and
 * \ref mtb_pmbus_smbalert_apply_mask.
 *
 * \{
 */

/** The command supports write direction */
#define MTB_PMBUS_CMD_CAP_DIR_WR                (0x1U)
/** The command supports read direction */
#define MTB_PMBUS_CMD_CAP_DIR_RD                (0x2U)
/** The command supports Process Call */
#define MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL      (0x4U)
/** The command supports Block Write/Read protocols */
#define MTB_PMBUS_CMD_CAP_BLOCK                 (0x8U)
/** The command is paged */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) || MTB_PMBUS_DOXYGEN
#define MTB_PMBUS_CMD_CAP_PAGE                  (0x10U)
#else
#define MTB_PMBUS_CMD_CAP_PAGE                  (0U)
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) || MTB_PMBUS_DOXYGEN */
/** The command is phased */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) || MTB_PMBUS_DOXYGEN
#define MTB_PMBUS_CMD_CAP_PHASE                 (0x20U)
#else
#define MTB_PMBUS_CMD_CAP_PHASE                 (0U)
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) || MTB_PMBUS_DOXYGEN */
/** The command uses LINEAR11 or ULINEAR16 numeric format  */
#define MTB_PMBUS_CMD_CAP_FORMAT_LIN_11_16      (0U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command uses 16 bit signed number */
#define MTB_PMBUS_CMD_CAP_FORMAT_16_BIT         (1U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command uses IEEE Half Precision Floating Point Format */
#define MTB_PMBUS_CMD_CAP_FORMAT_IEEE           (2U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command uses Direct Mode Format */
#define MTB_PMBUS_CMD_CAP_FORMAT_DIR_MODE       (3U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command uses 8 bit unsigned */
#define MTB_PMBUS_CMD_CAP_FORMAT_8_BIT          (4U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command uses VID Mode Format */
#define MTB_PMBUS_CMD_CAP_FORMAT_VID_MODE       (5U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command uses Manufacturer specific format */
#define MTB_PMBUS_CMD_CAP_FORMAT_MFC_SPEC       (6U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command does not use any numeric data  */
#define MTB_PMBUS_CMD_CAP_FORMAT_NO_NUM         (7U << MTB_PMBUS_CMD_CAP_FORMAT_POS)
/** The command requires PEC on every write transaction; a write received
 *  without PEC is rejected and \ref MTB_PMBUS_ERR_PEC_REQUIRED is set */
#define MTB_PMBUS_CMD_CAP_PEC_MANDATORY         (8U << MTB_PMBUS_CMD_CAP_FORMAT_POS)

/** \} group_pmbus_macro_cmd_cap */

/**
 * \defgroup group_pmbus_macro_error_evt Error events
 * \{
 *
 * The Middleware only reports these events and never sets STATUS_BYTE, STATUS_CML or SMBALERT#.
 * Informational events that must not be reported as a fault: \ref MTB_PMBUS_ERR_WR_LESS_BYTES,
 * \ref MTB_PMBUS_ERR_RD_LESS_BYTES (PMBus Part II 10.8.4) and \ref MTB_PMBUS_ERR_PASSKEY_LOCKED_OUT
 * (19.3.7). The class of every event and its specification section are listed in the Design
 * Considerations guide, section "Error Event Classification".
 */

/** Controller attempts to read too many bytes. Reported at the STOP or repeated START that ends the
 *  read, when the controller clocked out at least one filler byte (0xFF) after the data and PEC. */
#define MTB_PMBUS_ERR_RD_TOO_MANY_BYTES         (0x01U)
/** Controller attempts to write too many bytes */
#define MTB_PMBUS_ERR_WR_TOO_MANY_BYTES         (0x02U)
/** Received command is unsupported or disabled. Also raised, instead of
 * \ref MTB_PMBUS_ERR_REQ_WR_FOR_RD_ONLY, for a write to READ_NONCE (Part II Section 19.4.1)
 * when \ref MTB_PMBUS_SEC_LEVEL is 1 or above. */
#define MTB_PMBUS_ERR_UNSUPPORTED_CMD           (0x04U)
/** Controller writes less byte than expected. Informational: PMBus Part II 10.8.4 prefers not to
 *  treat an early STOP as an error, so do not report it in STATUS_CML. Not raised for a PASSKEY
 *  write while Locked or LockedOut (Part II 19.3.5, 19.3.7). */
#define MTB_PMBUS_ERR_WR_LESS_BYTES             (0x08U)
/** Controller read less byte than expected. Informational, see \ref MTB_PMBUS_ERR_WR_LESS_BYTES. */
#define MTB_PMBUS_ERR_RD_LESS_BYTES             (0x10U)
/** Bus reset timeout occurred */
#define MTB_PMBUS_ERR_TIMEOUT                   (0x20U)
/** Received PEC does not match */
#define MTB_PMBUS_ERR_CORRUPTED_DATA            (0x40U)
/** Controller attempts to write data after the second address match */
#define MTB_PMBUS_ERR_WR_AFTER_SECOND_ADDR      (0x80U)
/** The received count byte exceeds the maximum command size.
 * Applicable only for Block Protocols. For PASSKEY it is raised in the Unlocked and SetNotLocked
 * states and, while Locked, for a count above both 8 and the PASSKEY \c data_size (PMBus Part II
 * 19.3.5, 19.3.9); never in LockedOut.
 */
#define MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG        (0x100U)
/** The controller attempts to write data for the read only command. Not raised for READ_NONCE,
 * see \ref MTB_PMBUS_ERR_UNSUPPORTED_CMD. */
#define MTB_PMBUS_ERR_REQ_WR_FOR_RD_ONLY        (0x200U)
/** The Middleware loses Arbitration. This error is not reported
 * in the following cases:
 * - Arbitration is lost during Target response on ARA
 * (Address Response Alert)
 * - Arbitration is lost during Zone Read Protocol
 *
 * In these cases, the lost Arbitration is not an error.
 */
#define MTB_PMBUS_ERR_ARB_LOST                  (0x400U)
/** The controller sets an unsupported page for the current target.
 * These errors can be triggered only if the PAGE command implemented
 * is enabled in \ref mtb_pmbus_stc_config_t::impl_cmd_mask.
 */
#define MTB_PMBUS_ERR_INVALID_PAGE              (0x800U)
/** The controller sets an unsupported phase for the current target.
 * These errors can be triggered only if the implemented PHASE command
 * is enabled in \ref mtb_pmbus_stc_config_t::impl_cmd_mask.
 */
#define MTB_PMBUS_ERR_INVALID_PHASE             (0x1000U)
/** Command callback from the application sends NACK after receiving the byte. The legacy
 *  \ref mtb_pmbus_stc_config_t::errors_callback also receives it, instead of
 *  \ref MTB_PMBUS_ERR_INVALID_DATA, when the Middleware NACKs an invalid WRITE_PROTECT value or a
 *  PASSKEY value in the state SetNotLocked and
 *  \ref mtb_pmbus_stc_config_t::errors_callback_ext is not set. */
#define MTB_PMBUS_ERR_APP_NACK_BYTE             (0x2000U)
/** The error code indicating a write operation to a protected PMBus command. A write without data
 *  bytes (a Send Byte command, or a command code with no data) is discarded at the STOP condition,
 *  as there is no byte to NACK (PMBus Part II 19.2.6.1). A write + Process Call command is not
 *  NACKed on its first byte, because its write phase may belong to a read: the error is raised at
 *  the STOP condition and the write is discarded.
 * */
#define MTB_PMBUS_ERR_WR_TO_PROT_CMD            (0x4000U)
/** An error is detected on the bus. Typically, it is an
 * unexpected Start or Stop condition.
 */
#define MTB_PMBUS_ERR_BUS_ERROR                 (0x8000U)
/** The protocol is started with Target Address with Read Direction.
 *
 * The error is only applicable for PMBus mode.
 */
#define MTB_PMBUS_ERR_ADDR_WITH_RD_BIT          (0x10000U)
/** An error is detected when a read request occurs for a command
 *  specified as write and the process call.
 */
#define MTB_PMBUS_ERR_REQ_RD_FOR_PC_ONLY        (0x20000U)
/** An error is detected when a write request occurs for a command
 *  specified as read and the process call, or as the process call only. The write phase is
 *  ACKed, the error is raised at the STOP condition and the write is discarded.
 */
#define MTB_PMBUS_ERR_REQ_WR_FOR_PC_ONLY        (0x40000U)
/** The zone value assigned by the controller is out of range */
#define MTB_PMBUS_ERR_ZONE_VALUE_OUT_OF_RANGE   (0x80000U)
/** Controller request read transfer for the paged/phased command when
 * an active page/phase is set to 0xFF.
 */
#define MTB_PMBUS_ERR_READ_REQ_FOR_FF           (0x100000U)
/** The controller attempts to read data for the write-only command */
#define MTB_PMBUS_ERR_REQ_RD_FOR_WR_ONLY        (0x200000U)
/** Read is attempted to a command that is ACL read-protected
 * (ACCESS_CONTROL bit [6]) */
#define MTB_PMBUS_ERR_RD_FROM_PROT_CMD          (0x400000U)
/** ACCESS_CONTROL write was rejected: the target command's ACL byte has the No More [1] or
 *  Never Again [0] bit set, or the target command is not supported (PMBus Part II 19.2.5) */
#define MTB_PMBUS_ERR_ACL_WR_REJECTED           (0x800000U)
/** A write was received without a valid PEC byte */
#define MTB_PMBUS_ERR_PEC_REQUIRED              (0x1000000U)
/** The PASSKEY fail counter reached the maximum allowed attempts and the device
 *  transitioned to the Locked Out state (no further PASSKEY unlock is possible).
 *  Application only: PMBus Part II 19.3.7 allows no STATUS bit or other indication to the
 *  controller, so never map it to STATUS_CML, SMBALERT# or a NACK. */
#define MTB_PMBUS_ERR_PASSKEY_LOCKED_OUT        (0x2000000U)
/** The controller sent a block count that does not match the fixed size required by a
 *  Block Write-Block Read Process Call command (e.g., SMBALERT_MASK, which requires
 *  exactly 1). The request is rejected without producing a response. */
#define MTB_PMBUS_ERR_INVALID_BLOCK_COUNT       (0x4000000U)
/** The controller referenced a STATUS_x command code that is not one of the standard
 *  PMBus status registers and is not listed in \ref
 * mtb_pmbus_stc_config_t::smbalert_mfr_status_cmds.
 *  Applies to SMBALERT_MASK (0x1B) writes and Process Call reads; the request is rejected
 *  without updating the table or producing a response. */
#define MTB_PMBUS_ERR_INVALID_STATUS_CMD_FOR_MASK (0x8000000U)
/** A SECURITY_BYTE / SECURITY_BLOCK / SECURITY_AUTOINCREMENT access targeted a
 *  read-only or reserved Security Memory Map address. A read of a reserved address, or of an
 *  unhandled manufacturer address, returns 0xFF (PMBus Part IV Table 3). */
#define MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR           (0x10000000U)
/** A SECURITY_BYTE / SECURITY_BLOCK / SECURITY_AUTOINCREMENT window access
 *  (address 0x20-0x3F) was rejected because the selected buffer region does not
 *  exist or the cursor is out of bounds for that region. A rejected read returns 0xFF. */
#define MTB_PMBUS_ERR_SEC_MEM_OOB                (0x20000000U)
/** A SECURITY_BLOCK / SECURITY_AUTOINCREMENT transfer size is outside the configured range. */
#define MTB_PMBUS_ERR_SEC_BLOCK_SIZE             (0x40000000U)
/** A write to the Security Action details (0x17-0x18), the Security Action request (0x19) or a
 *  buffer region was rejected because a Security Action is in progress (PMBus Part IV Section 7.3).
 *  The data is discarded. The application reports this in STATUS_CML bit 6 (Invalid or
 *  Unsupported Data). */
#define MTB_PMBUS_ERR_SEC_ACT_BUSY               (0x80000000U)
/** Invalid or unsupported data received by the Middleware (PMBus Part II Section 10.9.3): an
 *  invalid WRITE_PROTECT value, or a PASSKEY value in the state SetNotLocked that is neither all
 *  zeros nor the passkey (Section 19.3.4 item 2). The application reports STATUS_CML bit 6. */
#define MTB_PMBUS_ERR_INVALID_DATA               (((uint64_t)1U) << 32U)
/** \} group_pmbus_macro_error_evt */

/**
 * \defgroup group_pmbus_macro_impl_cmd Implemented Commands macro
 * \{
 */

/** Enable the PAGE (0x00) command
 * \note This command can be disabled only if \ref mtb_pmbus_stc_config_t::num_pages
 * is equal to 0 or related compile-time option is disabled.
 */
#define MTB_PMBUS_IMPL_CMD_PAGE_EN              (1U << 0U)
/** Enable the PHASE (0x04) command
 * \note This command can be disabled only if \ref mtb_pmbus_stc_config_t::num_phases
 * is equal to 0 or related compile-time option is disabled.
 */
#define MTB_PMBUS_IMPL_CMD_PHASE_EN             (1U << 1U)
/** Enable the CAPABILITY (0x19) command */
#define MTB_PMBUS_IMPL_CMD_CAPABILITY_EN        (1U << 2U)
/** Enable the QUERY (0x1A) command */
#define MTB_PMBUS_IMPL_CMD_QUERY_EN             (1U << 3U)
/** Enable the PMBUS_REVISION (0x98) command */
#define MTB_PMBUS_IMPL_CMD_REVISION_EN          (1U << 4U)
/** Enable the ZONE_CONFIG (0x07) command
 * \note This command can be disabled only if \ref mtb_pmbus_stc_config_t::enable_zone
 * is true or related compile-time option is disabled.
 */
#define MTB_PMBUS_IMPL_CMD_ZONE_CONFIG_EN       (1U << 5U)
/** Enable the ZONE_ACTIVE (0x08) command
 * \note This command can be disabled only if \ref mtb_pmbus_stc_config_t::enable_zone
 * is true or related compile-time option is disabled.
 */
#define MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE_EN       (1U << 6U)
/** Enable the PAGE_PLUS_WRITE (0x05) command */
#define MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE_EN   (1U << 7U)
/** Enable the PAGE_PLUS_READ (0x06) command */
#define MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ_EN    (1UL << 8U)
/** Enable the P2_PLUS_WRITE (0x09) command */
#define MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE_EN     (1UL << 9U)
/** Enable the P2_PLUS_READ (0x0A) command */
#define MTB_PMBUS_IMPL_CMD_P2_PLUS_READ_EN      (1UL << 10U)
/** Enable the SMBALERT_MASK (0x1B) command
 * \note This command can be disabled only if \ref mtb_pmbus_stc_config_t::enable_smbalert
 * is true or related compile-time option is disabled.
 */
#define MTB_PMBUS_IMPL_CMD_SMBALERT_MASK_EN     (1UL << 11U)

/** \} group_pmbus_macro_impl_cmd */

/** \} group_pmbus_trgt_macro */

/**
 * \addtogroup group_pmbus_trgt_enums
 * \{
 */
/** Used to return the statuses of most PMBus APIs */
typedef enum
{
    /** Correct status. No error. */
    MTB_PMBUS_STATUS_SUCCESS = MTB_PMBUS_HAL_STATUS_SUCCESS,
    /** The provided command code is incorrect */
    MTB_PMBUS_STATUS_INVALID_CMD_CODE = MTB_PMBUS_HAL_STATUS_INVALID_CMD_CODE,
    /** The provided page is incorrect */
    MTB_PMBUS_STATUS_INVALID_PAGE = MTB_PMBUS_HAL_STATUS_INVALID_PAGE,
    /** The provided phase is incorrect */
    MTB_PMBUS_STATUS_INVALID_PHASE = MTB_PMBUS_HAL_STATUS_INVALID_PHASE,
    /** One or more of input parameters are invalid */
    MTB_PMBUS_STATUS_BAD_PARAM = MTB_PMBUS_HAL_STATUS_BAD_PARAM,
    /** The requested size is bigger than command size */
    MTB_PMBUS_STATUS_TOO_MANY_BYTES = MTB_PMBUS_HAL_STATUS_TOO_MANY_BYTES,
    /** The requested action is aborted for the command as this command takes part in communication
     */
    MTB_PMBUS_STATUS_CMD_IS_ACTIVE = MTB_PMBUS_HAL_STATUS_CMD_IS_ACTIVE,
    /** The requested action is aborted as the PMBus instance takes part in communication */
    MTB_PMBUS_STATUS_IS_BUSY = MTB_PMBUS_HAL_STATUS_IS_BUSY,
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
    /** One or more mandatory Security Level 0 commands are missing from the
     *  command table; see \ref mtb_pmbus_sec_check_l0_cmds. */
    MTB_PMBUS_STATUS_L0_CMDS_MISSING = MTB_PMBUS_HAL_STATUS_L0_CMDS_MISSING
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
#if (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
    ,
#endif
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
    /** One or more mandatory Security Level 1 commands are missing from the
     *  command table, or SECURITY_BYTE is registered without mandatory PEC;
     *  see \ref mtb_pmbus_sec_check_l1_cmds. */
    MTB_PMBUS_STATUS_L1_CMDS_MISSING = MTB_PMBUS_HAL_STATUS_L1_CMDS_MISSING
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */
} mtb_pmbus_status_t;

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
/**
 * PASSKEY state machine state.
 * @see mtb_pmbus_get_passkey_state_isr
 * @see mtb_pmbus_passkey_transition_isr
 */
typedef enum
{
    /** PASSKEY is Unlocked. ACCESS_CONTROL writes are permitted.
     *  Passkey value can be changed. */
    MTB_PMBUS_PASSKEY_ST_UNLOCKED       = 0x00U,
    /** Intermediate state. First passkey write received; awaiting second confirmation write. */
    MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED = 0x01U,
    /** PASSKEY is Locked. ACCESS_CONTROL writes are blocked.
     *  Only accepting passkey write attempts for unlock. */
    MTB_PMBUS_PASSKEY_ST_LOCKED         = 0x02U,
    /** Fail count reached \c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT.
     *  All passkey writes with a block count of 2 or more are ACKed without an error event; 0 and 1
     *  stay NACKed (Part II 19.3.7, 19.3.9). The command callback events are still delivered.
     *  State is permanently frozen until power cycle. */
    MTB_PMBUS_PASSKEY_ST_LOCKED_OUT     = 0x03U
} mtb_pmbus_passkey_state_t;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** The modes for SMBALERT pin
 * \note This enum is only available when \ref MTB_PMBUS_SUPPORT_SMBALERT is enabled at compile time
 * options.
 */
typedef enum
{
    /** The user must manually clear SMBALERT signal.
     * Typically, in the Alert Response Address callback function.
     */
    MTB_PMBUS_SMBALERT_MODE_MANUAL = 0U,
    /** The middleware automatically clears SMBALERT signal
     * after receiving Alert Response Address.
     */
    MTB_PMBUS_SMBALERT_MODE_AUTO   = 1U
} mtb_pmbus_smbalert_mode_t;

#if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)) || \
    defined (MTB_PMBUS_DOXYGEN)
/** A single SMBALERT_MASK (0x1B) table entry: the mask byte currently configured for a
 * given STATUS_x command code.
 * \note This struct is only available when \ref MTB_PMBUS_IMPL_CMD_SMBALERT_MASK is enabled at
 * compile time.
 */
typedef struct
{
    /** The STATUS_x command code this mask applies to. 0x00 marks an unused slot. */
    uint8_t cmd_code;
    /** The mask byte, aligned with the bits of the corresponding status register. */
    uint8_t mask;
} mtb_pmbus_smbalert_mask_entry_t;
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK !=
          0U)) ||
          defined (MTB_PMBUS_DOXYGEN) */
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */

/** General events for PMBus Middleware */
typedef enum
{
    /** Quick command event with Read bit */
    MTB_PMBUS_QUICK_CMD_RD_EVENT       = 0U,

    /** Quick command event with Write bit */
    MTB_PMBUS_QUICK_CMD_WR_EVENT       = 1U,

    /** Receive byte is requested by the controller.
     * Use this event to set the byte to send with \ref mtb_pmbus_set_received_byte.
     * This event is triggered in two cases: when the controller
     * requests the Receive byte or when the controller sends Quick
     * command with Read bit. Use \ref MTB_PMBUS_RECEIVE_BYTE_CMPLT_EVENT
     * to determine if the controller requests Receive byte or
     * Quick command is executed.
     */
    MTB_PMBUS_RECEIVE_BYTE_EVENT       = 2U,

    /** Receive byte protocol is executed */
    MTB_PMBUS_RECEIVE_BYTE_CMPLT_EVENT = 3U,

    /** The target successfully sent its own address to Host.
     * This event occurs only when SMBALERT signal is pulled down
     * by this Target Device. If SMBALERT mode is manual ( \ref MTB_PMBUS_SMBALERT_MODE_MANUAL),
     * use this event to stop pulling down of SMBALERT signal.
     */
    MTB_PMBUS_ALERT_RESPONSE_ADDR_EVENT = 4U
} mtb_pmbus_events_t;

/** Command specific events */
typedef enum
{
    /** Command match event. Inside this event, the application can
     * protect or disable the command. In this case, the middleware sends
     * NACK after receiving the command code. If the callback returns false
     * for this event, the middleware will also send a NACK for the command,
     * but the command will not be disabled for next transactions.
     */
    MTB_PMBUS_CMD_MATCH         = 0U,
    /** The controller sends a data byte. Using this event,
     * the application may decide whether ACK or NACK will be sent
     * after receiving the byte. The event can be disabled per command
     * with \ref mtb_pmbus_cmd_wr_byte_event_enable_disable.
     */
    MTB_PMBUS_CMD_WRITE_BYTE    = 1U,
    /** Write is completed. The application can read the received data
     * inside the callback by \ref mtb_pmbus_cmd_read_data_isr
     * or \ref mtb_pmbus_cmd_read_data_ext_isr. For complex
     * protocols, like Group Protocol, it is recommended to apply the
     * received value only when the \ref MTB_PMBUS_CMD_DONE event occurs on
     * the bus.
     */
    MTB_PMBUS_CMD_WRITE_DONE    = 2U,
    /** Read data is requested. The application can update the data
     * before sending it to the controller inside this callback by
     * \ref mtb_pmbus_cmd_update_data_isr or \ref mtb_pmbus_cmd_update_data_ext_isr
     */
    MTB_PMBUS_CMD_READ_REQ      = 3U,
    /** Read is completed. This event does not mean that transfer is completed.
     * When complex protocols are initiated on the bus, like Zone Read, the completion
     * of read request does not mean that the controller completes the transfer, so
     * it is recommended to consider the data receiving event on the controller side
     * only when \ref MTB_PMBUS_CMD_DONE is occurred.
     */
    MTB_PMBUS_CMD_READ_DONE     = 4U,
    /** The transfer for command is completed, STOP event occurs on the Bus.
     * The application can perform any actions over a command including enabling or
     * disabling all commands. Before this event, the middleware clears the active transfer
     * status.
     */
    MTB_PMBUS_CMD_DONE          = 5U,
    /** The command arbitration is lost. This event occurs when the target
     * loses arbitration during a command transfer.
     */
    MTB_PMBUS_CMD_ARB_LOST      = 6U,
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The controller sets the new active page for PAGE command.
     * The requested active page can be accepted or rejected by setting the return value for
     * callback:
     * 0U - NACK is sent after receiving the requested value,
     * 1U - ACK is sent after receiving the requested value.
     * \note This enum value is only available when \ref MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV
     * is enabled at compile time options.
     */
    MTB_PMBUS_CMD_PAGE          = 7U,
    /** The controller sets the new active page for PAGE_PLUS_* commands.
     * The requested active page can be accepted or rejected by setting the return value for
     * callback:
     * 0U - NACK is sent after receiving the requested value,
     * 1U - ACK is sent after receiving the requested value.
     * \note This enum value is only available when \ref MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV
     * is enabled at compile time options.
     */
    MTB_PMBUS_CMD_PAGE_PLUS     = 8U,
    /** The controller sets the new active page for P2_PLUS_* commands.
     * The requested active page can be accepted or rejected by setting the return value for
     * callback:
     * 0U - NACK is sent after receiving the requested value,
     * 1U - ACK is sent after receiving the requested value.
     * \note This enum value is only available when \ref MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV
     * is enabled at compile time options.
     */
    MTB_PMBUS_CMD_PAGE_P2_PLUS  = 9U,
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) || \
    defined (MTB_PMBUS_DOXYGEN)
    /** The controller sets the new active phase for PHASE command.
     * The requested active phase can be accepted or rejected by setting the return value for
     * callback:
     * 0U - NACK is sent after receiving the requested value,
     * 1U - ACK is sent after receiving the requested value.
     * \note This enum value is only available when \ref MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV
     * is enabled at compile time options.
     */
    MTB_PMBUS_CMD_PHASE         = 10U,
    /** The controller sets the new active phase for P2_PLUS_* commands.
     * The requested active phase can be accepted or rejected by setting the return value for
     * callback:
     * 0U - NACK is sent after receiving the requested value,
     * 1U - ACK is sent after receiving the requested value.
     * \note This enum value is only available when \ref MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV
     * is enabled at compile time options.
     */
    MTB_PMBUS_CMD_PHASE_P2_PLUS = 11U
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
    || defined (MTB_PMBUS_DOXYGEN) */
} mtb_pmbus_cmd_events_t;

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Zone events
 * \note This enum is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile time
 * options.
 */
typedef enum
{
    /** Zone Read protocol is completed */
    MTB_PMBUS_ZONE_READ_STATUS_CMPLT    = 0U,
    /** The Status byte is requested */
    MTB_PMBUS_ZONE_READ_STATUS_BYTE_REQ = 1U,
    /** The Word byte is requested */
    MTB_PMBUS_ZONE_READ_STATUS_WORD_REQ = 2U,
#if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The controller assigns the new read zone for the whole instance or specific page.
     * The requested zone value can be accepted or rejected by setting the return value
     * for the callback: 0U - NACK is sent after receiving the requested value, 1U - ACK is sent
     * after receiving the requested
     * value.
     * \note This enum value is only available when \ref MTB_PMBUS_ZONE_SEL_ADV is enabled at
     * compile time options.
     */
    MTB_PMBUS_ZONE_CONFIG_RD = 3U,
    /** The controller assigns a new write zone for the whole instance or specific page.
     * The requested zone value can be accepted or rejected by setting the return value
     * for callback: 0U - NACK is sent after receiving the the requested value, 1U - ACK is sent
     * after receiving the requested
     * value.
     * \note This enum value is only available when \ref MTB_PMBUS_ZONE_SEL_ADV is enabled at
     * compile time options.
     */
    MTB_PMBUS_ZONE_CONFIG_WR = 4U,
    /** The controller selects the new active read zone.
     * The requested zone value can be accepted or rejected by setting the return value
     * for callback: 0U - the NACK is sent after receiving the requested value, 1U - the ACK is sent
     * after receiving the requested
     * value.
     * \note This enum value is only available when \ref MTB_PMBUS_ZONE_SEL_ADV is enabled at
     * compile time options.
     */
    MTB_PMBUS_ZONE_ACTIVE_RD = 5U,
    /** The controller selects the new active write zone.
     * The requested zone value can be accepted or rejected by setting the return value
     * for callback: 0U - NACK is sent after receiving the requested value, 1U - ACK is sent after
     * receiving the requested
     * value.
     * \note This enum value is only available when \ref MTB_PMBUS_ZONE_SEL_ADV is enabled at
     * compile time options.
     */
    MTB_PMBUS_ZONE_ACTIVE_WR = 6U,
#endif /* #if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U)) || defined (MTB_PMBUS_DOXYGEN) */
    /** The ZONE_READ arbitration lost during reading Status  */
    MTB_PMBUS_ZONE_READ_STATUS_ARB_LOST = 7U
} mtb_pmbus_zone_events_t;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN) */

#if (defined(MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Host Notify events
 * \note This enum is only available when \ref MTB_PMBUS_SUPPORT_HOST_NOTIFY is enabled at compile
 * time options.
 */
typedef enum
{
    /** The Host Notify transfer successful complete */
    MTB_PMBUS_HOST_NOTIFY_COMPLETE    = 0U,
    /** The arbitration is lost during Host Notify transfer */
    MTB_PMBUS_HOST_NOTIFY_ARB_LOST    = 1U,
    /** An error occurred during Host Notify transfer */
    MTB_PMBUS_HOST_NOTIFY_ERROR       = 2U
} mtb_pmbus_host_notify_events_t;
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */

/** I2C HW actions */
typedef enum
{
    /** Enable the I2C HW */
    MTB_PMBUS_HW_RESOURCES_ENABLE  = 0U,
    /** Disable the I2C HW */
    MTB_PMBUS_HW_RESOURCES_DISABLE = 1U
} mtb_pmbus_hw_resources_ctrl_action_t;

#if (defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Revision of the PMBus specification
 * \note This enum is only available when \ref MTB_PMBUS_IMPL_CMD_REVISION is enabled at compile
 * time options.
 */
typedef enum
{
    /** PMBus revision 1.4 */
    MTB_PMBUS_REVISION_1_4 = 0U,
    /** PMBus revision 1.5.
     *
     * \note Reporting PMBus v1.5 implies the device complies with the
     * Secure Device Application Profile. It is strongly recommended to
     * enable \ref MTB_PMBUS_SUPPORT_SECURITY and implement the mandatory
     * Security Level 0 commands (PASSKEY, ACCESS_CONTROL, WRITE_PROTECT)
     * when this revision is selected.
     */
    MTB_PMBUS_REVISION_1_5 = 1U
} mtb_pmbus_revision_t;
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */

#if (defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** The Bus Speed
 * \note This enum is only available when \ref MTB_PMBUS_IMPL_CMD_CAPABILITY is enabled at compile
 * time options.
 */
typedef enum
{
    /** The maximum supported bus speed is 100 kHz */
    MTB_PMBUS_SPEED_100  = 0U,
    /** The maximum supported bus speed is 400 kHz */
    MTB_PMBUS_SPEED_400  = 1U,
    /** The maximum supported bus speed is 1 MHz */
    MTB_PMBUS_SPEED_1000 = 2U
} mtb_pmbus_speed_t;
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */
/** \} group_pmbus_trgt_enums */

/**
 * \addtogroup group_pmbus_trgt_data_structs
 * \{
 */

/** Provides the typedef for the callback function called in ISR to
 * notify the user about occurrences of \ref mtb_pmbus_events_t
 */
typedef void (*mtb_pmbus_handle_events_t)(mtb_pmbus_events_t event);

/** Provides the typedef for the callback function called in ISR to
 * notify the user about the occurrences of error events
 */
typedef void (*mtb_pmbus_handle_error_events_t)(uint32_t events, uint8_t cmd_code, bool cmd_is_ext);

/** Provides the callback function called in ISR to notify the user about error events.
 * When configured, this callback replaces the legacy callback and receives the complete 64-bit
 * error set.
 */
typedef void (*mtb_pmbus_handle_error_events_ext_t)(uint64_t events, uint8_t cmd_code, bool cmd_is_ext);

#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
/** Provides the typedef for the callback function with an extended set of parameters called in ISR
   to
 * notify the user about occurrences of \ref mtb_pmbus_events_t
 */
typedef bool (*mtb_pmbus_handle_cmd_events_ext_t)(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase,
                                                  uint8_t byte, uint8_t idx);
#else
/** Provides the typedef for the callback function called in ISR to
 * notify the user about occurrences of \ref mtb_pmbus_events_t
 */
typedef bool (*mtb_pmbus_handle_cmd_events_t)(mtb_pmbus_cmd_events_t event, int32_t page, int32_t phase, uint8_t byte);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */

#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Provides the typedef for the callback function called in ISR to
 * notify the user about occurrences of \ref mtb_pmbus_cmd_events_t related to PAGE commands.
 * The requested active page can be accepted or rejected by setting the return value for callback:
 * 0U - NACK is sent after receiving the requested value,
 * 1U - ACK is sent after receiving the requested value.
 */
typedef uint8_t (*mtb_pmbus_handle_cmd_page_events_t)(mtb_pmbus_cmd_events_t event, bool is_write, int32_t page);
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */

#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) || \
    defined (MTB_PMBUS_DOXYGEN)
/** Provides the typedef for the callback function called in ISR to
 * notify the user about occurrences of \ref mtb_pmbus_cmd_events_t related to PHASE commands.
 * The requested active phase can be accepted or rejected by setting the return value for callback:
 * 0U - NACK is sent after receiving the requested value,
 * 1U - ACK is sent after receiving the requested value.
 */
typedef uint8_t (*mtb_pmbus_handle_cmd_phase_events_t)(mtb_pmbus_cmd_events_t event, bool is_write, int32_t phase);
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
    || defined (MTB_PMBUS_DOXYGEN) */

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Provides the typedef for the callback function called in ISR to
 * notify the user about occurrences of \ref mtb_pmbus_zone_events_t
 */
typedef uint8_t (*mtb_pmbus_handle_zone_events_t)(mtb_pmbus_zone_events_t event, uint8_t data_byte, int32_t page);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN) */

#if (defined(MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/** Provides the typedef for the callback function called in ISR to
 * notify the user about occurrences of \ref mtb_pmbus_host_notify_events_t
 */
typedef void (*mtb_pmbus_handle_host_notify_t)(mtb_pmbus_host_notify_events_t event);
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */

/** Provides the typedef for the callback function called in
 * \ref mtb_pmbus_enable and \ref mtb_pmbus_disable to perform
 * enabling/disabling HW resources.
 */
typedef void (*mtb_pmbus_hw_resources_ctrl_t)(mtb_pmbus_hw_resources_ctrl_action_t action);

/** Provides the typedef for the callback function called inside
 * the middleware to enable/disable PMBus related interrupts.
 */
typedef void (*mtb_pmbus_hw_isr_ctrl_t)(void);

/* Forward declaration: the Security HAL callback types take the instance. Defined below. */
typedef struct mtb_pmbus_stc_t mtb_pmbus_stc_t;

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
/** Security HAL: nonce generation callback. The implementation must fill \p out with
 *  \p requested_len cryptographically random bytes and set \p actual_len to the
 *  number of bytes produced (must be >= \p requested_len on success).
 *  \return CY_RSLT_SUCCESS on success; any other value is treated as failure.
 *  \note May be called from ISR context. When it generates the READ_NONCE value it runs in the
 * PMBus ISR while SCL can be stretched, once per \ref mtb_pmbus_nonce_consume_isr and once per
 *  \ref mtb_pmbus_get_nonce_isr that finds no valid nonce. It must return well within the SMBus
 *  clock-low timeout (25 ms minimum). A slow source must serve a value generated in advance, for
 *  example from a pool that the application refills outside the ISR. For an instance with
 *  \ref mtb_pmbus_sec_hal_t::dyn_passkey_cb the callback runs in \ref mtb_pmbus_passkey_dyn_process
 *  only and these limits do not apply. */
typedef cy_rslt_t (*mtb_pmbus_sec_nonce_cb_t)(uint32_t requested_len, uint8_t *out,
                                              uint32_t *actual_len);

#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U)) || \
    defined(MTB_PMBUS_DOXYGEN)
/** Security HAL: dynamic passkey callback (Part II Section 19.3.10). Calculates the value that the
 *  host must write to PASSKEY to unlock the device with the given nonce: the hash of the stored
 *  passkey and the nonce. The hash function and the nonce as the additional data source must be
 *  listed in the device literature (Section 19.3.10). The Middleware never sees the stored passkey
 *  and contains no cryptography.
 *  \param inst       The pointer to the PMBus instance.
 *  \param nonce      The nonce that READ_NONCE returns for this value.
 *  \param nonce_len  Size of \p nonce in bytes (\ref MTB_PMBUS_NONCE_SIZE).
 *  \param key        Output: the expected dynamic passkey value.
 *  \param key_len    In: capacity of \p key (\ref MTB_PMBUS_DYN_PASSKEY_SIZE). Out: size of the
 *                    value, 2 up to the capacity, or 0 when the device has no passkey set (the
 *                    state is Unlocked and nothing can be compared).
 *  \return CY_RSLT_SUCCESS if \p key and \p key_len are valid; any other value makes the
 *  Middleware keep READ_NONCE not ready and call again at the next
 *  \ref mtb_pmbus_passkey_dyn_process.
 *  \note Called only from \ref mtb_pmbus_passkey_dyn_process, in the context of the caller of that
 *  function and never from the PMBus ISR, so a slow hash does not stretch SCL. The PMBus interrupt
 *  is enabled during the call. Use the passkey that is stored at the moment of the call. */
typedef cy_rslt_t (*mtb_pmbus_sec_dyn_passkey_cb_t)(mtb_pmbus_stc_t *inst, const uint8_t *nonce,
                                                    uint32_t nonce_len, uint8_t *key,
                                                    uint32_t *key_len);
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */

/** Attestation request passed to \ref mtb_pmbus_sec_attest_cb_t. The Middleware fills it at the
 *  Execute write of the Security Action 0x00; the data is valid during the callback only, so a
 *  callback that finishes later copies what it needs. */
typedef struct
{
    /** Attestation algorithm set (Part IV Table 21): 0 to 7 or 20 to 23, one of the sets in
     *  \ref mtb_pmbus_sec_hal_t::attest_algo_sets. */
    uint8_t set;
    /** Start of the measurement input (Part IV Table 27): the 7-bit target address shifted left by
     *  one, Security Action details [0], details [1] and the Security Action request register.
     *  The request byte is the opcode written at Execute, always 00h for the attestation; the 80h
     *  flagged value of the Start write is not used. Table 27 does not name the value, so the PRoT
     *  must use 00h in its expected measurement. The firmware and the active configuration follow
     *  it in the input of the hash. */
    uint8_t prefix[MTB_PMBUS_ATTEST_PREFIX_SIZE];
    /** Nonce the PRoT wrote to buffer region 1 (Part IV Table 23, 256 bit). */
    uint8_t nonce[MTB_PMBUS_ATTEST_NONCE_SIZE];
} mtb_pmbus_sec_attest_req_t;

/** Security HAL: attestation callback (Security Action 0x00, Part IV Section 8.4). Called in the
 *  Execute phase, after the Middleware checked the details, the order of the request and the
 *  nonce. The action status is In Progress (0xFF) until the application ends the attestation with
 *  \ref mtb_pmbus_sec_attest_complete or \ref mtb_pmbus_sec_attest_complete_isr. The calculation
 *  does not have to run in the callback: the application may start it in its main loop or on a
 *  hardware engine and complete it later. The Profile expects the result within 10 ms.
 *
 *  The application calculates, with the PSK it keeps (Part IV Section 8.4):
 *  - meas = Hash(prefix + firmware + active configuration), Hash per Table 22;
 *  - mk = KDF(PSK, nonce), Table 23. For Keyed Hash A, mk = HMAC-SHA-256(PSK, X), with X from
 *    \ref mtb_pmbus_sec_attest_kdf_input_a;
 *  - mac = MAC(mk, meas), Table 24.
 *
 *  Complete with \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED and the mac, or with a failure status,
 *  for example \ref MTB_PMBUS_SEC_ACT_STATUS_BLOCKED when PSK0 is not set. The callback returns
 *  void, so a callback that cannot start the calculation must complete with a failure status
 *  itself; otherwise the action stays In Progress until the watchdog of the application ends it.
 *  The application zeroizes the key material it used.
 *  \param inst  The pointer to the PMBus instance that runs the attestation. Pass it to
 *               \ref mtb_pmbus_sec_attest_complete or \ref mtb_pmbus_sec_attest_complete_isr, so
 * that
 *               an application with several secured instances completes the right one.
 *  \param req   The request, valid during the call only.
 *  \note Called from ISR context. It must return quickly. */
typedef void (*mtb_pmbus_sec_attest_cb_t)(mtb_pmbus_stc_t *inst, const mtb_pmbus_sec_attest_req_t *req);

/** Security HAL: PSK0 state callback (Security Action 0x05, Part IV Section 8.1.3). Reports whether
 *  the application has already provisioned PSK0. What "provisioned" means (a flag, a fuse, a key
 *  slot) is the application's decision: the Middleware never reads the key and assumes no erased
 *  value. Called at the Execute write of the Security Action 0x05.
 *  The persistent lock-out is the application's job: the Profile requires PSK0 provisioning to be
 *  locked out permanently "regardless of power cycle" (Profile Section 8.2.1). The Middleware keeps
 *  only a RAM latch of a success, and \ref mtb_pmbus_init() clears it. After every reset and every
 *  \ref mtb_pmbus_init() this callback must report the stored state, so do not rely on the RAM
 * latch
 *  as the lock.
 *  \param inst         The pointer to the PMBus instance that runs the request.
 *  \param provisioned  Set to true when PSK0 is provisioned, to false when it is not. Used only
 *                      when the callback returns CY_RSLT_SUCCESS.
 *  \return CY_RSLT_SUCCESS if the state is known; any other value ends the request with
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_FAILED, so a state that cannot be determined never allows the
 *  provisioning.
 *  \note Called from ISR context. It must return quickly. */
typedef cy_rslt_t (*mtb_pmbus_sec_psk0_state_cb_t)(mtb_pmbus_stc_t *inst, bool *provisioned);

/** Security HAL: PSK0 provisioning callback (Security Action 0x05, Part IV Section 8.1.3, Table
   13).
 *  Called in the Execute phase when the request is valid and PSK0 is not provisioned. The
 *  Middleware checked that the buffer region 1 was written from address 0 without a gap in this
 *  request and that the length equals the PSK size of the attestation sets in
 *  \ref mtb_pmbus_sec_hal_t::attest_algo_sets (16 bytes for Keyed Hash B, the sets 1 and 5, and 32
 *  bytes for the other keyed hashes; Part IV Table 23, Profile Table 8-2); otherwise the status is
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET. When the sets name both sizes, either one
 * passes.
 *  The PSK size of a manufacturer defined set (20 to 23) is unknown to the Middleware: with such a
 *  set the Middleware checks only the gap, and the application checks \p psk_len.
 *  The application takes PSK0 from the buffer region 1 with its own region storage, stores it in
 *  the secure non-volatile memory and permanently locks the write path (Profile Section 8.2.1).
 *  The Middleware does not read the key. The PSK must not be readable from outside (Part IV
 *  Section 8.1), but the buffer region 1 is readable through the data window, so the Middleware
 *  writes 0x00 over the bytes that the PRoT wrote to the region 1 through
 *  \ref mtb_pmbus_sec_hal_t::region_cb (one byte per call) before the final status is published.
 *  It does so when the request ends with
 *  any status, also the watchdog status and a failure, and when the request ends without a call of
 *  this callback: a request that the Middleware rejects, an Execute out of order, or a new Start
 *  that aborts the pending request. While the request is in progress the key is in the region 1:
 *  the application should clear it itself as soon as it has taken the key. A request that is
 *  started and never followed by another write to the request register is not cleared. The
 *  action status is In Progress (0xFF) until the application ends the
 *  request with \ref mtb_pmbus_sec_act_complete or \ref mtb_pmbus_sec_act_complete_isr and
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED or a failure status. The callback may finish the work
 *  later (main loop, hardware engine). The callback returns void, so one that cannot start the
 *  work must complete with a failure status itself; otherwise the action stays In Progress until
 *  the watchdog of the application ends it.
 *  After \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED the Middleware rejects every further request with
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_BLOCKED until the next \ref mtb_pmbus_init(), even if the state
 *  callback is late. This RAM latch is not the lock that the Profile requires (Section 8.2.1,
 *  "regardless of power cycle"): the callback locks the write path permanently and
 *  \ref mtb_pmbus_sec_psk0_state_cb_t reports it after every reset and re-initialization.
 *  \param inst     The pointer to the PMBus instance that runs the request. Pass it to
 *                  \ref mtb_pmbus_sec_act_complete or \ref mtb_pmbus_sec_act_complete_isr.
 *  \param psk_len  Number of bytes the PRoT wrote to the buffer region 1 in this request, from
 *                  address 0 without a gap. The bytes behind it hold old data (for example the
 *                  nonce of an attestation). Not 0.
 *  \note Called from ISR context. It must return quickly. */
typedef void (*mtb_pmbus_sec_psk0_provision_cb_t)(mtb_pmbus_stc_t *inst, uint32_t psk_len);

/** Security HAL: buffer region byte I/O callback. Provides unified read/write access
 *  to all three Security Memory Map buffer regions (0/1/2). \p write selects the
 *  direction: false = read from region into \p buf, true = write \p buf into region.
 *  Invoked for every byte accessed through the 0x20-0x3F data window, including the
 *  bytes of SECURITY_AUTOINCREMENT transfers, for every byte of the nonce and the MAC of the
 *  attestation and for every byte that the Middleware clears at the end of a PSK0 request
 *  (\p len is always 1).
 *  \return CY_RSLT_SUCCESS on success; any other value aborts the window access and
 *  is surfaced to the caller as \ref MTB_PMBUS_STATUS_BAD_PARAM. The implementation should
 *  return an error only for an undefined region or an address past the end of the region,
 *  because the Middleware treats an error on a later byte of a SECURITY_AUTOINCREMENT
 *  write as "block ran past the end of the region" and discards the remaining bytes silently.
 *  \note May be called from ISR context. */
typedef cy_rslt_t (*mtb_pmbus_sec_region_cb_t)(uint8_t region, uint32_t addr, uint32_t len,
                                               uint8_t *buf, bool write);

/** Security HAL: power-on reset trigger callback. The implementation triggers a
 *  hardware reset through the platform reset controller and does not return on
 *  success. Called for Security Action 0x07 (Part IV Section 10.4.2) after the output
 *  was found off.
 *  Part IV Section 10.4.2 requires that the reset does not clear the PASSKEY failed-attempt
 *  counter, also not in the state LockedOut (Part II Section 19.3.7). The state is kept in RAM, so
 *  the implementation must save the byte of \ref mtb_pmbus_get_passkey_read_byte_isr to NVM before
 *  resetting and restore it after \ref mtb_pmbus_init() with
 *  \ref mtb_pmbus_passkey_restore_state_isr.
 *  \return CY_RSLT_SUCCESS on success; any other value is treated as failure.
 *  \note May be called from ISR context. */
typedef cy_rslt_t (*mtb_pmbus_sec_por_cb_t)(void);

/** Security HAL: optional manufacturer area (0xD0-0xFF) byte access callback.
 *  When NULL, reads return 0xFF and writes are rejected, both with
 *  \ref MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR. Invoked by \ref mtb_pmbus_sec_mem_read_isr
 *  and \ref mtb_pmbus_sec_mem_write_isr for every manufacturer-area byte access.
 *  \return CY_RSLT_SUCCESS on success; any other value is treated the same as a
 *  NULL callback (read returns 0xFF, write is rejected, both with
 *  \ref MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR).
 *  \note May be called from ISR context. This field is optional; NULL is legal. */
typedef cy_rslt_t (*mtb_pmbus_sec_mem_mfr_cb_t)(uint8_t addr, bool write, uint8_t *byte);

/** Security HAL: output state callback. Reports whether the device output (the rails
 *  controlled through OPERATION / the enable pin) is enabled. Used to refuse the
 *  output-off power-on reset (Security Action 0x07, Part IV Section 10.4.2) while an
 *  output is on.
 *  \return true if any output is enabled, false if all outputs are off.
 *  \note May be called from ISR context. */
typedef bool (*mtb_pmbus_sec_output_on_cb_t)(void);

/** Security HAL: optional Security Action state notification. Called when a Security Action
 *  enters the In Progress state (\p in_progress is true) and when it leaves it (\p in_progress
 *  is false), including when it is completed by \ref mtb_pmbus_sec_act_complete. The
 *  application can use it to start and stop its own watchdog timer; when the timer expires
 *  the application calls \ref mtb_pmbus_sec_act_complete with
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_WATCHDOG_TIMEOUT (Part IV Section 7.3).
 *  \param opcode       The opcode of the Security Action (bits [6:0] of the request).
 *  \param in_progress  true when the action starts running, false when it ends.
 *  \note May be called from ISR context. This field is optional; NULL is legal. */
typedef void (*mtb_pmbus_sec_act_state_cb_t)(uint8_t opcode, bool in_progress);

/** Security HAL: optional handler for manufacturer-defined Security Actions (opcodes
 *  \ref MTB_PMBUS_SEC_ACT_OP_MFR_FIRST to \ref MTB_PMBUS_SEC_ACT_OP_MFR_LAST, Part IV
 *  Table 10). Called in the Execute phase after the ordering rules of Part IV Appendix I were
 *  met. When NULL, these opcodes finish with \ref MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED.
 *  \param opcode    The opcode of the Security Action.
 *  \param details0  Value of Security Action details [0] (0x17).
 *  \param details1  Value of Security Action details [1] (0x18).
 *  \return The final action status: \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED, a manufacturer
 *  defined code (\ref MTB_PMBUS_SEC_ACT_STATUS_MFR_FIRST to
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_MFR_LAST) or one of the failure codes from Part IV Table 12.
 *  Any other value is replaced by \ref MTB_PMBUS_SEC_ACT_STATUS_FAILED. Return
 *  \ref MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS to finish the action later with
 *  \ref mtb_pmbus_sec_act_complete.
 *  \note Called from ISR context. This field is optional; NULL is legal. */
typedef uint8_t (*mtb_pmbus_sec_act_mfr_cb_t)(uint8_t opcode, uint8_t details0, uint8_t details1);

/**
 * Security HAL configuration structure.
 *
 * Aggregates all cryptographic and I/O callbacks required by the Security Level 1
 * security subsystem. The application allocates an instance of this struct
 * as a const object and passes a pointer to it in \ref mtb_pmbus_stc_config_t::sec_hal.
 *
 * \ref mtb_pmbus_init() validates that every callback required by the compiled
 * \ref MTB_PMBUS_SEC_LEVEL is non-NULL; it returns \ref MTB_PMBUS_STATUS_BAD_PARAM
 * otherwise. See \ref mtb_pmbus_sec_hal_check.
 */
typedef struct
{
    /** Nonce generation callback. See \ref mtb_pmbus_sec_nonce_cb_t. */
    mtb_pmbus_sec_nonce_cb_t     nonce_cb;
    /** Attestation callback (Security Action 0x00). See \ref mtb_pmbus_sec_attest_cb_t. */
    mtb_pmbus_sec_attest_cb_t    attest_cb;
    /** Attestation algorithm sets the application implements: a bitwise OR of the
     *  \c MTB_PMBUS_ATTEST_SET_x macros. Must not be 0 and must not contain bits outside of
     *  \ref MTB_PMBUS_ATTEST_SETS_VALID_MASK. The Middleware publishes it at 0x0A-0x0C and
     *  rejects a request for a set that is not in it. */
    uint32_t                     attest_algo_sets;
    /** PSK0 state callback (Security Action 0x05). See \ref mtb_pmbus_sec_psk0_state_cb_t. */
    mtb_pmbus_sec_psk0_state_cb_t     psk0_state_cb;
    /** PSK0 provisioning callback (Security Action 0x05). See
     *  \ref mtb_pmbus_sec_psk0_provision_cb_t. */
    mtb_pmbus_sec_psk0_provision_cb_t psk0_provision_cb;
    /** Buffer region byte I/O callback. See \ref mtb_pmbus_sec_region_cb_t. */
    mtb_pmbus_sec_region_cb_t    region_cb;
    /** Power-on reset trigger callback. See \ref mtb_pmbus_sec_por_cb_t. */
    mtb_pmbus_sec_por_cb_t       por_cb;
    /** Output state callback. See \ref mtb_pmbus_sec_output_on_cb_t. */
    mtb_pmbus_sec_output_on_cb_t output_on_cb;
    /** Optional manufacturer area byte access callback. NULL is legal.
     *  See \ref mtb_pmbus_sec_mem_mfr_cb_t. */
    mtb_pmbus_sec_mem_mfr_cb_t   sec_mem_mfr_cb;
    /** Optional Security Action state notification. NULL is legal.
     *  See \ref mtb_pmbus_sec_act_state_cb_t. */
    mtb_pmbus_sec_act_state_cb_t act_state_cb;
    /** Optional manufacturer Security Action handler. NULL is legal.
     *  See \ref mtb_pmbus_sec_act_mfr_cb_t. */
    mtb_pmbus_sec_act_mfr_cb_t   act_mfr_cb;
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U)) || \
    defined(MTB_PMBUS_DOXYGEN)
    /** Optional dynamic passkey callback. NULL is legal: the instance then uses a static passkey
     *  and the nonce is generated in the PMBus ISR. When set, the instance supports dynamic
     *  passkeys and the application must call \ref mtb_pmbus_passkey_dyn_process in its main loop.
     *  See \ref mtb_pmbus_sec_dyn_passkey_cb_t.
     * \note Only available when \ref MTB_PMBUS_SUPPORT_DYN_PASSKEY is enabled. */
    mtb_pmbus_sec_dyn_passkey_cb_t dyn_passkey_cb;
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
} mtb_pmbus_sec_hal_t;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY && MTB_PMBUS_SEC_LEVEL >= 1U */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
/** PASSKEY match callback (PMBus Part II Section 19.3.4, item 2). Tells the Middleware whether the
 *  value of a PASSKEY write matches the passkey that the application stores.
 *
 *  Called in the PMBus ISR at the last data byte of a PASSKEY write while the state is
 *  SetNotLocked and the passkey is static (a new passkey is being confirmed). Not called when the
 *  value is all zeros: the Middleware accepts that value itself (item 1). The Middleware NACKs the
 *  last data byte when the callback returns \c false, reports \ref MTB_PMBUS_ERR_INVALID_DATA and
 *  does not deliver \ref MTB_PMBUS_CMD_WRITE_DONE, so the state stays SetNotLocked. It does so
 *  whatever the PASSKEY command callback returns for that byte.
 *
 *  The callback compares the value the way the application stores the passkey: an application that
 *  pads or reduces the value to a supported length (Section 19.3.9) applies the same function to
 *  \p value before the comparison. The Middleware never receives the stored passkey.
 *  \param inst   The pointer to the PMBus instance.
 *  \param value  The data bytes of the PASSKEY write. Valid during the call only.
 *  \param len    The number of bytes in \p value, the block count that the controller sent (at
 *                least \ref MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN).
 *  \return true if \p value matches the stored passkey; false otherwise, also when no passkey is
 *  stored.
 *  \note Called from ISR context while SCL can be stretched. It must return well within the SMBus
 *  clock-low timeout (25 ms minimum) and must not read the passkey from slow non-volatile memory
 *  (keep a copy in RAM). */
typedef bool (*mtb_pmbus_passkey_match_cb_t)(mtb_pmbus_stc_t *inst, const uint8_t *value, uint8_t len);
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

/** Command configuration structure */
typedef struct
{
    /** Command code */
    uint8_t cmd_code;
    /** Command capabilities, see \ref group_pmbus_macro_cmd_cap */
    uint16_t cmd_cap;
    /** The pointer to command data buffer */
    void *data_buf;
    /** The command data size */
    uint8_t data_size;
    /** Command callback */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
    mtb_pmbus_handle_cmd_events_ext_t callback;
#else
    mtb_pmbus_handle_cmd_events_t callback;
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
} mtb_pmbus_stc_config_cmd_t;

/** Hardware configuration structure */
typedef struct
{
    /** The pointer to HAL configuration structure, see \ref mtb_pmbus_stc_config_hal_t */
    mtb_pmbus_stc_config_hal_t *hal_config;
    /** The pointer to the user callback for enabling/disabling the I2C Hardware */
    mtb_pmbus_hw_resources_ctrl_t hw_resource_ctrl_callback;
    /** The pointer to the user callback for enabling I2C HW interrupts */
    mtb_pmbus_hw_isr_ctrl_t enable_hw_irq_callback;
    /** The pointer to the user callback for disabling I2C HW interrupts */
    mtb_pmbus_hw_isr_ctrl_t disable_hw_irq_callback;
} mtb_pmbus_stc_config_hw_t;

/** Configuration structure */
typedef struct
{
    /** Pointer to hardware configuration structure */
    mtb_pmbus_stc_config_hw_t *hw_config;

    /** Target address */
    uint8_t address;

#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Enable PEC support.
     * - With PEC enabled, the middleware can handle the protocols with or
     * without PEC.
     * \note If the received and calculated PEC bytes do not match, the
     * middleware sends NACK to PEC byte
     * - With PEC disabled, the middleware supports only protocols without PEC.
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_PEC is enabled at compile time
     * options.
     */
    bool enable_pec;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) || defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Enable SMBALERT signal
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_SMBALERT is enabled at compile
     * time options.
     */
    bool enable_smbalert;
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Enable General Call address handling
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_GEN_CALL_ADDR is enabled at
     * compile time options.
     */
    bool enable_gen_call_addr;
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Enable PMBus support. If this option is disabled, only SMBUS features are supported
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_PMBUS is enabled at compile
     * time options.
     */
    bool enable_pmbus;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U)) || defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The total number of pages. If set to 0, the pages are not supported
     * \note This field is only available when \ref MTB_PMBUS_PAGES_NUM is greater than 0U at
     * compile time options.
     */
    uint8_t num_pages;
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The pointer to the user callback for page-related commands
     * \note This field is only available when \ref MTB_PMBUS_PAGES_NUM is enabled at compile time
     * options.
     */
    mtb_pmbus_handle_cmd_page_events_t page_callback;
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) || defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The total number of phases. If set to 0, the phases are not supported
     * \note This field is only available when \ref MTB_PMBUS_PHASES_NUM is greater than 0U at
     * compile time options.
     */
    uint8_t num_phases;
#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) || \
    defined (MTB_PMBUS_DOXYGEN)
    /** The pointer to the user callback for phase-related commands
     * \note This field is only available when \ref MTB_PMBUS_PHASES_NUM is enabled at compile time
     * options.
     */
    mtb_pmbus_handle_cmd_phase_events_t phase_callback;
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
    || defined (MTB_PMBUS_DOXYGEN) */
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) || defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Enable Zone Write and Zone Read protocols
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile
     * time options.
     */
    bool enable_zone;

    /** The pointer to the user callback for zone protocol
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile
     * time options.
     */
    mtb_pmbus_handle_zone_events_t zone_callback;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN) */

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U) || defined (MTB_PMBUS_DOXYGEN)
    /** List of implemented commands
     *
     * Use this field to define the list of the implemented commands
     * \ref group_pmbus_macro_impl_cmd
     * \note This field is only available when at least one preimplemented command is enabled at
     * compile time options.
     */
    uint32_t impl_cmd_mask;
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) || defined (MTB_PMBUS_DOXYGEN) */
    /** The pointer to commands table */
    mtb_pmbus_stc_config_cmd_t *cmd_table;
    /** Number of defined commands in commands table  */
    uint8_t cmd_num;

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Enable extended commands support
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_EXT_CMD is enabled at compile
     * time options.
     */
    bool enable_ext_cmd;
    /** Pointer to commands table of extended commands
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_EXT_CMD is enabled at compile
     * time options.
     */
    mtb_pmbus_stc_config_cmd_t *ext_cmd_table;
    /** Number of defined commands in extended commands table
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_EXT_CMD is enabled at compile
     * time options.
     */
    uint8_t ext_cmd_num;
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
    /** Optional application-supplied storage for extended-command ACL bytes.
     *  Length must be at least \c ext_cmd_num bytes. If NULL, extended-command
     *  ACL is disabled.
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_EXT_CMD and
     * \ref MTB_PMBUS_SUPPORT_SECURITY are enabled at compile time options.
     */
    uint8_t *ext_acl_table;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The pointer to the user callback for host notify events */
    mtb_pmbus_handle_host_notify_t hnp_callback;
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */
    /** The pointer to the user callback for general events */
    mtb_pmbus_handle_events_t gen_callback;

    /** The pointer to the user callback for error events */
    mtb_pmbus_handle_error_events_t errors_callback;

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
    /** Enable the security requirements for this instance. When \c true,
     *  \ref mtb_pmbus_init() verifies that the mandatory security commands of the compiled
     *  \ref MTB_PMBUS_SEC_LEVEL are registered (see \ref mtb_pmbus_sec_check_l0_cmds and
     *  \ref mtb_pmbus_sec_check_l1_cmds) and, at Security Level 1 and above, validates
     *  \ref mtb_pmbus_stc_config_t::sec_hal and initializes the nonce state. When \c false,
     *  these checks are skipped for the instance, so an instance of a security build can run
     *  without security (for example an SMBus-only instance). The Security Level 0 commands that
     *  the application registers and the helper functions keep working on the instance either way.
     *  At Security Level 1 and above, SECURITY_BYTE, SECURITY_BLOCK, SECURITY_AUTOINCREMENT and
     *  READ_NONCE need the security HAL and the nonce state, so \ref mtb_pmbus_init() returns
     *  \ref MTB_PMBUS_STATUS_BAD_PARAM when one of them is registered and this flag is \c false.
     * \note Set \c enable_security to \c true on every instance that follows the security
     * requirements. It requires \ref mtb_pmbus_stc_config_t::enable_pmbus to be \c true.
     * \note This field is only available when \ref MTB_PMBUS_SUPPORT_SECURITY is enabled at
     * compile time options.
     */
    bool enable_security;

    /** Optional PASSKEY match callback, see \ref mtb_pmbus_passkey_match_cb_t. When set, the
     *  Middleware decides at the last data byte of a PASSKEY write in the state SetNotLocked
     *  whether the value is all zeros or matches the stored passkey, and NACKs any other value
     *  as an Invalid Data Fault (Part II 19.3.4 item 2, 10.9.3). When NULL, the application must
     *  do that itself in \ref MTB_PMBUS_CMD_WRITE_BYTE; it cannot identify the last data byte of a
     *  value shorter than the stored passkey, so a prefix of the stored passkey is accepted.
     * \note Only available when \ref MTB_PMBUS_SUPPORT_SECURITY is enabled at compile time
     * options.
     */
    mtb_pmbus_passkey_match_cb_t passkey_match_cb;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
    /** Pointer to the application-supplied Security HAL callback table, see
     *  \ref mtb_pmbus_sec_hal_t. When \ref mtb_pmbus_stc_config_t::enable_security is \c true,
     *  \ref mtb_pmbus_init() validates that every
     *  callback required by the compiled \ref MTB_PMBUS_SEC_LEVEL is non-NULL
     *  and returns \ref MTB_PMBUS_STATUS_BAD_PARAM otherwise. The pointed-to
     *  struct must remain valid for the lifetime of the instance (typically a
     *  const global).
     * \note This field is only available when \ref MTB_PMBUS_SEC_LEVEL is 1 or
     * above at compile time options.
     */
    const mtb_pmbus_sec_hal_t *sec_hal;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY && MTB_PMBUS_SEC_LEVEL >= 1U */

#if (defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** Revision of PMBus specification
     * \note This field is only available when \ref MTB_PMBUS_IMPL_CMD_REVISION is enabled at
     * compile time options.
     */
    mtb_pmbus_revision_t revision;
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)) || defined (MTB_PMBUS_DOXYGEN)
    /** The maximum supported speed
     * \note This field is only available when \ref MTB_PMBUS_IMPL_CMD_CAPABILITY is enabled at
     * compile time options.
     */
    mtb_pmbus_speed_t speed;
    /** If enabled the Numeric data is in IEEE Half Precision
     * Floating Point Format, otherwise in LINEAR11, ULINEAR16 or
     * DIRECT formats
     * \note This field is only available when \ref MTB_PMBUS_IMPL_CMD_CAPABILITY is enabled at
     * compile time options.
     */
    bool enable_ieee_format;
#endif \
    /* #if (defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)) || \
    defined (MTB_PMBUS_DOXYGEN)
    /** Optional list of manufacturer-specific STATUS_x command codes, in addition to the 11
     * standard PMBus status registers, that the SMBALERT_MASK (0x1B) command is allowed to
     * mask. Each entry is pre-populated into the SMBALERT_MASK table at init with mask 0x00
     * (nothing masked). Command codes not in the standard set and not listed here are
     * rejected at runtime (\ref MTB_PMBUS_ERR_INVALID_STATUS_CMD_FOR_MASK) instead of
     * silently occupying a table slot. Set to NULL if there are no manufacturer-specific
     * status registers to mask.
     * \note The combined total of standard (11) plus \ref smbalert_mfr_status_cmds_num entries
     * must not exceed MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE; entries beyond that limit are
     * dropped at init and logged.
     * \note This field is only available when \ref MTB_PMBUS_IMPL_CMD_SMBALERT_MASK is enabled
     * at compile time options.
     */
    const uint8_t *smbalert_mfr_status_cmds;
    /** Number of entries in \ref smbalert_mfr_status_cmds.
     * \note This field is only available when \ref MTB_PMBUS_IMPL_CMD_SMBALERT_MASK is enabled
     * at compile time options.
     */
    uint8_t smbalert_mfr_status_cmds_num;
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK !=
          0U)) || \
          defined (MTB_PMBUS_DOXYGEN) */
    /** Optional callback for the complete 64-bit error set. When non-NULL, this callback replaces
     *  \ref mtb_pmbus_stc_config_t::errors_callback. If NULL, the legacy callback receives only
     *  error bits 0-31; errors that use higher bits are not reported to it, except that
     *  \ref MTB_PMBUS_ERR_INVALID_DATA is reported as \ref MTB_PMBUS_ERR_APP_NACK_BYTE.
     */
    mtb_pmbus_handle_error_events_ext_t errors_callback_ext;
} mtb_pmbus_stc_config_t;

/** \cond INTERNAL */
typedef struct
{
    /** Command position in command table */
    uint8_t cmd_pos;
    /** Command flags */
    uint8_t flags;
} mtb_pmbus_cmd_lookup_tbl_t;
/** \endcond*/

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
/** \cond INTERNAL */
/** Security Action request engine state, the variables of the ordering pseudo-code in
 *  PMBus Part IV Appendix I. */
typedef struct
{
    /** Highest buffer address written so far in the region \c last_region */
    uint32_t last_address;
    /** Bytes of buffer region 1 written without a gap from address 0 in this request */
    uint32_t region1_len;
    /** Highest address plus one written to buffer region 1 through the data window since the last
     *  wipe. The Middleware clears this many bytes when a PSK0 request ends. */
    uint32_t region1_end;
    /** Opcode announced by the Start write */
    uint8_t opcode_exp;
    /** Lowest buffer region written so far, \c MTB_PMBUS_SEC_ACT_NO_REGION when none */
    uint8_t last_region;
    /** Engine state, one of the \c MTB_PMBUS_SEC_ACT_ST_* values */
    uint8_t state;
    /** false once the Security Action ordering rules were violated in this request */
    bool order_ok;
    /** Security Action details [0] was written in this request */
    bool wrote_details0;
    /** Security Action details [1] was written in this request */
    bool wrote_details1;
    /** Buffer region 1 was written with a gap (not from the end of the previous write) in this
       request */
    bool region1_gap;
    /** PSK0 was provisioned since the last \ref mtb_pmbus_init() (RAM latch of the Security Action
       0x05) */
    bool psk0_latched;
} mtb_pmbus_sec_act_ctx_t;
/** \endcond*/
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY && MTB_PMBUS_SEC_LEVEL >= 1U */

/** Instance structure */
struct mtb_pmbus_stc_t
{
    /** \cond INTERNAL */
    mtb_pmbus_stc_config_t const *cfg;
    mtb_pmbus_cmd_lookup_tbl_t cmd_lookup_tbl[MTB_PMBUS_CMD_MAX_NUM];
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    mtb_pmbus_cmd_lookup_tbl_t ext_cmd_lookup_tbl[MTB_PMBUS_CMD_MAX_NUM];
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    /*  Command table and look up table for implemented commands */
#if (MTB_PMBUS_IMPL_CMD_NUM > 0U)
    mtb_pmbus_stc_config_cmd_t pre_impl_cmd_table[MTB_PMBUS_IMPL_CMD_NUM];
    mtb_pmbus_cmd_lookup_tbl_t pre_impl_cmd_lookup_tbl[MTB_PMBUS_IMPL_CMD_NUM];
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM > 0U) */
    uint32_t state;
    uint64_t errors;
    uint16_t byte_received;
    uint16_t byte_requested; /* Applicable only for Block commands */
    uint16_t byte_sent;
    uint16_t byte_to_send;
    uint8_t cmd_pos;
    uint8_t cmd_code;
    uint16_t cmd_code_full;
    /* Filler bytes queued after the response (and PEC) in the current read phase */
    uint8_t tx_filler_cnt;
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
    uint8_t crc;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
    /* Add additional byte for Block commands and 2 additional bytes for Zone Read */
    uint8_t int_buff[MTB_PMBUS_CMD_MAX_SIZE + MTB_PMBUS_BLOCK_COUNT_BYTE_SIZE + MTB_PMBUS_ZONE_READ_PAGE_STATUS_SIZE];
#else /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
    /* Add additional byte for Block commands */
    uint8_t int_buff[MTB_PMBUS_CMD_MAX_SIZE + MTB_PMBUS_BLOCK_COUNT_BYTE_SIZE];
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM > 0U))
    uint8_t act_page;
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM > 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM > 0U))
    uint8_t act_phase;
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM > 0U)) */
#if ((defined(MTB_PMBUS_IMPL_CMD_PX_PLUS) && (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)) || (defined(MTB_PMBUS_SUPPORT_ZONE) && \
    (MTB_PMBUS_SUPPORT_ZONE != 0U)))
    uint8_t stored_page;
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PX_PLUS) && (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)) */
#if (defined(MTB_PMBUS_IMPL_CMD_P2_PLUS) && (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U))
    uint8_t stored_phase;
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_P2_PLUS) && (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U)) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
    uint8_t read_zones[MTB_PMBUS_PAGES_NUM];
    uint8_t write_zones[MTB_PMBUS_PAGES_NUM];
#else /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
    uint8_t read_zones[1U];
    uint8_t write_zones[1U];
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
    uint8_t act_read_zone;
    uint8_t act_write_zone;
    uint8_t cmd_ctrl_byte;
    uint8_t zone_sts_mask;
    uint8_t zone_pages;
    uint8_t num_available_zone;
    bool zone_is_read;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
    bool    is_cmd_block;
    bool    is_pause_allowed;
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    bool    ext_cmd_en;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    mtb_pmbus_stc_config_cmd_t *active_cmd_tbl;
    mtb_pmbus_cmd_lookup_tbl_t *active_lookup_tbl;
    /* Byte for Received byte protocol */
    uint8_t received_byte;
    mtb_pmbus_hal_state_t hal_state;
#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U))
    mtb_pmbus_smbalert_mode_t smbalert_mode;
    bool smbalert_is_trig;
#if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U))
    /** Per-STATUS_x-command SMBALERT_MASK storage, populated/consulted by the
     * pre-implemented SMBALERT_MASK (0x1B) command handler.
     * cmd_code == 0x00 marks an unused slot (0x00 is the PAGE command code and is
     * never a valid SMBALERT_MASK target per PMBus specification. */
    mtb_pmbus_smbalert_mask_entry_t smbalert_mask_tbl[MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE];
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)) */
#endif /* #if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) */
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
    /** Per-command ACL bytes.
     *  Index = command code (0x00–0xFF).
     *  0x00 = all access permitted. */
    uint8_t acl_table[MTB_PMBUS_CMD_MAX_NUM];
    /** Current PASSKEY state machine state. */
    mtb_pmbus_passkey_state_t passkey_state;
    /** Number of non-matching unlock attempts; valid when \c passkey_state is Locked. */
    uint8_t passkey_fail_cnt;
    /** Result of the comparison that the Middleware made at the last data byte of the PASSKEY
     *  write, one of the \c MTB_PMBUS_PASSKEY_RX_x values. */
    uint8_t passkey_rx_result;
    /** Current WRITE_PROTECT byte value. Power-on default is 0x00 (no protection).
     *  Updated by \ref mtb_pmbus_apply_write_protect_isr(). Read back by the user
     *  WRITE_PROTECT callback to respond to a Read Byte request. */
    uint8_t write_protect_val;
    /** True after \ref mtb_pmbus_sec_apply_default_acl_isr(): bits [5], [4] and [3] of every Access
     *  Control Byte (and the whole fixed byte of STORE_* and RESTORE_*) cannot be cleared. */
    bool acl_profile_defaults;
#if (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
    /** Security Memory Map register image: byte-addressable 256-byte address
     * space accessed via SECURITY_BYTE, SECURITY_BLOCK, and
     * SECURITY_AUTOINCREMENT. Application code must not access this field
     * directly; use \ref mtb_pmbus_sec_mem_read_isr and
     * \ref mtb_pmbus_sec_mem_write_isr. Present only when \ref MTB_PMBUS_SEC_LEVEL
     * is 1 or above. */
    uint8_t sec_mem[MTB_PMBUS_SEC_MEM_MAP_SIZE];
    /** Errors of Security Memory Map reads, merged into the transfer errors at the end of the
     * transfer. They are kept apart from \c errors because a non-zero \c errors suppresses the
     * read response. */
    uint32_t sec_rd_errors;
    /** READ_NONCE value. Valid only when \c nonce_valid is true. Application code must not access
     * this field directly; use \ref mtb_pmbus_get_nonce_isr. */
    uint8_t nonce_buf[MTB_PMBUS_NONCE_SIZE];
    /** True when \c nonce_buf holds a valid nonce that has not been consumed. */
    bool nonce_valid;
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U)) || \
    defined(MTB_PMBUS_DOXYGEN)
    /** The dynamic passkey the host must write for the nonce in \c nonce_buf. Valid only when
     *  \c nonce_valid is true; \c dyn_key_len is 0 when no passkey is set. */
    uint8_t dyn_key[MTB_PMBUS_DYN_PASSKEY_SIZE];
    /** Size of \c dyn_key in bytes. */
    uint8_t dyn_key_len;
    /** Counts the invalidations of the nonce and the dynamic passkey; lets
     *  \ref mtb_pmbus_passkey_dyn_process detect that its result is outdated. */
    volatile uint16_t nonce_epoch;
    /** True when \ref mtb_pmbus_passkey_dyn_process has to prepare a new nonce and dynamic
     *  passkey. */
    volatile bool nonce_pending;
    /** True when the instance supports dynamic passkeys (\c dyn_passkey_cb is set). */
    bool dyn_active;
    /** True while the state is SetNotLocked after a dynamic unlock step; the next valid write
     *  unlocks the device. */
    bool passkey_unlocking;
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
    /** Security Action request engine state. Maintained by the Middleware only. */
    mtb_pmbus_sec_act_ctx_t sec_act;
#endif /* #if (MTB_PMBUS_SEC_LEVEL >= 1U) */
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
    /** \endcond */
};

/** \} group_pmbus_trgt_data_structs */

/**
 * \addtogroup group_pmbus_trgt_functions
 * \{
 */

/**
 * \defgroup group_pmbus_init_func Initialization Functions
 * \{
 */

/**
 * @brief Initialize the PMBus Middleware
 *
 * @param inst  The pointer to the PMBus instance structure
 * @param config The pointer to PMBus configuration structure
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_init(mtb_pmbus_stc_t *inst, mtb_pmbus_stc_config_t const *config);

/**
 * @brief Enable PMBus Middleware
 *
 * After calling of this function Middleware starts to response on Controller transfers
 *
 * @param inst The pointer to the PMBus instance structure
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_enable(mtb_pmbus_stc_t *inst);

/**
 * @brief Disable PMBus Middleware
 *
 * After calling of this function Middleware stops to response on Controller transfers
 *
 * @param inst The pointer to the PMBus instance structure
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_disable(mtb_pmbus_stc_t *inst);

/** \} group_pmbus_init_func */

/**
 * \defgroup group_pmbus_cmd_func Command Handler Functions
 * A variety of functions are provided to work with commands:
 * - Update or read the command data.
 * - Retrieve the last transfer size (applicable for Block protocols).
 * - Enable or disable commands.
 * - Protect commands against write operations.
 *
 * In this section, functions with the `isr` suffix are optimized for use during ISRs,
 * typically in command callback functions. APIs without the `isr` suffix return the
 * \ref MTB_PMBUS_STATUS_CMD_IS_ACTIVE status if the selected command is participating
 * in an active transfer.
 * To access data for specific pages or phases of commands, use APIs with the `ext` suffix.
 * \{
 */

/**
 * @brief Update the data buffer for the selected command with new data.
 *
 * For the Block Read and Block Write-Block Read Process Call protocols:
 * If the updated data size is smaller than the command size in the command
 * table, only updated bytes will be transferred.
 *
 * This function always updates data from the 0 position.
 *
 * The function validates the input parameters and returns the appropriate error status.
 *
 * The function prevents updating the data content if the command is active, to avoid data
 * corruption. Therefore, using this function within a PMBus callback (executed inside an ISR)
 * will have no effect.
 *
 * Use this function only for not paged/phased commands.
 *
 * \warning Updating the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is updated
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and update order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 *
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_update_data(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data, uint32_t data_size);

/**
 * @brief Update the data buffer for the selected command with new data.
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * For the Block Read and Block Write-Block Read Process Call protocols:
 * If the updated data size is smaller than the command size in the command
 * table, only the updated bytes will be transferred.
 *
 * This function always updates data from position 0.
 *
 * Use this function only for non-paged/non-phased commands.
 *
 * \warning The updating data for active command can lead to data corruption.
 * \warning Updating the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is updated
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and update order.
 *
 * @param inst      Pointer to the PMBus instance structure
 * @param code      Command code
 * @param data      Pointer to the data array
 * @param data_size Size of the data array
 */
void mtb_pmbus_cmd_update_data_isr(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data, uint32_t data_size);

/**
 * @brief Update the data buffer for the selected command, page and phase with the new data.
 *
 * For the Block Read and Block Write-Block Read Process Call protocols:
 * If the updated data size is smaller than the command size in the command
 * table, only updated bytes will be transferred.
 *
 * This function always updates data from the 0 position.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning Updating the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is updated
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and update order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param page  The page number to update. If the command is not paged, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param phase  The phase number to update. If the command is not phased, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_update_data_ext(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page, int32_t phase,
                                                 uint8_t *data, uint32_t data_size);

/**
 * @brief Update the data buffer for the selected command, page and phase with the new data.
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * For the Block Read and Block Write-Block Read Process Call protocols:
 * If the updated data size is smaller than the command size in the command
 * table, only updated bytes will be transferred.
 *
 * This function always update data from the 0 position.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning The updating data for active command can lead to data corruption.
 * \warning Updating the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is updated
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and update order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param page  The page number to update. If the command is not paged, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param phase  The phase number to update. If the command is not phased, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 */
void mtb_pmbus_cmd_update_data_ext_isr(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page, int32_t phase, uint8_t *data,
                                       uint32_t data_size);

/**
 * @brief Read the data from the internal buffer for selected command
 *
 * The function validates the input parameters and returns the appropriate error status.
 *
 * The function prevents reading the data content if the command is active, to avoid data
 * corruption. Therefore, using this function within a PMBus callback (executed inside an ISR)
 * will have no effect.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning Reading the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is accessed
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and access order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_read_data(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data, uint32_t data_size);

/**
 * @brief Read the data from the internal buffer for selected command
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning The returned data for command which take part in active transfer can be
 * invalid.
 * \warning Reading the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is accessed
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and access order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 */
void mtb_pmbus_cmd_read_data_isr(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data, uint32_t data_size);

/**
 * @brief Read the data from the buffer for the selected command, page and phase.
 *
 * The function validates the input parameters and returns the appropriate error status.
 *
 * The function prevents reading the data content if the command is active, to avoid data
 * corruption. Therefore, using this function within a PMBus callback (executed inside an ISR)
 * will have no effect.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning Reading the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is accessed
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and access order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param page The page number to update. If the command is not paged, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param phase  The phase number to update. If the command is not phased, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_read_data_ext(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page, int32_t phase,
                                               uint8_t *data, uint32_t data_size);

/**
 * @brief Read the data from the buffer for the selected command, page and phase.
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning The returned data for command which take part in active transfer can be
 * invalid.
 * \warning Reading the command buffer is not an atomic operation and does not occur
 * within a critical section. Therefore, in projects where the command buffer is accessed
 * from multiple execution contexts, it is the user's responsibility to ensure the proper
 * synchronization and access order.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param page  The page number to update. If the command is not paged, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param phase  The phase number to update. If the command is not phased, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param data The pointer to the data array
 * @param data_size The size of the data array
 */
void mtb_pmbus_cmd_read_data_ext_isr(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page, int32_t phase, uint8_t *data,
                                     uint32_t data_size);

/**
 * @brief Returns the number of bytes which is transferred during last transaction.
 *
 * For majority of protocol the size of read/write data equal to command size,
 * but for the Block Write-Block Read Process Call, Block Write, Block Read protocols,
 * the size of transfer can be smaller than the maximum size of command in command table.
 *
 * The function validates the input parameters and returns the appropriate error status.
 *
 * The function prevents reading the transfer size if the command is active, to avoid data
 * corruption. Therefore, using this function within a PMBus callback (executed inside an ISR)
 * will have no effect.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param size The size of the last transaction
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_get_transfer_size(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *size);

/**
 * @brief Returns the number of bytes which is transferred during last transaction.
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * For the majority of protocols, the size of read/write data is equal to the command size,
 * but for the Block Write-Block Read Process Call, Block Write, Block Read protocols,
 * the size of transfer can be smaller than the maximum size of a command in the command table.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning The returned transfer size for command which takes part in active transfer can be
 * invalid.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param size The size of the last transaction
 */
void mtb_pmbus_cmd_get_transfer_size_isr(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *size);

/**
 * @brief Returns the number of bytes which is transferred during last transaction.
 *
 * For the majority of protocols, the size of read/write data is equal to the command size,
 * but for the Block Write-Block Read Process Call, Block Write, Block Read protocols,
 * the size of transfer can be smaller than the maximum size of command in command table.
 *
 * The function validates the input parameters and returns the appropriate error status.
 *
 * The function prevents reading the transfer size if the command is active, to avoid data
 * corruption. Therefore, using this function within a PMBus callback (executed inside an ISR)
 * will have no effect.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param page  The page number to update. If the command is not paged, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param phase  The phase number to update. If the command is not phased, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param size The pointer to transfer size
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_get_transfer_size_ext(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                                       int32_t phase, uint8_t *size);

/**
 * @brief Returns the number of bytes which is transferred during last transaction.
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * For the majority of protocols, the size of read/write data is equal to the command size,
 * but for the Block Write-Block Read Process Call, Block Write, Block Read protocols,
 * the size of transfer can be smaller than the maximum size of a command in the command table.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning The returned transfer size for command which takes part in active transfer can be
 * invalid.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param page The page number to update. If the command is not paged, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param phase  The phase number to update. If the command is not phased, then use
 * \ref MTB_PMBUS_NO_PAGE_PHASE as input parameters
 * @param size The pointer to transfer size
 */
void mtb_pmbus_cmd_get_transfer_size_ext_isr(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page, int32_t phase,
                                             uint8_t *size);

/**
 * @brief Returns true if command participate in current transfer, otherwise returns false
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status True if command is active, otherwise false
 */
void mtb_pmbus_cmd_is_active_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool *status);

/**
 * @brief Returns true if command participate in current transfer, otherwise returns false
 *
 * The function validates the input parameters and returns the appropriate error status.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status True if command is active, otherwise false
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_is_active(mtb_pmbus_stc_t *inst, uint32_t code, bool *status);

/**
 * @brief Enable/Disable command. If the command is enabled, the PMBus Middleware sends
 * ACK bit after receiving the command code and transmits or receives data, otherwise the PMBus
 * sends
 * NACK after receiving the command code.
 *
 * The function can be used to enable/disable commands from both command tables:
 * main ( \ref mtb_pmbus_stc_config_t::cmd_table) and extended ( \ref
 * mtb_pmbus_stc_config_t::ext_cmd_table).
 *
 * To disable the extended command, use \ref mtb_pmbus_cmd_ext_enable_disable.
 *
 * This function is optimized for use during ISR and is recommended to be used in a command
 * callback.
 * The function skips validation of input parameters and does not check if the command is currently
 * being updated or read by the controller.
 *
 * \warning Enabling/Disabling the command which take part in active transfer can lead
 * to unexpected behavior.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status Set to true to enable command, set to false to disable command
 */
void mtb_pmbus_cmd_enable_disable_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool status);

/**
 * @brief Enable/Disable command. If the command is enabled, the PMBus Middleware sends
 * ACK bit after receiving the command code and transmits or receives data, otherwise the PMBus
 * sends
 * NACK after receiving the command code.
 *
 * The function can be used to enable/disable commands from both command tables:
 * main ( \ref mtb_pmbus_stc_config_t::cmd_table) and extended ( \ref
 * mtb_pmbus_stc_config_t::ext_cmd_table).
 *
 * To disable the extended command, use \ref mtb_pmbus_cmd_ext_enable_disable.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status Set to true to enable command, set to false to disable command
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_enable_disable(mtb_pmbus_stc_t *inst, uint32_t code, bool status);

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Enable/Disable the extended command. If the command is enabled, the PMBus middleware sends
 * ACK bit after receiving the command code and transmits or receives data, otherwise the PMBus
 * sends
 * NACK after receiving the command code.
 *
 * When the extended command is disabled, none commands from the extended table will be transmitted.
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_EXT_CMD is enabled at compile
 * time options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param status Set to true to enable the command, set to false to disable the command
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_ext_enable_disable(mtb_pmbus_stc_t *inst, bool status);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */

/**
 * @brief Enable/Disable all commands from both command tables: main ( \ref
 * mtb_pmbus_stc_config_t::cmd_table)
 * and extended ( \ref mtb_pmbus_stc_config_t::ext_cmd_table). If the command is enabled, the PMBus
 * middleware
 * sends ACK bit after receiving the command code and transmits or receives data, otherwise the
 * PMBus sends
 * NACK after receiving the command code.
 *
 * The function prevents enabling/disabling the commands if PMBus instance takes
 * part in communication.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param status Set to true to enable all the commands, set to false to disable all the commands
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_all_enable_disable(mtb_pmbus_stc_t *inst, bool status);

/**
 * @brief Returns true if a command is executed at least one time.
 *
 * Returns true if a command is executed at least one time (The controller executes transaction
 * for this command and transaction is completed). Returns false if a command never executed after
 * enabling of middleware or after the last calling of \ref mtb_pmbus_cmd_get_status() for this
 * command.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status Status of command execution
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_get_status(mtb_pmbus_stc_t *inst, uint32_t code, bool *status);

/**
 * @brief Enable or disable write protection for a specific command.
 *
 * When write protection is enabled (status = true), the PMBus middleware
 * will NACK any write attempts to the specified command code.
 * When disabled (status = false), normal write access is allowed.
 * A read-only command is never write protected. The write phase of a write + Process Call command
 * is ACKed and a write that ends with STOP is discarded and reported as
 * \ref MTB_PMBUS_ERR_WR_TO_PROT_CMD. Reads are never blocked.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * \warning Enabling/Disabling write protection for the command which take part in active transfer
 * can lead
 * to unexpected behavior.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code for target command
 * @param status Set to true to enable write protection, false to disable
 */
void mtb_pmbus_cmd_wr_protect_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool status);

/**
 * @brief Enable or disable write protection for a specific command.
 *
 * When write protection is enabled (status = true), the PMBus middleware
 * will NACK any write attempts to the specified command code.
 * When disabled (status = false), normal write access is allowed.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code for target command
 * @param status Set to true to enable write protection, false to disable
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_wr_protect(mtb_pmbus_stc_t *inst, uint32_t code, bool status);

/**
 * @brief Enables or disables write protection for all PMBus commands.
 *
 * This function sets the write protection status for all commands in the PMBus instance.
 *
 * The function prevents enabling/disabling the commands protection if PMBus instance takes
 * part in communication.
 *
 * @param inst   The pointer to the PMBus instance structure.
 * @param status Set to true to enable write protection, false to disable.
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_all_wr_protect(mtb_pmbus_stc_t *inst, bool status);

/**
 * @brief Enables or disables the \ref MTB_PMBUS_CMD_WRITE_BYTE event for a specific command.
 *
 * By default, the command callback receives \ref MTB_PMBUS_CMD_WRITE_BYTE for every data byte
 * written by the controller. When the event is disabled (status = false), the middleware accepts
 * each data byte without calling the command callback; all other checks (write direction, write
 * protection, data length, PEC) and the \ref MTB_PMBUS_CMD_MATCH, \ref MTB_PMBUS_CMD_WRITE_DONE
 * and \ref MTB_PMBUS_CMD_DONE events are unchanged. Disabling the event reduces the interrupt
 * processing time per received byte. Because the callback does not decide ACK/NACK for individual
 * data bytes, validate the received data in the \ref MTB_PMBUS_CMD_WRITE_DONE event.
 *
 * The setting is evaluated for every received data byte, so it can also be changed inside the
 * \ref MTB_PMBUS_CMD_MATCH event for the current transfer; a change applies from the next data
 * byte. \ref mtb_pmbus_init enables the event for all commands.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT. The setting does not apply to pre-implemented commands.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status Set to true to enable the event, set to false to disable the event
 */
void mtb_pmbus_cmd_wr_byte_event_enable_disable_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool status);

/**
 * @brief Enables or disables the \ref MTB_PMBUS_CMD_WRITE_BYTE event for a specific command.
 *
 * Same as \ref mtb_pmbus_cmd_wr_byte_event_enable_disable_isr, with parameter validation and the
 * PMBus interrupt disabled while the setting is updated.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code The command code
 * @param status Set to true to enable the event, set to false to disable the event
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_cmd_wr_byte_event_enable_disable(mtb_pmbus_stc_t *inst, uint32_t code, bool status);

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
/**
 * @brief Returns the Access Control Byte for the specified command code.
 *
 * Accepts a standard 8-bit code (0x00-0xFF) or an encoded extended code
 * of the form produced by \ref MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * @param inst     The pointer to the PMBus instance structure.
 * @param cmd_code Command code whose ACL byte is queried.
 * @return         Current ACL byte value (0x00 = all access permitted).
 */
uint8_t mtb_pmbus_get_acl(const mtb_pmbus_stc_t *inst, uint32_t cmd_code);

/**
 * @brief ISR-safe: stores the Access Control Byte for the specified command and
 *        synchronizes the write-access restriction with the IS_WR_PROTECTED flag.
 *
 * Must be called from the PMBus ISR context (e.g. in a CMD_WRITE_DONE callback).
 * Enforces Never Again [0] and No More [1] permanence guards: an update is rejected and reported
 * as \ref MTB_PMBUS_ERR_ACL_WR_REJECTED if either bit is set.
 * A target command that is not supported (not in the command table, not a registered
 * pre-implemented command, not an extended command with an ACL byte) is rejected the same
 * way and nothing is stored (PMBus Part II 19.2.5); the application reports the invalid data
 * fault in STATUS_CML.
 *
 * \warning Behaviour change since 1.5.0 (visible in \ref mtb_pmbus_stc_config_t::errors_callback):
 * up to 1.4.0 an update for an unsupported standard command was stored without an error, and an
 * update for an extended command that is not present, or for an instance without
 * \ref mtb_pmbus_stc_config_t::ext_acl_table, was ignored without an error. Both are now rejected
 * with \ref MTB_PMBUS_ERR_ACL_WR_REJECTED.
 *
 * @param inst     The pointer to the PMBus instance structure.
 * @param cmd_code Target command code (standard or encoded extended).
 * @param acl_byte Access Control Byte value to store.
 */
void mtb_pmbus_set_acl_isr(mtb_pmbus_stc_t *inst, uint32_t cmd_code, uint8_t acl_byte);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_set_acl_isr.
 *
 * May be called from any non-ISR context. Disables the PMBus hardware IRQ
 * around the update. Returns \ref MTB_PMBUS_STATUS_IS_BUSY if the bus is active.
 *
 * @param inst     The pointer to the PMBus instance structure.
 * @param cmd_code Target command code (standard or encoded extended).
 * @param acl_byte Access Control Byte value to store.
 * @return         \ref MTB_PMBUS_STATUS_SUCCESS, \ref MTB_PMBUS_STATUS_IS_BUSY, or
 *                 \ref MTB_PMBUS_STATUS_BAD_PARAM if the encoded extended code has
 *                 no backing store or is out of range.
 */
mtb_pmbus_status_t mtb_pmbus_set_acl(mtb_pmbus_stc_t *inst, uint32_t cmd_code, uint8_t acl_byte);

/**
 * @brief ISR-safe: builds the response of an ACCESS_CONTROL read (Process Call).
 *
 * ACCESS_CONTROL is read with the Process Call protocol (PMBus Part II Section 19.2): the
 * controller writes [target command code][read option] and reads back two bytes, the command
 * code (low byte) followed by a value (high byte). The value depends on the read option (Table 29):
 * - \ref MTB_PMBUS_ACL_READ_OPT_CURRENT returns the current Access Control Byte, or
 *   \ref MTB_PMBUS_ACL_UNSUPPORTED_CMD_VAL for an unsupported command.
 * - \ref MTB_PMBUS_ACL_READ_OPT_SETTABLE returns the bits that can be set: all bits, or 0 if the
 *   byte is locked by No More [1] or Never Again [0]. After \ref
 * mtb_pmbus_sec_apply_default_acl_isr
 *   the bits [5], [4] and [3] are fixed and not reported.
 * - \ref MTB_PMBUS_ACL_READ_OPT_STORABLE returns the bits that can be stored to the application's
 *   non-volatile memory (all bits, \ref mtb_pmbus_set_acl_from_nvm restores them at power-on).
 *
 * @param inst        The pointer to the PMBus instance structure.
 * @param cmd_code    Target command code, as received in the first data byte. ACCESS_CONTROL
 *                    addresses a command by its one-byte code (PMBus Part II Section 19.2), so
 *                    extended commands cannot be selected here; 0xFE (the extended command
 *                    prefix) is reported as unsupported. Read the Access Control Byte of an
 *                    extended command with \ref mtb_pmbus_get_acl().
 * @param read_option Read option, as received in the second data byte.
 * @param response    Output buffer of \ref MTB_PMBUS_ACL_READ_RESP_SIZE bytes.
 * @return            \ref MTB_PMBUS_STATUS_SUCCESS if \p response is valid.
 *                    \ref MTB_PMBUS_STATUS_INVALID_CMD_CODE if the target command is not supported,
 *                    \p response then holds the command code and 0xFF for read option 00h, or
 *                    0x00 for the other read options.
 *                    \ref MTB_PMBUS_STATUS_BAD_PARAM if the read option is reserved or a pointer is
 *                    NULL. In these cases \p response holds \ref MTB_PMBUS_ACL_INVALID_READ_VAL in
 *                    both bytes (PMBus Part II Section 10.9.3), unless it is NULL.
 *
 * @note The application reports the two failure cases in STATUS_CML bit 6 (Invalid or Unsupported
 * Data, Part II Section 19.2.5 and 19.2.7). Queue \p response in both cases, so that the controller
 * does not read back the bytes of the write phase.
 * @note Call this from the ACCESS_CONTROL callback during the \ref MTB_PMBUS_CMD_READ_REQ event
 * and pass \p response to \ref mtb_pmbus_cmd_update_data_isr(). In the
 * \ref MTB_PMBUS_CMD_WRITE_DONE event use \ref mtb_pmbus_cmd_process_call_wr_done() and call
 * \ref mtb_pmbus_set_acl_isr() only for a genuine write, because the Process Call write phase
 * carries the same two bytes.
 * @note While PASSKEY is Locked an ACCESS_CONTROL write is discarded at STOP, a read is still
 * possible.
 */
mtb_pmbus_status_t mtb_pmbus_acl_read_isr(const mtb_pmbus_stc_t *inst, uint8_t cmd_code,
                                          uint8_t read_option, uint8_t *response);

/**
 * @brief ISR-safe: returns the current PASSKEY state.
 *
 * May be called from a command callback or any ISR context.
 *
 * @param inst  The pointer to the PMBus instance.
 * @return      Current \c mtb_pmbus_passkey_state_t value.
 */
mtb_pmbus_passkey_state_t mtb_pmbus_get_passkey_state_isr(const mtb_pmbus_stc_t *inst);

/**
 * @brief ISR-safe: returns the byte to send as the PASSKEY read response.
 *
 * Call from the \c MTB_PMBUS_CMD_READ_REQ event in the PASSKEY command callback.
 *
 * @param inst  The pointer to the PMBus instance.
 * @return      `0x00` = Unlocked/SetNotLocked;
 *              \c MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE to
 *              (\c MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE + \c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT -
 * 1U)
 *              = Locked (fail count in bits [3:0], extractable with \c
 * MTB_PMBUS_PASSKEY_FAIL_CNT_MASK);
 *              \c MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_OUT = LockedOut.
 */
uint8_t mtb_pmbus_get_passkey_read_byte_isr(const mtb_pmbus_stc_t *inst);

/**
 * @brief ISR-safe: drives the PASSKEY state machine one step.
 *
 * Must be called from the \c MTB_PMBUS_CMD_WRITE_DONE callback of the PASSKEY command.
 *
 * State transition rules:
 * - Unlocked + non-zero key → SetNotLocked.
 * - SetNotLocked + matching key → Locked.
 * - SetNotLocked + all-zero key → Unlocked.
 * - SetNotLocked + non-matching non-zero key → stays SetNotLocked. With
 *   \ref mtb_pmbus_stc_config_t::passkey_match_cb the Middleware NACKs the last data byte itself
 *   (see below). Without it the application must detect the mismatch in
 *   \c MTB_PMBUS_CMD_WRITE_BYTE and return \c false to NACK the last data byte, which it cannot
 *   do for a value that is a prefix of the stored passkey. \c MTB_PMBUS_CMD_WRITE_DONE is not
 *   fired in that case (MW suppresses it when errors are set) and this function is not called.
 * - Locked + matching key → SetNotLocked (first unlock step).
 * - Locked + non-matching key → stays Locked; increments fail counter (stealth).
 * - Locked, fail counter ≥ \c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT → LockedOut.
 * - LockedOut → no change.
 *
 * While Locked or LockedOut the Middleware ignores a \c false returned for
 * \c MTB_PMBUS_CMD_WRITE_BYTE (no NACK, Part II 19.3.5, 19.3.7) and does not report
 * \ref MTB_PMBUS_ERR_WR_LESS_BYTES for a truncated write. A truncated write gives no
 * \c MTB_PMBUS_CMD_WRITE_DONE event, so it is not counted as a failed attempt.
 *
 * Static passkey with \ref mtb_pmbus_stc_config_t::passkey_match_cb (Part II Section 19.3.4,
 * items 1 to 3): in the state SetNotLocked the Middleware decides at the last data byte. It
 * accepts an all-zero value, calls the callback for any other value and NACKs the last data byte
 * when the callback returns \c false, with \ref MTB_PMBUS_ERR_INVALID_DATA. It ignores
 * \p key_matched and \p is_zero_key in that state.
 *
 * Dynamic passkeys (\ref MTB_PMBUS_SUPPORT_DYN_PASSKEY and \ref mtb_pmbus_sec_hal_t::dyn_passkey_cb
 * set, Part II Section 19.3.10): in the state Locked and in the state SetNotLocked that follows an
 * unlock step, the Middleware compares the received value with the dynamic passkey itself, at the
 * last data byte, and ignores \p key_matched there. The static passkey does not unlock the device.
 * - Locked + dynamic passkey → SetNotLocked (first unlock step).
 * - Locked + any other value → stays Locked; increments the fail counter (stealth).
 * - SetNotLocked after an unlock step + dynamic passkey or all-zero value → Unlocked. The
 *   all-zero value stays valid in every SetNotLocked state (Section 19.3.4, item 1).
 * - SetNotLocked after an unlock step + other non-zero value: the Middleware NACKs the last data
 *   byte (Invalid Data Fault); this function is not called.
 * Every comparison of a dynamic passkey uses the nonce, so the Middleware invalidates it and the
 * dynamic passkey (Section 19.4.3) and \ref mtb_pmbus_passkey_dyn_process prepares new ones. The
 * Unlocked state and the SetNotLocked state that follows a new passkey stay static.
 *
 * @param inst        The pointer to the PMBus instance.
 * @param key_matched \c true if the received passkey matches the application's stored key.
 * @param is_zero_key \c true if all received passkey data bytes are \c 0x00.
 */
void mtb_pmbus_passkey_transition_isr(mtb_pmbus_stc_t *inst, bool key_matched, bool is_zero_key);

/**
 * @brief ISR-safe: forces the PASSKEY state to Locked with an initial fail count.
 *
 * Call after \ref mtb_pmbus_init() and before the PMBus HAL IRQ is enabled, when
 * NVM indicates that a passkey was previously set. With dynamic passkeys it also invalidates the
 * nonce and the dynamic passkey, so that \ref mtb_pmbus_passkey_dyn_process prepares them for the
 * stored passkey.
 *
 * @param inst      The pointer to the PMBus instance.
 * @param fail_cnt  Initial fail count. Clamped to \c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT - 1.
 */
void mtb_pmbus_passkey_force_locked_isr(mtb_pmbus_stc_t *inst, uint8_t fail_cnt);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_passkey_force_locked_isr.
 *
 * Returns \ref MTB_PMBUS_STATUS_IS_BUSY if a transaction is in progress.
 *
 * @param inst      The pointer to the PMBus instance.
 * @param fail_cnt  Initial fail count.
 * @return          \ref MTB_PMBUS_STATUS_SUCCESS or \ref MTB_PMBUS_STATUS_IS_BUSY.
 */
mtb_pmbus_status_t mtb_pmbus_passkey_force_locked(mtb_pmbus_stc_t *inst, uint8_t fail_cnt);

/**
 * @brief ISR-safe: restores the PASSKEY state that \ref mtb_pmbus_get_passkey_read_byte_isr
 * returned before a reset.
 *
 * Use it after a Security Action 0x07 reset: Part IV Section 10.4.2 requires that the reset does
 * not clear the failed-attempt counter, and Part II Section 19.3.7 keeps the state LockedOut
 * (also for the matching passkey). \ref mtb_pmbus_passkey_force_locked_isr cannot restore
 * LockedOut: it clamps the count to \c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT - 1.
 *
 * Call after \ref mtb_pmbus_init() and before the PMBus HAL IRQ is enabled.
 * - \c MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE + n (n below \c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT):
 *   state Locked with n failed attempts, as \ref mtb_pmbus_passkey_force_locked_isr.
 * - \c MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_OUT: state LockedOut.
 * - Any other value, including 0x00: the state does not change.
 * With dynamic passkeys a restored state invalidates the nonce and the dynamic passkey, as
 * \ref mtb_pmbus_passkey_force_locked_isr does.
 *
 * @param inst        The pointer to the PMBus instance.
 * @param state_byte  The PASSKEY read byte that the application saved before the reset.
 */
void mtb_pmbus_passkey_restore_state_isr(mtb_pmbus_stc_t *inst, uint8_t state_byte);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_passkey_restore_state_isr.
 *
 * Returns \ref MTB_PMBUS_STATUS_IS_BUSY if a transaction is in progress.
 *
 * @param inst        The pointer to the PMBus instance.
 * @param state_byte  The PASSKEY read byte that the application saved before the reset.
 * @return            \ref MTB_PMBUS_STATUS_SUCCESS or \ref MTB_PMBUS_STATUS_IS_BUSY.
 */
mtb_pmbus_status_t mtb_pmbus_passkey_restore_state(mtb_pmbus_stc_t *inst, uint8_t state_byte);

/**
 * @brief Bulk-initialises the ACL table from an NVM-stored array.
 *
 * Copies up to \p count bytes from \p nvm_acl into \c acl_table[], then
 * synchronizes the IS_WR_PROTECTED flag for every entry with bit [7] set.
 * Never Again [0] and No More [1] guards are bypassed — the NVM image is the
 * authoritative source at power-on. A byte is replaced, so call
 * \ref mtb_pmbus_sec_apply_default_acl_isr after this function, not before.
 *
 * Must be called after \ref mtb_pmbus_init() and before the PMBus HAL IRQ is enabled.
 *
 * @param inst    The pointer to the PMBus instance structure.
 * @param nvm_acl Pointer to the application NVM buffer (index = command code).
 * @param count   Number of ACL bytes to restore.
 */
void mtb_pmbus_set_acl_from_nvm(mtb_pmbus_stc_t *inst, const uint8_t *nvm_acl, uint16_t count);

/**
 * @brief ISR-safe: applies the Secure Device Application Profile default access control.
 *
 * Applies the mandatory defaults of the Profile Rev 1.1 section 10.1 to every command of the
 * command table, every enabled pre-implemented command and every extended command (the access
 * control bytes of extended commands are in \c mtb_pmbus_stc_config_t::ext_acl_table):
 * - bit [5] (\ref MTB_PMBUS_ACL_BIT_AUTH_WRITE), bit [4] (\ref MTB_PMBUS_ACL_BIT_NVM_STORE) and
 *   bit [3] (\ref MTB_PMBUS_ACL_BIT_NVM_RESTORE) are set. [5] is required in every system without
 *   security level 3, [4] and [3] for all command groups.
 * - STORE_* and RESTORE_* (command codes 0x11 to 0x18) get 0xBB: write access and secure access
 *   disabled, NVM store and restore disabled, No More and Never Again set (Profile 10.1: all write
 *   accesses permanently disabled, access control changes never again allowed). The Profile prints
 *   `0011_101x` for these groups; bit [7] = 0 contradicts the same sentence and Part II 19.2.6.1,
 *   which names STORE_DEFAULT_ALL as a command that bit [7] blocks, so [7] is set.
 *
 * The function only sets bits and never clears one (Part II 19.2.6.7, 19.2.6.8). The bits are
 * afterwards fixed: an ACCESS_CONTROL write that clears [5], [4] or [3] is accepted without a fault
 * (Part II 19.2.2) but the bits stay set (Part II 19.2.3), and \ref mtb_pmbus_set_acl_from_nvm sets
 * them too. Group
 * defaults that the Profile only recommends are applied with \p policy. Only the groups with a
 * recommendation in Profile Table 9-2 or section 10.1 have a flag: Voltage Dynamics, Device
 * Attributes and Protect Locks. The SMB Alert Mask Lock group (SMBALERT_MASK) and the Fault
 * Configuration group (limits and responses) have none: the Profile only requires that they can be
 * blocked, which the access control bytes support. Set them with \ref mtb_pmbus_set_acl or restore
 * them with \ref mtb_pmbus_set_acl_from_nvm. The Device Attributes flag disables write access only,
 * without No More, as Table 9-2 does not recommend a lock for that group; an ACCESS_CONTROL write
 * with an unlocked PASSKEY can still clear [7] there. Extended commands get the mandatory bits
 * [5], [4] and [3] only, as Table 9-3 assigns the groups to standard command codes.
 *
 * Contract:
 * - Call it after \ref mtb_pmbus_init(), after \ref mtb_pmbus_set_acl_from_nvm if the access
 * control
 *   bytes are restored from NVM (the restore replaces a byte and keeps only the mandatory bits, so
 *   the group bits applied before it are lost), and before the PMBus HAL IRQ is enabled. The
 *   application stores the "No More" or "Never Again" setting of its product in NVM.
 * - It walks the command table, the enabled pre-implemented commands and the extended commands of
 *   the instance configuration. Commands cannot be registered after \ref mtb_pmbus_init().
 * - It needs \c enable_security: on an instance without it the function returns
 *   \ref MTB_PMBUS_STATUS_BAD_PARAM, as the Profile applies to a secured instance only.
 * - \ref mtb_pmbus_init() clears the result (access control bytes, extended command bytes and the
 *   fixed bits), so call it after every init. A second call with another \p policy adds the bits of
 *   that policy and never removes any, so the protection can be raised but not lowered until the
 *   next \ref mtb_pmbus_init().
 * - The init default of all access control bytes stays 0x00; applications that do not call this
 *   function are not affected.
 *
 * @param inst   The pointer to the PMBus instance structure.
 * @param policy Bit mask of \ref MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS,
 *               \ref MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES and
 *               \ref MTB_PMBUS_ACL_DEFAULT_PROTECT_LOCKS. 0 applies the mandatory defaults only.
 * @return       \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM if \p inst is
 *               NULL, \p policy has an unknown bit, \c enable_security is false or the instance has
 *               extended commands without \c ext_acl_table. Nothing is changed in the error cases.
 */
mtb_pmbus_status_t mtb_pmbus_sec_apply_default_acl_isr(mtb_pmbus_stc_t *inst, uint32_t policy);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_sec_apply_default_acl_isr.
 *
 * Disables the PMBus HAL IRQ around the update. Returns \ref MTB_PMBUS_STATUS_IS_BUSY if a
 * transaction is in progress.
 *
 * @param inst   The pointer to the PMBus instance structure.
 * @param policy See \ref mtb_pmbus_sec_apply_default_acl_isr.
 * @return       \ref MTB_PMBUS_STATUS_SUCCESS, \ref MTB_PMBUS_STATUS_IS_BUSY or
 *               \ref MTB_PMBUS_STATUS_BAD_PARAM.
 */
mtb_pmbus_status_t mtb_pmbus_sec_apply_default_acl(mtb_pmbus_stc_t *inst, uint32_t policy);

/**
 * @brief ISR-safe: applies a WRITE_PROTECT byte value to all registered commands.
 *
 * Sets or clears the IS_WR_PROTECTED flag for every command in
 * \c inst->cfg->cmd_table (and \c ext_cmd_table when \ref MTB_PMBUS_SUPPORT_EXT_CMD is
 * enabled) according to the protection level encoded in \p value. Only WRITE_PROTECT itself is
 * never protected; ACCESS_CONTROL and PASSKEY are protected like any other command
 * (PMBus Part II Table 6 and 19.1):
 *
 * \warning Breaking change since 1.5.0: up to 1.4.0 PASSKEY and ACCESS_CONTROL stayed writable at
 * every WRITE_PROTECT level. Now a PASSKEY write is rejected while WRITE_PROTECT is not
 * \c MTB_PMBUS_WP_VAL_NO_PROTECTION, so an application has to write WRITE_PROTECT `0x00` before it
 * unlocks a protected device with PASSKEY.
 *
 * - \c MTB_PMBUS_WP_VAL_PROTECT_ALL (`0x80`): protect all except
 *   \c MTB_PMBUS_WRITE_PROTECT_CMD_CODE.
 * - \c MTB_PMBUS_WP_VAL_PROTECT_IMMEDIATE (`0x40`): protect all except WRITE_PROTECT,
 *   \c MTB_PMBUS_OPERATION_CMD_CODE and \c MTB_PMBUS_PAGE_CMD_CODE.
 * - \c MTB_PMBUS_WP_VAL_PROTECT_VOLATILE (`0x20`): protect all except WRITE_PROTECT,
 *   \c MTB_PMBUS_OPERATION_CMD_CODE, \c MTB_PMBUS_PAGE_CMD_CODE, \c
 * MTB_PMBUS_ON_OFF_CONFIG_CMD_CODE and
 *   \c MTB_PMBUS_VOUT_COMMAND_CMD_CODE (PMBus Part II Table 6).
 * - The pre-implemented QUERY, PAGE_PLUS_WRITE and P2_PLUS_WRITE commands are never protected by
 * WRITE_PROTECT:
 *   QUERY only reads, and the command embedded in PAGE_PLUS_WRITE or P2_PLUS_WRITE is checked on
 * its own.
 * - Reads are never blocked (Part II 11.1). A read-only command is not protected. The write phase
 *   of a write + Process Call command (ACCESS_CONTROL, SMBALERT_MASK,
 * SECURITY_BYTE,
 *   SECURITY_BLOCK) is ACKed, so a Process Call read works; a write that ends with STOP is
 *   discarded and reported as \ref MTB_PMBUS_ERR_WR_TO_PROT_CMD.
 * - \c MTB_PMBUS_WP_VAL_NO_PROTECTION (`0x00`): clear WRITE_PROTECT-sourced protection
 *   from all commands. Commands that are also protected by \c MTB_PMBUS_ACL_BIT_WRITE_ACCESS
 *   in the ACL table remain write-protected (most-restrictive-wins rule).
 *
 * **Most-restrictive-wins**: WRITE_PROTECT level and \c MTB_PMBUS_ACL_BIT_WRITE_ACCESS are
 * independent sources of write protection. IS_WR_PROTECTED is set when either source demands
 * protection. Therefore, writing \c MTB_PMBUS_WP_VAL_NO_PROTECTION does NOT unprotect a
 * command whose \c acl_table entry has \c MTB_PMBUS_ACL_BIT_WRITE_ACCESS set.
 *
 * Stores the new value in \c inst->write_protect_val for read-back by the user callback.
 *
 * The value is not validated: any value that is not listed above protects all commands like
 * \c MTB_PMBUS_WP_VAL_PROTECT_ALL. Use \ref mtb_pmbus_set_write_protect_isr to reject such values.
 *
 * Must be called from ISR context or with the PMBus HAL IRQ disabled.
 *
 * @param inst   The pointer to the PMBus instance.
 * @param value  WRITE_PROTECT byte value. One of the \c MTB_PMBUS_WP_VAL_* macros.
 */
void mtb_pmbus_apply_write_protect_isr(mtb_pmbus_stc_t *inst, uint8_t value);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_apply_write_protect_isr.
 *
 * Disables the PMBus HAL IRQ, calls \ref mtb_pmbus_apply_write_protect_isr, then
 * re-enables the IRQ. Returns \ref MTB_PMBUS_STATUS_IS_BUSY if a transaction is in
 * progress.
 *
 * @param inst   The pointer to the PMBus instance.
 * @param value  WRITE_PROTECT byte value. One of the \c MTB_PMBUS_WP_VAL_* macros.
 * @return       \ref MTB_PMBUS_STATUS_SUCCESS or \ref MTB_PMBUS_STATUS_IS_BUSY.
 */
mtb_pmbus_status_t mtb_pmbus_apply_write_protect(mtb_pmbus_stc_t *inst, uint8_t value);

/**
 * @brief ISR-safe: validates a WRITE_PROTECT byte value and applies it with
 * \ref mtb_pmbus_apply_write_protect_isr.
 *
 * Only the values 0x00, 0x20, 0x40 and 0x80 (\c MTB_PMBUS_WP_VAL_*) are accepted. The manufacturer
 * specified values 0x01-0x03 of PMBus Part II Table 6 are not supported (the Middleware defines no
 * manufacturer specific level) and every other value is undefined: both are invalid data (Part II
 * 11.1, 10.9.3) and nothing is changed.
 *
 * The Middleware NACKs such a value on the bus of every instance with
 * \ref mtb_pmbus_stc_config_t::enable_pmbus and reports \ref MTB_PMBUS_ERR_INVALID_DATA through
 * \ref mtb_pmbus_stc_config_t::errors_callback_ext. An application that sets only the legacy
 * \ref mtb_pmbus_stc_config_t::errors_callback receives \ref MTB_PMBUS_ERR_APP_NACK_BYTE instead,
 * because that callback cannot receive bit 32. In both cases the application reports STATUS_CML
 * bit 6 (Part II 10.9.3).
 * The Middleware does not deliver \ref MTB_PMBUS_CMD_WRITE_DONE, so the WRITE_PROTECT callback only
 * receives valid values. Use this function in the callback and when the value comes from another
 * source, for example non-volatile memory.
 *
 * \warning Breaking change since 1.5.0: up to 1.4.0 the Middleware accepted any WRITE_PROTECT value
 * on
 * the bus and a value that is not listed above protected all commands like
 * \c MTB_PMBUS_WP_VAL_PROTECT_ALL.
 *
 * @param inst   The pointer to the PMBus instance.
 * @param value  WRITE_PROTECT byte value.
 * @return       \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM if \p value is
 * not
 *               supported.
 */
mtb_pmbus_status_t mtb_pmbus_set_write_protect_isr(mtb_pmbus_stc_t *inst, uint8_t value);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_set_write_protect_isr.
 *
 * @param inst   The pointer to the PMBus instance.
 * @param value  WRITE_PROTECT byte value.
 * @return       \ref MTB_PMBUS_STATUS_SUCCESS, \ref MTB_PMBUS_STATUS_BAD_PARAM if \p value is not
 *               supported, or \ref MTB_PMBUS_STATUS_IS_BUSY if a transaction is in progress.
 */
mtb_pmbus_status_t mtb_pmbus_set_write_protect(mtb_pmbus_stc_t *inst, uint8_t value);
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

/**
 * @brief Requests to pause the Process Call protocol execution and exit from the ISR handler.
 *
 * This function must be called from within the command callback during the MTB_PMBUS_CMD_WRITE_DONE
 * event for Process Call protocols. It allows the application to defer the read response phase,
 * enabling time-consuming processing outside the ISR context.
 *
 * When called during the allowed window (\ref MTB_PMBUS_CMD_WRITE_DONE event), the function pauses
 * the I2C hardware transmission.
 * The middleware will suspend the transaction after the write phase completes, allowing the
 * application
 * to process the received data and prepare the response outside of ISR context. After processing,
 * the application must call \ref mtb_pmbus_cmd_complete_transfer() to resume and complete the
 * transaction.
 *
 * Usage pattern:
 * 1. Controller initiates Process Call write phase
 * 2. In MTB_PMBUS_CMD_WRITE_DONE callback, call mtb_pmbus_cmd_exit_isr()
 * 3. Exit ISR and process received data in main application context
 * 4. Update response data buffer
 * 5. Call \ref mtb_pmbus_cmd_complete_transfer() to resume and send response
 *
 * @param inst The pointer to the PMBus instance structure
 *
 * @return \ref mtb_pmbus_status_t Status of the operation:
 *         - MTB_PMBUS_STATUS_SUCCESS: Pause request was accepted and hardware transmission paused
 * successfully
 *         - MTB_PMBUS_STATUS_BAD_PARAM: Function was called outside the allowed context
 *           (not during MTB_PMBUS_CMD_WRITE_DONE event for Process Call) or hardware pause
 * operation failed
 *
 * @note This function should only be used with Process Call protocols
 * @note Must be called from within the MTB_PMBUS_CMD_WRITE_DONE event callback
 * @note If a command supports both write and process call capabilities
 *       (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL), the user can call
 *       \ref mtb_pmbus_cmd_process_call_wr_done() function to determine whether the current
 *       MTB_PMBUS_CMD_WRITE_DONE event occurred for a Process Call transaction
 */
mtb_pmbus_status_t mtb_pmbus_cmd_exit_isr(mtb_pmbus_stc_t *inst);

/**
 * @brief Resumes a paused Process Call protocol transaction.
 *
 * This function must be called outside of ISR context after calling \ref mtb_pmbus_cmd_exit_isr()
 * to complete a Process Call protocol transaction. After the write phase completes and the
 * application processes the received data, this function resumes the I2C transaction and
 * sends the response data to the controller.
 *
 * To apply this function to an extended command, put parameter code into macros \ref
 * MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT.
 *
 * Usage pattern:
 * 1. In MTB_PMBUS_CMD_WRITE_DONE callback, call \ref mtb_pmbus_cmd_exit_isr() to pause the
 * transaction
 * 2. Exit ISR and process received data in the main application context
 * 3. Update the command buffer with response data
 * 4. Call mtb_pmbus_cmd_complete_transfer() to resume and complete the transaction
 *
 * @param inst The pointer to the PMBus instance structure
 * @param code Command code of the paused Process Call command
 *
 * @return \ref mtb_pmbus_status_t Status of the operation:
 *         - MTB_PMBUS_STATUS_SUCCESS: Transaction resumed and completed successfully
 *         - MTB_PMBUS_STATUS_BAD_PARAM: The specified command is not in paused state
 *           (either not a Process Call or \ref mtb_pmbus_cmd_exit_isr() was not called)
 *
 * @note This function must be called outside of ISR/callback context
 * @note This function should only be used with Process Call protocols
 */
mtb_pmbus_status_t mtb_pmbus_cmd_complete_transfer(mtb_pmbus_stc_t *inst, uint32_t code);

/**
 * @brief Determines if the current MTB_PMBUS_CMD_WRITE_DONE event is for a Process Call protocol.
 *
 * This function checks whether the current MTB_PMBUS_CMD_WRITE_DONE event occurred
 * for a Process Call transaction. It is useful when a command supports both standard
 * write and Process Call capabilities (MTB_PMBUS_CMD_CAP_DIR_WR |
 * MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL),
 * allowing the application to distinguish between the two operation types.
 *
 * When a command supports both capabilities, the WRITE_DONE callback will be triggered
 * for both write and Process Call operations. This function returns true only when
 * the event is for a Process Call, indicating that:
 * - The pause mechanism is available (mtb_pmbus_cmd_exit_isr() can be called)
 * - A read phase will follow to send response data back to the controller
 *
 * @param inst The pointer to the PMBus instance structure
 * @param status Pointer to a boolean variable that will be updated with the result:
 *               - true: Current WRITE_DONE event is for a Process Call protocol
 *               - false: Current WRITE_DONE event is for a standard write operation
 *
 * @return @ref mtb_pmbus_status_t Status of the operation:
 *         - MTB_PMBUS_STATUS_SUCCESS: Status retrieved successfully
 *         - MTB_PMBUS_STATUS_BAD_PARAM: Invalid parameter (status pointer is NULL)
 *
 * @note This function should be called from within the MTB_PMBUS_CMD_WRITE_DONE callback
 */
mtb_pmbus_status_t mtb_pmbus_cmd_process_call_wr_done(mtb_pmbus_stc_t *inst, bool *status);

/** \} group_pmbus_cmd_func */

/**
 * \defgroup group_pmbus_zone_func Zone Functions
 * \{
 */

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Returns assigned Read Zone to this target device
 *
 * If the instance does not support pages, then the @p page parameter is ignored
 * and the function returns the global zones assigned to this instance.
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile time
 * options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param zone The pointer to variable for storing the Read Zone
 * @param page The page number for zone assignment
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_get_read_zone(mtb_pmbus_stc_t *inst, uint32_t *zone, uint32_t page);

/**
 * @brief Returns assigned Write Zone to this target device
 *
 * If the instance does not support pages, then the @p page parameter is ignored
 * and the function returns the global zones assigned to this instance.
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile time
 * options.
 *
 * @param inst  The pointer to the PMBus instance structure
 * @param zone The pointer to variable for storing the Write Zone
 * @param page The page number for zone assignment
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_get_write_zone(mtb_pmbus_stc_t *inst, uint32_t *zone, uint32_t page);

/**
 * @brief Returns the active zones
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile time
 * options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param zone_read The pointer to variable for storing the active Read Zone
 * @param zone_write The pointer to variable for storing the active Write Zone
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_get_active_zones(mtb_pmbus_stc_t *inst, uint32_t *zone_read, uint32_t *zone_write);

/**
 * @brief Sets the default zones for the device. Use this function to change the default zones
 * during the initialization of the device: after \ref mtb_pmbus_init() and before \ref
 * mtb_pmbus_enable().
 *
 * By default the 0xFE is assigned to Read and Write Zones during initialization stage.
 *
 * If instance does not support pages, then the @p page parameter value is ignored
 * and zones are assigned globally for instance.
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_ZONE is enabled at compile time
 * options.
 *
 * \warning This function does not check for invalid zone values. This is done for flexibility
 * purposes,
 * as there are several ranges of zone values.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param zone_read The Read Zone to assign to this device
 * @param zone_write The Write Zone to assign to this device
 * @param page The page number for zone assignment
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_set_default_zones(mtb_pmbus_stc_t *inst, uint32_t zone_read, uint32_t zone_write,
                                               uint32_t page);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) || defined (MTB_PMBUS_DOXYGEN) */

/** \} group_pmbus_zone_func */

/**
 * \defgroup group_pmbus_page_phase_func Page/Phase Functions
 * \{
 */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM > 0U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Returns the active page number
 *
 * \note This function is only available when \ref MTB_PMBUS_PAGES_NUM is greater than 0U at compile
 * time options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @return uint8_t The active page number
 */
uint8_t mtb_pmbus_get_active_page(mtb_pmbus_stc_t *inst);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM > 0U)) || defined (MTB_PMBUS_DOXYGEN) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM > 0U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Returns the active phase number
 *
 * \note This function is only available when \ref MTB_PMBUS_PHASES_NUM is greater than 0U at
 * compile time options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @return uint8_t The active phase number
 */
uint8_t mtb_pmbus_get_active_phase(mtb_pmbus_stc_t *inst);
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM > 0U)) || defined (MTB_PMBUS_DOXYGEN) */
/** \} group_pmbus_page_phase_func */

/**
 * \defgroup group_pmbus_smbalert_func SMBALERT Functions
 * \{
 */

#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Sets the mode for SMBALERT pin
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_SMBALERT is enabled at compile
 * time options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param mode The selected mode, \ref mtb_pmbus_smbalert_mode_t
 */
void mtb_pmbus_smbalert_config_mode(mtb_pmbus_stc_t *inst, mtb_pmbus_smbalert_mode_t mode);

/**
 * @brief Set low level for SMBALERT pin.
 *
 * Once the SMBALERT signal sets to 0, the Middleware starts to response on
 * Alert Response Address.
 *
 * This function does nothing if \ref mtb_pmbus_stc_config_t::enable_smbalert
 * is set to NULL.
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_SMBALERT is enabled at compile
 * time options.
 *
 * @param inst The pointer to the PMBus instance structure
 */
void mtb_pmbus_smbalert_set_signal(mtb_pmbus_stc_t *inst);

/**
 * @brief Set hign level for SMBALERT pin
 *
 * This function does nothing if \ref mtb_pmbus_stc_config_t::enable_smbalert
 * is set to NULL.
 *
 * The middleware stops response on Alert Response Address once this function is
 * called. If the SMBALERT mode is \ref MTB_PMBUS_SMBALERT_MODE_AUTO, the middleware
 * automatic clears the SMBALERT signal, otherwise clear the signal
 * manually in \ref mtb_pmbus_handle_events_t callback when \ref MTB_PMBUS_ALERT_RESPONSE_ADDR_EVENT
 * is triggered.
 *
 * \note This function is only available when \ref MTB_PMBUS_SUPPORT_SMBALERT is enabled at compile
 * time options.
 *
 * @param inst The pointer to the PMBus instance structure
 */
void mtb_pmbus_smbalert_clear_signal(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)) || \
    defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Applies the currently configured SMBALERT_MASK (0x1B) mask for the given STATUS_x
 * command code to a set of candidate status bits.
 *
 * Per the PMBus specification, the bits in a SMBALERT_MASK mask byte align with the bits of
 * the corresponding STATUS_x register: a mask bit of 1 blocks the associated status bit from
 * causing the SMBALERT# signal to be assigned; a mask bit of 0 allows it.
 * The application code that detects a fault/warning condition should call this function
 * with the relevant STATUS_x command code and the raw candidate status bits, then only call
 * \ref mtb_pmbus_smbalert_set_signal if the returned value is non-zero.
 *
 * In addition to a register's own mask, this function also applies the cross-register
 * cascading effect that masking STATUS_BYTE or STATUS_WORD has on the following registers,
 * when \c status_cmd_code identifies one of them: STATUS_VOUT, STATUS_IOUT, STATUS_INPUT,
 * STATUS_TEMPERATURE, STATUS_CML, STATUS_OTHER, STATUS_MFR_SPECIFIC, STATUS_FANS_1_2, and
 * STATUS_FANS_3_4. Masking via STATUS_BYTE/STATUS_WORD only ever adds more blocked bits; it
 * never unblocks a bit already blocked by the register's own mask.
 *
 * \note Any other manufacturer-specific/uncategorized byte status command is unaffected by
 * this cascading behavior - only the application knows which of its status commands fall
 * outside the named list above (this corresponds to the catch-all "none of the above"/
 * "unknown" bit of STATUS_BYTE/STATUS_WORD). To honor that bit for such a command, call this
 * function a second time with STATUS_BYTE's (0x78) or STATUS_WORD's (0x79) own command code
 * and a candidate value with only that catch-all bit set (bit 0 for both); a return value of
 * 0 means the catch-all bit is masked and the application should suppress SMBALERT# for the
 * uncategorized condition as well, e.g.:
 * \code
 * if (mtb_pmbus_smbalert_apply_mask(inst, 0x78U, 0x01U) == 0U)
 * {
 *     // STATUS_BYTE's "none of the above" bit is masked: suppress SMBALERT# for any
 *     // uncategorized fault/warning not covered by the named registers above.
 * }
 * \endcode
 *
 * \note The mask is global per STATUS_x command code - it applies identically regardless of
 * the active PAGE/PHASE, even if status_cmd_code identifies a register that itself varies by
 * page (e.g. STATUS_VOUT, STATUS_IOUT). This is not a simplification: the SMBALERT_MASK wire
 * protocol has no PAGE/PHASE field (only TARGET ADDRESS, SMBALERT_MASK command code, STATUS_x
 * command code, and the mask byte), so a per-page mask has no standard representation and
 * would be a specification deviation. Applications needing different masking per page/rail
 * must track that distinction themselves and re-apply the appropriate mask value.
 *
 * \note This function is only available when \ref MTB_PMBUS_IMPL_CMD_SMBALERT_MASK is enabled
 * at compile time options.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param status_cmd_code The STATUS_x command code the candidate bits belong to
 * @param status_bits The raw candidate status bits about to be signalled
 * @return uint8_t The subset of status_bits that are not masked (0 means fully masked - do not
 * assert SMBALERT# for this condition)
 */
uint8_t mtb_pmbus_smbalert_apply_mask(mtb_pmbus_stc_t *inst, uint8_t status_cmd_code, uint8_t status_bits);
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK !=
          0U)) || defined
          (MTB_PMBUS_DOXYGEN) */
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */
/** \} group_pmbus_smbalert_func */

/**
 * \defgroup group_pmbus_miscellaneous_func Miscellaneous Functions
 * \{
 */

/**
 * @brief Set the data byte for the Receive Byte protocol. The middleware will
 * automatically send this byte when it is requested by the controller.
 *
 * \note If the Quick Command with Read direction and Received Byte protocols
 * must be used in the same application, set the first bit of the data byte
 * to 1. See \ref communication-protocols "Communication Protocols" for more information.
 *
 * @param inst The pointer to the PMBus instance structure
 * @param byte The byte to send
 */
void mtb_pmbus_set_received_byte(mtb_pmbus_stc_t *inst, uint8_t byte);

#if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief Notifies an error to PMBus host as defined by Host Notify Protocol(HNP).
 * It starts data transmission to the host as a controller device. During transmission,
 * the PMBus instance becomes unavailable for operations as target. To check transmission
 * results, use \ref mtb_pmbus_handle_host_notify_t callback.
 *
 * \note It needs specific hardware settings. Refer to \ref scb-i2c-configuration
 *       "SCB I2C Configuration"
 *
 * @param inst The pointer to the PMBus instance structure
 * @param data The data to send
 * \note Only lower 16 bits are used.
 * @return \ref mtb_pmbus_status_t
 */
mtb_pmbus_status_t mtb_pmbus_send_host_notify(mtb_pmbus_stc_t *inst, uint32_t data);
#endif \
    /* #if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) ||
       defined (MTB_PMBUS_DOXYGEN) */

/**
 * @brief Checks if the PMBus instance is currently busy.
 *
 * This function determines whether the specified PMBus instance is engaged in communication.
 * The busy status is set once the PMBus instance receives any of the supported addresses (Own
 * Target Address, Alert Response Address, etc.) and cleared after a STOP condition. Use this
 * function together with \ref mtb_pmbus_disable to avoid disabling the PMBus instance during
 * active communication and to prevent bus errors.
 *
 * @param inst Pointer to the PMBus instance structure
 * @return true if the PMBus instance is busy; false otherwise.
 */
bool mtb_pmbus_is_busy(mtb_pmbus_stc_t *inst);

/** \} group_pmbus_miscellaneous_func */

/**
 * \defgroup group_pmbus_isr_func ISR Functions
 * \{
 */

/**
 * @brief PMBus Target interrupt service routine
 *
 * This function should be called from the I2C interrupt handler
 *
 * @param inst The pointer to the PMBus instance structure
 */
void mtb_pmbus_i2c_isr(mtb_pmbus_stc_t *inst);

#if (defined (MTB_PMBUS_ENABLE_TIMEOUT) && (MTB_PMBUS_ENABLE_TIMEOUT == 1U)) || defined (MTB_PMBUS_DOXYGEN)
#if (defined (MTB_PMBUS_HAL_USE_TCPWM) && (MTB_PMBUS_HAL_USE_TCPWM == 1U)) || defined (MTB_PMBUS_DOXYGEN)
/**
 * @brief PMBus Timer interrupt service routine
 *
 * This function should be called from the TCPWM interrupt handler
 *
 * \note This function is only available when \ref MTB_PMBUS_ENABLE_TIMEOUT
 * and \ref MTB_PMBUS_HAL_USE_TCPWM are enabled at compile time options.
 *
 * @param inst The pointer to the PMBus instance structure
 */
void mtb_pmbus_timer_isr(mtb_pmbus_stc_t *inst);
#endif /* #if (defined (MTB_PMBUS_HAL_USE_TCPWM) && (MTB_PMBUS_HAL_USE_TCPWM == 1U)) || defined (MTB_PMBUS_DOXYGEN) */
#endif /* #if (defined (MTB_PMBUS_ENABLE_TIMEOUT) && (MTB_PMBUS_ENABLE_TIMEOUT == 1U)) || defined (MTB_PMBUS_DOXYGEN) */

/** \} group_pmbus_isr_func */

/** \} group_pmbus_trgt_functions */

/**
 * \defgroup group_pmbus_sec_func Security Functions
 * \{
 */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U)) || defined(MTB_PMBUS_DOXYGEN)
/** Encoded Security Level 0 value returned by \ref mtb_pmbus_sec_get_level. */
#define MTB_PMBUS_SEC_LEVEL_ENCODED_L0          (0x01U)
/** Encoded Security Level 1 value returned by \ref mtb_pmbus_sec_get_level. */
#define MTB_PMBUS_SEC_LEVEL_ENCODED_L1          (0x02U)
/** Encoded Security Level 2 value returned by \ref mtb_pmbus_sec_get_level. */
#define MTB_PMBUS_SEC_LEVEL_ENCODED_L2          (0x04U)
/** Encoded Security Level 3 value returned by \ref mtb_pmbus_sec_get_level. */
#define MTB_PMBUS_SEC_LEVEL_ENCODED_L3          (0x08U)

/**
 * @brief Returns the encoded Security Level currently compiled into the Middleware.
 *
 * Returns one of \ref MTB_PMBUS_SEC_LEVEL_ENCODED_L0, \ref MTB_PMBUS_SEC_LEVEL_ENCODED_L1,
 * \ref MTB_PMBUS_SEC_LEVEL_ENCODED_L2, or \ref MTB_PMBUS_SEC_LEVEL_ENCODED_L3
 * corresponding to the value of \ref MTB_PMBUS_SEC_LEVEL.
 *
 * @return Encoded Security Level byte.
 */
uint8_t mtb_pmbus_sec_get_level(void);

/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l0_cmds when
 *  the PASSKEY command is absent from the command table. */
#define MTB_PMBUS_L0_MISSING_PASSKEY            (0x01U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l0_cmds when
 *  the ACCESS_CONTROL command is absent from the command table. */
#define MTB_PMBUS_L0_MISSING_ACCESS_CONTROL     (0x02U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l0_cmds when
 *  the WRITE_PROTECT command is absent from the command table. */
#define MTB_PMBUS_L0_MISSING_WRITE_PROTECT      (0x04U)

/**
 * @brief Checks that all mandatory Security Level 0 commands are registered in the command table.
 *
 * Verifies that the command table pointed to by \p inst contains entries for:
 * - PASSKEY     (\c MTB_PMBUS_PASSKEY_CMD_CODE)
 * - ACCESS_CONTROL (\c MTB_PMBUS_ACCESS_CONTROL_CMD_CODE)
 * - WRITE_PROTECT  (\c MTB_PMBUS_WRITE_PROTECT_CMD_CODE)
 *
 * @param inst          The pointer to the PMBus instance.
 * @param missing_mask  Output bitmask of missing commands. Use \ref MTB_PMBUS_L0_MISSING_PASSKEY,
 *                      \ref MTB_PMBUS_L0_MISSING_ACCESS_CONTROL, and
 *                      \ref MTB_PMBUS_L0_MISSING_WRITE_PROTECT to test individual bits.
 *                      Set to 0 on success. May be NULL if the caller does not need details.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS if all three commands are present,
 *         \ref MTB_PMBUS_STATUS_L0_CMDS_MISSING otherwise,
 *         \ref MTB_PMBUS_STATUS_BAD_PARAM if \p inst is NULL.
 */
mtb_pmbus_status_t mtb_pmbus_sec_check_l0_cmds(mtb_pmbus_stc_t *inst, uint8_t *missing_mask);
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) ||
       defined(MTB_PMBUS_DOXYGEN) */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l1_cmds when
 *  the PASSKEY command is absent from the command table. */
#define MTB_PMBUS_L1_MISSING_PASSKEY            (0x01U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l1_cmds when
 *  the ACCESS_CONTROL command is absent from the command table. */
#define MTB_PMBUS_L1_MISSING_ACCESS_CONTROL     (0x02U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l1_cmds when
 *  the WRITE_PROTECT command is absent from the command table. */
#define MTB_PMBUS_L1_MISSING_WRITE_PROTECT      (0x04U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l1_cmds when
 *  the SECURITY_BYTE command is absent from the command table, or registered
 *  without mandatory PEC (missing \ref MTB_PMBUS_CMD_CAP_PEC_MANDATORY or
 *  \c enable_pec is false). */
#define MTB_PMBUS_L1_MISSING_SECURITY_BYTE      (0x08U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l1_cmds when
 *  the SECURITY_BLOCK command is absent from the command table. */
#define MTB_PMBUS_L1_MISSING_SECURITY_BLOCK     (0x10U)
/** Bit set in the \p missing_mask output of \ref mtb_pmbus_sec_check_l1_cmds when
 *  the SECURITY_AUTOINCREMENT command is absent from the command table, or registered
 *  without mandatory PEC (missing \ref MTB_PMBUS_CMD_CAP_PEC_MANDATORY or
 *  \c enable_pec is false). */
#define MTB_PMBUS_L1_MISSING_SECURITY_AUTOINC   (0x20U)

/**
 * @brief Checks that all mandatory Security Level 1 commands are registered in the command
 * table: the three commands inherited from Security Level 0 (\c MTB_PMBUS_PASSKEY_CMD_CODE,
 * \c MTB_PMBUS_ACCESS_CONTROL_CMD_CODE, \c MTB_PMBUS_WRITE_PROTECT_CMD_CODE) plus
 * \c MTB_PMBUS_SECURITY_BYTE_CMD_CODE, \c MTB_PMBUS_SECURITY_BLOCK_CMD_CODE and
 * \c MTB_PMBUS_SECURITY_AUTOINC_CMD_CODE. When any of them is registered, also confirms it
 * carries \ref MTB_PMBUS_CMD_CAP_PEC_MANDATORY and that \c cfg->enable_pec is true; a
 * registered but misconfigured command is reported the same as absent.
 *
 * @param inst          The pointer to the PMBus instance.
 * @param missing_mask  Output bitmask of missing commands. Use \ref MTB_PMBUS_L1_MISSING_PASSKEY,
 *                      \ref MTB_PMBUS_L1_MISSING_ACCESS_CONTROL,
 *                      \ref MTB_PMBUS_L1_MISSING_WRITE_PROTECT,
 *                      \ref MTB_PMBUS_L1_MISSING_SECURITY_BYTE,
 *                      \ref MTB_PMBUS_L1_MISSING_SECURITY_BLOCK, and
 *                      \ref MTB_PMBUS_L1_MISSING_SECURITY_AUTOINC to test individual bits.
 *                      Set to 0 on success. May be NULL if the caller does not need details.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS if all six commands are present and correctly
 *         configured, \ref MTB_PMBUS_STATUS_L1_CMDS_MISSING otherwise;
 *         \ref MTB_PMBUS_STATUS_BAD_PARAM if \p inst is NULL.
 */
mtb_pmbus_status_t mtb_pmbus_sec_check_l1_cmds(mtb_pmbus_stc_t *inst, uint8_t *missing_mask);
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN)
/**
 * @brief ISR-safe: reads one byte from the Security Memory Map.
 *
 * Window addresses (0x20-0x3F) are routed through the Security HAL region callback
 * (\c mtb_pmbus_sec_region_cb_t); if it rejects the region as undefined or the
 * cursor as out of bounds, 0xFF is returned and \ref MTB_PMBUS_ERR_SEC_MEM_OOB is reported.
 *
 * A read of the reserved area (0x40-0xCF), or of the manufacturer area (0xD0-0xFF) when
 * \c sec_mem_mfr_cb is NULL or fails, returns 0xFF and reports
 * \ref MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR (PMBus Part IV Table 3).
 *
 * A reported read error does not change the read response. It is passed to
 * \c errors_callback at the end of the transfer, so the application can set STATUS_CML bit 6
 * (Invalid or Unsupported Data).
 *
 * @param inst  The pointer to the PMBus instance. Must not be NULL.
 * @param addr  Byte address within the map (0x00-0xFF).
 * @return      The current byte value stored at \p addr, or 0xFF if the read is invalid.
 *
 * @note The read error is stored in the instance, so call this only from the callbacks of the
 * transfer being served; an error set by a call made outside a transfer is reported at the end
 * of the next transfer.
 *
 * @note Call this from the owning command's callback, during the \ref MTB_PMBUS_CMD_READ_REQ
 * event (SECURITY_BYTE-style byte reads) or the \ref MTB_PMBUS_CMD_WRITE_DONE event when
 * preparing a Process Call response ahead of the read phase, followed by
 * \ref mtb_pmbus_cmd_update_data_isr() to queue the result.
 */
uint8_t mtb_pmbus_sec_mem_read_isr(mtb_pmbus_stc_t *inst, uint8_t addr);

/**
 * @brief ISR-safe: writes one byte to the Security Memory Map.
 *
 * Read-only / reserved addresses (0x00-0x16 and 0x40-0xCF) are rejected:
 * the register is left unchanged, \ref MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR is set in
 * \c inst->errors, and \ref MTB_PMBUS_STATUS_BAD_PARAM is returned.
 *
 * A value for \ref MTB_PMBUS_SEC_MEM_READ_LENGTH outside \c MTB_PMBUS_BLOCK_READ_SIZE_MIN/MAX or
 * wider than the window (\ref MTB_PMBUS_SEC_MEM_WINDOW_WIDTH) is rejected the same way with
 * \ref MTB_PMBUS_ERR_SEC_BLOCK_SIZE (PMBus Part IV Section 6.4.2).
 *
 * Window addresses (0x20-0x3F) are routed through the Security HAL region callback
 * (\c mtb_pmbus_sec_region_cb_t); if it rejects the region as undefined or the
 * cursor as out of bounds, \ref MTB_PMBUS_ERR_SEC_MEM_OOB is set in \c inst->errors
 * and \ref MTB_PMBUS_STATUS_BAD_PARAM is returned.
 *
 * Manufacturer area addresses (0xD0-0xFF) are passed to \c sec_mem_mfr_cb; if it is NULL or reports
 * failure, \ref MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR is set in \c inst->errors and
 * \ref MTB_PMBUS_STATUS_BAD_PARAM is returned.
 *
 * Writes to the Security Action details (0x17, 0x18) and request (0x19) registers and to the
 * buffer regions drive the Security Action request engine (\ref group_pmbus_sec_act_macro).
 * While a Security Action is in progress, such a write is discarded,
 * \ref MTB_PMBUS_ERR_SEC_ACT_BUSY is set in \c inst->errors and
 * \ref MTB_PMBUS_STATUS_BAD_PARAM is returned (PMBus Part IV Section 7.3).
 *
 * @param inst  The pointer to the PMBus instance. Must not be NULL.
 * @param addr  Byte address within the map (0x00-0xFF).
 * @param value Byte value to store.
 * @return      \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM
 *              if \p addr is read-only, \p value is an unsupported
 *              \ref MTB_PMBUS_SEC_MEM_READ_LENGTH, the window access is out of bounds, the
 *              manufacturer area write is rejected or a Security Action is in progress.
 *
 * @note Call this from the owning command's callback, during the \ref MTB_PMBUS_CMD_WRITE_DONE
 * event, after reading the received bytes with \ref mtb_pmbus_cmd_read_data_isr().
 */
mtb_pmbus_status_t mtb_pmbus_sec_mem_write_isr(mtb_pmbus_stc_t *inst, uint8_t addr, uint8_t value);

/**
 * @brief ISR-safe: sets the firmware and configuration version published in the Security Memory
 * Map (registers 0x04 and 0x05, PMBus Part IV Section 12.1.2, Table 41).
 *
 * The least significant byte goes to 0x04 and the most significant byte to 0x05. The registers
 * are 0 after \ref mtb_pmbus_init(), which clears them: call this function after every
 * initialization. The meaning of the value and the rule that it does not decrease belong to the
 * application.
 *
 * @param inst     The pointer to the PMBus instance. Must not be NULL.
 * @param version  The firmware and configuration version.
 */
void mtb_pmbus_sec_set_fw_version_isr(mtb_pmbus_stc_t *inst, uint16_t version);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_sec_set_fw_version_isr.
 *
 * Disables the PMBus interrupt while the registers are updated, so that a host never reads the
 * two bytes from different versions.
 *
 * @param inst     The pointer to the PMBus instance. Must not be NULL.
 * @param version  The firmware and configuration version.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_IS_BUSY if a PMBus transaction
 *         is in progress; the version is not changed then.
 */
mtb_pmbus_status_t mtb_pmbus_sec_set_fw_version(mtb_pmbus_stc_t *inst, uint16_t version);

/**
 * @brief ISR-safe: reads a consecutive block from the Security Memory Map.
 *
 * The block length is validated before any byte is read. Window
 * addresses (0x20-0x3F) route through the Security HAL region callback per
 * byte, same as \ref mtb_pmbus_sec_mem_read_isr. A byte that cannot be read returns 0xFF and is
 * reported like in \ref mtb_pmbus_sec_mem_read_isr; the call still returns
 * \ref MTB_PMBUS_STATUS_SUCCESS and the block is delivered.
 *
 * If \p addr + \p length exceeds the map (0x100), the bytes up to 0xFF are read normally and the
 * rest read as 0xFF (PMBus Part II Section 19.6.2). \ref MTB_PMBUS_ERR_SEC_MEM_OOB is reported
 * (Part IV Table 3), the call still returns \ref MTB_PMBUS_STATUS_SUCCESS and the block is
 * delivered with its PEC.
 *
 * An accepted read stores \p length in \ref MTB_PMBUS_SEC_MEM_READ_LENGTH, which sets the block
 * length of the following SECURITY_AUTOINCREMENT reads (PMBus Part II Section 19.6.2). A
 * rejected read leaves \ref MTB_PMBUS_SEC_MEM_READ_LENGTH unchanged.
 *
 * @param inst      The pointer to the PMBus instance. Must not be NULL.
 * @param addr      Starting byte address within the map (0x00-0xFF).
 * @param length    Number of bytes to read; must be within
 *                  \c MTB_PMBUS_BLOCK_READ_SIZE_MIN/MAX and must not exceed the window width
 *                  (\ref MTB_PMBUS_SEC_MEM_WINDOW_WIDTH).
 * @param data_out  Output buffer receiving \p length bytes. Must not be NULL.
 * @return          \ref MTB_PMBUS_STATUS_SUCCESS on success, or
 *                  \ref MTB_PMBUS_STATUS_BAD_PARAM if \p length is out of range
 *                  (\ref MTB_PMBUS_ERR_SEC_BLOCK_SIZE).
 *
 * @note Call this from the owning command's callback, during the \ref MTB_PMBUS_CMD_WRITE_DONE
 * event once the Block Write-Block Read Process Call write phase (address + length) has been
 * received, then queue \p data_out with \ref mtb_pmbus_cmd_update_data_isr() before the read
 * phase starts.
 */
mtb_pmbus_status_t mtb_pmbus_sec_block_read_isr(mtb_pmbus_stc_t *inst,
                                                uint8_t addr, uint8_t length,
                                                uint8_t *data_out);

/**
 * @brief ISR-safe: writes a consecutive block to the Security Memory Map.
 *
 * The complete address span is validated (size, wraparound, read-only/reserved addresses and,
 * while a Security Action is in progress, the guarded addresses 0x17-0x19 and 0x20-0x3F) before
 * any byte is written, so a rejected block never partially commits. Window/manufacturer-area
 * addresses still dispatch per byte through \ref mtb_pmbus_sec_mem_write_isr. A value for
 * \ref MTB_PMBUS_SEC_MEM_READ_LENGTH that \ref mtb_pmbus_sec_mem_write_isr would reject also
 * rejects the block (\ref MTB_PMBUS_ERR_SEC_BLOCK_SIZE).
 *
 * A block that starts at a valid window low byte index but runs past the end of the buffer region
 * keeps the bytes that fit, discards the rest and raises no error (PMBus Part IV Section 6.4.3).
 * An invalid index or an undefined region is rejected with \ref MTB_PMBUS_ERR_SEC_MEM_OOB.
 *
 * @param inst    The pointer to the PMBus instance. Must not be NULL.
 * @param addr    Starting byte address within the map (0x00-0xFF).
 * @param length  Number of data bytes to write, not counting the address byte. The SMBus block
 *                length \p length + 1 must be within \c MTB_PMBUS_BLOCK_WRITE_SIZE_MIN/MAX.
 * @param data    Buffer of \p length bytes to write. Must not be NULL.
 * @return        \ref MTB_PMBUS_STATUS_SUCCESS on success, or
 *                \ref MTB_PMBUS_STATUS_BAD_PARAM on size/address-range
 *                rejection (\ref MTB_PMBUS_ERR_SEC_BLOCK_SIZE,
 *                \ref MTB_PMBUS_ERR_SEC_MEM_OOB) or a read-only/window
 *                write failure (\ref MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR).
 *
 * @note Call this from the owning command's callback, during the \ref MTB_PMBUS_CMD_WRITE_DONE
 * event for a genuine Block Write (not a Process Call read-setup — use
 * \ref mtb_pmbus_cmd_process_call_wr_done() to tell the two apart), after reading the received
 * bytes with \ref mtb_pmbus_cmd_read_data_isr().
 */
mtb_pmbus_status_t mtb_pmbus_sec_block_write_isr(mtb_pmbus_stc_t *inst, uint8_t addr,
                                                 uint8_t length, const uint8_t *data);

/**
 * @brief ISR-safe: performs one SECURITY_AUTOINCREMENT block write into the buffer window.
 *
 * Writes \p length bytes through the 0x20-0x3F data window to the buffer region selected by
 * \ref MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET, starting at the 24-bit cursor stored at
 * \ref MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE, then advances the cursor by \p length (modulo
 * 2^24). Bytes go through the same window path as SECURITY_BYTE / SECURITY_BLOCK window
 * writes (Security HAL region callback \c mtb_pmbus_sec_region_cb_t, one byte per call).
 * No Security Memory Map control register (0x17-0x19) is touched.
 *
 * Rejection and out-of-bounds handling follow PMBus Part IV Section 6.4:
 * - A Security Action is in progress: \ref MTB_PMBUS_ERR_SEC_ACT_BUSY is set, nothing is written
 *   and the cursor is unchanged (Part IV Section 7.3).
 * - \p length outside \c MTB_PMBUS_BLOCK_WRITE_SIZE_MIN/MAX or wider than the window
 *   (\ref MTB_PMBUS_SEC_MEM_WINDOW_WIDTH): \ref MTB_PMBUS_ERR_SEC_BLOCK_SIZE is set, nothing
 *   is written and the cursor is unchanged.
 * - The first byte is rejected by the region callback (undefined region or invalid cursor):
 *   \ref MTB_PMBUS_ERR_SEC_MEM_OOB is set, nothing is written and the cursor is unchanged.
 * - A later byte is rejected (the block runs past the end of the region): the remaining
 *   bytes are discarded without an error, the bytes before it stay committed, and the
 *   cursor still advances by \p length.
 *
 * @param inst    The pointer to the PMBus instance. Must not be NULL.
 * @param length  Number of data bytes in the block (the SMBus block count).
 * @param data    Buffer of \p length bytes to write. Must not be NULL.
 * @return        \ref MTB_PMBUS_STATUS_SUCCESS if the block was accepted, or
 *                \ref MTB_PMBUS_STATUS_BAD_PARAM on a size or first-byte rejection.
 *
 * @note Call this from the SECURITY_AUTOINCREMENT callback during the
 * \ref MTB_PMBUS_CMD_WRITE_DONE event, after reading the received bytes with
 * \ref mtb_pmbus_cmd_read_data_isr(). The event fires only after the mandatory PEC has been
 * verified, so a transaction with a bad or missing PEC never reaches this function.
 */
mtb_pmbus_status_t mtb_pmbus_sec_autoinc_write_isr(mtb_pmbus_stc_t *inst, uint8_t length,
                                                   const uint8_t *data);

/**
 * @brief ISR-safe: performs one SECURITY_AUTOINCREMENT block read from the buffer window.
 *
 * Reads N bytes, where N is the value held in \ref MTB_PMBUS_SEC_MEM_READ_LENGTH, through the
 * 0x20-0x3F data window from the buffer region selected by
 * \ref MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET, starting at the 24-bit cursor stored at
 * \ref MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE, then advances the cursor by N (modulo 2^24).
 * A byte the region callback cannot provide (undefined region, or cursor past the end of the
 * region) reads as 0xFF and \ref MTB_PMBUS_ERR_SEC_MEM_OOB is reported at the end of the
 * transfer, same as \ref mtb_pmbus_sec_mem_read_isr; the call still returns
 * \ref MTB_PMBUS_STATUS_SUCCESS and the block is delivered.
 *
 * If N is outside \c MTB_PMBUS_BLOCK_READ_SIZE_MIN/MAX or wider than the window
 * (\ref MTB_PMBUS_SEC_MEM_WINDOW_WIDTH), \ref MTB_PMBUS_ERR_SEC_BLOCK_SIZE is set, no data
 * is produced, \p length_out is set to 0 and the cursor is unchanged. The controller then reads
 * 0xFF for every byte and no valid byte count or PEC (PMBus Part IV Table 3). Writes and
 * SECURITY_BLOCK reads only store a supported value in \ref MTB_PMBUS_SEC_MEM_READ_LENGTH, so N
 * can be invalid only while it has not been programmed yet (it is 0 after \ref mtb_pmbus_init()).
 *
 * Table 3 also requires the application to report the rejection in STATUS_CML (bit 6, Invalid
 * or Unsupported Data); the cause is delivered through \c errors_callback.
 *
 * @param inst        The pointer to the PMBus instance. Must not be NULL.
 * @param data_out    Output buffer receiving up to \c MTB_PMBUS_BLOCK_READ_SIZE_MAX bytes.
 *                    Must not be NULL.
 * @param length_out  Receives the number of bytes written to \p data_out. Must not be NULL.
 * @return            \ref MTB_PMBUS_STATUS_SUCCESS on success, or
 *                    \ref MTB_PMBUS_STATUS_BAD_PARAM if N is invalid.
 *
 * @note Call this from the SECURITY_AUTOINCREMENT callback during the
 * \ref MTB_PMBUS_CMD_READ_REQ event, then queue the result with
 * \ref mtb_pmbus_cmd_update_data_isr() using \p length_out as the size, also on failure (size 0),
 * so no stale data from an earlier transfer is returned. The cursor advances when the
 * response is prepared; if the PRoT detects a PEC error in the response it must re-write the
 * window low byte index (PMBus Part IV Section 6.4.1).
 */
mtb_pmbus_status_t mtb_pmbus_sec_autoinc_read_isr(mtb_pmbus_stc_t *inst, uint8_t *data_out,
                                                  uint8_t *length_out);

/**
 * @brief ISR-safe: returns the current READ_NONCE value (Part II Section 19.4).
 *
 * The Middleware generates the nonce itself with the Security HAL \c nonce_cb: at
 * \ref mtb_pmbus_init() and again after every \ref mtb_pmbus_nonce_consume_isr(). Values that are
 * all 0x00 or all 0xFF are never published (Section 19.4.5). If no valid nonce is available (for
 * example \c nonce_cb failed), one new attempt is made here, that is one \c nonce_cb call, and if
 * it fails again the function returns 0 ("Nonce Not Ready", Section 19.4.6).
 * A valid nonce is returned without calling \c nonce_cb. The call runs in the
 * caller's ISR context, so \c nonce_cb must return quickly (see \ref mtb_pmbus_sec_nonce_cb_t).
 *
 * With dynamic passkeys (\ref mtb_pmbus_sec_hal_t::dyn_passkey_cb set) this function never calls
 * \c nonce_cb: \ref mtb_pmbus_passkey_dyn_process generates the nonce together with its dynamic
 * passkey, and the function returns 0 until both are ready.
 *
 * Reading does not consume the nonce. Section 19.4.3 invalidates it only when another command uses
 * it; the application reports that with \ref mtb_pmbus_nonce_consume_isr.
 *
 * @param inst       The pointer to the PMBus instance. Must not be NULL.
 * @param nonce_out  Output buffer of at least \ref MTB_PMBUS_NONCE_SIZE bytes. Must not be NULL.
 * @return           Number of nonce bytes written to \p nonce_out (\ref MTB_PMBUS_NONCE_SIZE), or 0
 *                   if no valid nonce is available.
 *
 * @note Call this from the READ_NONCE callback during the \ref MTB_PMBUS_CMD_READ_REQ event, then
 * queue the result with \ref mtb_pmbus_cmd_update_data_isr() using the returned value as the size,
 * also when it is 0: the response is then a Block Read with Block Size 0x00, one of the three valid
 * "Invalid NONCE" responses of Section 19.4.6. The same function gives a PASSKEY or manufacturer
 * command callback the nonce to hash.
 */
uint8_t mtb_pmbus_get_nonce_isr(mtb_pmbus_stc_t *inst, uint8_t *nonce_out);

/**
 * @brief ISR-safe: marks the current READ_NONCE value as used and generates a new one.
 *
 * Call it when a command has used the nonce (Part II Section 19.4.3), for example a PASSKEY write
 * checked against a dynamic passkey, or a manufacturer specific command. The old value is erased
 * before the Security HAL \c nonce_cb is called once for the new one. If that call fails or returns
 * an invalid value, the next \ref mtb_pmbus_get_nonce_isr makes a new attempt. The call runs in the
 * caller's ISR context, so \c nonce_cb must return quickly (see
 * \ref mtb_pmbus_sec_nonce_cb_t).
 *
 * With dynamic passkeys (\ref mtb_pmbus_sec_hal_t::dyn_passkey_cb set) the function only
 * invalidates the nonce and its dynamic passkey and no callback runs in the ISR;
 * \ref mtb_pmbus_passkey_dyn_process prepares the new ones. The Middleware does that itself after a
 * PASSKEY comparison, so the application calls this function only for other commands that use the
 * nonce.
 *
 * @param inst  The pointer to the PMBus instance. Must not be NULL.
 */
void mtb_pmbus_nonce_consume_isr(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U)) || \
    defined(MTB_PMBUS_DOXYGEN)
/**
 * @brief Prepares the nonce and the dynamic passkey of the instance (Part II Section 19.3.10).
 *
 * Call it repeatedly from the main loop (not from an ISR) of an instance with
 * \ref mtb_pmbus_sec_hal_t::dyn_passkey_cb set. It does nothing while nothing is pending. After
 * \ref mtb_pmbus_init(), after every use of the nonce and after the passkey changed, it
 * - generates a nonce with the Security HAL \c nonce_cb (invalid values, Section 19.4.5, are
 *   rejected),
 * - lets \c dyn_passkey_cb calculate the dynamic passkey that matches it,
 * - publishes both together.
 * The PMBus ISR only compares the received PASSKEY value with the published dynamic passkey, so
 * no \c nonce_cb or hash runs in the ISR and SCL is not stretched. The PMBus interrupt is disabled
 * for the copy of the two values only. Until the nonce is published, READ_NONCE answers "Nonce
 * Not Ready" (Section 19.4.6) and a PASSKEY write in the Locked state does not match.
 * A result that became outdated while the callbacks ran (the nonce was used meanwhile) is
 * discarded and the next call prepares it again.
 *
 * @param inst  The pointer to the PMBus instance. Must not be NULL.
 * @return      \c true when the nonce and the dynamic passkey are published (or the instance does
 *              not use dynamic passkeys), \c false when a callback failed or the result was
 *              outdated: call the function again.
 */
bool mtb_pmbus_passkey_dyn_process(mtb_pmbus_stc_t *inst);
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */

/**
 * @brief Checks that the application-supplied Security HAL provides every callback
 * mandated by the compiled Security Level.
 *
 * Validates \c inst->cfg->sec_hal is non-NULL, that every callback required at
 * \ref MTB_PMBUS_SEC_LEVEL 1 is non-NULL and that \ref mtb_pmbus_sec_hal_t::attest_algo_sets is a
 * non-empty subset of \ref MTB_PMBUS_ATTEST_SETS_VALID_MASK. The optional \c sec_mem_mfr_cb,
 * \c act_state_cb and \c act_mfr_cb fields are never checked. When \c dyn_passkey_cb is set, it
 * also checks that \ref MTB_PMBUS_DYN_PASSKEY_SIZE does not exceed the longest PASSKEY block
 * (the larger of \ref MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN and the PASSKEY \c data_size).
 *
 * @param inst The pointer to the PMBus instance.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS if the Security HAL configuration is valid,
 *         \ref MTB_PMBUS_STATUS_BAD_PARAM if \p inst is NULL, \c sec_hal is NULL,
 *         any required callback is NULL, \c attest_algo_sets is 0 or has reserved bits set, or
 *         \ref MTB_PMBUS_DYN_PASSKEY_SIZE is larger than the longest PASSKEY block.
 */
mtb_pmbus_status_t mtb_pmbus_sec_hal_check(const mtb_pmbus_stc_t *inst);

/**
 * @brief Returns the Security Action status (Security Memory Map address 0x15, PMBus Part IV
 * Table 12).
 *
 * @param inst The pointer to the PMBus instance. Must not be NULL.
 * @return One of the \c MTB_PMBUS_SEC_ACT_STATUS_* values or a manufacturer defined code.
 *
 * @note Thread-safe: a single byte is read.
 */
uint8_t mtb_pmbus_sec_act_get_status(const mtb_pmbus_stc_t *inst);

/**
 * @brief ISR-safe: completes the Security Action that is in progress.
 *
 * Use it to finish an action that was left running (a manufacturer handler returned
 * \ref MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS) or to stop an action that hangs: the application's
 * watchdog calls it with \ref MTB_PMBUS_SEC_ACT_STATUS_WATCHDOG_TIMEOUT (PMBus Part IV
 * Section 7.3). The action status is set to \p status, the engine accepts the next request
 * sequence and \c act_state_cb is called with \c in_progress false.
 *
 * The application must not complete an action twice: once the watchdog has ended an action, the
 * handler that was running must be abandoned, otherwise its late completion would end the next
 * action.
 *
 * A running attestation (Security Action 0x00) accepts only failure statuses here, for example the
 * watchdog status: a success needs the MAC and ends with \ref mtb_pmbus_sec_attest_complete_isr.
 *
 * A running PSK0 provisioning (Security Action 0x05, \ref mtb_pmbus_sec_psk0_provision_cb_t) ends
 * here. It accepts \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED or a failure status, no manufacturer
 * success code. Succeeded sets the RAM latch that blocks a second provisioning until the next
 * \ref mtb_pmbus_init(); the persistent lock is the job of the application.
 *
 * @param inst    The pointer to the PMBus instance. Must not be NULL.
 * @param status  The final status: \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED, a manufacturer
 *                defined code or a failure code from Part IV Table 12. \ref
 *                MTB_PMBUS_SEC_ACT_STATUS_IDLE and \ref MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS are
 *                not accepted.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM if no Security Action
 *         is in progress, \p status is not a final status, or \p status is a success status
 *         that the running action does not accept (an attestation needs the MAC, a PSK0
 *         provisioning accepts only Succeeded).
 */
mtb_pmbus_status_t mtb_pmbus_sec_act_complete_isr(mtb_pmbus_stc_t *inst, uint8_t status);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_sec_act_complete_isr.
 *
 * Disables the PMBus interrupt while the engine state is updated.
 *
 * @param inst    The pointer to the PMBus instance. Must not be NULL.
 * @param status  The final status, see \ref mtb_pmbus_sec_act_complete_isr.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM.
 */
mtb_pmbus_status_t mtb_pmbus_sec_act_complete(mtb_pmbus_stc_t *inst, uint8_t status);

/**
 * @brief Writes the Keyed Hash A input X of the attestation key derivation (Part IV Table 23).
 *
 * X = 0001h + \ref MTB_PMBUS_ATTEST_KDF_LABEL + 00h + nonce + 0100h, the counter, the label, the
 * separator, the context (nonce) and L = 256 bit, most significant byte first. The ephemeral key of
 * the sets 0 and 4 is mk = HMAC-SHA-256(PSK, X). The Middleware contains no cryptography; the
 * function only arranges bytes.
 *
 * @param nonce  The nonce, \ref MTB_PMBUS_ATTEST_NONCE_SIZE bytes. Must not be NULL.
 * @param x_out  Output buffer of \ref MTB_PMBUS_ATTEST_KDF_INPUT_A_SIZE bytes. Must not be NULL.
 */
void mtb_pmbus_sec_attest_kdf_input_a(const uint8_t *nonce, uint8_t *x_out);

/**
 * @brief ISR-safe: ends the attestation that is in progress (Security Action 0x00).
 *
 * Call it from the \ref mtb_pmbus_sec_attest_cb_t callback or later. With
 * \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED the MAC is written to buffer region 0 at address 0 and
 * the action status becomes Succeeded. With a failure status nothing is written. The MAC length of
 * the sets 0 to 7 is checked: 16 bytes for Keyed Hash B (sets 1 and 5), otherwise 32 bytes (Part IV
 * Table 24). The sets 20 to 23 accept up to \ref MTB_PMBUS_ATTEST_MAC_MAX_SIZE bytes.
 *
 * @param inst     The pointer to the PMBus instance. Must not be NULL.
 * @param status   \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED or a failure status of Part IV Table 12.
 * @param mac      The MAC, used with Succeeded only.
 * @param mac_len  Length of \p mac in bytes, used with Succeeded only.
 * @return \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM. With no attestation in
 *         progress or a \p status that is not final, BAD_PARAM is returned and nothing changes.
 * With
 *         \ref MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED and a missing MAC, a wrong MAC length or a
 * failing
 *         region 0 write, the action ends with \ref MTB_PMBUS_SEC_ACT_STATUS_FAILED and BAD_PARAM
 *         is returned.
 */
mtb_pmbus_status_t mtb_pmbus_sec_attest_complete_isr(mtb_pmbus_stc_t *inst, uint8_t status,
                                                     const uint8_t *mac, uint8_t mac_len);

/**
 * @brief Thread-safe variant of \ref mtb_pmbus_sec_attest_complete_isr.
 *
 * Disables the PMBus interrupt while the engine state and region 0 are updated.
 *
 * @param inst     The pointer to the PMBus instance. Must not be NULL.
 * @param status   See \ref mtb_pmbus_sec_attest_complete_isr.
 * @param mac      See \ref mtb_pmbus_sec_attest_complete_isr.
 * @param mac_len  See \ref mtb_pmbus_sec_attest_complete_isr.
 * @return See \ref mtb_pmbus_sec_attest_complete_isr.
 */
mtb_pmbus_status_t mtb_pmbus_sec_attest_complete(mtb_pmbus_stc_t *inst, uint8_t status,
                                                 const uint8_t *mac, uint8_t mac_len);
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) &&
       defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U)) || defined(MTB_PMBUS_DOXYGEN) */

/** \} group_pmbus_sec_func */

#ifdef __cplusplus
}
#endif
#endif /* MTB_PMBUS_TRGT_H */
