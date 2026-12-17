/***************************************************************************//**
* \file mtb_pmbus.h
* \version 1.0
*
* Provides API declarations for the PMBus Middleware.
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

/**
 * \defgroup group_pmbus_trgt_api                    Target API
 * \{
 *      \defgroup group_pmbus_trgt_macro_conf        Compile Time Options Macros
 *      \defgroup group_pmbus_trgt_macro             Macros
 *      \defgroup group_pmbus_trgt_functions         Functions
 *      \defgroup group_pmbus_trgt_data_structs      Data Structures
 *      \defgroup group_pmbus_trgt_enums             Enumerated Types
 *      \defgroup group_pmbus_trgt_hal_apis          Hardware Specific APIs
 * \}
 *
 * \defgroup group_pmbus_ctrl_api                    Controller API
 * \{
 *      \defgroup group_pmbus_ctrl_functions         Functions
 *      \defgroup group_pmbus_ctrl_data_structs      Data Structures
 *      \defgroup group_pmbus_ctrl_enums             Enumerated Types
 *      \defgroup group_pmbus_ctrl_hal_apis          Hardware Specific APIs
 * \}
 *
 * \defgroup group_pmbus_common_api                  Common API
 * \{
 *      \defgroup group_pmbus_common_macro_conf      Compile Time Options Macros
 *      \defgroup group_pmbus_macro_log              Logging level Macros
 *      \defgroup group_pmbus_helper_func            Helper Functions
 *      \defgroup group_pmbus_common_hal_apis        Common Hardware Specific APIs
 * \}
 *
 * \page group_pmbus_changelog Changelog
 *
 * <table class="doxtable">
 *   <tr><th>Version</th><th>Changes</th><th>Reason for Change</th></tr>
 *   <tr>
 *     <td rowspan="2">1.5.0</td>
 *     <td>
 *       <ul>
 *         <li>
 *           Security Level 1 of the PMBus 1.5 Secure Device Application Profile (see
 *           \ref MTB_PMBUS_SUPPORT_SECURITY and \ref MTB_PMBUS_SEC_LEVEL):
 *           <ul>
 *             <li>The Security Memory Map with the SECURITY_BYTE (0x70), SECURITY_BLOCK (0x71)
 *                 and SECURITY_AUTOINCREMENT (0x72) commands, and the READ_NONCE (0x0D)
 *                 command.</li>
 *             <li>Security Actions with attestation and PSK0 provisioning, supported by the
 *                 application-provided Security HAL \ref mtb_pmbus_sec_hal_t.</li>
 *             <li>Dynamic PASSKEY (\ref MTB_PMBUS_SUPPORT_DYN_PASSKEY and
 *                 \ref mtb_pmbus_passkey_dyn_process).</li>
 *             <li>New compile time options \c MTB_PMBUS_BLOCK_WRITE_SIZE_MIN/MAX,
 *                 \c MTB_PMBUS_BLOCK_READ_SIZE_MIN/MAX, \c MTB_PMBUS_NONCE_SIZE and
 *                 \c MTB_PMBUS_DYN_PASSKEY_SIZE.</li>
 *             <li>Security Level 2 and above, and the firmware update through the Security
 *                 Action 01h, are not supported. Security Level 1 requires more commands than
 *                 the Profile does.</li>
 *           </ul>
 *         </li>
 *         <li>New APIs at Security Level 0: \ref mtb_pmbus_acl_read_isr, which builds the read
 *             response of ACCESS_CONTROL, and \ref mtb_pmbus_set_write_protect,
 *             \ref mtb_pmbus_sec_apply_default_acl and \ref mtb_pmbus_passkey_restore_state,
 *             each with its \c _isr variant.</li>
 *         <li>New APIs at Security Level 1: \ref mtb_pmbus_sec_set_fw_version, the Security Memory
 *             Map functions \c mtb_pmbus_sec_mem_read_isr, \c mtb_pmbus_sec_mem_write_isr,
 *             \c mtb_pmbus_sec_block_read_isr, \c mtb_pmbus_sec_block_write_isr,
 *             \c mtb_pmbus_sec_autoinc_read_isr and \c mtb_pmbus_sec_autoinc_write_isr, the nonce
 *             functions \c mtb_pmbus_get_nonce_isr and \c mtb_pmbus_nonce_consume_isr, the
 *             Security Action functions \c mtb_pmbus_sec_act_get_status,
 *             \c mtb_pmbus_sec_act_complete, \c mtb_pmbus_sec_attest_complete and
 *             \c mtb_pmbus_sec_attest_kdf_input_a, the checks \c mtb_pmbus_sec_check_l1_cmds and
 *             \c mtb_pmbus_sec_hal_check, and \ref mtb_pmbus_passkey_dyn_process.</li>
 *         <li>The target error events are 64-bit values. When set, the new optional callback
 *             \ref mtb_pmbus_stc_config_t::errors_callback_ext is called instead of
 *             \ref mtb_pmbus_stc_config_t::errors_callback and receives all of them, including
 *             the new \ref MTB_PMBUS_ERR_INVALID_DATA. Without it, \c errors_callback keeps its
 *             signature and receives the events 0-31; \ref MTB_PMBUS_ERR_INVALID_DATA is reported
 *             to it as \ref MTB_PMBUS_ERR_APP_NACK_BYTE.</li>
 *         <li>The new option Enable Extended Bus Recovery of the TGS PMBus personality.</li>
 *         <li>The PMBus Configurator and the personalities do not support the PMBus 1.5
 *         features. Create the configuration for the PMBus specification 1.5 manually.
 *         Support from the PMBus Configurator will be provided in the next release (1.6.0).</li>
 *         <li>New guide "Target Mode: Security Configuration (PMBus 1.5)" and the "Error Event
 *         Classification" section.</li>
 *       </ul>
 *     </td>
 *     <td>New functionality and improvements</td>
 *   </tr>
 *   <tr>
 *     <td>
 *       <ul>
 *         <li>Fixed the false \ref MTB_PMBUS_ERR_RD_TOO_MANY_BYTES event and the lost READ_DONE and
 *             DONE events of a one-byte read.</li>
 *         <li>Changes with \ref MTB_PMBUS_SUPPORT_SECURITY enabled (PMBus Part II 11.1, 19.2,
 *             19.3):
 *           <ul>
 *             <li>WRITE_PROTECT protects the PASSKEY and ACCESS_CONTROL commands like any other
 *                 command. A write to them is reported as \ref MTB_PMBUS_ERR_WR_TO_PROT_CMD. This
 *                 includes a PASSKEY write without data, which was reported as
 *                 \ref MTB_PMBUS_ERR_WR_LESS_BYTES.</li>
 *             <li>A WRITE_PROTECT value that Table 6 does not define (for example 01h to 03h) is
 *                 NACKed. It is reported as \ref MTB_PMBUS_ERR_INVALID_DATA to
 *                 \ref mtb_pmbus_stc_config_t::errors_callback_ext and as
 *                 \ref MTB_PMBUS_ERR_APP_NACK_BYTE to a legacy
 *                 \ref mtb_pmbus_stc_config_t::errors_callback.
 *                 \ref mtb_pmbus_set_write_protect returns \ref MTB_PMBUS_STATUS_BAD_PARAM for
 *                 such a value. Up to 1.4.0 any value was accepted.</li>
 *             <li>An ACCESS_CONTROL write for a command that the target does not support is
 *                 rejected and reported as \ref MTB_PMBUS_ERR_ACL_WR_REJECTED.</li>
 *             <li>A Process Call command that is protected by WRITE_PROTECT or by its Access
 *                 Control Byte acknowledges the write phase, so that the read phase succeeds. A
 *                 write is discarded and reported as \ref MTB_PMBUS_ERR_WR_TO_PROT_CMD. Up to
 *                 1.4.0 the first data byte was NACKed.</li>
 *             <li>PASSKEY block counts from \ref MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN to the larger
 *                 of 8 and the PASSKEY \c data_size are acknowledged in every state. In the
 *                 states Locked and LockedOut a truncated write no longer reports
 *                 \ref MTB_PMBUS_ERR_WR_LESS_BYTES and a \c false result of the application
 *                 callback no longer NACKs a byte. A longer count in the state Locked is NACKed,
 *                 counts as a failed attempt and is reported as
 *                 \ref MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG. A count of 2 or more in the state
 *                 LockedOut is acknowledged and discarded.</li>
 *             <li>\c MTB_PMBUS_PASSKEY_MAX_FAIL_CNT must be in the range 1 to 15.</li>
 *             <li>Set \ref mtb_pmbus_stc_config_t::enable_security to \c true on every instance
 *                 that follows the security requirements. The default \c false skips the checks
 *                 of the mandatory security commands.</li>
 *           </ul>
 *         </li>
 *         <li>The structures \ref mtb_pmbus_stc_t and \ref mtb_pmbus_stc_config_t have changed.
 *             \ref mtb_pmbus_stc_config_t has the new member \c errors_callback_ext at the end
 *             and, with \ref MTB_PMBUS_SUPPORT_SECURITY enabled, the members
 *             \c enable_security, \c passkey_match_cb and \c sec_hal. Rebuild the application
 *             with all files of this release and do not mix files of different versions.</li>
 *       </ul>
 *     </td>
 *     <td>Bug fixing and compliance with PMBus 1.5</td>
 *   </tr>
 *   <tr>
 *     <td rowspan="2">1.4.0</td>
 *     <td>
 *       <ul>
 *         <li>
 *           \ref MTB_PMBUS_IMPL_CMD_SMBALERT_MASK adds SMBALERT_MASK (0x1B) as a
 *           pre-implemented command that handles its asymmetric write and read wire protocols.
 *         </li>
 *         <li>
 *           Improvements to PMBus utilization were introduced:
 *           <ul>
 *             <li><b>Command lookup:</b> pre-implemented commands now use fixed slots,
 *                 including \c MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_WRITE and
 *                 \c MTB_PMBUS_IMPL_SLOT_SMBALERT_MASK, and a switch instead of the
 *                 scan.</li>
 *             <li><b>CRC:</b> the CRC-8 table \c mtb_pmbus_int_crc8_table is exported,
 *                 and \c mtb_pmbus_int_crc8_update and \c mtb_pmbus_int_crc_calc are
 *                 forced inline.</li>
 *             <li><b>HAL callbacks:</b> \ref mtb_pmbus_i2c_isr and the HAL callbacks load
 *                 \ref mtb_pmbus_stc_t and the HAL configuration once.</li>
 *             <li><b>New API:</b> \ref mtb_pmbus_cmd_wr_byte_event_enable_disable and
 *                 \ref mtb_pmbus_cmd_wr_byte_event_enable_disable_isr.</li>
 *             <li><b>HAL write buffer:</b> \c MTB_PMBUS_HAL_WRITE_BUF_SIZE increases
 *                 from 2 to 32.</li>
 *           </ul>
 *         </li>
 *         <li>The PMBus I2C personality includes corrected low/high phase
 *         calculation for configured data rates.</li>
 *         <li>Public API macros and constants have been added to the
 *         documentation.</li>
 *       </ul>
 *     </td>
 *     <td>New functionality and improvements</td>
 *   </tr>
 *   <tr>
 *     <td>Fixed the pre-implemented QUERY (0x1A) command returning incorrect command capabilities
 *     (read direction and data format bits).</td>
 *     <td>Bug fixing</td>
 *   </tr>
 *   <tr>
 *     <td rowspan="1">1.3.0</td>
 *     <td>Add support for the WRITE_PROTECT, ACCESS_CONTROL and PASSKEY commands.</td>
 *     <td>New functionality</td>
 *   </tr>
 *   <tr>
 *     <td rowspan="4">1.2.0</td>
 *     <td>
 *       <ul>
 *         <li><b>Extended Commands Support</b>
 *         (see \ref extended-commands-support)
 *           <ul>
 *             <li> \ref MTB_PMBUS_SUPPORT_EXT_CMD </li>
 *             <li> \ref MTB_PMBUS_CONV_CMD_EXT_CMD_FORMAT </li>
 *             <li> \ref mtb_pmbus_cmd_ext_enable_disable </li>
 *           </ul>
 *         </li>
 *         <li><b>Support TGS timeout handling</b>
 *         (see \ref timeout-handling)
 *           <ul>
 *             <li> \ref MTB_PMBUS_HAL_USE_TGS </li>
 *           </ul>
 *         </li>
 *         <li><b>New pre-implemented commands</b>
 *         (see \ref implemented-commands)
 *           <ul>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_P2_PLUS_READ </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE_EN </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ_EN </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE_EN </li>
 *             <li> \ref MTB_PMBUS_IMPL_CMD_P2_PLUS_READ_EN </li>
 *           </ul>
 *         </li>
 *         <li><b>Host Notify Protocol support</b>
 *         (see \ref host-notify-protocol)
 *           <ul>
 *             <li> \ref mtb_pmbus_send_host_notify </li>
 *             <li> \ref mtb_pmbus_handle_host_notify_t </li>
 *           </ul>
 *         </li>
 *         <li><b>Exit ISR feature:</b>
 *           <ul>
 *             <li> \ref mtb_pmbus_cmd_exit_isr </li>
 *             <li> \ref mtb_pmbus_cmd_complete_transfer </li>
 *             <li> \ref mtb_pmbus_cmd_process_call_wr_done </li>
 *           </ul>
 *         </li>
 *         <li>New Zone event \ref MTB_PMBUS_ZONE_READ_STATUS_ARB_LOST </li>
 *         <li>The return value of the command callback is now handled for the \ref
 * MTB_PMBUS_CMD_MATCH event.</li>
 *       </ul>
 *     </td>
 *     <td>Expanding functionality</td>
 *   </tr>
 *   <tr>
 *     <td>
 *       <ul>
 *         <li>Fixed mixing of the Zone Read command and status events.</li>
 *         <li>Fixed the Zone Read issue when using the block read protocol.</li>
 *         <li>Fixed the update of a missing page after an arbitration lost during the Zone Read
 * transfer.</li>
 *         <li>Fixed the issue when the next command after Zone Read is NACKed.</li>
 *         <li>The Arbitration Lost error does not occur during Zone Read.</li>
 *         <li>Fixed the silicon freeze when a command callback is not implemented.</li>
 *         <li>Fixed the issue: \ref MTB_PMBUS_STATUS_CMD_IS_ACTIVE is not cleared.</li>
 *         <li>Added validation to ensure the runtime PAGES and PHASES settings match the command
 * capability settings.</li>
 *       </ul>
 *     </td>
 *     <td>Bug fixing</td>
 *   </tr>
 *   <tr>
 *     <td>
 *       <ul>
 *         <li>Updated section "Quick Start Guide"</li>
 *         <li>Added a diagram for the Events visualization for the Zone Read command transfer.</li>
 *         <li>General documentation improvements</li>
 *       </ul>
 *     </td>
 *     <td>Documentation enhancements</td>
 *   </tr>
 *   <tr>
 *     <td>
 *       <ul>
 *         <li>Controller Mode</li>
 *         <li>Solution personality and PMBus-Configurator support</li>
 *       </ul>
 *     </td>
 *     <td>New functionality</td>
 *   </tr>
 *   <tr>
 *     <td rowspan="1">1.0.0</td>
 *     <td>Initial version</td>
 *     <td></td>
 *   </tr>
 * </table>
 *
 */

