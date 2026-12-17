/***************************************************************************//**
* \file mtb_pmbus_trgt_isr.c
* \version 1.0
*
* Provides ISR handler for the PMBus Target Middleware.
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

#include "mtb_pmbus_trgt_int.h"


/* The size of received byte protocol (Size without PEC) */
#define MTB_PMBUS_RECEIVED_BYTE_SIZE            (1U)
/* The size of response on Alert Address (Size without PEC) */
#define MTB_PMBUS_ALERT_ADDR_RESPONSE_SIZE      (1U)

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
/* Position for the status field in status response for the PMBus zone read protocol */
#define MTB_PMBUS_ZONE_READ_STS_POS             (0U)
/* Position for the address field in status response for the PMBus zone read protocol */
#define MTB_PMBUS_ZONE_READ_ADDR_POS            (1U)
/* Position for the page field in status response for the PMBus zone read protocol */
#define MTB_PMBUS_ZONE_READ_PAGE_POS            (2U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

/* Size (in bytes) of the status response for the PMBus zone read command */
#define MTB_PMBUS_ZONE_READ_STATUS_RESP_SIZE    (3U)

#if defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)
/* The General Call address */
#define MTB_PMBUS_GENERAL_CALL_ADDR             (0U)
#endif /* #if defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U) */

/* The minimum size of the PAGE_PLUS command block count */
#define MTB_PMBUS_PAGE_PLUS_MIN_BLOCK_SIZE      (2U)
/* The size of PAGE data in PAGE_PLUS command */
#define MTB_PMBUS_PAGE_PLUS_SUP_DATA_SIZE       (1U)
/* The minimum size of the P2_PLUS command block count */
#define MTB_PMBUS_P2_PLUS_MIN_BLOCK_SIZE        (3U)
/* The size of PAGE and PHASE data in P2_PLUS command */
#define MTB_PMBUS_P2_PLUS_SUP_DATA_SIZE         (2U)

#define MTB_PMBUS_ACK_BIT                       (true)
#define MTB_PMBUS_NACK_BIT                      (false)

/* End of a read phase, judged from the bytes the controller did not clock out */
typedef enum
{
    MTB_PMBUS_RD_END_EXACT, /* All data was read; only a queued PEC or filler byte is left */
    MTB_PMBUS_RD_END_LESS,  /* Data bytes are left: the controller ended the read early */
    MTB_PMBUS_RD_END_MORE   /* A filler byte was clocked out: the controller read too many bytes */
} mtb_pmbus_int_rd_end_t;

static mtb_pmbus_int_rd_end_t mtb_pmbus_int_get_rd_end(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
__STATIC_FORCEINLINE void mtb_pmbus_int_crc_calc(mtb_pmbus_stc_t *inst, uint8_t byte);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */

static void mtb_pmbus_int_update_data(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
static void mtb_pmbus_int_reverse_byte_order(uint8_t *array, uint32_t length);
static bool mtb_pmbus_int_zone_rd_is_prohibited(const mtb_pmbus_stc_t *inst, uint8_t code);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
__STATIC_INLINE uint8_t mtb_pmbus_int_impl_cmd_slot(uint8_t cmd_code);
static bool mtb_pmbus_int_impl_cmd_handler(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)
static bool mtb_pmbus_int_impl_cmd_rev(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)
static bool mtb_pmbus_int_impl_cmd_capability(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U)
static bool mtb_pmbus_int_impl_cmd_query(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U)
static bool mtb_pmbus_int_impl_cmd_page(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U)
static bool mtb_pmbus_int_impl_cmd_phase(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U)
static bool mtb_pmbus_int_impl_cmd_zone_cfg(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U)
static bool mtb_pmbus_int_impl_cmd_zone_act(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U)
static bool mtb_pmbus_int_impl_cmd_page_plus_write(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U)
static bool mtb_pmbus_int_impl_cmd_page_plus_read(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U)
static bool mtb_pmbus_int_impl_cmd_p2_plus_write(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U)
static bool mtb_pmbus_int_impl_cmd_p2_plus_read(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)
static bool mtb_pmbus_int_impl_cmd_smbalert_mask(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event);
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U) */
#if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)
static bool mtb_pmbus_int_handle_p_plus_cmd(mtb_pmbus_stc_t *inst);
#endif /* #if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U) */

void mtb_pmbus_int_reset_state(mtb_pmbus_stc_t *inst);

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
static uint8_t mtb_pmbus_int_get_num_available_zone(mtb_pmbus_stc_t *inst);
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
static uint8_t mtb_pmbus_int_get_next_page2actzone(mtb_pmbus_stc_t *inst);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */


#if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U))
bool mtb_pmbus_handle_gen_call(mtb_pmbus_stc_t *inst)
{
    bool status = MTB_PMBUS_NACK_BIT;

    if (inst->cfg->enable_gen_call_addr)
    {
        MTB_PMBUS_LOG_DBG("Gen Call Addr");
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
        mtb_pmbus_int_crc_calc(inst, MTB_PMBUS_GENERAL_CALL_ADDR);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
        inst->state |= MTB_PMBUS_STATE_GENERAL_CALL_ADDR;
        inst->state |= MTB_PMBUS_STATE_DIR_WR;

        /* Set default cmd and lookup tables */
        inst->active_cmd_tbl = inst->cfg->cmd_table;
        inst->active_lookup_tbl = inst->cmd_lookup_tbl;
        status = MTB_PMBUS_ACK_BIT;
    }
    return status;
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)) */

/* True when a write to the active command is refused (Part II 11.1, 19.1). The first byte of a
 * write-only command is NACKed at once. A command that also supports Process Call is decided at
 * STOP, because its write phase may belong to a read (Part II 10.9.3). */
static bool mtb_pmbus_int_wr_is_blocked(const mtb_pmbus_stc_t *inst, uint8_t wr_prot_idx)
{
    bool blocked = ((inst->active_lookup_tbl[wr_prot_idx].flags & MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED) != 0U);

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
    /* A Locked PASSKEY blocks ACCESS_CONTROL writes whatever the flag says (Part II 19.3) */
    if ((inst->cmd_code_full == MTB_PMBUS_ACCESS_CONTROL_CMD_CODE) &&
        ((inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED) ||
         (inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED_OUT)))
    {
        blocked = true;
    }
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

    return blocked;
}


#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
/* True for a PASSKEY write in the Locked or LockedOut state, where the controller gets no
 * indication of a failed attempt (Part II 19.3.5, 19.3.7). */
static bool mtb_pmbus_int_passkey_is_hidden(const mtb_pmbus_stc_t *inst)
{
    return (inst->cmd_code_full == MTB_PMBUS_PASSKEY_CMD_CODE) &&
           ((inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED) ||
            (inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED_OUT));
}
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */


bool mtb_pmbus_handle_addr(mtb_pmbus_stc_t *inst, uint8_t addr)
{
    MTB_PMBUS_LOG_DBG("Addr [%x]", addr);
    bool status = MTB_PMBUS_ACK_BIT;
    bool dir = (bool)(addr & (~MTB_PMBUS_ADDR_MASK));

    /* Check the address */
    if (((addr & (uint8_t)MTB_PMBUS_ADDR_MASK) == (inst->cfg->address << 1U)) &&
        ((inst->state & MTB_PMBUS_STATE_TARGET_ADDR_NOT_MATCH) == 0U))
    {
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
        mtb_pmbus_int_crc_calc(inst, addr);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
        if (inst->errors == 0U)
        {
            if ((inst->state & MTB_PMBUS_STATE_TARGET_ADDR_MATCH_1) != 0U)
            {
                MTB_PMBUS_LOG_DBG("Target Addr in Second time");
                inst->state |= MTB_PMBUS_STATE_TARGET_ADDR_MATCH_2;

                /* Check transfer direction */
                if (dir)
                {
                    /* Update the direction in state machine */
                    inst->state |= MTB_PMBUS_STATE_DIR_RD;
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
                    /* The handler of the case when PEC was executed in the Process Call Write Word
                     * part
                     */
                    if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) != 0U) &&
                        ((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) != 0U))
                    {
                        inst->errors &= ~((uint64_t)MTB_PMBUS_ERR_CORRUPTED_DATA);
                        inst->errors |= MTB_PMBUS_ERR_WR_TOO_MANY_BYTES;
                        MTB_PMBUS_LOG_WRN(
                            "Controller attempts to write too many bytes(Process Call with PEC in Write Word part) [%d]",
                            inst->byte_received + 1U);
                    }
                    else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
                    {
                        /* Store the received data in case of process call */
                        if ((((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) !=
                              0U) && (0U != inst->byte_received)))
                        {
                            inst->is_pause_allowed = true;
                            /* Check if all requested data is received */
                            if (inst->byte_received == inst->byte_requested)
                            {
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                                if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
                                {
                                    (void)mtb_pmbus_int_impl_cmd_handler(inst, MTB_PMBUS_CMD_WRITE_DONE);
                                }
                                else
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
                                {
                                    mtb_pmbus_int_update_data(inst);
                                    /* Call the command callback */
                                    if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                                    {
                                        (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_WRITE_DONE,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                                           (int32_t)inst->act_page,
#else
                                                                                           MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                                           (int32_t)inst->act_phase,
#else
                                                                                           MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                                           0U, 0U);
#else
                                                                                           0U);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                                    }
                                }
                            }
                            else
                            {
                                inst->errors |= MTB_PMBUS_ERR_WR_LESS_BYTES;
                                MTB_PMBUS_LOG_WRN("Less bytes are received");
                            }
                            inst->is_pause_allowed = false;
                        }

                        if (!(
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) != 0U) &&
                                 (inst->act_page == MTB_PMBUS_PAGE_ALL))
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                || (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PHASE) != 0U) &&
                                    (inst->act_phase == MTB_PMBUS_PHASE_ALL))
#endif
#elif (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PHASE) != 0U) &&
                                 (inst->act_phase == MTB_PMBUS_PHASE_ALL))
#else
                                0U != 0U
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                                ))
                        {
                            if (
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                                (0U != (inst->state & MTB_PMBUS_STATE_IMPL_CMD)) ||
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
                                (0U == (inst->active_lookup_tbl[inst->cmd_code].flags & MTB_PMBUS_CMD_FLAG_IS_PAUSED)))
                            {
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                /* ACL read restriction (ACCESS_CONTROL bit [6]):
                                 * applied to all commands including pre-implemented ones */
                                if ((mtb_pmbus_get_acl(inst,
                                                       inst->cmd_code_full) & MTB_PMBUS_ACL_BIT_READ_ACCESS) != 0U)
                                {
                                    inst->errors |= MTB_PMBUS_ERR_RD_FROM_PROT_CMD;
                                    MTB_PMBUS_LOG_WRN("Cmd [%x] is ACL read-protected", inst->cmd_code);
                                    /* int_buff left unset — controller receives 0xFF */
                                }
                                else
                                {
                                    mtb_pmbus_int_cmd_handle_tx(inst);
                                }
#else
                                mtb_pmbus_int_cmd_handle_tx(inst);
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                            }
                        }
                        else
                        {
                            inst->errors |= MTB_PMBUS_ERR_READ_REQ_FOR_FF;
                            MTB_PMBUS_LOG_WRN("Read request for paged/phased command when page or phase is set to 0xFF");
                        }
                    }
                }
                else
                {
                    /* Error: After second address match only read direction is expected */
                    inst->errors |= MTB_PMBUS_ERR_WR_AFTER_SECOND_ADDR;
                    MTB_PMBUS_LOG_WRN("Only Read direction is expected when the Target Addr is received in second time");
                }
            }
            else /* The first occurrence of target address */
            {
                MTB_PMBUS_LOG_DBG("Target Addr in First time");

                inst->state |= MTB_PMBUS_STATE_TARGET_ADDR_MATCH_1;

                /* After first address match, the read direction is
                 * applicable only for received byte protocol or Quick command
                 */
                if (dir)
                {
#if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U))
                    if (inst->cfg->enable_pmbus)
                    {
                        inst->errors |= MTB_PMBUS_ERR_ADDR_WITH_RD_BIT;
                        MTB_PMBUS_LOG_WRN(
                            "The protocol can not be started with Target Address and RD direction. (Only for PMBus)");
                    }
                    else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U)) */
                    {
                        MTB_PMBUS_LOG_DBG("Received byte protocol");
                        inst->state |= MTB_PMBUS_STATE_DIR_RD | MTB_PMBUS_STATE_RECEIVED_BYTE_PROT;

                        /* Call the User callback to update data before sending */
                        if (inst->cfg->gen_callback != NULL)
                        {
                            inst->cfg->gen_callback(MTB_PMBUS_RECEIVE_BYTE_EVENT);
                        }
                        inst->byte_to_send = MTB_PMBUS_RECEIVED_BYTE_SIZE;
                        inst->int_buff[0U] = inst->received_byte;
                    }
                }
                else
                {
                    inst->state |= MTB_PMBUS_STATE_DIR_WR;
                }

                /* Set default cmd and lookup tables */
                inst->active_cmd_tbl = inst->cfg->cmd_table;
                inst->active_lookup_tbl = inst->cmd_lookup_tbl;
            }
        }
    }
#if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)
    else if (((addr & MTB_PMBUS_ADDR_MASK) == MTB_PMBUS_ALERT_RESPONSE_ADDR) && inst->smbalert_is_trig &&
             inst->cfg->enable_smbalert)
    {
        MTB_PMBUS_LOG_DBG("Alert Response Addr");
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
        mtb_pmbus_int_crc_calc(inst, addr);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */

        inst->state |= MTB_PMBUS_STATE_ALERT_RESP_ADDR | MTB_PMBUS_STATE_DIR_RD;
        inst->byte_to_send = MTB_PMBUS_ALERT_ADDR_RESPONSE_SIZE;
        inst->int_buff[0U] = inst->cfg->address << 1U;
    }
