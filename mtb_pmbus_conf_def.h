/***************************************************************************//**
* \file mtb_pmbus_conf_def.h
* \version 1.0
*
* Default compile time options configurations.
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

#ifndef MTB_PMBUS_CONF_DEF_H
#define MTB_PMBUS_CONF_DEF_H

/**
 * \addtogroup group_pmbus_common_macro_conf
 * \{
 */

#include "mtb_pmbus_log_level.h"
#include "mtb_pmbus_conf.h"

#if !defined (MTB_PMBUS_LOG_LEVEL) || defined (MTB_PMBUS_DOXYGEN)
/** Select the Log Level
 *
 * Default: \ref MTB_PMBUS_LOG_LEVEL_WARNING
 */
    #define MTB_PMBUS_LOG_LEVEL                 (MTB_PMBUS_LOG_LEVEL_WARNING)
#endif /* #ifndef (MTB_PMBUS_LOG_LEVEL) */

#if !defined (MTB_PMBUS_CUSTOM_LOG) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable the custom log
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_CUSTOM_LOG                (0U)
#endif /* #ifndef (MTB_PMBUS_CUSTOM_LOG) */

#if !defined (MTB_PMBUS_ENABLE_TIMEOUT) || defined (MTB_PMBUS_DOXYGEN)
/** Enable the timeout error when the clock line is held low for 25 ms.
 * The timeout is a mandatory feature of the SMBus specification, so
 * it is recommended to disable it only during debugging.
 *
 * Default: 1U (Enabled)
 */
    #define MTB_PMBUS_ENABLE_TIMEOUT            (1U)
#endif /* #ifndef MTB_PMBUS_ENABLE_TIMEOUT */

/** \} group_pmbus_common_macro_conf */

/**
 * \addtogroup group_pmbus_trgt_macro_conf
 * \{
 */
