/***************************************************************************//**
* \file mtb_pmbus_trgt_int.h
* \version 1.0
*
* Provides internal definition for PMBUS Target.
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

#ifndef MTB_PMBUS_TRGT_INT_H
#define MTB_PMBUS_TRGT_INT_H

#include "mtb_pmbus.h"
#include "mtb_pmbus_trgt_cmd_conf.h"
#include <string.h>

/* The Target Address is matched in the first time */
#define MTB_PMBUS_STATE_TARGET_ADDR_MATCH_1     (0x01U)
/* The Target Address is matched in the second time. The transfer direction is changed */
#define MTB_PMBUS_STATE_TARGET_ADDR_MATCH_2     (0x02U)
/* The Received byte protocol is initiated by Controller */
#define MTB_PMBUS_STATE_RECEIVED_BYTE_PROT      (0x04U)
/* The received command is matched */
#define MTB_PMBUS_STATE_CMD_MATCH               (0x08U)
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
/* The received command is extended command */
#define MTB_PMUBS_STATE_CMD_MATCH_EXT           (0x10U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
/* The Target Address has not matched before repeated start. Only for SMBus mode */
#define MTB_PMBUS_STATE_TARGET_ADDR_NOT_MATCH   (0x20U)
/* Write direction */
#define MTB_PMBUS_STATE_DIR_WR                  (0x40U)
/* Read direction */
#define MTB_PMBUS_STATE_DIR_RD                  (0x80U)
/* The count byte is received */
#define MTB_PMBUS_STATE_GOT_BYTE_COUNT          (0x100U)
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
/* The PEC byte is sent or received */
#define MTB_PMBUS_STATE_PEC_IS_EXECUTED         (0x200U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
/* Implemented command is received */
#define MTB_PMBUS_STATE_IMPL_CMD                (0x400U)
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
#if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)
/* The Alert Response Address is received */
#define MTB_PMBUS_STATE_ALERT_RESP_ADDR         (0x800U)
#endif /* #if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
/* Zone Write */
#define MTB_PMBUS_STATE_ZONE_WRITE              (0x1000U)
/* Zone Read */
#define MTB_PMBUS_STATE_ZONE_READ               (0x2000U)
/* Zone Read Status */
#define MTB_PMBUS_STATE_ZONE_READ_STATUS        (0x4000U)
/* Zone Read Command */
#define MTB_PMBUS_STATE_ZONE_READ_CMD           (0x8000U)
/* Zone Response type */
#define MTB_PMBUS_STATE_ZONE_RESP_CONTINUE      (0x10000U)
/* Zone Read Retry Response after arbitration lost */
#define MTB_PMBUS_STATE_ZONE_RETRY_RESP         (0x20000U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
#if defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)
/* The General Call address is received */
#define MTB_PMBUS_STATE_GENERAL_CALL_ADDR       (0x40000U)
#endif /* #if defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U) */
/* The command should be ignored */
#define MTB_PMBUS_CMD_IS_IGNORED                (0x80000U)
/* The PAGE_PLUS command is received */
#define MTB_PMBUS_STATE_PAGE_PLUS_CMD           (0x100000U)
/* The P2_PLUS command is received */
#define MTB_PMBUS_STATE_P2_PLUS_CMD             (0x200000U)
#if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U))
/* The Host Notify transaction is started */
#define MTB_PMBUS_STATE_HOST_NOTIFY             (0x400000U)
#endif /* #if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) */

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
#define MTB_PMBUS_CMD_CODE_EXT                  (0xFEU)
#define MTB_PMBUS_CMD_EXT_POS                   (8U)
#define MTB_PMBUS_CMD_EXT_MASK                  (0x000000FFU)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
/* Fixed position of each compiled-in pre-implemented command in pre_impl_cmd_table */
#define MTB_PMBUS_IMPL_SLOT_REVISION            (0U)
#define MTB_PMBUS_IMPL_SLOT_CAPABILITY          (MTB_PMBUS_IMPL_SLOT_REVISION + MTB_PMBUS_IMPL_CMD_REVISION)
#define MTB_PMBUS_IMPL_SLOT_QUERY               (MTB_PMBUS_IMPL_SLOT_CAPABILITY + MTB_PMBUS_IMPL_CMD_CAPABILITY)
#define MTB_PMBUS_IMPL_SLOT_PAGE                (MTB_PMBUS_IMPL_SLOT_QUERY + MTB_PMBUS_IMPL_CMD_QUERY)
#define MTB_PMBUS_IMPL_SLOT_PHASE               (MTB_PMBUS_IMPL_SLOT_PAGE + MTB_PMBUS_IMPL_CMD_PAGE)
#define MTB_PMBUS_IMPL_SLOT_ZONE_CONFIG         (MTB_PMBUS_IMPL_SLOT_PHASE + MTB_PMBUS_IMPL_CMD_PHASE)
#define MTB_PMBUS_IMPL_SLOT_ZONE_ACTIVE         (MTB_PMBUS_IMPL_SLOT_ZONE_CONFIG + MTB_PMBUS_IMPL_CMD_ZONE_CONFIG)
#define MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_WRITE     (MTB_PMBUS_IMPL_SLOT_ZONE_ACTIVE + MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE)
#define MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_READ      \
    (MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_WRITE + MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE)