#endif /* #if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
    else if ((addr == MTB_PMBUS_ZONE_WRITE_ADDR) && inst->cfg->enable_zone && inst->cfg->enable_pmbus)
    {
        /* The Zone write needs to be always processed despite the zone configuration
         * because the ZONE_ACTIVE command shall be processed for all Zone capable devices
         */
        MTB_PMBUS_LOG_DBG("Zone Write Addr");
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
        mtb_pmbus_int_crc_calc(inst, addr);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
        inst->state |= MTB_PMBUS_STATE_ZONE_WRITE | MTB_PMBUS_STATE_DIR_WR;

        /* Set default cmd and lookup tables */
        inst->active_cmd_tbl = inst->cfg->cmd_table;
        inst->active_lookup_tbl = inst->cmd_lookup_tbl;
    }
    else if (((addr & MTB_PMBUS_ADDR_MASK) == MTB_PMBUS_ZONE_READ_ADDR) && inst->cfg->enable_zone &&
             inst->cfg->enable_pmbus)
    {
        MTB_PMBUS_LOG_DBG("Zone Read Addr");

        if ((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U)
        {
            if (!dir)
            {
                /* Error incorrect direction */
                MTB_PMBUS_LOG_WRN("Incorrect direction for Zone Read Addr");
            }
            else
            {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                if ((inst->state & MTB_PMBUS_STATE_ZONE_RETRY_RESP) == 0U)
                {
                    /* Set the next page for the active zone */
                    inst->act_page = mtb_pmbus_int_get_next_page2actzone(inst);
                    MTB_PMBUS_LOG_DBG("Set active page [%x] for zone [%x]", inst->act_page, inst->act_read_zone);
                }
                else
                {
                    /* Skip page update if arb lost occurred during previous response */
                    inst->state &= ~MTB_PMBUS_STATE_ZONE_RETRY_RESP;
                }
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                /* Change direction in state machine */
                inst->state |= MTB_PMBUS_STATE_DIR_RD;
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
                /* Reset PEC, as it is calculated only for second part of transfer */
                inst->crc = 0U;
                mtb_pmbus_int_crc_calc(inst, addr);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */

                /* The status need to be sent for all pages
                 * If command is not pages, it also should be sent for all pages
                 * If command is paged, it should be send only for supported pages
                 */
                if (inst->zone_pages < inst->num_available_zone)
                {
                    if ((inst->state & MTB_PMBUS_STATE_ZONE_READ_STATUS) != 0U)
                    {
                        MTB_PMBUS_LOG_DBG("Control byte %x", inst->cmd_ctrl_byte);

                        {
                            uint8_t zone_status = 0x0U;

                            if (inst->cfg->zone_callback != NULL)
                            {
                                if ((inst->cmd_ctrl_byte & MTB_PMBUS_ZONE_DS_MASK) != 0U)
                                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                    zone_status = inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_BYTE_REQ,
                                                                           inst->zone_sts_mask, inst->act_page);
#else
                                    zone_status = inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_BYTE_REQ,
                                                                           inst->zone_sts_mask,
                                                                           MTB_PMBUS_NO_PAGE_PHASE);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                                }
                                else
                                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                    zone_status = inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_WORD_REQ,
                                                                           inst->zone_sts_mask, inst->act_page);
#else
                                    zone_status = inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_WORD_REQ,
                                                                           inst->zone_sts_mask,
                                                                           MTB_PMBUS_NO_PAGE_PHASE);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                                }
                            }
                            else
                            {
                                MTB_PMBUS_LOG_ERR("The incorrect status is send as Zone Callback is not registered");
                            }

                            /* Put the status into internal buffer */
                            if ((inst->cmd_ctrl_byte & MTB_PMBUS_ZONE_DI_MASK) == 0U)
                            {
                                inst->int_buff[MTB_PMBUS_ZONE_READ_STS_POS] = zone_status;
                            }
                            else
                            {
                                inst->int_buff[MTB_PMBUS_ZONE_READ_STS_POS] = ~zone_status;
                            }
                            /* Put the address and page number into internal buffer */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                            if (inst->cfg->num_pages > 0U)
                            {
                                inst->int_buff[MTB_PMBUS_ZONE_READ_ADDR_POS] = ((inst->cfg->address << 1U) | 0x01U);
                                inst->int_buff[MTB_PMBUS_ZONE_READ_PAGE_POS] = inst->act_page;
                            }
                            else
                            {
                                inst->int_buff[MTB_PMBUS_ZONE_READ_ADDR_POS] = (inst->cfg->address << 1U);
                                inst->int_buff[MTB_PMBUS_ZONE_READ_PAGE_POS] = 0xFFU;
                            }
#else
                            inst->int_buff[MTB_PMBUS_ZONE_READ_ADDR_POS] = (inst->cfg->address << 1U);
                            inst->int_buff[MTB_PMBUS_ZONE_READ_PAGE_POS] = 0xFFU;
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                            inst->byte_to_send = MTB_PMBUS_ZONE_READ_STATUS_RESP_SIZE;
                            inst->byte_sent = 0U;
                        }
                    }
                    else /* Command handling */
                    {
                        if ((inst->state & MTB_PMBUS_STATE_CMD_MATCH) != 0U)
                        {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                            if (!((inst->cfg->num_pages > 0U) &&
                                  ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) != 0U)))
                            {
                                /* One response if the command does not support pages */
                                inst->num_available_zone = 1U;
                            }
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                            defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                            /* ACL read restriction (ACCESS_CONTROL bit [6]), the same as for a
                               plain read.
                             * The error makes the HAL send FFh instead of the response. */
                            if ((mtb_pmbus_get_acl(inst, inst->cmd_code_full) & MTB_PMBUS_ACL_BIT_READ_ACCESS) != 0U)
                            {
                                inst->errors |= MTB_PMBUS_ERR_RD_FROM_PROT_CMD;
                                MTB_PMBUS_LOG_WRN("Zone Read: cmd [%x] is ACL read-protected", inst->cmd_code);
                            }
                            else
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                            {
                                mtb_pmbus_int_cmd_handle_tx(inst);
                            }

                            /* A failed read leaves no response to post-process, the HAL sends FFh
                             */
                            if (inst->errors == 0U)
                            {
                                if ((inst->cmd_ctrl_byte & MTB_PMBUS_ZONE_DS_MASK) != 0U)
                                {
                                    mtb_pmbus_int_reverse_byte_order(inst->int_buff + (uint8_t)(inst->is_cmd_block),
                                                                     (uint32_t)(inst->byte_to_send) -
                                                                     (uint32_t)(inst->is_cmd_block));
                                }

                                if ((inst->cmd_ctrl_byte & MTB_PMBUS_ZONE_DI_MASK) != 0U)
                                {
                                    for (uint16_t i = 0U; i < inst->byte_to_send; i++)
                                    {
                                        inst->int_buff[i] = ~inst->int_buff[i];
                                    }
                                }

                                inst->byte_to_send += 2U;
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                if ((inst->cfg->num_pages > 0U) &&
                                    ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) != 0U))
                                {
                                    inst->int_buff[inst->byte_to_send - 2U] = ((inst->cfg->address << 1U) | 0x01U);
                                    inst->int_buff[inst->byte_to_send - 1U] = inst->act_page;
                                }
                                else
                                {
                                    inst->int_buff[inst->byte_to_send - 2U] = (inst->cfg->address << 1U);
                                    inst->int_buff[inst->byte_to_send - 1U] = 0xFFU;
                                }
#else
                                inst->int_buff[inst->byte_to_send - 2U] = (inst->cfg->address << 1U);
                                inst->int_buff[inst->byte_to_send - 1U] = 0xFFU;
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                            }
                        }
                        else
                        {
                            /* Command does not match */
                        }
                    }
                }
                else
                {
                    /* No more pages to read */
                    MTB_PMBUS_LOG_DBG("Zone doesn't have more data to read");
                    inst->zone_is_read = true;
                    status = MTB_PMBUS_NACK_BIT;
                }
            }
        }
        else
        {
            /* Set default cmd and lookup tables */
            inst->active_cmd_tbl = inst->cfg->cmd_table;
            inst->active_lookup_tbl = inst->cmd_lookup_tbl;

            inst->num_available_zone = mtb_pmbus_int_get_num_available_zone(inst);

#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
            if (inst->num_available_zone > 0U)
            {
                /* Store the current page */
                inst->stored_page = inst->act_page;
            }
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */

            inst->state |= MTB_PMBUS_STATE_ZONE_READ | MTB_PMBUS_STATE_DIR_WR;
            MTB_PMBUS_LOG_DBG("Zone Read first time");
        }
    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
    else /* Unsupported address */
    {
        /* Just ignore the address */
        status = MTB_PMBUS_NACK_BIT;
    }

    return status;
}