#if !defined (MTB_PMBUS_SUPPORT_PMBUS) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable PMBus support
 *
 * Default: 1U (Enabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::enable_pmbus
 *
 * \note This option must be enabled to use Zone protocols (\ref MTB_PMBUS_SUPPORT_ZONE),
 * Extended commands (\ref MTB_PMBUS_SUPPORT_EXT_CMD), Pages (\ref MTB_PMBUS_PAGES_NUM),
 * Phases (\ref MTB_PMBUS_PHASES_NUM) or any implemented commands. If this option is disabled,
 * all these features must also be disabled (set to 0) to avoid compilation errors.
 */
    #define MTB_PMBUS_SUPPORT_PMBUS             (1U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_PMBUS) */

#if !defined (MTB_PMBUS_SUPPORT_ZONE) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable Zone Write and Zone Read support.
 *
 * Default: 1U (Enabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::enable_zone
 * - \ref mtb_pmbus_stc_config_t::zone_callback
 * - \ref mtb_pmbus_get_read_zone
 * - \ref mtb_pmbus_get_write_zone
 * - \ref mtb_pmbus_get_active_zones
 * - \ref mtb_pmbus_set_default_zones
 *
 */
    #define MTB_PMBUS_SUPPORT_ZONE              (1U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_ZONE) */

#if !defined (MTB_PMBUS_SUPPORT_SMBALERT) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable SMBus Alert support
 *
 * Default: 1U (Enabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::enable_smbalert
 * - \ref mtb_pmbus_smbalert_config_mode
 * - \ref mtb_pmbus_smbalert_set_signal
 * - \ref mtb_pmbus_smbalert_clear_signal
 */
    #define MTB_PMBUS_SUPPORT_SMBALERT          (1U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_SMBALERT) */

#if !defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable Host Notify Protocol
 *
 * Default: 0U (Disabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_send_host_notify
 * - \ref mtb_pmbus_stc_config_t::hnp_callback
 */
    #define MTB_PMBUS_SUPPORT_HOST_NOTIFY          (0U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_HOST_NOTIFY) */

#if !defined (MTB_PMBUS_CTRL_SUPPORT_HOST_NOTIFY) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable Host Notify Protocol to support Controller Host mode
 *
 * Default: 0U (Disabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_ctrl_hnp_get_trgt_addr
 * - \ref mtb_pmbus_ctrl_hnp_get_trgt_data
 * - \ref mtb_pmbus_ctrl_cfg_t::callback_hnp
 */
    #define MTB_PMBUS_CTRL_SUPPORT_HOST_NOTIFY          (0U)
#endif /* #ifndef (MTB_PMBUS_CTRL_SUPPORT_HOST_NOTIFY) */

#if !defined (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable General Call support
 *
 * Default: 1U (Enabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::enable_gen_call_addr
 */
    #define MTB_PMBUS_SUPPORT_GEN_CALL_ADDR     (1U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) */

#if !defined (MTB_PMBUS_SUPPORT_EXT_CMD) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable Extended commands
 *
 * Default: 0U (Disabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::enable_ext_cmd
 * - \ref mtb_pmbus_stc_config_t::ext_cmd_table
 * - \ref mtb_pmbus_stc_config_t::ext_cmd_num
 * - \ref MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT
 *
 */
    #define MTB_PMBUS_SUPPORT_EXT_CMD           (0U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_EXT_CMD) */

#if !defined (MTB_PMBUS_SUPPORT_PEC) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable PEC
 *
 * Default: 1U (Enabled)
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::enable_pec
 */
    #define MTB_PMBUS_SUPPORT_PEC               (1U)
#endif /* #ifndef (MTB_PMBUS_SUPPORT_PEC) */

#if !defined (MTB_PMBUS_SUPPORT_SECURITY) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable PMBus Security feature support.
 *
 * When enabled, the Middleware enforces the Security Level defined by
 * \ref MTB_PMBUS_SEC_LEVEL and exposes the related APIs. The requirements are applied to the
 * instances that set \ref mtb_pmbus_stc_config_t::enable_security.
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_SUPPORT_SECURITY          (0U)
#endif /* #ifndef MTB_PMBUS_SUPPORT_SECURITY */

#if !defined (MTB_PMBUS_SEC_LEVEL) || defined (MTB_PMBUS_DOXYGEN)
/** Select the PMBus Security Level.
 *
 * Supported values:
 * - 0 — Security Level 0 (supported, except for the FW update)
 * - 1 — Security Level 1 (supported, except for the FW update)
 * - 2 — Security Level 2 (not currently supported; rejected at compile time)
 * - 3 — Security Level 3 (not currently supported; rejected at compile time)
 *
 * Default: 0U (Level 0)
 */
    #define MTB_PMBUS_SEC_LEVEL                 (0U)
#endif /* #ifndef MTB_PMBUS_SEC_LEVEL */

#if !defined (MTB_PMBUS_BLOCK_WRITE_SIZE_MIN) || defined (MTB_PMBUS_DOXYGEN)
/** Minimum write transfer size, as an SMBus block count, for SECURITY_BLOCK /
   SECURITY_AUTOINCREMENT.
 * For SECURITY_BLOCK the count includes the address byte (Part IV Table 8). Published in the
 * Security Memory Map at offset 0x11 (\ref MTB_PMBUS_SEC_MEM_BLOCK_WR_MIN).
 * At Security Level 1 a block length of 8 must lie within the write range (checked at compile
 * time).
 *
 * Default: 1U
 */
    #define MTB_PMBUS_BLOCK_WRITE_SIZE_MIN       (1U)
#endif /* #ifndef MTB_PMBUS_BLOCK_WRITE_SIZE_MIN */

#if !defined (MTB_PMBUS_BLOCK_WRITE_SIZE_MAX) || defined (MTB_PMBUS_DOXYGEN)
/** Maximum write transfer size, as an SMBus block count, for SECURITY_BLOCK /
   SECURITY_AUTOINCREMENT.
 * For SECURITY_BLOCK the count includes the address byte (Part IV Table 8). Published in the
 * Security Memory Map at offset 0x10 (\ref MTB_PMBUS_SEC_MEM_BLOCK_WR_MAX).
 * At Security Level 1 a block length of 8 must lie within the write range (checked at compile
 * time).
 * Valid range is 1-255 per the SMBus block-transfer byte-count limit;
 * SECURITY_AUTOINCREMENT additionally cannot exceed the 32-byte window width.
 *
 * Default: 32U
 */
    #define MTB_PMBUS_BLOCK_WRITE_SIZE_MAX       (32U)
#endif /* #ifndef MTB_PMBUS_BLOCK_WRITE_SIZE_MAX */

#if !defined (MTB_PMBUS_BLOCK_READ_SIZE_MIN) || defined (MTB_PMBUS_DOXYGEN)
/** Minimum SECURITY_BLOCK / SECURITY_AUTOINCREMENT read transfer size in bytes. Published in the
 * Security Memory Map at offset 0x13 (\ref MTB_PMBUS_SEC_MEM_BLOCK_RD_MIN).
 * At Security Level 1 a block length of 8 must lie within the read range (checked at compile time).
 *
 * Default: 1U
 */
    #define MTB_PMBUS_BLOCK_READ_SIZE_MIN        (1U)
#endif /* #ifndef MTB_PMBUS_BLOCK_READ_SIZE_MIN */

#if !defined (MTB_PMBUS_BLOCK_READ_SIZE_MAX) || defined (MTB_PMBUS_DOXYGEN)
/** Maximum SECURITY_BLOCK / SECURITY_AUTOINCREMENT read transfer size in bytes. Published in the
 * Security Memory Map at offset 0x12 (\ref MTB_PMBUS_SEC_MEM_BLOCK_RD_MAX).
 * At Security Level 1 a block length of 8 must lie within the read range (checked at compile time).
 * Valid range is 1-255 per the SMBus block-transfer byte-count limit;
 * reads additionally cannot exceed the 32-byte window width.
 *
 * Default: 32U
 */
    #define MTB_PMBUS_BLOCK_READ_SIZE_MAX        (32U)
#endif /* #ifndef MTB_PMBUS_BLOCK_READ_SIZE_MAX */

#if !defined (MTB_PMBUS_NONCE_SIZE) || defined (MTB_PMBUS_DOXYGEN)
/** Size in bytes of the READ_NONCE value (Part II Section 19.4) generated by the Middleware.
 * Used only at Security Level 1 and above. The entropy of the value is up to the Security HAL
 * \c nonce_cb, which must provide at least 2^(N-2) with N the bit length of the nonce.
 * Valid range is 1-255 (SMBus block count).
 * READ_NONCE is a plain Block Read, so it is not limited by \ref MTB_PMBUS_BLOCK_READ_SIZE_MAX
 * (Part IV Table 8: the read portion of block process calls). A PRoT that sizes its reads from the
 * published bounds, or a Linux PMBus driver (32 bytes), needs a value within them.
 *
 * Default: 32U
 */
    #define MTB_PMBUS_NONCE_SIZE                 (32U)
#endif /* #ifndef MTB_PMBUS_NONCE_SIZE */

#if !defined (MTB_PMBUS_SUPPORT_DYN_PASSKEY) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable the dynamic PASSKEY support (Part II Section 19.3.10). Requires
 * \ref MTB_PMBUS_SUPPORT_SECURITY and \ref MTB_PMBUS_SEC_LEVEL 1 or above (checked at compile
 * time), because the dynamic passkey is a hash of the stored passkey and the READ_NONCE value.
 *
 * The middleware compares the received value with a value that the application prepared in
 * advance, so that no hash is calculated in the PMBus ISR. An instance uses it when
 * \ref mtb_pmbus_sec_hal_t::dyn_passkey_cb is set. See \ref mtb_pmbus_passkey_dyn_process.
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_SUPPORT_DYN_PASSKEY        (0U)
#endif /* #ifndef MTB_PMBUS_SUPPORT_DYN_PASSKEY */

#if !defined (MTB_PMBUS_DYN_PASSKEY_SIZE) || defined (MTB_PMBUS_DOXYGEN)
/** Maximum size in bytes of the dynamic passkey value (the hash that the host writes to PASSKEY).
 * Used only when \ref MTB_PMBUS_SUPPORT_DYN_PASSKEY is enabled. The value must not exceed the
 * longest PASSKEY block that the PASSKEY command accepts, that is the larger of
 * \ref MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN (8) and the PASSKEY \c data_size; otherwise
 * \ref mtb_pmbus_init() returns \ref MTB_PMBUS_STATUS_BAD_PARAM. Valid range is 2-255.
 *
 * Default: 8U
 */
    #define MTB_PMBUS_DYN_PASSKEY_SIZE           (8U)
#endif /* #ifndef MTB_PMBUS_DYN_PASSKEY_SIZE */

#if !defined (MTB_PMBUS_PAGES_NUM) || defined (MTB_PMBUS_DOXYGEN)
/** Set the maximum number of pages. The valid range is 0x0-0x20.
 * If set to 0x0, the pages are disabled.
 *
 * Default: 0x10U
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::num_pages
 * - \ref mtb_pmbus_get_active_page
 */
    #define MTB_PMBUS_PAGES_NUM                 (0x10U)
#endif /* #ifndef (MTB_PMBUS_PAGES_NUM) */

#if !defined (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) || defined (MTB_PMBUS_DOXYGEN)
/** When enabled, the application can control the page selection
 * initiated by the controller using the Page callback.
 *
 * The APIs will be not available if option is disabled:
 * - \ref mtb_pmbus_cmd_events_t::MTB_PMBUS_CMD_PAGE
 * - \ref mtb_pmbus_cmd_events_t::MTB_PMBUS_CMD_PAGE_PLUS
 * - \ref mtb_pmbus_cmd_events_t::MTB_PMBUS_CMD_PAGE_P2_PLUS
 * - \ref mtb_pmbus_stc_config_t::page_callback
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV     (0U)
#endif /* #ifndef MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV */

#if !defined (MTB_PMBUS_PHASES_NUM) || defined (MTB_PMBUS_DOXYGEN)
/** Set the maximum number of phases. The valid range is 0x0-0x80.
 * If set to 0x0, the phases are disabled.
 *
 * Default: 0x10U
 *
 * The APIs will be not available if this option is disabled:
 * - \ref mtb_pmbus_stc_config_t::num_phases
 * - \ref mtb_pmbus_get_active_phase
 */
    #define MTB_PMBUS_PHASES_NUM                (0x10U)
#endif /* #ifndef (MTB_PMBUS_PHASES_NUM) */

#if !defined (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) || defined (MTB_PMBUS_DOXYGEN)
/** When enabled, the application can control the phase selection
 * initiated by the controller using the Phase callback.
 *
 * The APIs will be not available if option is disabled:
 * - \ref mtb_pmbus_cmd_events_t::MTB_PMBUS_CMD_PHASE
 * - \ref mtb_pmbus_cmd_events_t::MTB_PMBUS_CMD_PHASE_P2_PLUS
 * - \ref mtb_pmbus_stc_config_t::phase_callback
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV    (0U)
#endif /* #ifndef MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV */

#if !defined (MTB_PMBUS_ENABLE_CONFIG_CHECK) || defined (MTB_PMBUS_DOXYGEN)
/** Enable the checking of configuration parameters (recommended
 * only for debug purposes). The checking of configuration parameters
 * is performed in the \ref mtb_pmbus_init function. Enabling this option
 * will increase the code size.
 *
 * Default: 1U (Enabled)
 *
 */
    #define MTB_PMBUS_ENABLE_CONFIG_CHECK       (1U)
#endif /* #ifndef (MTB_PMBUS_ENABLE_CONFIG_CHECK) */

#if !defined (MTB_PMBUS_CONFIG_FULL_CHECK) || defined (MTB_PMBUS_DOXYGEN)
/** Define the level of the configuration parameter checking:
 *  0U: Minimal checking, only critical parameters (e.g., to avoid hard faults).
 *  1U: Full checking, includes all parameter validations.
 *
 * Default: 1U (Full checking)
 */
    #define MTB_PMBUS_CONFIG_FULL_CHECK         (1U)
#endif /* #ifndef MTB_PMBUS_CONFIG_FULL_CHECK */

#if !defined (MTB_PMBUS_ZONE_MAX_NUM) || defined (MTB_PMBUS_DOXYGEN)
/** Define the range for Zone values. By default, the range
 * 0x00 - 0x7FU is used for normal active zones. But the range
 * can be extended by redefining this macro to cover the reserved for
 * PMBus product manufacturer's values up to 0xBF.
 *
 * Default: 0x7FU
 */
    #define MTB_PMBUS_ZONE_MAX_NUM              (0x7FU)
#endif /* #ifndef MTB_PMBUS_ZONE_MAX_NUM */

#if !defined (MTB_PMBUS_ZONE_SEL_ADV) || defined (MTB_PMBUS_DOXYGEN)
/** When enabled, the application can control the zone selection
 * initiated by the controller using the Zone callback.
 *
 * The APIs will be not available if option is disabled:
 * - \ref mtb_pmbus_zone_events_t::MTB_PMBUS_ZONE_CONFIG_RD
 * - \ref mtb_pmbus_zone_events_t::MTB_PMBUS_ZONE_CONFIG_WR
 * - \ref mtb_pmbus_zone_events_t::MTB_PMBUS_ZONE_ACTIVE_RD
 * - \ref mtb_pmbus_zone_events_t::MTB_PMBUS_ZONE_ACTIVE_WR
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_ZONE_SEL_ADV              (0U)
#endif /* #ifndef MTB_PMBUS_ZONE_SEL_ADV */

#if !defined (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) || defined (MTB_PMBUS_DOXYGEN)
/** When enabled, the command callback also provides a sequence number for
 * each received byte.
 *
 * This option only applies to the following event:
 * - \ref mtb_pmbus_cmd_events_t::MTB_PMBUS_CMD_WRITE_BYTE
 *
 * Default: 0U (Disabled)
 */
    #define MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV   (0U)
#endif /* #if !defined (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) */

#if !defined (MTB_PMBUS_IMPL_CMD_REVISION) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable the automatic response on the PMBUS_REVISION (0x98) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
   \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 */
    #define MTB_PMBUS_IMPL_CMD_REVISION         (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_REVISION) */

#if !defined (MTB_PMBUS_IMPL_CMD_CAPABILITY) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable the automatic response on CAPABILITY (0x19) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 */
    #define MTB_PMBUS_IMPL_CMD_CAPABILITY       (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_CAPABILITY) */

#if !defined (MTB_PMBUS_IMPL_CMD_QUERY) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on QUERY (0x1A) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 */
    #define MTB_PMBUS_IMPL_CMD_QUERY            (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_QUERY) */

#if !defined (MTB_PMBUS_IMPL_CMD_PAGE) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on PAGE (0x00) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note \ref MTB_PMBUS_PAGES_NUM must be greater than 0 to use this command.
 */
    #define MTB_PMBUS_IMPL_CMD_PAGE             (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_PAGE) */

#if !defined (MTB_PMBUS_IMPL_CMD_PHASE) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on PHASE (0x04) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note \ref MTB_PMBUS_PHASES_NUM must be greater than 0 to use this command.
 */
    #define MTB_PMBUS_IMPL_CMD_PHASE            (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_PHASE) */

#if !defined (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on ZONE_CONFIG (0x07) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note \ref MTB_PMBUS_SUPPORT_ZONE must be enabled to use this command.
 */
    #define MTB_PMBUS_IMPL_CMD_ZONE_CONFIG      (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) */

#if !defined (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on ZONE_ACTIVE (0x08) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note \ref MTB_PMBUS_SUPPORT_ZONE must be enabled to use this command.
 */
    #define MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE      (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) */

#if !defined (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on PAGE_PLUS_WRITE (0x05) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note MTB_PMBUS_PAGES_NUM must be greater than 0 to use this command.
 */
    #define MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE  (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) */

#if !defined (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on PAGE_PLUS_READ (0x06) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note MTB_PMBUS_PAGES_NUM must be greater than 0 to use this command.
 */
    #define MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ   (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) */

#if !defined (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on P2_PLUS_WRITE (0x09) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note Both \ref MTB_PMBUS_PAGES_NUM and \ref MTB_PMBUS_PHASES_NUM must be greater than 0 to use
 * this command.
 */
    #define MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE    (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) */

#if !defined (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on P2_PLUS_READ (0x0A) command
 *
 * Default: 1U (Enabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note Both \ref MTB_PMBUS_PAGES_NUM and \ref MTB_PMBUS_PHASES_NUM must be greater than 0 to use
 * this command.
 */
    #define MTB_PMBUS_IMPL_CMD_P2_PLUS_READ     (1U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) */

#if !defined (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) || defined (MTB_PMBUS_DOXYGEN)
/** Enable or disable automatic response on SMBALERT_MASK (0x1B) command
 *
 * Default: 0U (Disabled)
 *
 * Also, enable this command in the run-time configuration:
 * \ref mtb_pmbus_stc_config_t::impl_cmd_mask
 *
 * \note \ref MTB_PMBUS_SUPPORT_SMBALERT must be enabled to use this command. Unlike some other
 * pre-implemented commands, this defaults to disabled (rather than following the usual
 * "enabled unless its prerequisite forbids it" convention) to avoid unconditionally growing
 * \ref mtb_pmbus_stc_t with the \ref mtb_pmbus_smbalert_mask_entry_t "smbalert_mask_tbl" array
 * for applications that enable \ref MTB_PMBUS_SUPPORT_SMBALERT but do not need per-STATUS_x
 * masking. Define this macro to 1U before including this header to enable the command.
 */
    #define MTB_PMBUS_IMPL_CMD_SMBALERT_MASK    (0U)
#endif /* #if !defined (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) */

/** \} group_pmbus_trgt_macro_conf */

/* Number of implemented commands */
#define MTB_PMBUS_IMPL_CMD_NUM                   (MTB_PMBUS_IMPL_CMD_REVISION + MTB_PMBUS_IMPL_CMD_CAPABILITY + \
                                                  MTB_PMBUS_IMPL_CMD_QUERY + MTB_PMBUS_IMPL_CMD_PAGE + \
                                                  MTB_PMBUS_IMPL_CMD_PHASE + MTB_PMBUS_IMPL_CMD_ZONE_CONFIG + \
                                                  MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE + \
                                                  MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE + MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ + \
                                                  MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE + MTB_PMBUS_IMPL_CMD_P2_PLUS_READ + \
                                                  MTB_PMBUS_IMPL_CMD_SMBALERT_MASK)

#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) || defined (MTB_PMBUS_DOXYGEN)
#if !defined (MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE) || defined (MTB_PMBUS_DOXYGEN)
/** Number of distinct STATUS_x command codes for which an SMBALERT_MASK value can be
 * stored simultaneously by the pre-implemented SMBALERT_MASK (0x1B) command.
 *
 * Default: 11U (covers all standard PMBus status registers:
 * STATUS_BYTE, STATUS_WORD, STATUS_VOUT, STATUS_IOUT, STATUS_INPUT, STATUS_TEMPERATURE,
 * STATUS_CML, STATUS_OTHER, STATUS_MFR_SPECIFIC, STATUS_FANS_1_2, STATUS_FANS_3_4).
 * Increase this value if the application also needs to mask manufacturer specific
 * status registers concurrently with all the standard ones.
 */
    #define MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE  (11U)
#endif /* #if !defined (MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE) */
#endif /* #if MTB_PMBUS_SUPPORT_SMBALERT */

/* Internal macros for configuration conditions to improve readability */
#if ((defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U)) || \
    (defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U)))
    #define MTB_PMBUS_IMPL_CMD_PAGE_PLUS            (1U)
#else
    #define MTB_PMBUS_IMPL_CMD_PAGE_PLUS            (0U)
#endif

#if ((defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U)) || \
    (defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U)))
    #define MTB_PMBUS_IMPL_CMD_P2_PLUS              (1U)
#else
    #define MTB_PMBUS_IMPL_CMD_P2_PLUS              (0U)
#endif

#define MTB_PMBUS_IMPL_CMD_PX_PLUS                  \
    ((MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U) || (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U))


/* Compile time options validation */
#if (MTB_PMBUS_PAGES_NUM > 0x20U)
    #error "MTB_PMBUS_PAGES_NUM must be in the range 0x0-0x20"
#endif /* #if (MTB_PMBUS_PAGES_NUM > 0x20U) */

#if (MTB_PMBUS_PHASES_NUM > 0x80U)
    #error "MTB_PMBUS_PHASES_NUM must be in the range 0x0-0x80"
#endif /* #if (MTB_PMBUS_PHASES_NUM > 0x80U) */

#if (MTB_PMBUS_ZONE_MAX_NUM > 0xBFU)
    #error "MTB_PMBUS_ZONE_MAX_NUM must be in the range 0x00-0xBF"
#endif /* #if (MTB_PMBUS_ZONE_MAX_NUM > 0xBFU) */

#if ((MTB_PMBUS_SUPPORT_PMBUS == 0U) && \
    ((MTB_PMBUS_SUPPORT_ZONE != 0U) || \
    (MTB_PMBUS_SUPPORT_EXT_CMD != 0U) || \
    (MTB_PMBUS_PAGES_NUM > 0U) || \
    (MTB_PMBUS_PHASES_NUM > 0U) || \
    (MTB_PMBUS_IMPL_CMD_NUM > 0U)))
    #error \
    "MTB_PMBUS_SUPPORT_PMBUS must be enabled to use Zone protocols, Extended commands, Pages, Phases or implemented commands"
#endif /* #if (MTB_PMBUS_SUPPORT_PMBUS == 0U) && ... */

#if ((MTB_PMBUS_SUPPORT_ZONE == 0U) && \
    ((MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U) || \
    (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U)))
    #error "MTB_PMBUS_SUPPORT_ZONE must be enabled to use implemented commands for Zone protocols"
#endif /* #if (MTB_PMBUS_SUPPORT_ZONE == 0U) && ... */

#if ((MTB_PMBUS_PAGES_NUM == 0U) && \
    ((MTB_PMBUS_IMPL_CMD_PAGE != 0U) || \
    (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)))
    #error "MTB_PMBUS_PAGES_NUM must be greater than 0 to use implemented commands for Pages"