#ifndef MTB_PMBUS_H
#define MTB_PMBUS_H

#include "mtb_pmbus_trgt.h"
#include "mtb_pmbus_ctrl.h"
#include "string.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
*                          Middleware Version
*******************************************************************************/

/** PMBus middleware major version
 * \ingroup group_pmbus_common_macro_conf
 */
#define MTB_PMBUS_MW_VERSION_MAJOR                (1U)

/** PMBus middleware minor version
 * \ingroup group_pmbus_common_macro_conf
 */
#define MTB_PMBUS_MW_VERSION_MINOR                (5U)

/** PMBus middleware version
 * \ingroup group_pmbus_common_macro_conf
 */
#define MTB_PMBUS_MW_VERSION                      (15U)


/**
 * \addtogroup group_pmbus_helper_func
 * \{
 */

/**
 * @brief Converts the argument "linear11" to a floating point and returns it.
 *
 * @param linear_11 A number in the LINEAR11 format.
 * @return float32_t The LINEAR11 parameter converted to a floating point.
 */
float32_t mtb_pmbus_lin11_to_float(uint16_t linear_11);

/**
 * @brief Takes the argument "floatvar" (a floating point number) and converts
 * it to a 16-bit LINEAR11 value (11-bit mantissa + 5-bit exponent), which it returns.
 *
 * @param float_var  A floating point number.
 * @return uint16_t float_var converted to LINEAR11
 *
 * @note Conversion to LINEAR11 may result in the loss of precision, because
 * LINEAR11 uses less bits to represent the floating point number and mantissa is not normalized.
 */