/* Return true for ACK and false for NACK */
bool mtb_pmbus_handle_rx(mtb_pmbus_stc_t *inst, uint8_t byte)
{
    MTB_PMBUS_LOG_DBG("RX");
    bool response = false;
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
    bool skip_data_handling = false;
    bool pages_is_act = false;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

    if (((inst->state & MTB_PMBUS_STATE_DIR_WR) != 0U) && (inst->errors == 0U))
    {
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
        if ((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U)
        {
            if (inst->byte_received > 2U)
            {
                MTB_PMBUS_LOG_WRN("(Zone Read) Controller sent too many bytes");
                skip_data_handling = true;
                inst->errors |= MTB_PMBUS_ERR_WR_TOO_MANY_BYTES;
            }
            else if (inst->byte_received == 0U)
            {
                if (inst->num_available_zone > 0U)
                {
                    MTB_PMBUS_LOG_DBG("The control byte [%x]", byte);
                    skip_data_handling = true;
                    response = true;
                    inst->cmd_ctrl_byte = byte;
                    inst->byte_received++;
                }
                else
                {
                    MTB_PMBUS_LOG_WRN("Ignored zone read operation");
                    skip_data_handling = true;
                }
            }
            else
            {
                if ((inst->cmd_ctrl_byte & MTB_PMBUS_ZONE_AR_MASK) != 0U)
                {
                    inst->state |= MTB_PMBUS_STATE_ZONE_RESP_CONTINUE;
                }

                if ((inst->cmd_ctrl_byte & MTB_PMBUS_ZONE_ST_MASK) != 0U)
                {
                    /* Handle status */
                    MTB_PMBUS_LOG_DBG("Zone Read: Handle Status");
                    inst->state |= MTB_PMBUS_STATE_ZONE_READ_STATUS;
                    inst->zone_sts_mask = byte;
                    skip_data_handling = true;
                }
                else
                {
                    /* Handle command */
                    MTB_PMBUS_LOG_DBG("Zone Read: Handle Command");
                    inst->state |= MTB_PMBUS_STATE_ZONE_READ_CMD;
                    inst->cmd_code = byte;
                }
                response = true;
                inst->byte_received++;
            }
        }
        /* The command code of a ZONE_READ is being matched */
        bool zone_cmd_byte = ((inst->state & (MTB_PMBUS_STATE_ZONE_READ_CMD | MTB_PMBUS_STATE_CMD_MATCH)) ==
                              MTB_PMBUS_STATE_ZONE_READ_CMD);

        if (!skip_data_handling)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
        {
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
            if (zone_cmd_byte &&
                ((inst->errors & MTB_PMBUS_ERR_UNSUPPORTED_CMD) == 0U) &&
                mtb_pmbus_int_zone_rd_is_prohibited(inst, byte))
            {
                /* PMBus Part I 5.6.3.7.1: NACK the command code and report the fault */
                response = false;
                inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
                MTB_PMBUS_LOG_WRN("Zone Read: cmd [%x] uses a prohibited protocol", byte);
            }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
            if ((inst->state & MTB_PMBUS_STATE_CMD_MATCH) != 0U)
            {
                /* Check if command supports write direction */
                if ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap &
                     (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) != 0U)
                {
                    /* Determine the correct lookup index */
                    uint8_t wr_prot_idx = inst->cmd_code;
                    #if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                    if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
                    {
                        wr_prot_idx = inst->cmd_pos;
                    }
                    #endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                    /* cmd_code_full encodes FE-extended commands with MTB_PMBUS_CMD_CODE_EXT
                     * in the upper byte, so a plain compare against the 8-bit standard codes
                     * naturally excludes any FE-prefixed command without an explicit ext guard. */
                    bool is_passkey_cmd = (inst->cmd_code_full == MTB_PMBUS_PASSKEY_CMD_CODE);
#if (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
                    bool is_security_block_cmd = (inst->cmd_code_full == MTB_PMBUS_SECURITY_BLOCK_CMD_CODE);
                    bool is_security_autoinc_cmd = (inst->cmd_code_full == MTB_PMBUS_SECURITY_AUTOINC_CMD_CODE);
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

                    /* Part II 11.1: a command without a write direction cannot be write protected.
                     * A write + Process Call command is ACKed and judged at STOP, see
                     * mtb_pmbus_int_wr_is_blocked(). */
                    uint32_t wr_cap = inst->active_cmd_tbl[inst->cmd_pos].cmd_cap;
                    bool wr_nack = ((wr_cap & (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) ==
                                    MTB_PMBUS_CMD_CAP_DIR_WR) && mtb_pmbus_int_wr_is_blocked(inst, wr_prot_idx);

                    if (!wr_nack)
                    {
                        /* Check if it is a Count byte*/
                        if (inst->is_cmd_block && ((inst->state & MTB_PMBUS_STATE_GOT_BYTE_COUNT) == 0U))
                        {
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                            defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                            bool passkey_stealth =
                                (is_passkey_cmd &&
                                 ((inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED) ||
                                  (inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED_OUT)));
                            /* PMBus Part II 19.3.9: 2 to 8 bytes are always accepted, longer values
                               up to
                             * the PASSKEY data_size */
                            uint8_t passkey_max_len =
                                (inst->active_cmd_tbl[inst->cmd_pos].data_size > MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN) ?
                                inst->active_cmd_tbl[inst->cmd_pos].data_size :
                                (uint8_t)MTB_PMBUS_PASSKEY_STEALTH_MAX_LEN;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                            defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                            if (passkey_stealth)
                            {
                                /* Special length rules when Locked */
                                if (byte < MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN)
                                {
                                    /* Block count below minimum — NACK, no STATUS bits */
                                    response = false;
                                    MTB_PMBUS_LOG_WRN("PASSKEY Locked: block count [%x] < %u (NACK)",
                                                      byte, MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN);
                                }
                                else if ((byte > passkey_max_len) &&
                                         (inst->passkey_state == MTB_PMBUS_PASSKEY_ST_LOCKED))
                                {
                                    /* Longer than the longest accepted passkey value: NACK, count
                                     * the attempt and report the 10.8.5 fault (Part II 19.3.9) */
                                    inst->passkey_fail_cnt++;
                                    if (inst->passkey_fail_cnt >= MTB_PMBUS_PASSKEY_MAX_FAIL_CNT)
                                    {
                                        inst->passkey_state = MTB_PMBUS_PASSKEY_ST_LOCKED_OUT;
                                        inst->errors |= MTB_PMBUS_ERR_PASSKEY_LOCKED_OUT;
                                    }
                                    inst->errors |= MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG;
                                    response = false;
                                    MTB_PMBUS_LOG_WRN(
                                        "PASSKEY Locked: block count [%x] exceeds the maximum (NACK)", byte);
                                }
                                else
                                {
                                    /* ACK every count from 2 up without error bits; LockedOut ACKs
                                     * all attempts (Part II 19.3.7). A value longer than data_size
                                     * is stored truncated. */
                                    response = true;
                                    inst->byte_requested = (uint16_t)(byte) + 1U;
                                    inst->int_buff[inst->byte_received] = byte;
                                    inst->byte_received++;
                                    inst->state |= MTB_PMBUS_STATE_GOT_BYTE_COUNT;
                                }
                            }
                            else if (is_passkey_cmd && (byte < MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN))
                            {
                                /* PMBus Part II 19.3.9: 0 or 1 byte is never a passkey value */
                                response = false;
                                MTB_PMBUS_LOG_WRN("PASSKEY: block count [%x] < %u (NACK)",
                                                  byte, MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN);
                            }
#if (defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
                            else if (is_security_block_cmd && (byte != MTB_PMBUS_SEC_BLOCK_READ_SETUP_SIZE) &&
                                     ((byte < MTB_PMBUS_BLOCK_WRITE_SIZE_MIN) ||
                                      (byte > MTB_PMBUS_BLOCK_WRITE_SIZE_MAX)))
                            {
                                /* Reject the announced block count in real time, before any
                                 * payload byte - unless it could still be a 3-byte Process Call
                                 * read-setup (fixed size, not governed by these bounds). The limits
                                 * are SMBus block lengths, so the address byte is part of the count
                                 * (Part IV Table 8). */
                                inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
                                response = false;
                                MTB_PMBUS_LOG_WRN("SECURITY_BLOCK block count [%x] out of range (NACK)", byte);
                            }
                            else if (is_security_autoinc_cmd &&
                                     ((byte < MTB_PMBUS_BLOCK_WRITE_SIZE_MIN) ||
                                      (byte > MTB_PMBUS_BLOCK_WRITE_SIZE_MAX) ||
                                      (byte > inst->sec_mem[MTB_PMBUS_SEC_MEM_WINDOW_WIDTH])))
                            {
                                /* The block count carries only data bytes (no address byte), so it
                                 * is checked directly against the write size range and the window
                                 * width, before any payload byte. */
                                inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
                                response = false;
                                MTB_PMBUS_LOG_WRN("SECURITY_AUTOINCREMENT block count [%x] out of range (NACK)",
                                                  byte);
                            }
#endif /* #if MTB_PMBUS_SEC_LEVEL >= 1U */
                            else
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                            {
                                uint8_t count_max = inst->active_cmd_tbl[inst->cmd_pos].data_size;
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                if (is_passkey_cmd)
                                {
                                    count_max = passkey_max_len;
                                }
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                                /* Block-count check; a PASSKEY value longer than data_size is
                                   stored
                                 * truncated */
                                if (byte > count_max)
                                {
                                    inst->errors |= MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG;
                                    MTB_PMBUS_LOG_WRN("Count byte [%x] exceed length", byte);
                                }
                                else
                                {
                                    /* Send ACK */
                                    response = true;

                                    /* Store count value */
                                    inst->byte_requested = (uint16_t)(byte) + 1U;
                                    inst->int_buff[inst->byte_received] = byte;
                                    inst->byte_received++;
                                    inst->state |= MTB_PMBUS_STATE_GOT_BYTE_COUNT;
                                }
                            }
                        }
                        else
                        {
                            /* Check if all data is already received */
                            if (inst->byte_received == inst->byte_requested)
                            {
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
                                /* Check if PEC is supported */
                                if (inst->cfg->enable_pec)
                                {
                                    if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap &
                                          MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) != 0U) &&
                                        ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_WR) ==
                                         0U))
                                    {
                                        inst->errors |= MTB_PMBUS_ERR_WR_TOO_MANY_BYTES;
                                        MTB_PMBUS_LOG_WRN(
                                            "Controller attempts to write too many bytes(Process Call with PEC in Write Word part) [%d]",
                                            inst->byte_received + 1U);
                                    }
                                    else if ((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) == 0U)
                                    {
                                        /* Check if PEC is correct */
                                        if (byte == inst->crc)
                                        {
                                            /* Send ACK */
                                            response = true;
                                        }
                                        else
                                        {
                                            inst->errors |= MTB_PMBUS_ERR_CORRUPTED_DATA;
                                            MTB_PMBUS_LOG_WRN("PEC [%x] is not correct. Exp [%x]", byte, inst->crc);
                                        }
                                        inst->state |= MTB_PMBUS_STATE_PEC_IS_EXECUTED;
                                    }
                                    else
                                    {
                                        inst->errors |= MTB_PMBUS_ERR_WR_TOO_MANY_BYTES;
                                        MTB_PMBUS_LOG_WRN("Controller attempts to write too many bytes (PEC) [%d]",
                                                          inst->byte_received + 1U);
                                    }
                                }
                                else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
                                {
                                    inst->errors |= MTB_PMBUS_ERR_WR_TOO_MANY_BYTES;
                                    MTB_PMBUS_LOG_WRN("Controller attempts to write too many bytes [%d]",
                                                      inst->byte_received + 1U);
                                }
                            }
                            else
                            {
                                /* Store byte into internal buffer to use it by pre-implemented
                                   commands */
                                inst->int_buff[inst->byte_received] = byte;
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                bool is_invalid_data = false;
                                /* Last data byte of a PASSKEY comparison that the Middleware makes:
                                   it
                                   decides ACK or NACK, whatever the callback returns */
                                uint8_t passkey_decision = MTB_PMBUS_PASSKEY_DECISION_NONE;

                                if (is_passkey_cmd && ((inst->byte_received + 1U) == inst->byte_requested))
                                {
                                    passkey_decision = mtb_pmbus_int_passkey_last_byte_isr(inst);
                                }
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                if (inst->cfg->enable_pmbus &&
                                    (inst->cmd_code_full == MTB_PMBUS_WRITE_PROTECT_CMD_CODE) &&
                                    !mtb_pmbus_int_wp_value_is_valid(byte))
                                {
                                    /* Part II 11.1, 10.9.3: a value outside Table 6 is invalid
                                       data. 01h-03h are manufacturer specified and the Middleware
                                       defines none. */
                                    response = false;
                                    inst->errors |= MTB_PMBUS_ERR_INVALID_DATA;
                                    is_invalid_data = true;
                                }
                                else
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                                if (((inst->active_lookup_tbl[wr_prot_idx].flags & MTB_PMBUS_CMD_FLAG_NO_WR_BYTE_EVT) ==
                                     0U) &&
                                    (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL))
                                {
                                    response = inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_WRITE_BYTE,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                                            (int32_t)inst->act_page,
#else
                                                                                            MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                                            (int32_t)inst->act_phase,
#else
                                                                                            MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                                            byte,
                                                                                            inst->byte_received - 1U);
#else
                                                                                            byte);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                                }
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                                else if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
                                {
                                    response = mtb_pmbus_int_impl_cmd_handler(inst, MTB_PMBUS_CMD_WRITE_BYTE);
                                }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
                                else
                                {
                                    response = true;
                                }
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                if (MTB_PMBUS_PASSKEY_DECISION_NONE != passkey_decision)
                                {
                                    response = (MTB_PMBUS_PASSKEY_DECISION_ACK == passkey_decision);
                                    if (!response)
                                    {
                                        /* Part II 19.3.4 item 2, 10.9.3 */
                                        inst->errors |= MTB_PMBUS_ERR_INVALID_DATA;
                                        is_invalid_data = true;
                                    }
                                }

                                /* PASSKEY Locked or LockedOut: never NACK a data byte (19.3.5) */
                                if (!response && mtb_pmbus_int_passkey_is_hidden(inst))
                                {
                                    response = true;
                                }
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */

                                if (response)
                                {
                                    inst->byte_received++;
                                    MTB_PMBUS_LOG_DBG("WR Byte [%x]", byte);
                                }
                                else
                                {
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                    if (!is_invalid_data)
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                                    {
                                        inst->errors |= MTB_PMBUS_ERR_APP_NACK_BYTE;
                                        MTB_PMBUS_LOG_WRN("Application sends Nack on byte [%x]", byte);
                                    }
                                }
                            }
                        }
                    }
                    else
                    {
                        inst->errors |= MTB_PMBUS_ERR_WR_TO_PROT_CMD;
                        MTB_PMBUS_LOG_WRN("Cmd [%x] is protected against write", inst->cmd_code);
                    }
                }
                else
                {
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
                    if (inst->cmd_code_full == MTB_PMBUS_READ_NONCE_CMD_CODE)
                    {
                        /* Part II 19.4.1: a write to READ_NONCE is an unsupported command code
                         * fault (10.9.2), not the invalid data of 10.9.3. */
                        inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
                    }
                    else
#endif /* #if (MTB_PMBUS_SUPPORT_SECURITY && MTB_PMBUS_SEC_LEVEL >= 1U) */
                    {
                        inst->errors |= MTB_PMBUS_ERR_REQ_WR_FOR_RD_ONLY;
                    }
                    MTB_PMBUS_LOG_WRN("Cmd [%x] doesn't support write dir", inst->cmd_code);
                }
            }
            else if ((inst->errors & MTB_PMBUS_ERR_UNSUPPORTED_CMD) == 0U)
            {
#if ((defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)))
                if ((inst->state & MTB_PMBUS_STATE_ZONE_WRITE) != 0U)
                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                    if (inst->cfg->num_pages != 0U)
                    {
                        /* Find if at least one page has an active Zone */
                        for (uint8_t i = 0U; i < inst->cfg->num_pages; i++)
                        {
                            if ((inst->act_write_zone == inst->write_zones[i]) ||
                                ((inst->act_write_zone == MTB_PMBUS_ZONE_ALL) &&
                                 (inst->write_zones[i] != MTB_PMBUS_ZONE_NONE)))
                            {
                                pages_is_act = true;
                                MTB_PMBUS_LOG_DBG("Page [%x] has active zone [%x]", i, inst->act_write_zone);
                                break;
                            }
                        }
                    }
                    else
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                    {
                        /* If page is not supported, check the global zone */
                        if ((inst->act_write_zone == inst->write_zones[0U]) ||
                            ((inst->act_write_zone == MTB_PMBUS_ZONE_ALL) &&
                             (inst->write_zones[0U] != MTB_PMBUS_ZONE_NONE)))
                        {
                            pages_is_act = true;
                            MTB_PMBUS_LOG_DBG("Target has active zone [%x]", inst->act_write_zone);
                        }
                    }
                }
#endif \
                /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) &&
                   (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                /* Check if implemented commands are present */
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                if ((inst->cfg->impl_cmd_mask != 0U) && inst->cfg->enable_pmbus)
                {
                    /* Find the implemented command */
                    uint8_t i = mtb_pmbus_int_impl_cmd_slot(byte);

                    if ((i != MTB_PMBUS_IMPL_SLOT_NONE) &&
                        ((inst->pre_impl_cmd_lookup_tbl[i].flags &
                          (MTB_PMBUS_CMD_FLAG_IS_PRESENT | MTB_PMBUS_CMD_FLAG_IS_ENABLED)) ==
                         (MTB_PMBUS_CMD_FLAG_IS_PRESENT | MTB_PMBUS_CMD_FLAG_IS_ENABLED)))
                    {
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                        if (((inst->state & MTB_PMBUS_STATE_ZONE_WRITE) != 0U) &&
#if (defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U))
                            (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE_CODE != byte) &&
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U)) */
                            (!pages_is_act))
                        {
                            /* Ignore the command, Send NACK */

                            /* Set state to impl command to skip user's command processing */
                            inst->state = MTB_PMBUS_STATE_IMPL_CMD;
                            MTB_PMBUS_LOG_DBG("Zone Write: Cmd [%x] is ignored", byte);
                        }
                        else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                        {
                            /* Store the command position */
                            inst->cmd_pos = i;

                            /* Switch command table */
                            inst->active_cmd_tbl = inst->pre_impl_cmd_table;
                            inst->active_lookup_tbl = inst->pre_impl_cmd_lookup_tbl;

                            inst->state |= MTB_PMBUS_STATE_CMD_MATCH | MTB_PMBUS_STATE_IMPL_CMD;

                            inst->cmd_code = byte;
                            inst->cmd_code_full = inst->cmd_code;

                            inst->byte_requested = inst->active_cmd_tbl[inst->cmd_pos].data_size;

                            if ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_BLOCK) != 0U)
                            {
                                inst->is_cmd_block = true;
                            }

                            /* In case of PAGE_PLUS or P2_PLUS cmds, receive response from
                               mtb_pmbus_int_handle_p_plus_cmd */
                            response = mtb_pmbus_int_impl_cmd_handler(inst, MTB_PMBUS_CMD_MATCH);

                            MTB_PMBUS_LOG_DBG("Cmd [%x] is pre-impl", byte);
                        }
                    }
                }
                if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) == 0U)
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
                {
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                    if (((inst->state & MTB_PMBUS_STATE_ZONE_WRITE) == 0U) || (pages_is_act))
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                    {
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
                        /* Check if extended commands are supported */
                        if ((inst->ext_cmd_en) &&
                            ((byte == MTB_PMBUS_CMD_CODE_EXT) && ((inst->state & MTB_PMUBS_STATE_CMD_MATCH_EXT) == 0U)))
                        {
                            /* Switch command table */
                            inst->active_cmd_tbl = inst->cfg->ext_cmd_table;
                            inst->active_lookup_tbl = inst->ext_cmd_lookup_tbl;

                            /* Update State Machine: Extended Code */
                            inst->state |= MTB_PMUBS_STATE_CMD_MATCH_EXT;
                            MTB_PMBUS_LOG_DBG("Cmd [%x] is extended", byte);

                            /* Send ACK */
                            response = true;
                        }
                        /* Check if command is present in command table */
                        else if ((inst->active_lookup_tbl[byte].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U)
#else
                        if ((inst->active_lookup_tbl[byte].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
                        {
                            MTB_PMBUS_LOG_DBG("Cmd [%x] is supported", byte);

                            /* Check if command is enabled */
                            if ((inst->active_lookup_tbl[byte].flags & MTB_PMBUS_CMD_FLAG_IS_ENABLED) != 0U)
                            {
                                /* Store the command position */
                                inst->cmd_pos = inst->active_lookup_tbl[byte].cmd_pos;
                                /* Send ACK on command code */
                                response = true;

                                /* Call the command callback */
                                if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                                {
                                    bool result = inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_MATCH,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                                               (int32_t)inst->act_page,
#else
                                                                                               MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                                               (int32_t)inst->act_phase,
#else
                                                                                               MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                                               0U, 0U);
#else
                                                                                               0U);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                                    if (((inst->active_lookup_tbl[byte].flags & MTB_PMBUS_CMD_FLAG_IS_ENABLED) == 0U) ||
                                        !result)
                                    {
                                        /* Send NACK on command code if user disable it in the c */
                                        response = false;
                                    }
                                }

                                if (response)
                                {
                                    /* Update State Machine: Cmd code is received */
                                    inst->state |= MTB_PMBUS_STATE_CMD_MATCH;

                                    inst->cmd_code = byte;
                                    inst->active_lookup_tbl[inst->cmd_code].flags |= MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE;

    #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
                                    if ((inst->state & MTB_PMUBS_STATE_CMD_MATCH_EXT) != 0U)
                                    {
                                        inst->cmd_code_full = (uint16_t)MTB_PMBUS_CMD_CODE_EXT |
                                                              ((uint16_t)(inst->cmd_code) << MTB_PMBUS_CMD_EXT_POS);
                                    }
                                    else
    #endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
                                    {
                                        inst->cmd_code_full = inst->cmd_code;
                                    }

                                    inst->byte_requested = inst->active_cmd_tbl[inst->cmd_pos].data_size;

                                    if ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_BLOCK) != 0U)
                                    {
                                        inst->is_cmd_block = true;
                                    }
#if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)
                                    if (((inst->state & MTB_PMBUS_STATE_PAGE_PLUS_CMD) != 0U) ||
                                        ((inst->state & MTB_PMBUS_STATE_P2_PLUS_CMD) != 0U))
                                    {
                                        /* Check and adjust embedded cmd */
                                        response = mtb_pmbus_int_handle_p_plus_cmd(inst);
                                        MTB_PMBUS_LOG_DBG("Cmd [%x] is embedded and %s", byte,
                                                          (response ? "accepted" : "not valid"));
                                    }
                                    else
#endif /* #if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U) */
                                    {
                                        MTB_PMBUS_LOG_DBG("Cmd [%x] is accepted", byte);
                                    }
                                }
                                /* Command is ignored */
                                else
                                {
                                    inst->state |= MTB_PMBUS_CMD_IS_IGNORED;
                                    inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
                                    MTB_PMBUS_LOG_WRN("Cmd [%x] is not enabled (Callback)", byte);
                                }
                            }
                            else
                            {
                                inst->state |= MTB_PMBUS_CMD_IS_IGNORED;
                                inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
                                MTB_PMBUS_LOG_WRN("Cmd [%x] is not enabled", byte);
                            }
                        }
                        else
                        {
                            inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
                            MTB_PMBUS_LOG_WRN("Cmd [%x] is not supported", byte);
                        }
                    }
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                    else
                    {
                        inst->state |= MTB_PMBUS_CMD_IS_IGNORED;
                        MTB_PMBUS_LOG_DBG("Cmd [%x] is ignored", byte);
                    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                }
            }
            else
            {
                /* Unsupported command */
            }
        }
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
        if (zone_cmd_byte &&
            ((inst->state & MTB_PMBUS_STATE_CMD_MATCH) == 0U) &&
            ((inst->errors & MTB_PMBUS_ERR_UNSUPPORTED_CMD) != 0U))
        {
            /* PMBus Part II 10.9.2: NACK the unsupported command code of a ZONE_READ as well */
            response = false;
        }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
        if ((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) == 0U)
        {
            mtb_pmbus_int_crc_calc(inst, byte);
        }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
    }

    return response;
}