#endif /* #if (MTB_PMBUS_PAGES_NUM == 0U) && ... */

#if ((MTB_PMBUS_PHASES_NUM == 0U) && \
    ((MTB_PMBUS_IMPL_CMD_PHASE != 0U) || \
    (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U)))
    #error "MTB_PMBUS_PHASES_NUM must be greater than 0 to use implemented commands for Phases"
#endif /* #if (MTB_PMBUS_PHASES_NUM == 0U) && ... */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) && \
    (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC == 0U))
    #error "MTB_PMBUS_SUPPORT_SECURITY requires MTB_PMBUS_SUPPORT_PEC to be enabled"
#endif

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY == 0U)) && \
    (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL != 0U))
    #error "MTB_PMBUS_SEC_LEVEL must be 0 when MTB_PMBUS_SUPPORT_SECURITY is disabled"
#endif

#if (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL > 1U))
    #error "MTB_PMBUS_SEC_LEVEL > 1 is not yet supported by this Middleware version"
#endif

#if (MTB_PMBUS_BLOCK_WRITE_SIZE_MAX > 255U)
    #error "MTB_PMBUS_BLOCK_WRITE_SIZE_MAX must be in the range 1-255"
#endif /* #if (MTB_PMBUS_BLOCK_WRITE_SIZE_MAX > 255U) */