uint16_t mtb_pmbus_float_to_lin11(float32_t float_var);

/**
 * @brief Converts argument LINEAR16 to a floating point and returns it.
 *
 * @param linear_16 The 16-bit mantissa of a LINEAR16 number.
 * @param int_exp The 5-bit exponent of a LINEAR16 number. Packed in the
 * lower 5 bits. 2's Complement.
 * @return float32_t The parameters converted to a floating point.
 */
float32_t mtb_pmbus_lin16_to_float(uint16_t linear_16, int8_t int_exp);

/**
 * @brief Takes the argument "floatvar" (a floating point number) and converts
 * it to a 16-bit LINEAR16 value (16-bit mantissa), which it returns.
 *
 * @param float_var A floating point number to be converted to LINEAR16.
 * @param out_exp User-provided 5-bit exponent to use in the conversion.
 * @return uint16_t The parameters converted to LINEAR16.
 *
 * @note Conversion to LINEAR16 may result in loss of precision, because
 * LINEAR16 use less bits to represent the floating point number and mantissa is not normalized.
 * @note Providing mismatched exponent lead to incorrect conversion:
 * @code
 *      Incorrect conversion examples:
 *      float_var = 10.5f, out_exp = 0     -> 0x000B LIN16 mantissa -> 11.0f when converted back to
 * float with the same exponent.
 *      float_var = 65535.0f, out_exp = -1 -> 0xFFFE LIN16 mantissa -> 32767.0f when converted back
 * to float with the same exponent.
 *      Correct conversion examples:
 *      float_var = 10.5f, out_exp = -1    -> 0x0015 LIN16 mantissa -> 10.5f when converted back to
 * float with the same exponent.
 *      float_var = 65535.0f, out_exp = 0  -> 0xFFFF LIN16 mantissa -> 65535.0f when converted back
 * to float with the same exponent.
 * @endcode
 */
uint16_t mtb_pmbus_float_to_lin16(float32_t float_var, int8_t out_exp);

/** \} group_pmbus_helper_func */

#ifdef __cplusplus
}
#endif
#endif /* MTB_PMBUS_H */