void mtb_pmbus_handle_restart(mtb_pmbus_stc_t *inst)
{
    MTB_PMBUS_LOG_DBG("RE");

    if (((inst->state & MTB_PMBUS_STATE_DIR_RD) != 0U) && (inst->tx_filler_cnt != 0U) &&
        (MTB_PMBUS_RD_END_MORE == mtb_pmbus_int_get_rd_end(inst)))
    {
        inst->errors |= MTB_PMBUS_ERR_RD_TOO_MANY_BYTES;
        MTB_PMBUS_LOG_WRN("Too many bytes is requested");
    }
    inst->tx_filler_cnt = 0U;

    /* The Re-Start condition can be handled only if the target address
     * are received
     */
    if ((inst->state & MTB_PMBUS_STATE_TARGET_ADDR_MATCH_1) != 0U)
    {
        /* Reset the number of requested byte for case when the command supports read and process
           call and
         * gets the just read request
         */
        if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_RD) != 0U)
            && ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) != 0U))
        {
            if (inst->byte_received == 0U)
            {
                MTB_PMBUS_LOG_DBG("Reset byte_requested");
                inst->byte_requested = 0U;
            }
        }
    }
    else
    {
#if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U))
        if (!inst->cfg->enable_pmbus)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U)) */
        {
            /* If the Target Address is not received, set the state to prevent
             * the Group Command Protocol to be processed in the next transfer
             */
            inst->state |= MTB_PMBUS_STATE_TARGET_ADDR_NOT_MATCH;
        }
    }
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
    if (((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U) && ((inst->state & MTB_PMBUS_STATE_DIR_RD) != 0U))
    {
        if (!inst->zone_is_read)
        {
            if ((inst->errors & MTB_PMBUS_ERR_ARB_LOST) == 0U)
            {
                if ((inst->state & MTB_PMBUS_STATE_ZONE_READ_STATUS) == 0U)
                {
                    if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                    {
                        (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_READ_DONE,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                           (int32_t)inst->act_page,
#else
                                                                           MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                           (int32_t)inst->act_phase,
#else
                                                                           MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                           0xFFU, 0U);
#else
                                                                           0xFFU);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                    }
                }
                inst->zone_pages++;
            }
            else
            {
                inst->errors &= ~((uint64_t)MTB_PMBUS_ERR_ARB_LOST);
                if ((inst->state & MTB_PMBUS_STATE_ZONE_RESP_CONTINUE) == 0U)
                {
                    inst->zone_pages++;
                }
                else
                {
                    inst->state |= MTB_PMBUS_STATE_ZONE_RETRY_RESP;
                }
            }
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
            if ((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) != 0U)
            {
                inst->state &= ~MTB_PMBUS_STATE_PEC_IS_EXECUTED;
            }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
        }
    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

    /* Always clear the direction */
    inst->state &= ~(MTB_PMBUS_STATE_DIR_WR | MTB_PMBUS_STATE_DIR_RD);
}


void mtb_pmbus_handle_tx(mtb_pmbus_stc_t *inst, uint8_t **data_ptr, uint16_t *size)
{
    MTB_PMBUS_LOG_DBG("TX");

    /* Update the pointer to external buffer */
    *data_ptr = inst->int_buff;
    /* Set the default size */
    *size = 1U;

    if (((inst->state & MTB_PMBUS_STATE_DIR_RD) != 0U) && (inst->errors == 0U)
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
        && !inst->zone_is_read
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
        )
    {
        if (inst->byte_sent == 0U)
        {
            inst->byte_sent = inst->byte_to_send;
            inst->tx_filler_cnt = 0U;
            *size = inst->byte_to_send;

            for (uint16_t i = 0U; i < inst->byte_to_send; i++)
            {
                MTB_PMBUS_LOG_DBG("RD Byte:%x", inst->int_buff[i]);
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
                mtb_pmbus_int_crc_calc(inst, inst->int_buff[i]);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
            }
        }
        else
        {
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
            if (((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) == 0U) && inst->cfg->enable_pec)
            {
                inst->int_buff[0U] = inst->crc;
                inst->state |= MTB_PMBUS_STATE_PEC_IS_EXECUTED;
            }
            else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */
            {
                /* The PDL can request the next byte before the controller NACKs the last one,
                 * so an over-read is decided at STOP or RESTART from the bytes left
                 * in the TX FIFO. */
                inst->int_buff[0U] = MTB_PMBUS_EXTRA_BYTE_VAL;
                if (inst->tx_filler_cnt < MTB_PMBUS_TX_FILLER_CNT_MAX)
                {
                    inst->tx_filler_cnt++;
                }
                MTB_PMBUS_LOG_DBG("Filler byte queued");
            }
        }
    }
    else
    {
        inst->int_buff[0U] = MTB_PMBUS_EXTRA_BYTE_VAL;
    }
}


/* A write that ends at STOP without a data byte is a write attempt to a protected command too, even
 * a Send Byte command that has no byte to NACK (Part II 19.2.6.1, 10.9.3). */
static bool mtb_pmbus_int_empty_write_is_blocked(const mtb_pmbus_stc_t *inst)
{
    const mtb_pmbus_stc_config_cmd_t *cmd = &inst->active_cmd_tbl[inst->cmd_pos];
    uint8_t idx = inst->cmd_code;

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
    if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
    {
        idx = inst->cmd_pos;
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

    return ((cmd->cmd_cap & MTB_PMBUS_CMD_CAP_DIR_WR) != 0U) && (inst->byte_received == 0U) &&
           mtb_pmbus_int_wr_is_blocked(inst, idx);
}


void mtb_pmbus_handle_stop(mtb_pmbus_stc_t *inst)
{
    MTB_PMBUS_LOG_DBG("STOP");

#if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U))
    if (!inst->cfg->enable_pmbus)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U)) */
    {
        /* Reset the state to allow the Group Command Protocol to be processed
         * in the next transfer after the Stop condition.
         */
        inst->state &= ~MTB_PMBUS_STATE_TARGET_ADDR_NOT_MATCH;
    }

    /* The Stop condition can be handled only if any supported addresses
     * are received
     */
    if ((inst->state & (
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
             MTB_PMBUS_STATE_ZONE_WRITE |
             MTB_PMBUS_STATE_ZONE_READ |
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
#if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)
             MTB_PMBUS_STATE_ALERT_RESP_ADDR |
#endif /* #if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U) */
#if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U))
             MTB_PMBUS_STATE_GENERAL_CALL_ADDR |
#endif /* #if (defined(MTB_PMBUS_SUPPORT_GEN_CALL_ADDR) && (MTB_PMBUS_SUPPORT_GEN_CALL_ADDR != 0U)) */
             MTB_PMBUS_STATE_TARGET_ADDR_MATCH_1)) != 0U)
    {
        mtb_pmbus_int_rd_end_t rd_end = MTB_PMBUS_RD_END_EXACT;

        if ((inst->state & MTB_PMBUS_STATE_DIR_RD) != 0U)
        {
            rd_end = mtb_pmbus_int_get_rd_end(inst);
            if (MTB_PMBUS_RD_END_MORE == rd_end)
            {
                inst->errors |= MTB_PMBUS_ERR_RD_TOO_MANY_BYTES;
                MTB_PMBUS_LOG_WRN("Too many bytes is requested");
            }
        }

        /* Check if error is present */
        if (inst->errors == 0U)
        {
            if ((inst->state & MTB_PMBUS_CMD_IS_IGNORED) == 0U)
            {
                if (((inst->state & MTB_PMBUS_STATE_CMD_MATCH) == 0U)
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                    && ((inst->state & MTB_PMBUS_STATE_ZONE_READ_STATUS) == 0U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                    )
                {
#if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)
                    if ((inst->state & MTB_PMBUS_STATE_ALERT_RESP_ADDR) != 0U)
                    {
                        if (inst->byte_sent == MTB_PMBUS_ALERT_ADDR_RESPONSE_SIZE)
                        {
                            if (inst->cfg->gen_callback != NULL)
                            {
                                inst->cfg->gen_callback(MTB_PMBUS_ALERT_RESPONSE_ADDR_EVENT);
                            }

                            if (inst->smbalert_mode == MTB_PMBUS_SMBALERT_MODE_AUTO)
                            {
                                MTB_PMBUS_LOG_DBG("Clear SMBALERT signal");
                                mtb_pmbus_smbalert_clear_signal(inst);
                            }
                        }
                    }
                    else
#endif /* #if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U) */
                    {
                        if ((inst->state & MTB_PMBUS_STATE_RECEIVED_BYTE_PROT) != 0U)
                        {
                            /* Receive byte protocol */
                            if (MTB_PMBUS_RD_END_LESS != rd_end)
                            {
                                if (inst->cfg->gen_callback != NULL)
                                {
                                    inst->cfg->gen_callback(MTB_PMBUS_RECEIVE_BYTE_CMPLT_EVENT);
                                }
                            }
                            else
                            {
                                if (inst->cfg->gen_callback != NULL)
                                {
                                    inst->cfg->gen_callback(MTB_PMBUS_QUICK_CMD_RD_EVENT);
                                }
                            }
                        }
                        else
                        {
                            if (inst->cfg->gen_callback != NULL)
                            {
                                inst->cfg->gen_callback(MTB_PMBUS_QUICK_CMD_WR_EVENT);
                            }
                        }
                    }
                }
                else
                {
                    if ((inst->state & MTB_PMBUS_STATE_DIR_RD) != 0U)
                    {
                        if (MTB_PMBUS_RD_END_LESS == rd_end)
                        {
                            inst->errors |= MTB_PMBUS_ERR_RD_LESS_BYTES;
                            MTB_PMBUS_LOG_DBG("Less bytes are sent");
                        }
                        else
                        {
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                            if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
                            {
                                (void)mtb_pmbus_int_impl_cmd_handler(inst, MTB_PMBUS_CMD_READ_DONE);
                            }
                            else
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
                            {
                                /* Call the command callback */
                                if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                                {
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                                    if ((inst->state & MTB_PMBUS_STATE_ZONE_READ_STATUS) == 0U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                                    {
                                        /* Ignore the return status as it is not applicable for this
                                           event */
                                        (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_READ_DONE,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                                           (int32_t)inst->act_page,
#else
                                                                                           MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                                           (int32_t)inst->act_phase,
#else
                                                                                           MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                                           0U, 0U);
#else
                                                                                           0U);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                                    }
                                    inst->active_lookup_tbl[inst->cmd_code].flags |= MTB_PMBUS_CMD_FLAG_IS_TRANSMITTED;
                                }
                            }
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                            if (((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U) &&
                                ((inst->state & MTB_PMBUS_STATE_ZONE_READ_STATUS) != 0U)
                                && !inst->zone_is_read)
                            {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                (void)inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_CMPLT, inst->zone_sts_mask,
                                                               inst->act_page);
#else
                                (void)inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_CMPLT, inst->zone_sts_mask,
                                                               MTB_PMBUS_NO_PAGE_PHASE);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                            }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                        }
                    }
                    else
                    {
                        uint8_t wr_prot_idx = inst->cmd_code;
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                        if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
                        {
                            wr_prot_idx = inst->cmd_pos;
                        }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

                        /* A write + Process Call command is not NACKed on its first byte, as the
                           bytes may belong to a read. A write that ends here with STOP is discarded
                           (Part II 11.1, 10.9.3). */
                        if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap &
                              (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) ==
                             (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) &&
                            mtb_pmbus_int_wr_is_blocked(inst, wr_prot_idx))
                        {
                            inst->errors |= MTB_PMBUS_ERR_WR_TO_PROT_CMD;
                            MTB_PMBUS_LOG_WRN("Cmd [%x] is protected against write", inst->cmd_code);
                        }
                        /* The handler of the case when the command supports process call without
                           write (process call only, or read and process call), but gets a write
                           request. */
                        else if ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap &
                                  (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) ==
                                 MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)
                        {
                            inst->errors |= MTB_PMBUS_ERR_REQ_WR_FOR_PC_ONLY;
                            MTB_PMBUS_LOG_WRN("Cmd [%x] doesn't support write transaction",
                                              inst->active_cmd_tbl[inst->cmd_pos].cmd_code);
                        }
                        else if (mtb_pmbus_int_empty_write_is_blocked(inst))
                        {
                            inst->errors |= MTB_PMBUS_ERR_WR_TO_PROT_CMD;
                            MTB_PMBUS_LOG_WRN("Cmd [%x] is protected against write", inst->cmd_code);
                        }
                        else
                        {
                            /* Check if all requested data is received */
                            if (inst->byte_received == inst->byte_requested)
                            {
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
                                /* Store data */
                                if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
                                {
                                    (void)mtb_pmbus_int_impl_cmd_handler(inst, MTB_PMBUS_CMD_WRITE_DONE);
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                    /* ACL Write Once [2] for pre-implemented commands.
                                     * Only a write ending with STOP consumes it,
                                     * not the read use of a Process Call (Sr) */
                                    mtb_pmbus_int_acl_write_once_isr(inst);
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                                }
                                else
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
                                {
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
                                    if (((inst->cmd_code_full == MTB_PMBUS_PASSKEY_CMD_CODE) ||
                                         ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap &
                                           MTB_PMBUS_CMD_CAP_PEC_MANDATORY) != 0U)) &&
                                        inst->cfg->enable_pec &&
                                        ((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) == 0U))
                                    {
                                        inst->errors |= MTB_PMBUS_ERR_PEC_REQUIRED;
                                        MTB_PMBUS_LOG_WRN("Write to cmd [%x] rejected: PEC is mandatory",
                                                          inst->active_cmd_tbl[inst->cmd_pos].cmd_code);
                                    }
                                    else
#endif /* #if MTB_PMBUS_SUPPORT_PEC */
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                                    {
                                        mtb_pmbus_int_update_data(inst);
                                        /* Call the command callback */
                                        if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                                        {
                                            /* Ignore the return status as it is not applicable for
                                               this
                                               event */
                                            (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_WRITE_DONE,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                                               (int32_t)inst->act_page,
#else
                                                                                               MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                                               (int32_t)inst->act_phase,
#else
                                                                                               MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                                               0U, 0U);
#else
                                                                                               0U);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                                            inst->active_lookup_tbl[inst->cmd_code].flags |=
                                                MTB_PMBUS_CMD_FLAG_IS_TRANSMITTED;
                                        }
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                                        defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                                        /* ACL Write Once [2]: auto-lock after first successful
                                           write
                                         * (normal write STOP path) */
                                        mtb_pmbus_int_acl_write_once_isr(inst);
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                                    } /* end PEC-mandatory else block */
                                }
                            }
                            else
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
                            defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
                            /* A truncated PASSKEY write is not a fault while Locked or LockedOut
                             * (Part II 19.3.5, 19.3.7); it is neither counted nor processed */
                            if (!mtb_pmbus_int_passkey_is_hidden(inst))
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
                            {
                                inst->errors |= MTB_PMBUS_ERR_WR_LESS_BYTES;
                                MTB_PMBUS_LOG_WRN("Less bytes are received");
                            }
                        }
                    }
                    if (inst->errors == 0U)
                    {
                        /* Temporarily clear state to allow user use command APIs inside of this
                           callback */
                        uint32_t state_temp = inst->state;
                        inst->state = 0U;
                        inst->active_lookup_tbl[inst->cmd_code].flags &= (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE);
                        /* Call the command callback */
                        if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                        {
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
                            if ((state_temp & MTB_PMBUS_STATE_ZONE_READ_STATUS) == 0U)
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
                            {
                                (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_DONE,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                                   (int32_t)inst->act_page,
#else
                                                                                   MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                                   (int32_t)inst->act_phase,
#else
                                                                                   MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                                   0U, 0U);
#else
                                                                                   0U);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                            }
                        }
                        /* Restore state */
                        inst->state = state_temp;
                    }
                }
            }
        }

        if (inst->errors != 0U)
        {
#if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)
            /* Clear the arbitration lost event for alert response address */
            if ((inst->state & MTB_PMBUS_STATE_ALERT_RESP_ADDR) != 0U)
            {
                inst->errors &= ~((uint64_t)MTB_PMBUS_ERR_ARB_LOST);
            }
#endif /* #if defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U) */

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
            if ((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U)
            {
                if (inst->errors == MTB_PMBUS_ERR_ARB_LOST)
                {
                    inst->errors &= ~((uint64_t)MTB_PMBUS_ERR_ARB_LOST);
                }
            }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

            /* Clear the arbitration lost event if the MTB_PMBUS_STATE_RECEIVED_BYTE_PROT
             * is set, as these two conditions means that Quick Command with Read direction
             * is occurred on the Bus */
            if ((inst->errors == MTB_PMBUS_ERR_ARB_LOST) &&
                ((inst->state & MTB_PMBUS_STATE_RECEIVED_BYTE_PROT) != 0U) && (!mtb_pmbus_hal_is_tx_cmpl(inst)))
            {
                inst->errors &= ~((uint64_t)MTB_PMBUS_ERR_ARB_LOST);
                if (inst->cfg->gen_callback != NULL)
                {
                    inst->cfg->gen_callback(MTB_PMBUS_QUICK_CMD_RD_EVENT);
                }
            }
        }

        mtb_pmbus_int_reset_state(inst);
    }
}