#if (MTB_PMBUS_BLOCK_WRITE_SIZE_MIN > MTB_PMBUS_BLOCK_WRITE_SIZE_MAX)
    #error "MTB_PMBUS_BLOCK_WRITE_SIZE_MIN must not exceed MTB_PMBUS_BLOCK_WRITE_SIZE_MAX"
#endif /* #if (MTB_PMBUS_BLOCK_WRITE_SIZE_MIN > MTB_PMBUS_BLOCK_WRITE_SIZE_MAX) */

#if (MTB_PMBUS_BLOCK_READ_SIZE_MAX > 255U)
    #error "MTB_PMBUS_BLOCK_READ_SIZE_MAX must be in the range 1-255"
#endif /* #if (MTB_PMBUS_BLOCK_READ_SIZE_MAX > 255U) */

#if (MTB_PMBUS_BLOCK_READ_SIZE_MIN > MTB_PMBUS_BLOCK_READ_SIZE_MAX)
    #error "MTB_PMBUS_BLOCK_READ_SIZE_MIN must not exceed MTB_PMBUS_BLOCK_READ_SIZE_MAX"
#endif /* #if (MTB_PMBUS_BLOCK_READ_SIZE_MIN > MTB_PMBUS_BLOCK_READ_SIZE_MAX) */