#define MTB_PMBUS_IMPL_SLOT_P2_PLUS_WRITE       (MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_READ + MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ)
#define MTB_PMBUS_IMPL_SLOT_P2_PLUS_READ        (MTB_PMBUS_IMPL_SLOT_P2_PLUS_WRITE + MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE)
#define MTB_PMBUS_IMPL_SLOT_SMBALERT_MASK       (MTB_PMBUS_IMPL_SLOT_P2_PLUS_READ + MTB_PMBUS_IMPL_CMD_P2_PLUS_READ)
/* The command code is not a compiled-in pre-implemented command */
#define MTB_PMBUS_IMPL_SLOT_NONE                (0xFFU)
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

#define MTB_PMBUS_CMD_BLOCK_EXTRA_BYTE          (1U)
/* The value for extra bytes requested by Controller */
#define MTB_PMBUS_EXTRA_BYTE_VAL                (0xFFU)
/* Saturation value of the filler byte counter (mtb_pmbus_stc_t::tx_filler_cnt) */
#define MTB_PMBUS_TX_FILLER_CNT_MAX             (0xFFU)

/* Number of bits in a byte and the mask of one byte */
#define MTB_PMBUS_BITS_IN_BYTE                  (8U)
#define MTB_PMBUS_BYTE_MASK                     (0xFFU)

#define MTB_PMBUS_CMD_FLAG_IS_PRESENT           (0x1U)
#define MTB_PMBUS_CMD_FLAG_IS_ENABLED           (0x2U)
#define MTB_PMBUS_CMD_FLAG_IS_TRANSMITTED       (0x4U)
/* The command is protected against write operation */
#define MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED      (0x8U)
#define MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE        (0x10U)
/* The process call response is paused */
#define MTB_PMBUS_CMD_FLAG_IS_PAUSED            (0x20U)
/* The command callback does not receive MTB_PMBUS_CMD_WRITE_BYTE */
#define MTB_PMBUS_CMD_FLAG_NO_WR_BYTE_EVT       (0x40U)

/* The maximum number of pages */
#define MTB_PMBUS_PAGE_MAX_NUM                  (0x20U)
#define MTB_PMBUS_PAGE_ALL                      (0xFFU)
/* The maximum number of phases */
#define MTB_PMBUS_PHASE_MAX_NUM                 (0x80U)
#define MTB_PMBUS_PHASE_ALL                     (0xFFU)

/* All Zones */
#define MTB_PMBUS_ZONE_ALL                      (0xFFU)
/* No Zones */
#define MTB_PMBUS_ZONE_NONE                     (0xFEU)