void mtb_pmbus_handle_arb_lost(mtb_pmbus_stc_t *inst)
{
    inst->errors |= MTB_PMBUS_ERR_ARB_LOST;

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
    if ((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U)
    {
        if (!inst->zone_is_read)
        {
            if ((inst->state & MTB_PMBUS_STATE_ZONE_READ_STATUS) == 0U)
            {
                if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
                {
                    (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_ARB_LOST,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                       (int32_t)inst->act_page,
#else
                                                                       MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                       (int32_t)inst->act_phase,
#else
                                                                       MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                       0xFFU, 0U);
#else
                                                                       0xFFU);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
                }
            }
            else
            {
                if (inst->cfg->zone_callback != NULL)
                {
                    (void)inst->cfg->zone_callback(MTB_PMBUS_ZONE_READ_STATUS_ARB_LOST, inst->zone_sts_mask,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                   inst->act_page
#else
                                                   MTB_PMBUS_NO_PAGE_PHASE
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                                                   );
                }
            }
        }
    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
}


void mtb_pmbus_handle_bus_error(mtb_pmbus_stc_t *inst)
{
    MTB_PMBUS_LOG_WRN("Bus error");
    inst->errors |= MTB_PMBUS_ERR_BUS_ERROR;
    mtb_pmbus_int_reset_state(inst);
}


#if (defined (MTB_PMBUS_ENABLE_TIMEOUT) && (MTB_PMBUS_ENABLE_TIMEOUT == 1U))
void mtb_pmbus_handle_timeout(mtb_pmbus_stc_t *inst)
{
    MTB_PMBUS_LOG_WRN("25 ms Timeout");
    inst->errors |= MTB_PMBUS_ERR_TIMEOUT;
    mtb_pmbus_int_reset_state(inst);
}
#endif /* #if (defined (MTB_PMBUS_ENABLE_TIMEOUT) && (MTB_PMBUS_ENABLE_TIMEOUT == 1U)) */

#if (defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U))
void mtb_pmbus_handle_hnp(mtb_pmbus_stc_t *inst, mtb_pmbus_host_notify_events_t event)
{
    mtb_pmbus_host_notify_events_t event_local = event;

    if ((inst->state & MTB_PMBUS_STATE_HOST_NOTIFY) != 0U)
    {
        if ((event_local == MTB_PMBUS_HOST_NOTIFY_ERROR) || (event_local == MTB_PMBUS_HOST_NOTIFY_ARB_LOST))
        {
            mtb_pmbus_hal_hnp_abort(inst);
        }

        if (inst->cfg->hnp_callback != NULL)
        {
            inst->cfg->hnp_callback(event_local);
        }

        mtb_pmbus_int_reset_state(inst);
    }
}
#endif /* #if(defined (MTB_PMBUS_SUPPORT_HOST_NOTIFY) && (MTB_PMBUS_SUPPORT_HOST_NOTIFY != 0U)) */

static mtb_pmbus_int_rd_end_t mtb_pmbus_int_get_rd_end(mtb_pmbus_stc_t *inst)
{
    mtb_pmbus_int_rd_end_t rd_end = MTB_PMBUS_RD_END_EXACT;
    uint32_t pending = mtb_pmbus_hal_get_tx_pending(inst);
    uint32_t optional = (uint32_t)inst->tx_filler_cnt;

#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
    /* In the read phase the flag is set only when the PEC byte was queued */
    if ((inst->state & MTB_PMBUS_STATE_PEC_IS_EXECUTED) != 0U)
    {
        optional++;
    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */

    /* Fillers are queued last: one was clocked out only if fewer bytes than fillers are left */
    if (pending < (uint32_t)inst->tx_filler_cnt)
    {
        rd_end = MTB_PMBUS_RD_END_MORE;
    }
    else if (pending > optional)
    {
        rd_end = MTB_PMBUS_RD_END_LESS;
    }
    else
    {
        /* All data bytes were read */
    }

    return rd_end;
}


static void mtb_pmbus_int_update_data(mtb_pmbus_stc_t *inst)
{
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
    int32_t page =
        ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) ==
         0U) ? MTB_PMBUS_NO_PAGE_PHASE : (int32_t)inst->act_page;
#else
    int32_t page = MTB_PMBUS_NO_PAGE_PHASE;
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
    int32_t phase =
        ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PHASE) ==
         0U) ? MTB_PMBUS_NO_PAGE_PHASE : (int32_t)inst->act_phase;
#else
    int32_t phase = MTB_PMBUS_NO_PAGE_PHASE;
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
    uint32_t len = (uint32_t)(inst->byte_received) - (uint32_t)(inst->is_cmd_block);

    /* A PASSKEY value longer than its data_size (Part II 19.3.9) is stored truncated */
    if (len > (uint32_t)inst->active_cmd_tbl[inst->cmd_pos].data_size)
    {
        len = (uint32_t)inst->active_cmd_tbl[inst->cmd_pos].data_size;
    }

#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) && (defined(MTB_PMBUS_PHASES_NUM) && \
    (MTB_PMBUS_PHASES_NUM != 0U))
    if ((page == (int32_t)MTB_PMBUS_PAGE_ALL) && (phase == (int32_t)MTB_PMBUS_PHASE_ALL))
    {
        for (int32_t i = 0; i < (int32_t)inst->cfg->num_pages; i++)
        {
            for (int32_t j = 0; j < (int32_t)inst->cfg->num_phases; j++)
            {
                MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", i, j);
                (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, i, j,
                                                        inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
            }
        }
    }
    else if (page == (int32_t)MTB_PMBUS_PAGE_ALL)
    {
        for (int32_t i = 0; (i < (int32_t)inst->cfg->num_pages); i++)
        {
            MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", i, phase);
            (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, i, phase,
                                                    inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
        }
    }
    else if (phase == (int32_t)MTB_PMBUS_PHASE_ALL)
    {
        for (int32_t i = 0; i < (int32_t)inst->cfg->num_phases; i++)
        {
            MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", page, i);
            (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, page, i,
                                                    inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
        }
    }
    else
#elif (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
    if (page == (int32_t)MTB_PMBUS_PAGE_ALL)
    {
        for (int32_t i = 0; i < (int32_t)inst->cfg->num_pages; i++)
        {
            MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", i, phase);
            (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, i, phase,
                                                    inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
        }
    }
    else
#elif (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
    if (phase == (int32_t)MTB_PMBUS_PHASE_ALL)
    {
        for (int32_t i = 0; i < (int32_t)inst->cfg->num_phases; i++)
        {
            MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", page, i);
            (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, page, i,
                                                    inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
        }
    }
    else
#endif /* if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) &&
          (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
    {
#if ((defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) && (defined(MTB_PMBUS_PAGES_NUM) && \
        (MTB_PMBUS_PAGES_NUM != 0U)))
        if (((inst->state & MTB_PMBUS_STATE_ZONE_WRITE) != 0U) && (inst->cfg->num_pages != 0U))
        {
            for (int32_t i = 0; i < (int32_t)inst->cfg->num_pages; i++)
            {
                if ((inst->act_write_zone == inst->write_zones[i]) ||
                    ((inst->act_write_zone == MTB_PMBUS_ZONE_ALL) && (inst->write_zones[i] != MTB_PMBUS_ZONE_NONE)))
                {
                    MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", i, phase);
                    (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, i, phase,
                                                            inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
                }
            }
        }
        else
#endif \
        /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) &&
           (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
        {
            MTB_PMBUS_LOG_DBG("Store data for page [%" PRIi32 "] phase [%" PRIi32 "]", page, phase);
            (void)mtb_pmbus_cmd_update_data_ext_isr(inst, inst->cmd_code_full, page, phase,
                                                    inst->int_buff + (uint8_t)(inst->is_cmd_block), len);
        }
    }
}


#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
__STATIC_FORCEINLINE void mtb_pmbus_int_crc_calc(mtb_pmbus_stc_t *inst, uint8_t byte)
{
    if ((inst->cfg->enable_pec) && !((bool)inst->errors))
    {
        inst->crc = mtb_pmbus_int_crc8_update(inst->crc, byte);
    }
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)) */

#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
static void mtb_pmbus_int_reverse_byte_order(uint8_t *array, uint32_t length)
{
    uint8_t temp;
    for (uint16_t i = 0U; i < (length / 2U); i++)
    {
        temp = array[i];
        array[i] = array[length - 1U - i];
        array[length - 1U - i] = temp;
    }
}


/* PMBus Part I 5.6.3.7.1: the commands that use Send Byte, Process Call or Block Write-Block Read
   Process Call
 * shall not be used to initiate a ZONE_READ. */
static bool mtb_pmbus_int_zone_rd_is_prohibited(const mtb_pmbus_stc_t *inst, uint8_t code)
{
    const mtb_pmbus_stc_config_cmd_t *cmd = NULL;
    bool result = false;
    const uint8_t found = (MTB_PMBUS_CMD_FLAG_IS_PRESENT | MTB_PMBUS_CMD_FLAG_IS_ENABLED);

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
    if ((inst->cfg->impl_cmd_mask != 0U) && inst->cfg->enable_pmbus)
    {
        uint8_t slot = mtb_pmbus_int_impl_cmd_slot(code);

        if ((slot != MTB_PMBUS_IMPL_SLOT_NONE) &&
            ((inst->pre_impl_cmd_lookup_tbl[slot].flags & found) == found))
        {
            cmd = &inst->pre_impl_cmd_table[slot];
        }
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    /* The extended command prefix is not a command */
    if (!(inst->ext_cmd_en && (code == MTB_PMBUS_CMD_CODE_EXT) &&
          ((inst->state & MTB_PMUBS_STATE_CMD_MATCH_EXT) == 0U)))
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    {
        if ((cmd == NULL) && ((inst->active_lookup_tbl[code].flags & found) == found))
        {
            cmd = &inst->active_cmd_tbl[inst->active_lookup_tbl[code].cmd_pos];
        }
    }

    if (cmd != NULL)
    {
        /* Process Call: no Read protocol. Send Byte: no data. */
        bool is_process_call = (((uint32_t)cmd->cmd_cap & MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) != 0U) &&
                               (((uint32_t)cmd->cmd_cap & MTB_PMBUS_CMD_CAP_DIR_RD) == 0U);
        bool is_send_byte = (cmd->data_size == 0U) && (((uint32_t)cmd->cmd_cap & MTB_PMBUS_CMD_CAP_BLOCK) == 0U);

        result = is_process_call || is_send_byte;
    }

    return result;
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
__STATIC_INLINE uint8_t mtb_pmbus_int_impl_cmd_slot(uint8_t cmd_code)
{
    uint8_t slot;

    switch (cmd_code)
    {
#if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)
        case MTB_PMBUS_IMPL_CMD_REVISION_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_REVISION;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)
        case MTB_PMBUS_IMPL_CMD_CAPABILITY_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_CAPABILITY;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U)
        case MTB_PMBUS_IMPL_CMD_QUERY_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_QUERY;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U)
        case MTB_PMBUS_IMPL_CMD_PAGE_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_PAGE;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U)
        case MTB_PMBUS_IMPL_CMD_PHASE_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_PHASE;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U)
        case MTB_PMBUS_IMPL_CMD_ZONE_CONFIG_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_ZONE_CONFIG;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U)
        case MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_ZONE_ACTIVE;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U)
        case MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_WRITE;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U)
        case MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_PAGE_PLUS_READ;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U)
        case MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_P2_PLUS_WRITE;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U)
        case MTB_PMBUS_IMPL_CMD_P2_PLUS_READ_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_P2_PLUS_READ;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)
        case MTB_PMBUS_IMPL_CMD_SMBALERT_MASK_CODE:
            slot = MTB_PMBUS_IMPL_SLOT_SMBALERT_MASK;
            break;
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U) */
        default:
            slot = MTB_PMBUS_IMPL_SLOT_NONE;
            break;
    }

    return slot;
}