/* Secure Device Application Profile Rev 1.1 Table 4-1 lists SECURITY_BLOCK and
 * SECURITY_AUTOINCREMENT with a minimum block length of 8 bytes at Level 3.
 * The middleware requires this length already at Level 1. */
#define MTB_PMBUS_SEC_PROFILE_BLOCK_LEN         (8U)

#if ((MTB_PMBUS_SUPPORT_SECURITY != 0U) && (MTB_PMBUS_SEC_LEVEL >= 1U)) && \
    ((MTB_PMBUS_BLOCK_WRITE_SIZE_MIN > MTB_PMBUS_SEC_PROFILE_BLOCK_LEN) || \
    (MTB_PMBUS_BLOCK_WRITE_SIZE_MAX < MTB_PMBUS_SEC_PROFILE_BLOCK_LEN) || \
    (MTB_PMBUS_BLOCK_READ_SIZE_MIN > MTB_PMBUS_SEC_PROFILE_BLOCK_LEN) || \
    (MTB_PMBUS_BLOCK_READ_SIZE_MAX < MTB_PMBUS_SEC_PROFILE_BLOCK_LEN))
    #error \
    "Security Level 1 requires a block length of 8 within MTB_PMBUS_BLOCK_WRITE_SIZE_MIN/MAX and MTB_PMBUS_BLOCK_READ_SIZE_MIN/MAX"