/* Zone Status Bits */
#define MTB_PMBUS_ZONE_AR_MASK                  (0x80U)
#define MTB_PMBUS_ZONE_AR_POS                   (7U)
#define MTB_PMBUS_ZONE_ST_MASK                  (0x40U)
#define MTB_PMBUS_ZONE_ST_POS                   (6U)
#define MTB_PMBUS_ZONE_DI_MASK                  (0x20U)
#define MTB_PMBUS_ZONE_DI_POS                   (5U)
#define MTB_PMBUS_ZONE_DS_MASK                  (0x10U)
#define MTB_PMBUS_ZONE_DS_POS                   (4U)

/* Mask for received address - clear R/W bit */
#define MTB_PMBUS_ADDR_MASK                     (0xFEU)
#if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)
/* Alert Response Address (0x0C) with one shifted bit of W/R */
#define MTB_PMBUS_ALERT_RESPONSE_ADDR           (0x18U)
#endif /* #if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
/* Zone Read Address (0x28) with one shifted bit of W/R */
#define MTB_PMBUS_ZONE_READ_ADDR                (0x50U)
/* Zone Write Address (0x37) with one shifted bit of W/R */
#define MTB_PMBUS_ZONE_WRITE_ADDR               (0x6EU)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

#if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)
/* Value for 1.4 PMBus revision */
#define MTB_PMBUS_REV_1_4_BITS                  (0x5U)
/* Value for 1.5 PMBus revision */
#define MTB_PMBUS_REV_1_5_BITS                  (0x6U)
/* Shift between revision of PMBus Spec Part 1 and Part 2 */
#define MTB_PMBUS_REV_SHIFT                     (4U)
/* The 1.4 PMBus revision returned by REVISION command */
#define MTB_PMBUS_REV_1_4                       \
    (MTB_PMBUS_REV_1_4_BITS | (MTB_PMBUS_REV_1_4_BITS << MTB_PMBUS_REV_SHIFT))
/* The 1.5 PMBus revision returned by REVISION command */
#define MTB_PMBUS_REV_1_5                       \
    (MTB_PMBUS_REV_1_5_BITS | (MTB_PMBUS_REV_1_5_BITS << MTB_PMBUS_REV_SHIFT))
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)
#define MTB_PMBUS_CAPABILITY_PEC_POS            (7U)
#define MTB_PMBUS_CAPABILITY_SPEED_POS          (5U) /* 2 bits wide */
#define MTB_PMBUS_CAPABILITY_SMBALERT_POS       (4U)
#define MTB_PMBUS_CAPABILITY_FORMAT_POS         (3U)
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U)
#define MTB_PMBUS_QUERY_CMD_SUP_POS             (7U)
#define MTB_PMBUS_QUERY_CMD_SUP_WR_POS          (6U)
#define MTB_PMBUS_QUERY_CMD_SUP_RD_POS          (5U)
#define MTB_PMBUS_QUERY_CMD_FORMAT_POS          (2U) /* 3 bits wide */
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U) */

#if (defined (MTB_PMBUS_ENABLE_TIMEOUT) && (MTB_PMBUS_ENABLE_TIMEOUT == 1U))
void mtb_pmbus_handle_timeout(mtb_pmbus_stc_t *inst);
#endif /* #if (defined (MTB_PMBUS_ENABLE_TIMEOUT) && (MTB_PMBUS_ENABLE_TIMEOUT == 1U)) */

#if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U))
bool mtb_pmbus_handle_gen_call(mtb_pmbus_stc_t *inst);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)) */
bool mtb_pmbus_handle_addr(mtb_pmbus_stc_t *inst, uint8_t addr);
bool mtb_pmbus_handle_rx(mtb_pmbus_stc_t *inst, uint8_t byte);
void mtb_pmbus_handle_tx(mtb_pmbus_stc_t *inst, uint8_t **data_ptr, uint16_t *size);
void mtb_pmbus_handle_restart(mtb_pmbus_stc_t *inst);
void mtb_pmbus_handle_stop(mtb_pmbus_stc_t *inst);
void mtb_pmbus_handle_arb_lost(mtb_pmbus_stc_t *inst);
void mtb_pmbus_handle_bus_error(mtb_pmbus_stc_t *inst);

void mtb_pmbus_int_cmd_handle_tx(mtb_pmbus_stc_t *inst);