static bool mtb_pmbus_int_impl_cmd_handler(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = false;

    switch (inst->cmd_code)
    {
#if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)
        case MTB_PMBUS_IMPL_CMD_REVISION_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_rev(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)
        case MTB_PMBUS_IMPL_CMD_CAPABILITY_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_capability(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U)
        case MTB_PMBUS_IMPL_CMD_QUERY_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_query(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U)
        case MTB_PMBUS_IMPL_CMD_PAGE_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_page(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U)
        case MTB_PMBUS_IMPL_CMD_PHASE_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_phase(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U)
        case MTB_PMBUS_IMPL_CMD_ZONE_CONFIG_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_zone_cfg(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U)
        case MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_zone_act(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U)
        case MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_page_plus_write(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U)
        case MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_page_plus_read(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U)
        case MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_p2_plus_write(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U)
        case MTB_PMBUS_IMPL_CMD_P2_PLUS_READ_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_p2_plus_read(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U) */
#if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)
        case MTB_PMBUS_IMPL_CMD_SMBALERT_MASK_CODE:
        {
            status = mtb_pmbus_int_impl_cmd_smbalert_mask(inst, event);
            break;
        }
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U) */

        default:
            /* Do nothing */
            break;
    }

#if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)
    if ((((inst->state & MTB_PMBUS_STATE_PAGE_PLUS_CMD) != 0U) ||
         ((inst->state & MTB_PMBUS_STATE_P2_PLUS_CMD) != 0U)) && (event == MTB_PMBUS_CMD_MATCH))
    {
        /* Check and adjust embedded cmd */
        status = mtb_pmbus_int_handle_p_plus_cmd(inst);
        MTB_PMBUS_LOG_DBG("Cmd [%x] is embedded and %s", inst->cmd_code, (status ? "accepted" : "not valid"));
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U) */

    return status;
}
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U)
static bool mtb_pmbus_int_impl_cmd_rev(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        /* Only one PMBus revision is supported in this Middleware version */
        if (inst->cfg->revision == MTB_PMBUS_REVISION_1_4)
        {
            /* Middleware supports only the same revision for Part 1 and Part 2 specification */
            inst->int_buff[0U] = MTB_PMBUS_REV_1_4;
            inst->byte_to_send = MTB_PMBUS_IMPL_CMD_REVISION_SIZE;
        }
        else if (inst->cfg->revision == MTB_PMBUS_REVISION_1_5)
        {
            inst->int_buff[0U] = MTB_PMBUS_REV_1_5;
            inst->byte_to_send = MTB_PMBUS_IMPL_CMD_REVISION_SIZE;
        }
        else
        {
            /* Unknown revision — return no data */
        }
    }

    /* Always return true */
    return true;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_REVISION) && (MTB_PMBUS_IMPL_CMD_REVISION != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U)
static bool mtb_pmbus_int_impl_cmd_capability(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        inst->int_buff[0U] =
#if (defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U))
            ((uint8_t)(inst->cfg->enable_pec) << MTB_PMBUS_CAPABILITY_PEC_POS) |
#else
            (0U << MTB_PMBUS_CAPABILITY_PEC_POS) |
#endif
            ((uint8_t)(inst->cfg->speed) << MTB_PMBUS_CAPABILITY_SPEED_POS) |
#if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U))
            ((inst->cfg->enable_smbalert ? 1U : 0U) << MTB_PMBUS_CAPABILITY_SMBALERT_POS) |
#else
            (0U << MTB_PMBUS_CAPABILITY_SMBALERT_POS) |
#endif /* #if (defined(MTB_PMBUS_SUPPORT_SMBALERT) && (MTB_PMBUS_SUPPORT_SMBALERT != 0U)) */
            ((uint8_t)(inst->cfg->enable_ieee_format) << MTB_PMBUS_CAPABILITY_FORMAT_POS);
        inst->byte_to_send = MTB_PMBUS_IMPL_CMD_CAPABILITY_SIZE;
    }

    /* Always return true */
    return true;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_CAPABILITY) && (MTB_PMBUS_IMPL_CMD_CAPABILITY != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U)
static bool mtb_pmbus_int_impl_cmd_query(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = true;

    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        /* Read the command code from internal buffer */
        uint8_t cmd_code = inst->int_buff[1U];
        /* Check if command is present in command table */
        bool cmd_is_present = ((inst->cmd_lookup_tbl[cmd_code].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U);
        uint32_t cmd_cap = cmd_is_present ? inst->cfg->cmd_table[inst->cmd_lookup_tbl[cmd_code].cmd_pos].cmd_cap : 0U;
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
        if (!cmd_is_present)
        {
            uint8_t cmd_slot = mtb_pmbus_int_impl_cmd_slot(cmd_code);
            if ((cmd_slot != MTB_PMBUS_IMPL_SLOT_NONE) &&
                ((inst->pre_impl_cmd_lookup_tbl[cmd_slot].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U))
            {
                cmd_is_present = true;
                cmd_cap = inst->pre_impl_cmd_table[cmd_slot].cmd_cap;
            }
        }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
        /* Set block count to 1 */
        inst->int_buff[0U] = 0x01U;
        inst->int_buff[1U] = ((uint8_t)(cmd_is_present) << MTB_PMBUS_QUERY_CMD_SUP_POS) |
                             (cmd_is_present ?
                              (uint8_t)(
                                  (((uint16_t)((cmd_cap & MTB_PMBUS_CMD_CAP_DIR_WR) != 0U) <<
                                    MTB_PMBUS_QUERY_CMD_SUP_WR_POS) |
                                   ((uint8_t)((cmd_cap &
                                               (MTB_PMBUS_CMD_CAP_DIR_RD | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) != 0U)
                                    << MTB_PMBUS_QUERY_CMD_SUP_RD_POS) |
                                   (uint16_t)(((cmd_cap >> MTB_PMBUS_CMD_CAP_FORMAT_POS) &
                                               MTB_PMBUS_CMD_CAP_FORMAT_MASK)
                                              << MTB_PMBUS_QUERY_CMD_FORMAT_POS))
                                  ) : 0U);
        inst->byte_to_send = MTB_PMBUS_IMPL_CMD_QUERY_SIZE;
    }

    return status;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_QUERY) && (MTB_PMBUS_IMPL_CMD_QUERY != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U)
static bool mtb_pmbus_int_impl_cmd_page(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = true;

    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        inst->int_buff[0U] = inst->act_page;
        inst->byte_to_send = MTB_PMBUS_IMPL_CMD_PAGE_SIZE;
    }
    else if (MTB_PMBUS_CMD_WRITE_DONE == event)
    {
        if ((inst->int_buff[0U] < inst->cfg->num_pages) || (inst->int_buff[0U] == MTB_PMBUS_PAGE_ALL))
        {
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U))
            if (inst->cfg->page_callback != NULL)
            {
                uint8_t ret = inst->cfg->page_callback(MTB_PMBUS_CMD_PAGE, true, inst->int_buff[0U]);
                status = (ret == 0U) ? false : true;
            }
            if (status)
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) */
            {
                inst->act_page = inst->int_buff[0U];
                MTB_PMBUS_LOG_DBG("New PAGE [%x]", inst->act_page);
            }
        }
        else
        {
            /* If Page number is out of scope, then drop the data */
            inst->errors |= MTB_PMBUS_ERR_INVALID_PAGE;
            MTB_PMBUS_LOG_WRN("The PAGE num is out of range [%x]", inst->int_buff[0U]);
        }
    }
    else
    {
        /* Unhandled event */
    }

    return status;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE) && (MTB_PMBUS_IMPL_CMD_PAGE != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U)
static bool mtb_pmbus_int_impl_cmd_phase(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = true;

    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        inst->int_buff[0U] = inst->act_phase;
        inst->byte_to_send = MTB_PMBUS_IMPL_CMD_PHASE_SIZE;
    }
    else if (MTB_PMBUS_CMD_WRITE_DONE == event)
    {
        if ((inst->int_buff[0U] < inst->cfg->num_phases) || (inst->int_buff[0U] == MTB_PMBUS_PHASE_ALL))
        {
#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
            if (inst->cfg->phase_callback != NULL)
            {
                uint8_t ret = inst->cfg->phase_callback(MTB_PMBUS_CMD_PHASE, true, inst->int_buff[0U]);
                status = (ret == 0U) ? false : true;
            }
            if (status)
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) */
            {
                inst->act_phase = inst->int_buff[0U];
                MTB_PMBUS_LOG_DBG("New PHASE [%x]", inst->act_phase);
            }
        }
        else
        {
            /* If Phase number is out of scope, then drop the data */
            inst->errors |= MTB_PMBUS_ERR_INVALID_PHASE;
            MTB_PMBUS_LOG_WRN("The PHASE num is out of range [%x]", inst->int_buff[0U]);
        }
    }
    else
    {
        /* Unhandled event */
    }

    return status;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PHASE) && (MTB_PMBUS_IMPL_CMD_PHASE != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U)
static bool mtb_pmbus_int_impl_cmd_zone_cfg(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = true;

    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
        inst->int_buff[0U] = inst->write_zones[inst->act_page];
        inst->int_buff[1U] = inst->read_zones[inst->act_page];
#else
        inst->int_buff[0U] = inst->write_zones[0U];
        inst->int_buff[1U] = inst->read_zones[0U];
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
        inst->byte_to_send = MTB_PMBUS_IMPL_CMD_ZONE_CONFIG_SIZE;
    }
    else if (MTB_PMBUS_CMD_WRITE_BYTE == event)
    {
        /* The first byte is received */
        if (inst->byte_received == 0U)
        {
            if ((inst->int_buff[0U] <= MTB_PMBUS_ZONE_MAX_NUM) || (inst->int_buff[0U] == MTB_PMBUS_ZONE_NONE))
            {
#if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U))
                if (inst->cfg->zone_callback != NULL)
                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                    uint8_t ret =
                        inst->cfg->zone_callback(MTB_PMBUS_ZONE_CONFIG_WR, inst->int_buff[0U], inst->act_page);
#else
                    uint8_t ret = inst->cfg->zone_callback(MTB_PMBUS_ZONE_CONFIG_WR, inst->int_buff[0U], 0U);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                    status = (ret == 0U) ? false : true;
                }
#endif /* #if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U)) */
            }
            else
            {
                /* If Write Zone number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_ZONE_VALUE_OUT_OF_RANGE;
                MTB_PMBUS_LOG_WRN("The WRITE ZONE num is out of range [%x]", inst->int_buff[0U]);
            }
        }
        /* The second byte is received */
        else if (inst->byte_received == 1U)
        {
            if ((inst->int_buff[1U] <= MTB_PMBUS_ZONE_MAX_NUM) || (inst->int_buff[1U] == MTB_PMBUS_ZONE_NONE))
            {
#if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U))
                if (inst->cfg->zone_callback != NULL)
                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                    uint8_t ret =
                        inst->cfg->zone_callback(MTB_PMBUS_ZONE_CONFIG_RD, inst->int_buff[1U], inst->act_page);
#else
                    uint8_t ret = inst->cfg->zone_callback(MTB_PMBUS_ZONE_CONFIG_RD, inst->int_buff[1U], 0U);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                    status = (ret == 0U) ? false : true;
                }
                if (status)
#endif /* #if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U)) */
                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                    inst->write_zones[inst->act_page] = inst->int_buff[0U];
                    MTB_PMBUS_LOG_DBG("New WRITE ZONE [%x] for page [%x]", inst->int_buff[0U], inst->act_page);
                    inst->read_zones[inst->act_page] = inst->int_buff[1U];
                    MTB_PMBUS_LOG_DBG("New READ ZONE [%x] for page [%x]", inst->int_buff[1U], inst->act_page);
#else
                    inst->write_zones[0U] = inst->int_buff[0U];
                    MTB_PMBUS_LOG_DBG("New WRITE ZONE [%x]", inst->int_buff[0U]);
                    inst->read_zones[0U] = inst->int_buff[1U];
                    MTB_PMBUS_LOG_DBG("New READ ZONE [%x]", inst->int_buff[1U]);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                }
            }
            else
            {
                /* If Write Zone number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_ZONE_VALUE_OUT_OF_RANGE;
                MTB_PMBUS_LOG_WRN("The READ ZONE num is out of range [%x]", inst->int_buff[0U]);
            }
        }
        else
        {
            /* Do nothing */
        }
    }
    else
    {
        /* Do nothing, not supported event for this command */
    }

    return status;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_CONFIG) && (MTB_PMBUS_IMPL_CMD_ZONE_CONFIG != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U)