#endif /* #if (MTB_PMBUS_SUPPORT_SECURITY != 0U) && (MTB_PMBUS_SEC_LEVEL >= 1U) && ... */

/* Part IV Table 8: a length of 0 means that block transfers are not supported, which contradicts
 * the mandatory SECURITY_BLOCK and SECURITY_AUTOINCREMENT support at Security Level 1. */
#if ((MTB_PMBUS_SUPPORT_SECURITY != 0U) && (MTB_PMBUS_SEC_LEVEL >= 1U)) && \
    ((MTB_PMBUS_BLOCK_WRITE_SIZE_MIN < 1U) || (MTB_PMBUS_BLOCK_READ_SIZE_MIN < 1U))
    #error "Security Level 1 requires MTB_PMBUS_BLOCK_WRITE_SIZE_MIN and MTB_PMBUS_BLOCK_READ_SIZE_MIN to be at least 1"
#endif /* #if (MTB_PMBUS_SUPPORT_SECURITY != 0U) && (MTB_PMBUS_SEC_LEVEL >= 1U) && ... */

#if (defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)) && \
    (MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE < 2U)
    #error "MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE must be at least 2 (STATUS_BYTE and STATUS_WORD)"
#endif

#if ((MTB_PMBUS_NONCE_SIZE < 1U) || (MTB_PMBUS_NONCE_SIZE > 255U))
    #error "MTB_PMBUS_NONCE_SIZE must be in the range 1-255"
#endif /* #if (MTB_PMBUS_NONCE_SIZE < 1U) || (MTB_PMBUS_NONCE_SIZE > 255U) */

#if ((MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U) && \
    ((MTB_PMBUS_SUPPORT_SECURITY == 0U) || (MTB_PMBUS_SEC_LEVEL < 1U)))
    #error "MTB_PMBUS_SUPPORT_DYN_PASSKEY requires MTB_PMBUS_SUPPORT_SECURITY and MTB_PMBUS_SEC_LEVEL 1 or above"
#endif /* #if (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U) && ... */

#if ((MTB_PMBUS_DYN_PASSKEY_SIZE < 2U) || (MTB_PMBUS_DYN_PASSKEY_SIZE > 255U))
    #error "MTB_PMBUS_DYN_PASSKEY_SIZE must be in the range 2-255"
#endif /* #if (MTB_PMBUS_DYN_PASSKEY_SIZE < 2U) || (MTB_PMBUS_DYN_PASSKEY_SIZE > 255U) */
#endif /* MTB_PMBUS_CONF_DEF_H */