void mtb_pmbus_hal_init(mtb_pmbus_stc_t *inst);
#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined (MTB_PMBUS_DOXYGEN)
void mtb_pmbus_hal_smbalert_set(mtb_pmbus_stc_t *inst);
void mtb_pmbus_hal_smbalert_clear(mtb_pmbus_stc_t *inst);
#if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U))
/* Find the pre-populated table slot for status_cmd_code. Returns NULL if status_cmd_code is
 * not one of the standard or application-configured manufacturer-specific STATUS_x command
 * codes SMBALERT_MASK supports (the table is never grown at runtime). */
mtb_pmbus_smbalert_mask_entry_t* mtb_pmbus_int_smbalert_mask_find_slot(mtb_pmbus_stc_t *inst,
                                                                       uint8_t status_cmd_code);
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)) */
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined
       (MTB_PMBUS_DOXYGEN) */
bool mtb_pmbus_hal_is_tx_cmpl(mtb_pmbus_stc_t *inst);
uint32_t mtb_pmbus_hal_get_tx_pending(mtb_pmbus_stc_t *inst);
#if defined(MTB_PMBUS_ENABLE_CONFIG_CHECK) && (MTB_PMBUS_ENABLE_CONFIG_CHECK != 0U)
bool mtb_pmbus_hal_check_hw_cfg(const mtb_pmbus_stc_config_t *cfg);
#endif /* #if defined(MTB_PMBUS_ENABLE_CONFIG_CHECK) && (MTB_PMBUS_ENABLE_CONFIG_CHECK != 0U) */
#if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U))
void mtb_pmbus_handle_hnp(mtb_pmbus_stc_t *inst, mtb_pmbus_host_notify_events_t event);
bool mtb_pmbus_hal_hnp_write(mtb_pmbus_stc_t *inst, uint8_t target_addr, uint32_t data);
void mtb_pmbus_hal_hnp_abort(mtb_pmbus_stc_t *inst);
#endif /* #if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) */
bool mtb_pmbus_hal_pause_tx(mtb_pmbus_stc_t *inst);
bool mtb_pmbus_hal_resume_tx(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
/** Returns true for the only command that stays writable at every WRITE_PROTECT level:
   WRITE_PROTECT
 *  itself (PMBus Part II Table 6), so that a protected device can always be released.
 * ACCESS_CONTROL
 *  and PASSKEY are protected like any other command (Part II 19.1). */
__STATIC_INLINE bool mtb_pmbus_int_is_wp_exempt(uint8_t cmd_code)
{
    return (cmd_code == MTB_PMBUS_WRITE_PROTECT_CMD_CODE);
}


/** Returns true for a WRITE_PROTECT value that Part II Table 6 defines and the Middleware supports.
   The
 *  manufacturer specified values 01h-03h and every other value are unsupported data (Part II
 *  10.9.3). */
__STATIC_INLINE bool mtb_pmbus_int_wp_value_is_valid(uint8_t value)
{
    return ((value == MTB_PMBUS_WP_VAL_NO_PROTECTION) || (value == MTB_PMBUS_WP_VAL_PROTECT_VOLATILE) ||
            (value == MTB_PMBUS_WP_VAL_PROTECT_IMMEDIATE) || (value == MTB_PMBUS_WP_VAL_PROTECT_ALL));
}
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
/* Pre-implemented command codes that WRITE_PROTECT does not apply to */
#define MTB_PMBUS_PAGE_PLUS_WRITE_CMD_CODE      (0x05U)
#define MTB_PMBUS_P2_PLUS_WRITE_CMD_CODE        (0x09U)
#define MTB_PMBUS_QUERY_CMD_CODE                (0x1AU)

/* Secure Device Application Profile 10.1: bits [5], [4] and [3] of every Access Control Byte */
#define MTB_PMBUS_ACL_PROFILE_FIXED_BITS        (0x38U)
/* Access Control Byte of STORE_* and RESTORE_* (command codes 0x11-0x18): bits [7], [5], [4], [3],
   [1], [0].
 * Profile 1.1 section 10.1 prints 0011_101x for these groups, with bit [7] = 0. The same bullet
 * requires all
 * write accesses to be permanently disabled, and Part II 19.2.6.1 says that bit [7] blocks
 * STORE_DEFAULT_ALL.
 * So bit [7] is set; the printed literal is treated as an erratum (CMNMW-5774, Q-3). */
#define MTB_PMBUS_ACL_PROFILE_NVM_CMD_BYTE      (0xBBU)
#define MTB_PMBUS_STORE_RESTORE_FIRST_CODE      (0x11U)
#define MTB_PMBUS_STORE_RESTORE_LAST_CODE       (0x18U)

/** ACL Write Once [2]: after a successful write of the active command sets Write Access [7] and the
 *  IS_WR_PROTECTED flag. Used for user, extended and pre-implemented commands. Call in ISR context.
 * */
void mtb_pmbus_int_acl_write_once_isr(mtb_pmbus_stc_t *inst);

/** Results of the comparison of a PASSKEY write that the Middleware makes (\c passkey_rx_result) */
#define MTB_PMBUS_PASSKEY_RX_NONE               (0U)
/** The value equals the passkey */
#define MTB_PMBUS_PASSKEY_RX_MATCH              (1U)
/** The value does not match and all its bytes are 0x00 */
#define MTB_PMBUS_PASSKEY_RX_ZERO               (2U)
/** The value does not match and is not all-zero */
#define MTB_PMBUS_PASSKEY_RX_MISMATCH           (3U)

/** The command callback decides: the state is not compared by the Middleware */
#define MTB_PMBUS_PASSKEY_DECISION_NONE         (0U)
/** The last PASSKEY data byte is ACKed */
#define MTB_PMBUS_PASSKEY_DECISION_ACK          (1U)
/** The last PASSKEY data byte is NACKed */
#define MTB_PMBUS_PASSKEY_DECISION_NACK         (2U)

/** Called in the PMBus ISR when the last data byte of a PASSKEY write was stored in \c int_buff.
 *  Where the Middleware compares the value itself (dynamic passkey in the state Locked or in
 *  SetNotLocked after an unlock step; static passkey in SetNotLocked when
 *  \ref mtb_pmbus_stc_config_t::passkey_match_cb is set) it records the result in
 *  \c passkey_rx_result.
 *  Returns \ref MTB_PMBUS_PASSKEY_DECISION_NACK when the last data byte must be NACKed
 * (SetNotLocked:
 *  neither all-zero nor a match, Part II 19.3.4 item 2), \ref MTB_PMBUS_PASSKEY_DECISION_ACK for
 * the
 *  other comparisons and \ref MTB_PMBUS_PASSKEY_DECISION_NONE when the Middleware does not compare
 *  in the state and the command callback decides. */
uint8_t mtb_pmbus_int_passkey_last_byte_isr(mtb_pmbus_stc_t *inst);
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
/** Returns true if \p addr is a read-only or reserved Security Memory Map address
 *  (0x00-0x16 or 0x40-0xCF). Pure function; safe to call from ISR context. */
__STATIC_INLINE bool mtb_pmbus_int_sec_mem_addr_is_ro(uint8_t addr)
{
    bool result;

    if (addr <= MTB_PMBUS_SEC_MEM_RO_AREA_END)
    {
        result = true;
    }
    else if (addr >= MTB_PMBUS_SEC_MEM_MFR_BASE)
    {
        result = false;
    }
    else if (addr >= MTB_PMBUS_SEC_MEM_RESERVED_BASE)
    {
        result = true;
    }
    else
    {
        result = false; /* 0x17-0x3F: Security Action/window control area, RW */
    }

    return result;
}


/** Publishes the read-only Security Memory Map fields from compile-time / build
 *  configuration. Called once from mtb_pmbus_init() before the HAL IRQ is enabled. */
void mtb_pmbus_int_sec_mem_init(mtb_pmbus_stc_t *inst);

/** Sets the Security Action status register (0x15). Single-writer path of the Security Action
 *  engine. */
void mtb_pmbus_int_sec_mem_status_set(mtb_pmbus_stc_t *inst, uint8_t status);

/** Maximum Security HAL \c nonce_cb calls to obtain the first READ_NONCE value in
 *  mtb_pmbus_init(), which runs before the PMBus interrupt is enabled. */
#define MTB_PMBUS_NONCE_GEN_ATTEMPTS_INIT       (3U)
/** Maximum Security HAL \c nonce_cb calls per ISR event (READ_NONCE read retry, nonce consume).
 *  One call keeps SCL stretching bounded by a single \c nonce_cb run. */
#define MTB_PMBUS_NONCE_GEN_ATTEMPTS_ISR        (1U)

/** Generates the first READ_NONCE value. Called once from mtb_pmbus_init() after the Security HAL
 *  has been validated. Leaves the nonce invalid if the Security HAL cannot provide one. */
void mtb_pmbus_int_nonce_init(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
/** Returns the longest PASSKEY block that the command accepts in every state: the larger of
 *  \ref MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN and the PASSKEY \c data_size (Part II 19.3.9). */
__STATIC_INLINE uint8_t mtb_pmbus_int_passkey_max_len(uint8_t data_size)
{
    return (data_size > MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN) ? data_size : (uint8_t)MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN;
}


/** Erases the nonce and the dynamic passkey and requests new ones from
 *  \ref mtb_pmbus_passkey_dyn_process. Called in ISR context or before the interrupt is enabled. */
void mtb_pmbus_int_dyn_invalidate(mtb_pmbus_stc_t *inst);

/** Dynamic passkey part of \ref mtb_pmbus_int_passkey_last_byte_isr: compares the value with the
 *  dynamic passkey in the states that compare dynamically (Locked, SetNotLocked after an unlock
 *  step), uses up the nonce and returns the decision, or \ref MTB_PMBUS_PASSKEY_DECISION_NONE in
 * the
 *  other states. */
uint8_t mtb_pmbus_int_dyn_passkey_last_byte_isr(mtb_pmbus_stc_t *inst);
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */

/** Publishes \ref mtb_pmbus_sec_hal_t::attest_algo_sets at the Security Memory Map addresses
*  0x0A-0x0C. Called once from mtb_pmbus_init() after the Security HAL has been validated. */
void mtb_pmbus_int_sec_attest_init(mtb_pmbus_stc_t *inst);

/** Buffer region that holds the nonce of the attestation (Part IV Table 10). */
#define MTB_PMBUS_ATTEST_NONCE_REGION           (1U)
/** Buffer region that receives the MAC of the attestation (Part IV Table 10). */
#define MTB_PMBUS_ATTEST_MAC_REGION             (0U)
/** Highest attestation algorithm set number that can be requested (Part IV Table 26). */
#define MTB_PMBUS_ATTEST_SET_MAX_ID             (23U)
/** Highest set number of Table 21 that has a defined keyed hash (sets 0 to 7 are defined by the
 *  specification, sets 20 to 23 are manufacturer defined). */
#define MTB_PMBUS_ATTEST_SET_STD_MAX_ID         (7U)
/** Number of keyed hash functions (A to D) that repeat in the sets of Table 21. */
#define MTB_PMBUS_ATTEST_KEYED_HASH_NUM         (4U)
/** Index of Keyed Hash B, the one with a 128-bit MAC (Part IV Table 24). */
#define MTB_PMBUS_ATTEST_KEYED_HASH_B           (1U)
/** MAC size of Keyed Hash B in bytes. */
#define MTB_PMBUS_ATTEST_MAC_B_SIZE             (16U)
/** MAC size of the other keyed hashes in bytes. */
#define MTB_PMBUS_ATTEST_MAC_STD_SIZE           (32U)
/** PSK size of Keyed Hash B in bytes: 128 bit (Part IV Table 23, Table 15 algorithm 1). */
#define MTB_PMBUS_ATTEST_PSK_B_SIZE             (16U)
/** PSK size of the other keyed hashes in bytes: 256 bit (Part IV Table 23, Table 15). */
#define MTB_PMBUS_ATTEST_PSK_STD_SIZE           (32U)
/** Counter [i]2 of the Keyed Hash A input X (Part IV Table 23). */
#define MTB_PMBUS_ATTEST_KDF_COUNTER            (0x0001U)
/** Length field [L]2 of the Keyed Hash A input X: 256 bit (Part IV Table 23). */
#define MTB_PMBUS_ATTEST_KDF_LENGTH_BITS        (0x0100U)
/** Separator byte between the label and the context in the input X (Part IV Table 23). */
#define MTB_PMBUS_ATTEST_KDF_SEPARATOR          (0x00U)

/** Engine state: no request sequence is pending and no action is running. */
#define MTB_PMBUS_SEC_ACT_ST_IDLE           (0U)
/** Engine state: a Start write was received and the Execute write is awaited. */
#define MTB_PMBUS_SEC_ACT_ST_PENDING        (1U)
/** Engine state: an action is running (action status In Progress). */
#define MTB_PMBUS_SEC_ACT_ST_RUNNING        (2U)
/** \c last_region value meaning that no buffer region was written yet (Part IV Appendix I). */
#define MTB_PMBUS_SEC_ACT_NO_REGION         (4U)
/** Last manufacturer defined action status that means success (Part IV Table 12). */
#define MTB_PMBUS_SEC_ACT_STATUS_MFR_OK_LAST (0x7FU)

/** Returns true while a Security Action is running. Writes to the Security Action details,
 *  request and the buffer regions are rejected during that time (Part IV Section 7.3). */
__STATIC_INLINE bool mtb_pmbus_int_sec_act_is_running(const mtb_pmbus_stc_t *inst)
{
    return (MTB_PMBUS_SEC_ACT_ST_RUNNING == inst->sec_act.state);
}


/** Returns true for the Security Memory Map addresses that cannot be written while a Security
 *  Action is running: action details, action request and the data window. */
__STATIC_INLINE bool mtb_pmbus_int_sec_act_addr_is_guarded(uint8_t addr)
{
    return (((addr >= MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0) &&
             (addr <= MTB_PMBUS_SEC_MEM_ACTION_REQUEST)) ||
            ((addr >= MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE) &&
             (addr <= MTB_PMBUS_SEC_MEM_WINDOW_DATA_END)));
}


/** Resets the Security Action engine to idle. Called from mtb_pmbus_init(). */
void mtb_pmbus_int_sec_act_init(mtb_pmbus_stc_t *inst);

/** Handles a write to the Security Action details (0x17, 0x18) or request (0x19) register:
 *  stores the value and applies the request sequence rules of Part IV Appendix I. The caller
 *  has already rejected the write when an action is running. */
void mtb_pmbus_int_sec_act_ctrl_write(mtb_pmbus_stc_t *inst, uint8_t addr, uint8_t value);

/** Records that \p count bytes were written to buffer \p region starting at the buffer address
 *  \p first_addr. Applies the ordering rules of Part IV Appendix I, or clears the action status
 *  to Idle when no request sequence is pending (Part IV Section 7.1). */
void mtb_pmbus_int_sec_act_buffer_written(mtb_pmbus_stc_t *inst, uint8_t region,
                                          uint32_t first_addr, uint8_t count);

/** Reads one byte from the 32-byte data window (0x20-0x3F). Translates the
 *  window offset plus the current \ref MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET
 *  and \ref MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE cursor into a single call to
 *  the Security HAL region callback (\c hal->region_cb).
 *  \return \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM if
 *  the region callback reports failure. */
mtb_pmbus_status_t mtb_pmbus_int_window_read(const mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                             uint8_t *out);

/** Writes one byte to the 32-byte data window (0x20-0x3F). Translates the
 *  window offset plus the current \ref MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET
 *  and \ref MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE cursor into a single call to
 *  the Security HAL region callback (\c hal->region_cb).
 *  \return \ref MTB_PMBUS_STATUS_SUCCESS, or \ref MTB_PMBUS_STATUS_BAD_PARAM if
 *  the region callback reports failure. */
mtb_pmbus_status_t mtb_pmbus_int_window_write(mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                              uint8_t value);
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */
#endif /* MTB_PMBUS_TRGT_INT_H */