static bool mtb_pmbus_int_impl_cmd_zone_act(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = true;

    if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        inst->int_buff[0U] = inst->act_write_zone;
        inst->int_buff[1U] = inst->act_read_zone;
        inst->byte_to_send = MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE_SIZE;
    }
    else if (MTB_PMBUS_CMD_WRITE_BYTE == event)
    {
        /* The first byte is received */
        if (inst->byte_received == 0U)
        {
            if ((inst->int_buff[0U] <= MTB_PMBUS_ZONE_MAX_NUM) || (inst->int_buff[0U] == MTB_PMBUS_ZONE_ALL))
            {
#if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U))
                if (inst->cfg->zone_callback != NULL)
                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                    uint8_t ret =
                        inst->cfg->zone_callback(MTB_PMBUS_ZONE_ACTIVE_WR, inst->int_buff[0U], inst->act_page);
#else
                    uint8_t ret = inst->cfg->zone_callback(MTB_PMBUS_ZONE_ACTIVE_WR, inst->int_buff[0U], 0U);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                    status = (ret == 0U) ? false : true;
                }
#endif /* #if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U)) */
            }
            else
            {
                /* If Write Zone number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_ZONE_VALUE_OUT_OF_RANGE;
                MTB_PMBUS_LOG_WRN("The WRITE ZONE num is out of range [%x]", inst->int_buff[0U]);
            }
        }
        /* The second byte is received */
        else if (inst->byte_received == 1U)
        {
            if ((inst->int_buff[1U] <= MTB_PMBUS_ZONE_MAX_NUM) || (inst->int_buff[1U] == MTB_PMBUS_ZONE_ALL))
            {
#if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U))
                if (inst->cfg->zone_callback != NULL)
                {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                    uint8_t ret =
                        inst->cfg->zone_callback(MTB_PMBUS_ZONE_ACTIVE_RD, inst->int_buff[1U], inst->act_page);
#else
                    uint8_t ret = inst->cfg->zone_callback(MTB_PMBUS_ZONE_ACTIVE_RD, inst->int_buff[1U], 0U);
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
                    status = (ret == 0U) ? false : true;
                }
                if (status)
#endif /* #if (defined(MTB_PMBUS_ZONE_SEL_ADV) && (MTB_PMBUS_ZONE_SEL_ADV != 0U)) */
                {
                    inst->act_write_zone  = inst->int_buff[0U];
                    MTB_PMBUS_LOG_DBG("New active WRITE ZONE [%x]", inst->int_buff[0U]);
                    inst->act_read_zone  = inst->int_buff[1U];
                    MTB_PMBUS_LOG_DBG("New active READ ZONE [%x]", inst->int_buff[1U]);
                }
            }
            else
            {
                /* If Write Zone number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_ZONE_VALUE_OUT_OF_RANGE;
                MTB_PMBUS_LOG_WRN("The READ ZONE num is out of range [%x]", inst->int_buff[0U]);
            }
        }
        else
        {
            /* Do nothing */
        }
    }
    else
    {
        /* Do nothing, not supported event for this command */
    }

    return status;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE) && (MTB_PMBUS_IMPL_CMD_ZONE_ACTIVE != 0U) */

#if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U)
static bool mtb_pmbus_int_impl_cmd_page_plus_common(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event, bool is_write)
{
    bool status = true;

    if (MTB_PMBUS_CMD_WRITE_BYTE == event)
    {
        if (inst->int_buff[0U] < MTB_PMBUS_PAGE_PLUS_MIN_BLOCK_SIZE)
        {
            status = false;
            MTB_PMBUS_LOG_WRN("PAGE_PLUS_%s command, block count is less than 2: %x",
                              is_write ? "WRITE" : "READ", inst->int_buff[0U]);
        }
        else if (inst->byte_received == MTB_PMBUS_PAGE_PLUS_SUP_DATA_SIZE)
        {
            if (!((inst->int_buff[1U] < inst->cfg->num_pages) || (inst->int_buff[1U] == MTB_PMBUS_PAGE_ALL)))
            {
                /* If Page number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_INVALID_PAGE;
                MTB_PMBUS_LOG_WRN("The PAGE num is out of range [%x]", inst->int_buff[1U]);
            }
            else
            {
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U))
                if (inst->cfg->page_callback != NULL)
                {
                    uint8_t ret = inst->cfg->page_callback(MTB_PMBUS_CMD_PAGE_PLUS, is_write, inst->int_buff[1U]);
                    status = (ret == 0U) ? false : true;
                }
                if (status)
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) */
                {
                    /* Store active page and replace it with the new one */
                    inst->state |= MTB_PMBUS_STATE_PAGE_PLUS_CMD;
                    MTB_PMBUS_LOG_DBG("PAGE_PLUS_%s COMMAND - SET STATE",
                                      is_write ? "WRITE" : "READ");
                    inst->stored_page = inst->act_page;
                    inst->act_page    = inst->int_buff[1U];
                    MTB_PMBUS_LOG_DBG("PAGE_PLUS_%s command, new PAGE [%x]",
                                      is_write ? "WRITE" : "READ", inst->act_page);
                    /* Reset the state for upcoming command */
                    inst->state &= ~(MTB_PMBUS_STATE_CMD_MATCH | MTB_PMBUS_STATE_IMPL_CMD);
                    inst->active_cmd_tbl = inst->cfg->cmd_table;
                    inst->active_lookup_tbl = inst->cmd_lookup_tbl;
                    inst->is_cmd_block = false;
                }
            }
        }
        else
        {
            /* Do nothing */
        }
    }

    return status;
}
#endif /* #if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U)
static bool mtb_pmbus_int_impl_cmd_page_plus_write(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    return mtb_pmbus_int_impl_cmd_page_plus_common(inst, event, true);
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_WRITE != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U)
static bool mtb_pmbus_int_impl_cmd_page_plus_read(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    return mtb_pmbus_int_impl_cmd_page_plus_common(inst, event, false);
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_PAGE_PLUS_READ != 0U) */

#if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U)
static bool mtb_pmbus_int_impl_cmd_p2_plus_common(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event, bool is_write)
{
    bool status = true;
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U))
    bool status_page = true;
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) */
#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
    bool status_phase = true;
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) */

    if (MTB_PMBUS_CMD_WRITE_BYTE == event)
    {
        if (inst->int_buff[0U] < MTB_PMBUS_P2_PLUS_MIN_BLOCK_SIZE)
        {
            status = false;
            MTB_PMBUS_LOG_WRN("P2_PLUS_%s command, block count is less than 3: %x",
                              is_write ? "WRITE" : "READ", inst->int_buff[0U]);
        }
        else if (inst->byte_received == MTB_PMBUS_P2_PLUS_SUP_DATA_SIZE)
        {
            if (!((inst->int_buff[2U] < inst->cfg->num_phases) || (inst->int_buff[2U] == MTB_PMBUS_PHASE_ALL)))
            {
                /* If Phase number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_INVALID_PHASE;
                MTB_PMBUS_LOG_WRN("The PHASE num is out of range [%x]", inst->int_buff[2U]);
            }
            else if (!((inst->int_buff[1U] < inst->cfg->num_pages) || (inst->int_buff[1U] == MTB_PMBUS_PAGE_ALL)))
            {
                /* If Page number is out of scope, then drop the data */
                inst->errors |= MTB_PMBUS_ERR_INVALID_PAGE;
                MTB_PMBUS_LOG_WRN("The PAGE num is out of range [%x]", inst->int_buff[1U]);
            }
            else
            {
                /* Store active page and phase and replace them with the new ones */
                inst->state |= MTB_PMBUS_STATE_P2_PLUS_CMD;
                MTB_PMBUS_LOG_DBG("P2_PLUS_%s COMMAND - SET STATE",
                                  is_write ? "WRITE" : "READ");
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U))
                if (inst->cfg->page_callback != NULL)
                {
                    uint8_t ret = inst->cfg->page_callback(MTB_PMBUS_CMD_PAGE_P2_PLUS, is_write, inst->int_buff[1U]);
                    status_page = (ret == 0U) ? false : true;
                }
                if (status_page)
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) */
                {
                    inst->stored_page = inst->act_page;
                    inst->act_page    = inst->int_buff[1U];
                    MTB_PMBUS_LOG_DBG("P2_PLUS_%s command, new PAGE [%x]",
                                      is_write ? "WRITE" : "READ", inst->act_page);
                }
#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
                if (inst->cfg->phase_callback != NULL)
                {
                    uint8_t ret = inst->cfg->phase_callback(MTB_PMBUS_CMD_PHASE_P2_PLUS, is_write, inst->int_buff[2U]);
                    status_phase = (ret == 0U) ? false : true;
                }
                if (status_phase)
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) */
                {
                    inst->stored_phase = inst->act_phase;
                    inst->act_phase    = inst->int_buff[2U];
                    MTB_PMBUS_LOG_DBG("P2_PLUS_%s command, new PHASE [%x]",
                                      is_write ? "WRITE" : "READ", inst->act_phase);
                }
                /* Reset the state for upcoming command */
                inst->state &= ~(MTB_PMBUS_STATE_CMD_MATCH | MTB_PMBUS_STATE_IMPL_CMD);
                inst->active_cmd_tbl = inst->cfg->cmd_table;
                inst->active_lookup_tbl = inst->cmd_lookup_tbl;
                inst->is_cmd_block = false;
            }
        }
        else
        {
            /* Do nothing */
        }
    }

    return (status
#if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U))
            && status_page
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PAGE_SEL_ADV != 0U)) */
#if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U))
            && status_phase
#endif /* #if (defined(MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV) && (MTB_PMBUS_IMPL_CMD_PHASE_SEL_ADV != 0U)) */
            );
}
#endif /* #if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U)
static bool mtb_pmbus_int_impl_cmd_p2_plus_write(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    return mtb_pmbus_int_impl_cmd_p2_plus_common(inst, event, true);
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_WRITE != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U)
static bool mtb_pmbus_int_impl_cmd_p2_plus_read(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    return mtb_pmbus_int_impl_cmd_p2_plus_common(inst, event, false);
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_P2_PLUS_READ) && (MTB_PMBUS_IMPL_CMD_P2_PLUS_READ != 0U) */

#if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U)
/* Find the pre-populated table slot for status_cmd_code (see
 * mtb_pmbus_int_smbalert_mask_init_tbl(), called at init). Returns NULL if status_cmd_code
 * is not one of the standard or application-configured manufacturer-specific STATUS_x
 * command codes SMBALERT_MASK supports - the table is never grown at runtime, so an
 * unrecognized code is rejected rather than silently claiming a slot. */
mtb_pmbus_smbalert_mask_entry_t* mtb_pmbus_int_smbalert_mask_find_slot(mtb_pmbus_stc_t *inst,
                                                                       uint8_t status_cmd_code)
{
    mtb_pmbus_smbalert_mask_entry_t *found_slot = NULL;
    uint32_t i = 0U;

    while ((i < MTB_PMBUS_SMBALERT_MASK_TABLE_SIZE) && (found_slot == NULL))
    {
        if (inst->smbalert_mask_tbl[i].cmd_code == status_cmd_code)
        {
            found_slot = &inst->smbalert_mask_tbl[i];
        }
        i++;
    }

    return found_slot;
}


/* Handles the SMBALERT_MASK (0x1B) command.
 * cmd_cap intentionally omits MTB_PMBUS_CMD_CAP_BLOCK (see MTB_PMBUS_IMPL_CMD_SMBALERT_MASK_CAP),
 * so both write-phase data bytes are collected into int_buff[0]/int_buff[1] by the generic
 * fixed-size accumulation path, regardless of which of the two wire protocols is in progress:
 * - Write Word (STOP after 2 bytes): int_buff[0] = STATUS_x command code, int_buff[1] = mask.
 * - Block Write-Block Read Process Call (Sr after 2 bytes):
 *   int_buff[0] = block count, expected to be exactly 1 (single mask byte); validated at
 *   MTB_PMBUS_CMD_READ_REQ, see below,
 *   int_buff[1] = STATUS_x command code being queried.
 *
 * Both wire protocols send the same number of data bytes before diverging (STOP vs. a repeated
 * START into a read), so MTB_PMBUS_CMD_WRITE_DONE alone does not indicate which protocol is in
 * progress. mtb_pmbus_cmd_process_call_wr_done() disambiguates this: it reports whether the
 * current WRITE_DONE occurred for the Process Call read's write-phase (true) or for a genuine
 * standalone Write Word (false), since the two are dispatched from separate, mutually exclusive
 * code paths in the ISR. */
static bool mtb_pmbus_int_impl_cmd_smbalert_mask(mtb_pmbus_stc_t *inst, mtb_pmbus_cmd_events_t event)
{
    bool status = true;

    if (MTB_PMBUS_CMD_WRITE_DONE == event)
    {
        bool is_process_call = false;

        (void)mtb_pmbus_cmd_process_call_wr_done(inst, &is_process_call);

        if (!is_process_call)
        {
            /* Genuine Write Word: commit the STATUS_x command code and mask to the table. */
            uint8_t status_cmd_code = inst->int_buff[0U];
            mtb_pmbus_smbalert_mask_entry_t *slot = mtb_pmbus_int_smbalert_mask_find_slot(inst, status_cmd_code);

            if (slot != NULL)
            {
                slot->mask = inst->int_buff[1U];
            }
            else
            {
                /* status_cmd_code is not a standard or configured manufacturer-specific STATUS_x
                   command. The STOP condition has already occurred by this point (WRITE_DONE), so
                   the transaction cannot be NACKed; drop the request and log it, matching the
                   pattern used by other pre-implemented commands for out-of-range values (e.g.
                   mtb_pmbus_int_impl_cmd_page). */
                inst->errors |= MTB_PMBUS_ERR_INVALID_STATUS_CMD_FOR_MASK;
                MTB_PMBUS_LOG_WRN("SMBALERT_MASK unsupported STATUS cmd [%x]", status_cmd_code);
            }
        }
        /* else: this is the write-phase of the process-call read (int_buff holds the block
           count and the queried STATUS_x code, not a value to commit) - the response is built
           below, at MTB_PMBUS_CMD_READ_REQ. */
    }
    else if (MTB_PMBUS_CMD_READ_REQ == event)
    {
        uint8_t block_count = inst->int_buff[0U];

        if (block_count != 0x01U)
        {
            /* Malformed request: the Process Call read requires exactly 1 data byte (single
               mask byte) in both directions. Reject without building a response, matching the
               ACL-read-protected precedent above (int_buff/byte_to_send left unset - controller
               receives 0xFF). */
            inst->errors |= MTB_PMBUS_ERR_INVALID_BLOCK_COUNT;
            MTB_PMBUS_LOG_WRN("SMBALERT_MASK invalid block count [%x], expected 1", block_count);
        }
        else
        {
            uint8_t status_cmd_code = inst->int_buff[1U];
            mtb_pmbus_smbalert_mask_entry_t *slot = mtb_pmbus_int_smbalert_mask_find_slot(inst, status_cmd_code);

            if (slot == NULL)
            {
                /* Not a standard or configured manufacturer-specific STATUS_x command: reject
                   without building a response (int_buff/byte_to_send left unset - controller
                   receives 0xFF), same as the invalid block count case above. */
                inst->errors |= MTB_PMBUS_ERR_INVALID_STATUS_CMD_FOR_MASK;
                MTB_PMBUS_LOG_WRN("SMBALERT_MASK unsupported STATUS cmd [%x]", status_cmd_code);
            }
            else
            {
                inst->int_buff[0U] = 0x01U;
                inst->int_buff[1U] = slot->mask;
                inst->byte_to_send = MTB_PMBUS_IMPL_CMD_SMBALERT_MASK_SIZE;
            }
        }
    }
    else
    {
        /* Unhandled event */
    }

    return status;
}
#endif /* #if defined(MTB_PMBUS_IMPL_CMD_SMBALERT_MASK) && (MTB_PMBUS_IMPL_CMD_SMBALERT_MASK != 0U) */

#if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)
static bool mtb_pmbus_int_handle_p_plus_cmd(mtb_pmbus_stc_t *inst)
{
    bool status = false;
#if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U)
    bool is_page_plus = ((inst->state & MTB_PMBUS_STATE_PAGE_PLUS_CMD) != 0U);

    if (is_page_plus)
    {
        if ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) == 0U)
        {
            /* If the command does not support PAGE, then it is not allowed to use PAGE_PLUS command
             */
            inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
            MTB_PMBUS_LOG_WRN("Cmd [%x] does not support PAGE and cannot be used with PAGE_PLUS command",
                              inst->active_cmd_tbl[inst->cmd_pos].cmd_code);
        }
        else if (inst->is_cmd_block &&
                 ((inst->int_buff[0] - MTB_PMBUS_PAGE_PLUS_MIN_BLOCK_SIZE) >
                  inst->active_cmd_tbl[inst->cmd_pos].data_size))
        {
            /* Byte count exceed length for embedded block command */
            inst->errors |= MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG;
            MTB_PMBUS_LOG_WRN("Count byte [%x] exceed length for embedded cmd",
                              inst->int_buff[0] - MTB_PMBUS_PAGE_PLUS_MIN_BLOCK_SIZE);
        }
        else
        {
            status = true;
        }
    }
    else
#endif /* #if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U) */
    {
#if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U)
        if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PHASE) == 0U) ||
            ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) == 0U))
        {
            /* If the command does not support PAGE and PHASE, then it is not allowed to use P2_PLUS
               command */
            inst->errors |= MTB_PMBUS_ERR_UNSUPPORTED_CMD;
            MTB_PMBUS_LOG_WRN("Cmd [%x] does not support PAGE or PHASE and cannot be used with P2_PLUS command",
                              inst->active_cmd_tbl[inst->cmd_pos].cmd_code);
        }
        else if (inst->is_cmd_block &&
                 ((inst->int_buff[0] - MTB_PMBUS_P2_PLUS_MIN_BLOCK_SIZE) >
                  inst->active_cmd_tbl[inst->cmd_pos].data_size))
        {
            /* Byte count exceed length for embedded block command */
            inst->errors |= MTB_PMBUS_ERR_BYTE_COUNT_TOO_BIG;
            MTB_PMBUS_LOG_WRN("Count byte [%x] exceed length for embedded cmd",
                              inst->int_buff[0] - MTB_PMBUS_P2_PLUS_MIN_BLOCK_SIZE);
        }
        else
        {
            status = true;
        }
#endif /* #if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U) */
    }

    if (status)
    {
        if (!inst->is_cmd_block)
        {
            inst->byte_received = 0U;
        }
        else
        {
#if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U)
            if (is_page_plus)
            {
                inst->byte_requested = (uint16_t)inst->int_buff[0U] - MTB_PMBUS_PAGE_PLUS_SUP_DATA_SIZE;
            }
            else
#endif /* #if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U) */
            {
#if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U)
                inst->byte_requested = (uint16_t)inst->int_buff[0U] - MTB_PMBUS_P2_PLUS_SUP_DATA_SIZE;
#endif /* #if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U) */
            }
            inst->byte_received = 1U;
        }
    }

    return status;
}
#endif /* #if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U) */

void mtb_pmbus_int_reset_state(mtb_pmbus_stc_t *inst)
{
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
    /* Report the Security Memory Map read errors without having suppressed the read response */
    inst->errors |= inst->sec_rd_errors;
    inst->sec_rd_errors = 0U;
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY && MTB_PMBUS_SEC_LEVEL >= 1U */

    if (inst->errors != 0U)
    {
        if (inst->cfg->errors_callback_ext != NULL)
        {
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
            bool is_cmd_ext = (((inst->state & MTB_PMUBS_STATE_CMD_MATCH_EXT) != 0U) ? true : false);
            inst->cfg->errors_callback_ext(inst->errors, inst->cmd_code, is_cmd_ext);
#else
            inst->cfg->errors_callback_ext(inst->errors, inst->cmd_code, false);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
        }
        else if (inst->cfg->errors_callback != NULL)
        {
            uint32_t legacy_events = (uint32_t)inst->errors;
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
            bool is_cmd_ext = (((inst->state & MTB_PMUBS_STATE_CMD_MATCH_EXT) != 0U) ? true : false);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */

            /* Part II 10.9.3: the application has to learn about invalid data to set STATUS_CML
               bit 6, but the legacy callback cannot receive bit 32 */
            if ((inst->errors & MTB_PMBUS_ERR_INVALID_DATA) != 0U)
            {
                legacy_events |= MTB_PMBUS_ERR_APP_NACK_BYTE;
            }

            if (legacy_events != 0U)
            {
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
                inst->cfg->errors_callback(legacy_events, inst->cmd_code, is_cmd_ext);
#else
                inst->cfg->errors_callback(legacy_events, inst->cmd_code, false);
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
            }
        }
        else
        {
            /* No error callback is registered */
        }
    }

#if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U)
    if ((inst->state & MTB_PMBUS_STATE_PAGE_PLUS_CMD) != 0U)
    {
        /* If the PAGE_PLUS command was active, then restore the page */
        inst->act_page = inst->stored_page;
        MTB_PMBUS_LOG_DBG("PAGE_PLUS command, restore PAGE [%x]", inst->act_page);
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_PAGE_PLUS != 0U) */
#if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U)
    if ((inst->state & MTB_PMBUS_STATE_P2_PLUS_CMD) != 0U)
    {
        /* If the P2_PLUS command was active, then restore the page and phase */
        inst->act_page = inst->stored_page;
        inst->act_phase = inst->stored_phase;
        MTB_PMBUS_LOG_DBG("P2_PLUS command, restore PAGE [%x] PHASE [%x]", inst->act_page, inst->act_phase);
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_P2_PLUS != 0U) */

#if ((defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)))
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
    if ((inst->state & MTB_PMBUS_STATE_ZONE_READ) != 0U)
    {
        inst->act_page = inst->stored_page;
    }
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */


    if (
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
        (0U == (inst->state & MTB_PMBUS_STATE_IMPL_CMD)) &&
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
        (NULL != inst->active_lookup_tbl))
    {
        if (0U != (inst->active_lookup_tbl[inst->cmd_code].flags & (uint8_t)MTB_PMBUS_CMD_FLAG_IS_PAUSED))
        {
            /* Resume TX to release the bus */
            (void)mtb_pmbus_hal_resume_tx(inst);
            MTB_PMBUS_LOG_DBG("Resuming paused command [%x]", inst->cmd_code);
        }
        /* Reset the command active and paused flags */
        inst->active_lookup_tbl[inst->cmd_code].flags &= ~((uint8_t)MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE |
                                                           (uint8_t)MTB_PMBUS_CMD_FLAG_IS_PAUSED);
    }

    /* Reset state machine */
    inst->state = 0U;
    inst->byte_received = 0U;
    inst->byte_sent = 0U;
    inst->cmd_pos = 0U;
    inst->cmd_code = 0U;
    inst->byte_requested = 0U;
    inst->byte_to_send = 0U;
    inst->errors = 0U;
    inst->is_cmd_block = false;
    inst->is_pause_allowed = false;
    inst->cmd_code_full = 0U;
    inst->tx_filler_cnt = 0U;
    inst->active_cmd_tbl = NULL;
    inst->active_lookup_tbl = NULL;
#if defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U)
    inst->crc = 0U;
#endif /* #if defined(MTB_PMBUS_SUPPORT_PEC) && (MTB_PMBUS_SUPPORT_PEC != 0U) */
#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
    inst->cmd_ctrl_byte = 0U;
    inst->zone_sts_mask = 0U;
    inst->zone_pages = 0U;
    inst->num_available_zone = 0U;
    inst->zone_is_read = false;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */

    /* Add empty line to logs */
    MTB_PMBUS_LOG_DBG("\n\r");
}


void mtb_pmbus_int_cmd_handle_tx(mtb_pmbus_stc_t *inst)
{
    /* The handler of the case when the command supports write and process call, but gets a read
       request. */
    if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_WR) != 0U)
        && ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) != 0U)
        && (inst->byte_received == 0U))
    {
        inst->errors |= MTB_PMBUS_ERR_REQ_RD_FOR_PC_ONLY;
        MTB_PMBUS_LOG_WRN("Cmd [%x] doesn't support read transaction", inst->active_cmd_tbl[inst->cmd_pos].cmd_code);
    }
    /* The handler of the case when the command is write-only (no DIR_RD, no DIR_PROCESS_CALL) */
    else if (((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_RD) == 0U)
             && ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL) == 0U))
    {
        inst->errors |= MTB_PMBUS_ERR_REQ_RD_FOR_WR_ONLY;
        MTB_PMBUS_LOG_WRN("Cmd [%x] doesn't support read transaction", inst->active_cmd_tbl[inst->cmd_pos].cmd_code);
    }
    else
    {
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
        if ((inst->state & MTB_PMBUS_STATE_IMPL_CMD) != 0U)
        {
            (void)mtb_pmbus_int_impl_cmd_handler(inst, MTB_PMBUS_CMD_READ_REQ);
        }
        else
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
        {
            uint8_t size = 0U;
            /* Select the page count */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
            int32_t page =
                ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PAGE) ==
                 0U) ? MTB_PMBUS_NO_PAGE_PHASE : (int32_t)inst->act_page;
#else
            int32_t page = MTB_PMBUS_NO_PAGE_PHASE;
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
            int32_t phase =
                ((inst->active_cmd_tbl[inst->cmd_pos].cmd_cap & MTB_PMBUS_CMD_CAP_PHASE) ==
                 0U) ? MTB_PMBUS_NO_PAGE_PHASE : (int32_t)inst->act_phase;
#else
            int32_t phase = MTB_PMBUS_NO_PAGE_PHASE;
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */

            /* Call the command callback */
            if (inst->active_cmd_tbl[inst->cmd_pos].callback != NULL)
            {
                /* Ignore the return status as it is not applicable for this event */
                (void)inst->active_cmd_tbl[inst->cmd_pos].callback(MTB_PMBUS_CMD_READ_REQ,
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
                                                                   (int32_t)inst->act_page,
#else
                                                                   MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
                                                                   (int32_t)inst->act_phase,
#else
                                                                   MTB_PMBUS_NO_PAGE_PHASE,
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
#if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U))
                                                                   0U, 0U);
#else
                                                                   0U);
#endif /* #if (defined(MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV) && (MTB_PMBUS_ENABLE_CMD_CALLBACK_ADV != 0U)) */
            }

            /* The read part of PAGE_PLUS_READ/P2_PLUS_READ is always a Block Read (PMBus Part II
               11.15, 11.18) */
            bool is_block_resp = inst->is_cmd_block;
#if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U)
            if (((inst->state & MTB_PMBUS_STATE_PAGE_PLUS_CMD) != 0U) ||
                ((inst->state & MTB_PMBUS_STATE_P2_PLUS_CMD) != 0U))
            {
                is_block_resp = true;
            }
#endif /* #if (MTB_PMBUS_IMPL_CMD_PX_PLUS != 0U) */

            if (inst->is_cmd_block)
            {
                (void)mtb_pmbus_cmd_get_transfer_size_ext_isr(inst, inst->cmd_code_full, page, phase, &size);
            }
            else
            {
                size = inst->active_cmd_tbl[inst->cmd_pos].data_size;
            }

            if (is_block_resp)
            {
                inst->int_buff[0U] = size;
            }
            inst->byte_to_send = is_block_resp ? ((uint16_t)(size) + MTB_PMBUS_CMD_BLOCK_EXTRA_BYTE) : (uint16_t)(size);
            /* Clear the sent bytes number, required only for Zone Read */
            inst->byte_sent = 0U;

            MTB_PMBUS_LOG_DBG("Read data for page [%" PRIi32 "] phase [%" PRIi32 "]", page, phase);
            (void)mtb_pmbus_cmd_read_data_ext_isr(inst, inst->cmd_code_full, page, phase,
                                                  inst->int_buff + (uint8_t)(is_block_resp),
                                                  (uint32_t)(size));
        }
    }
}


#if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U))
static uint8_t mtb_pmbus_int_get_num_available_zone(mtb_pmbus_stc_t *inst)
{
    uint8_t num_zones = 0U;
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
    if (inst->cfg->num_pages > 0U)
    {
        for (uint8_t i = 0U; i < inst->cfg->num_pages; i++)
        {
            if ((inst->read_zones[i] == inst->act_read_zone) ||
                ((inst->act_read_zone == MTB_PMBUS_ZONE_ALL) && (inst->read_zones[i] != MTB_PMBUS_ZONE_NONE)))
            {
                num_zones++;
            }
        }
    }
    else
    {
        if ((inst->read_zones[0U] == inst->act_read_zone) ||
            ((inst->act_read_zone == MTB_PMBUS_ZONE_ALL) && (inst->read_zones[0U] != MTB_PMBUS_ZONE_NONE)))
        {
            num_zones = 1U;
        }
    }
#else
    if ((inst->read_zones[0U] == inst->act_read_zone) ||
        ((inst->act_read_zone == MTB_PMBUS_ZONE_ALL) && (inst->read_zones[0U] != MTB_PMBUS_ZONE_NONE)))
    {
        num_zones = 1U;
    }
#endif // if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))

    return num_zones;
}


#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
static uint8_t mtb_pmbus_int_get_next_page2actzone(mtb_pmbus_stc_t *inst)
{
    uint8_t next_page = 0U;
    uint8_t i = 0U;
    if (inst->zone_pages > 0U)
    {
        i = inst->act_page + 1U; /* Start from the next page */
    }

    for (; i < inst->cfg->num_pages; i++)
    {
        if ((inst->read_zones[i] == inst->act_read_zone) ||
            ((inst->act_read_zone == MTB_PMBUS_ZONE_ALL) && (inst->read_zones[i] != MTB_PMBUS_ZONE_NONE)))
        {
            next_page = i;
            break;
        }
    }
    return next_page;
}
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
#endif /* #if (defined(MTB_PMBUS_SUPPORT_ZONE) && (MTB_PMBUS_SUPPORT_ZONE != 0U)) */
