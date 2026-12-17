/***************************************************************************//**
* \file mtb_pmbus_trgt_cmd.c
* \version 1.0
*
* Provides command APIs implementation for the PMBus Target Middleware.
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
#include "string.h"

#define CMD_DATA_PTR(code)                      ((uint8_t *)(cmd_table_ptr[cmd_lookup_tbl[code].cmd_pos].data_buf))
#define CMD_DATA_SIZE(code)                     (cmd_table_ptr[cmd_lookup_tbl[code].cmd_pos].data_size)
#define CMD_CAP(code)                           (cmd_table_ptr[cmd_lookup_tbl[code].cmd_pos].cmd_cap)

#define CMD_IS_BLOCK(code)                      ((CMD_CAP((code)) & MTB_PMBUS_CMD_CAP_BLOCK) != 0U)
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
#define CMD_IS_PAGED(code)                      ((CMD_CAP((code)) & MTB_PMBUS_CMD_CAP_PAGE) != 0U)
#else
#define CMD_IS_PAGED(code)                      (0U != 0U)
#endif
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
#define CMD_IS_PHASED(code)                     ((CMD_CAP((code)) & MTB_PMBUS_CMD_CAP_PHASE) != 0U)
#else
#define CMD_IS_PHASED(code)                     (0U != 0U)
#endif

#define CMD_BUFF_SIZE(code)                     \
    (CMD_IS_BLOCK((code)) ? ((uint32_t)(CMD_DATA_SIZE((code))) + MTB_PMBUS_CMD_BLOCK_EXTRA_BYTE) :                                             \
                                                 (uint32_t)(CMD_DATA_SIZE((code))))

#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
#define CMD_PHASES_IN_PAGE(code)                (((!CMD_IS_PHASED(code)) ? 1U : inst->cfg->num_phases))
#else
#define CMD_PHASES_IN_PAGE(code)                (1U)
#endif
#define CMD_PAGE_SHIFT(page)                    (((page) >= 0) ? ((uint32_t)page) : 0U)
#define CMD_PHASE_SHIFT(phase)                  (((phase) >= 0) ? ((uint32_t)phase) : 0U)

#define CMD_DATA_START_POS(code, page, phase)   (CMD_DATA_PTR((code)) + \
                                                ((CMD_PAGE_SHIFT((page)) * CMD_PHASES_IN_PAGE((code)) * CMD_BUFF_SIZE((code))) + \
                                                (CMD_PHASE_SHIFT((phase)) * CMD_BUFF_SIZE((code)))))


__STATIC_INLINE void mtb_pmbus_int_get_table(mtb_pmbus_stc_t *inst, uint32_t *code,
                                             mtb_pmbus_stc_config_cmd_t **cmd_table_ptr,
                                             mtb_pmbus_cmd_lookup_tbl_t **cmd_lookup_tbl);
static mtb_pmbus_status_t mtb_pmbus_int_cmd_arg_is_valid(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                                         int32_t phase, uint32_t size, bool skip_pp);

/* Get the tables based on command code */
__STATIC_INLINE void mtb_pmbus_int_get_table(mtb_pmbus_stc_t *inst, uint32_t *code,
                                             mtb_pmbus_stc_config_cmd_t **cmd_table_ptr,
                                             mtb_pmbus_cmd_lookup_tbl_t **cmd_lookup_tbl)
{
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    if (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & *code))
    {
        *cmd_table_ptr = inst->cfg->ext_cmd_table;
        *cmd_lookup_tbl = inst->ext_cmd_lookup_tbl;
        *code = *code >> MTB_PMBUS_CMD_EXT_POS;
    }
    else
#else
    /* To avoid compiler warning */
    (void)code;
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    {
        *cmd_table_ptr = inst->cfg->cmd_table;
        *cmd_lookup_tbl = inst->cmd_lookup_tbl;
    }
}


/* Check if arguments are valid */
static mtb_pmbus_status_t mtb_pmbus_int_cmd_arg_is_valid(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                                         int32_t phase, uint32_t size, bool skip_pp)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    CY_ASSERT(NULL != cmd_table_ptr);
    CY_ASSERT(NULL != cmd_lookup_tbl);

    /* Check if command is present */
    if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
    {
        MTB_PMBUS_LOG_WRN("The command with code %" PRIx32 " is not supported", code_tmp);
        status = MTB_PMBUS_STATUS_INVALID_CMD_CODE;
    }
    else
    {
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U))
        if ((((!CMD_IS_PAGED(code_tmp)) && (page >= 0)) || (page > ((int32_t)inst->cfg->num_pages - 1)) ||
             (CMD_IS_PAGED(code_tmp) && (page == MTB_PMBUS_NO_PAGE_PHASE))) && !skip_pp)
        {
            MTB_PMBUS_LOG_WRN("The page %" PRIu32 " is not valid for command %" PRIx32,
                              page, code_tmp);
            status = MTB_PMBUS_STATUS_INVALID_PAGE;
        }
        else
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM != 0U)) */
        {
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U))
            if ((((!CMD_IS_PHASED(code_tmp)) && (phase >= 0)) || (phase > ((int32_t)inst->cfg->num_phases - 1)) ||
                 (CMD_IS_PHASED(code_tmp) && (phase == MTB_PMBUS_NO_PAGE_PHASE))) && !skip_pp)
            {
                MTB_PMBUS_LOG_WRN("The phase %llu is not valid for command %llx",
                                  (int64_t)phase, (int64_t)code_tmp);
                MTB_PMBUS_LOG_WRN("The phase %" PRIu32 " is not valid for command %" PRIx32,
                                  phase, code_tmp);
                status = MTB_PMBUS_STATUS_INVALID_PHASE;
            }
            else
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM != 0U)) */
            {
                if (size > CMD_DATA_SIZE(code_tmp))
                {
                    MTB_PMBUS_LOG_WRN("The requested data size %" PRIu32 " is too big for command %" PRIx32,
                                      size, code_tmp);
                    status = MTB_PMBUS_STATUS_TOO_MANY_BYTES;
                }
            }
        }
    }
/* To avoid compiler warning */
#if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM == 0U))
    (void)page;
#endif /* #if (defined(MTB_PMBUS_PAGES_NUM) && (MTB_PMBUS_PAGES_NUM == 0U)) */
#if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM == 0U))
    (void)phase;
    (void)skip_pp;
#endif /* #if (defined(MTB_PMBUS_PHASES_NUM) && (MTB_PMBUS_PHASES_NUM == 0U)) */
    return status;
}


void mtb_pmbus_cmd_update_data_ext_isr(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                       int32_t phase, uint8_t *data, uint32_t data_size)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    /* Find the position of first element in data array */
    uint8_t *data_buff_start = CMD_DATA_START_POS(code_tmp, page, phase);
    if (CMD_IS_BLOCK(code_tmp))
    {
        /* Store the updated size in the first variable */
        *data_buff_start = (uint8_t)data_size;
        (void)memcpy(data_buff_start + MTB_PMBUS_CMD_BLOCK_EXTRA_BYTE, data, data_size);
    }
    else
    {
        (void)memcpy(data_buff_start, data, data_size);
    }
}


mtb_pmbus_status_t mtb_pmbus_cmd_update_data_ext(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                                 int32_t phase, uint8_t *data, uint32_t data_size)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_BAD_PARAM;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;
    uint32_t code_tmp = code;

    CY_ASSERT(NULL != inst);

    /* Disable I2C interrupt */
    inst->cfg->hw_config->disable_hw_irq_callback();

    if (NULL != data)
    {
        /* Check if requested data is valid */
        status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, page, phase, data_size, false);
        if (status == MTB_PMBUS_STATUS_SUCCESS)
        {
            mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

            /* Check if current command is transferring at this moment of time */
            if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) == 0U)
            {
                mtb_pmbus_cmd_update_data_ext_isr(inst, code, page, phase, data, data_size);
            }
            else
            {
                status = MTB_PMBUS_STATUS_CMD_IS_ACTIVE;
            }
        }
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return status;
}


void mtb_pmbus_cmd_update_data_isr(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data, uint32_t data_size)
{
    mtb_pmbus_cmd_update_data_ext_isr(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, data, data_size);
}


mtb_pmbus_status_t mtb_pmbus_cmd_update_data(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data,
                                             uint32_t data_size)
{
    return mtb_pmbus_cmd_update_data_ext(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, data, data_size);
}


void mtb_pmbus_cmd_read_data_ext_isr(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                     int32_t phase, uint8_t *data, uint32_t data_size)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    /* Find the position of first element in data array */
    uint8_t *data_buff_start =  CMD_DATA_START_POS(code_tmp, page, phase);

    if (CMD_IS_BLOCK(code_tmp))
    {
        (void)memcpy(data, data_buff_start + MTB_PMBUS_CMD_BLOCK_EXTRA_BYTE, data_size);
    }
    else
    {
        (void)memcpy(data, data_buff_start, data_size);
    }
}


mtb_pmbus_status_t mtb_pmbus_cmd_read_data_ext(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                               int32_t phase, uint8_t *data, uint32_t data_size)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_BAD_PARAM;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    CY_ASSERT(NULL != inst);

    /* Disable I2C interrupt */
    inst->cfg->hw_config->disable_hw_irq_callback();

    if (NULL != data)
    {
        /* Check if requested data is valid */
        status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, page, phase, data_size, false);
        if (status == MTB_PMBUS_STATUS_SUCCESS)
        {
            mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

            /* Check if current command is transferring at this moment of time */
            if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) == 0U)
            {
                mtb_pmbus_cmd_read_data_ext_isr(inst, code, page, phase, data, data_size);
            }
            else
            {
                status = MTB_PMBUS_STATUS_CMD_IS_ACTIVE;
            }
        }
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return status;
}


void mtb_pmbus_cmd_read_data_isr(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data, uint32_t data_size)
{
    mtb_pmbus_cmd_read_data_ext_isr(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, data, data_size);
}


mtb_pmbus_status_t mtb_pmbus_cmd_read_data(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *data,
                                           uint32_t data_size)
{
    return mtb_pmbus_cmd_read_data_ext(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, data, data_size);
}


void mtb_pmbus_cmd_get_transfer_size_ext_isr(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                             int32_t phase, uint8_t *size)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    if (CMD_IS_BLOCK(code_tmp))
    {
        *size = *(CMD_DATA_START_POS(code_tmp, page, phase));
    }
    else
    {
        *size = CMD_DATA_SIZE(code_tmp);
    }
}


mtb_pmbus_status_t mtb_pmbus_cmd_get_transfer_size_ext(mtb_pmbus_stc_t *inst, uint32_t code, int32_t page,
                                                       int32_t phase, uint8_t *size)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_BAD_PARAM;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    CY_ASSERT(NULL != inst);

    /* Disable I2C interrupt */
    inst->cfg->hw_config->disable_hw_irq_callback();

    if (NULL != size)
    {
        /* Check if requested data is valid */
        status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, page, phase, 0U, false);
        if (status == MTB_PMBUS_STATUS_SUCCESS)
        {
            mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

            /* Check if current command is transferring at this moment of time */
            if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) == 0U)
            {
                mtb_pmbus_cmd_get_transfer_size_ext_isr(inst, code, page, phase, size);
            }
            else
            {
                status = MTB_PMBUS_STATUS_CMD_IS_ACTIVE;
            }
        }
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return status;
}


void mtb_pmbus_cmd_get_transfer_size_isr(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *size)
{
    mtb_pmbus_cmd_get_transfer_size_ext_isr(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, size);
}


mtb_pmbus_status_t mtb_pmbus_cmd_get_transfer_size(mtb_pmbus_stc_t *inst, uint32_t code, uint8_t *size)
{
    return mtb_pmbus_cmd_get_transfer_size_ext(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, size);
}


void mtb_pmbus_cmd_is_active_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool *status)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    *status = ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) != 0U) ? true : false;
}


mtb_pmbus_status_t mtb_pmbus_cmd_is_active(mtb_pmbus_stc_t *inst, uint32_t code, bool *status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    CY_ASSERT(NULL != inst);

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    /* Check if requested data is valid */
    ret_status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, 0U, true);
    if (ret_status == MTB_PMBUS_STATUS_SUCCESS)
    {
        mtb_pmbus_cmd_is_active_isr(inst, code, status);
    }

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_cmd_get_status(mtb_pmbus_stc_t *inst, uint32_t code, bool *status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    CY_ASSERT(NULL != inst);

    /* Check if requested data is valid */
    ret_status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, 0U, true);
    if (ret_status == MTB_PMBUS_STATUS_SUCCESS)
    {
        mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

        CY_ASSERT(NULL != cmd_table_ptr);
        CY_ASSERT(NULL != cmd_lookup_tbl);

        /* Disable I2C interrupt to prevent status corruption */
        inst->cfg->hw_config->disable_hw_irq_callback();

        /* Check if current command is transferring at this moment of time */
        if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) == 0U)
        {
            *status = (cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_TRANSMITTED) != 0U;
            cmd_lookup_tbl[code_tmp].flags &= (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_TRANSMITTED);
        }
        else
        {
            ret_status = MTB_PMBUS_STATUS_CMD_IS_ACTIVE;
        }

        inst->cfg->hw_config->enable_hw_irq_callback();
    }

    return ret_status;
}


void mtb_pmbus_cmd_enable_disable_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool status)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    if (status)
    {
        cmd_lookup_tbl[code_tmp].flags |= MTB_PMBUS_CMD_FLAG_IS_ENABLED;
    }
    else
    {
        cmd_lookup_tbl[code_tmp].flags &= (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_ENABLED);
    }
}


mtb_pmbus_status_t mtb_pmbus_cmd_enable_disable(mtb_pmbus_stc_t *inst, uint32_t code, bool status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    CY_ASSERT(NULL != inst);

    /* Check if requested data is valid */
    ret_status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, 0U, true);
    if (ret_status == MTB_PMBUS_STATUS_SUCCESS)
    {
        mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

        CY_ASSERT(NULL != cmd_table_ptr);
        CY_ASSERT(NULL != cmd_lookup_tbl);

        inst->cfg->hw_config->disable_hw_irq_callback();

        /* Check if current command is transferring at this moment of time */
        if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) == 0U)
        {
            mtb_pmbus_cmd_enable_disable_isr(inst, code, status);
        }
        else
        {
            ret_status = MTB_PMBUS_STATUS_CMD_IS_ACTIVE;
        }

        inst->cfg->hw_config->enable_hw_irq_callback();
    }

    return ret_status;
}


#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) && (defined(MTB_PMBUS_SUPPORT_PMBUS) && \
    (MTB_PMBUS_SUPPORT_PMBUS != 0U))
mtb_pmbus_status_t mtb_pmbus_cmd_ext_enable_disable(mtb_pmbus_stc_t *inst, bool status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        if (inst->cfg->enable_ext_cmd && inst->cfg->enable_pmbus)
        {
            inst->ext_cmd_en = status;
        }
    }
    else
    {
        ret_status = MTB_PMBUS_STATUS_IS_BUSY;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}
#endif \
    /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) &&
       (defined(MTB_PMBUS_SUPPORT_PMBUS) && (MTB_PMBUS_SUPPORT_PMBUS != 0U)) */

mtb_pmbus_status_t mtb_pmbus_cmd_all_enable_disable(mtb_pmbus_stc_t *inst, bool status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        /* Enable/Disable all commands from main command table */
        for (uint16_t i = 0U; i < inst->cfg->cmd_num; i++)
        {
            /* Ignore the return status as the input parameters are always valid */
            (void)mtb_pmbus_cmd_enable_disable(inst, inst->cfg->cmd_table[i].cmd_code, status);
        }

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
        if (inst->cfg->enable_ext_cmd)
        {
            /* Enable/Disable the extended command */
            (void)mtb_pmbus_cmd_ext_enable_disable(inst, status);

            /* Enable/Disable all commands from extended table */
            for (uint16_t i = 0U; i < inst->cfg->ext_cmd_num; i++)
            {
                /* Ignore the return status as the input parameters are always valid */
                (void)mtb_pmbus_cmd_enable_disable(inst,
                                                   ((uint32_t)inst->cfg->ext_cmd_table[i].cmd_code <<
                                                    MTB_PMBUS_CMD_EXT_POS) | MTB_PMBUS_CMD_CODE_EXT, status);
            }
        }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    }
    else
    {
        ret_status = MTB_PMBUS_STATUS_IS_BUSY;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


void mtb_pmbus_cmd_wr_protect_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool status)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    if (status)
    {
        cmd_lookup_tbl[code_tmp].flags |= MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED;
    }
    else
    {
        cmd_lookup_tbl[code_tmp].flags &= (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED);
    }

#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
    for (uint8_t i = 0U; i < MTB_PMBUS_IMPL_CMD_NUM; i++)
    {
        if ((inst->pre_impl_cmd_lookup_tbl[i].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U)
        {
            if (inst->pre_impl_cmd_table[i].cmd_code == (uint8_t)code_tmp)
            {
                if (status)
                {
                    inst->pre_impl_cmd_lookup_tbl[i].flags |= MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED;
                }
                else
                {
                    inst->pre_impl_cmd_lookup_tbl[i].flags &=
                        (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED);
                }
                break;
            }
        }
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */
}


mtb_pmbus_status_t mtb_pmbus_cmd_wr_protect(mtb_pmbus_stc_t *inst, uint32_t code, bool status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    CY_ASSERT(NULL != inst);

    /* Check if requested data is valid */
    ret_status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, 0U, true);
    if (ret_status == MTB_PMBUS_STATUS_SUCCESS)
    {
        mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

        CY_ASSERT(NULL != cmd_table_ptr);
        CY_ASSERT(NULL != cmd_lookup_tbl);

        inst->cfg->hw_config->disable_hw_irq_callback();

        if ((cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_COM_ACTIVE) == 0U)
        {
            mtb_pmbus_cmd_wr_protect_isr(inst, code, status);
        }
        else
        {
            ret_status = MTB_PMBUS_STATUS_CMD_IS_ACTIVE;
        }

        inst->cfg->hw_config->enable_hw_irq_callback();
    }

    return ret_status;
}


void mtb_pmbus_cmd_wr_byte_event_enable_disable_isr(mtb_pmbus_stc_t *inst, uint32_t code, bool status)
{
    uint32_t code_tmp = code;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    if (status)
    {
        cmd_lookup_tbl[code_tmp].flags &= (uint8_t)(~MTB_PMBUS_CMD_FLAG_NO_WR_BYTE_EVT);
    }
    else
    {
        cmd_lookup_tbl[code_tmp].flags |= MTB_PMBUS_CMD_FLAG_NO_WR_BYTE_EVT;
    }
}


mtb_pmbus_status_t mtb_pmbus_cmd_wr_byte_event_enable_disable(mtb_pmbus_stc_t *inst, uint32_t code, bool status)
{
    mtb_pmbus_status_t ret_status;

    CY_ASSERT(NULL != inst);

    /* Check if requested data is valid */
    ret_status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, 0U, true);
    if (ret_status == MTB_PMBUS_STATUS_SUCCESS)
    {
        inst->cfg->hw_config->disable_hw_irq_callback();
        mtb_pmbus_cmd_wr_byte_event_enable_disable_isr(inst, code, status);
        inst->cfg->hw_config->enable_hw_irq_callback();
    }

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_cmd_all_wr_protect(mtb_pmbus_stc_t *inst, bool status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        /* Provide or not provide the protection for all commands from main command table */
        for (uint16_t i = 0U; i < inst->cfg->cmd_num; i++)
        {
            /* Ignore the return status as the input parameters are always valid */
            (void)mtb_pmbus_cmd_wr_protect(inst, inst->cfg->cmd_table[i].cmd_code, status);
        }

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
        if (inst->cfg->enable_ext_cmd)
        {
            /* Provide or not provide the protection for all commands from extended table */
            for (uint16_t i = 0U; i < inst->cfg->ext_cmd_num; i++)
            {
                /* Ignore the return status as the input parameters are always valid */
                (void)mtb_pmbus_cmd_wr_protect(inst,
                                               ((uint32_t)inst->cfg->ext_cmd_table[i].cmd_code << MTB_PMBUS_CMD_EXT_POS) | MTB_PMBUS_CMD_CODE_EXT,
                                               status);
            }
        }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    }
    else
    {
        ret_status = MTB_PMBUS_STATUS_IS_BUSY;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


/*******************************************************************************
* WRITE_PROTECT helpers
*******************************************************************************/
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
/** Returns true if cmd_code is unprotected (writable) at the given WRITE_PROTECT level. */
__STATIC_INLINE bool mtb_pmbus_int_is_wp_unprotected(uint8_t cmd_code, uint8_t wp_val)
{
    bool result;

    if (mtb_pmbus_int_is_wp_exempt(cmd_code))
    {
        result = true;   /* WRITE_PROTECT: always writable */
    }
    else
    {
        switch (wp_val)
        {
            case MTB_PMBUS_WP_VAL_PROTECT_ALL:
                result = false;
                break;

            case MTB_PMBUS_WP_VAL_PROTECT_IMMEDIATE:
                result = ((cmd_code == MTB_PMBUS_OPERATION_CMD_CODE) || (cmd_code == MTB_PMBUS_PAGE_CMD_CODE));
                break;

            case MTB_PMBUS_WP_VAL_PROTECT_VOLATILE:
                result = ((cmd_code == MTB_PMBUS_OPERATION_CMD_CODE) ||
                          (cmd_code == MTB_PMBUS_PAGE_CMD_CODE) ||
                          (cmd_code == MTB_PMBUS_ON_OFF_CONFIG_CMD_CODE) ||
                          (cmd_code == MTB_PMBUS_VOUT_COMMAND_CMD_CODE));
                break;

            case MTB_PMBUS_WP_VAL_NO_PROTECTION:
                result = true;
                break;

            default:
                /* Undefined WRITE_PROTECT value — apply PROTECT_ALL for safety. */
                result = false;
                break;
        }
    }

    return result;
}


/* WRITE_PROTECT does not apply to these pre-implemented commands: QUERY only reads, and
   PAGE_PLUS_WRITE and
 * P2_PLUS_WRITE write the embedded command, which is checked on its own. */
__STATIC_INLINE bool mtb_pmbus_int_is_preimpl_wp_exempt_code(uint8_t cmd_code)
{
    return ((cmd_code == MTB_PMBUS_QUERY_CMD_CODE) ||
            (cmd_code == MTB_PMBUS_PAGE_PLUS_WRITE_CMD_CODE) ||
            (cmd_code == MTB_PMBUS_P2_PLUS_WRITE_CMD_CODE));
}


/* The same codes are exempt only when the pre-implemented command is registered; a user command may
   use them otherwise. */
static bool mtb_pmbus_int_is_preimpl_wp_exempt(const mtb_pmbus_stc_t *inst, uint8_t cmd_code)
{
    bool result = false;

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
    if (mtb_pmbus_int_is_preimpl_wp_exempt_code(cmd_code))
    {
        for (uint8_t i = 0U; i < MTB_PMBUS_IMPL_CMD_NUM; i++)
        {
            if (((inst->pre_impl_cmd_lookup_tbl[i].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U) &&
                (inst->pre_impl_cmd_table[i].cmd_code == cmd_code))
            {
                result = true;
            }
        }
    }
#else
    (void)inst;
    (void)cmd_code;
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

    return result;
}


/* WRITE_PROTECT and ACCESS_CONTROL bit [7] share one IS_WR_PROTECTED flag: recompute it from both
 * sources (PMBus Part II 19.1, most restrictive wins). */
static void mtb_pmbus_int_wr_protect_sync(mtb_pmbus_stc_t *inst, uint32_t cmd_code)
{
    bool protect;

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    if (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & cmd_code))
    {
        uint8_t ext_code = (uint8_t)((cmd_code >> MTB_PMBUS_CMD_EXT_POS) & MTB_PMBUS_BYTE_MASK);

        /* The standard command codes of the WRITE_PROTECT levels do not apply to extended commands
         */
        protect = (inst->write_protect_val != MTB_PMBUS_WP_VAL_NO_PROTECTION);
        if ((inst->cfg->ext_acl_table != NULL) &&
            ((inst->ext_cmd_lookup_tbl[ext_code].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U))
        {
            uint8_t acl_byte = inst->cfg->ext_acl_table[inst->ext_cmd_lookup_tbl[ext_code].cmd_pos];
            protect = protect || ((acl_byte & MTB_PMBUS_ACL_BIT_WRITE_ACCESS) != 0U);
        }
    }
    else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    {
        uint8_t code = (uint8_t)cmd_code;

        protect = (!mtb_pmbus_int_is_wp_unprotected(code, inst->write_protect_val) &&
                   !mtb_pmbus_int_is_preimpl_wp_exempt(inst, code)) ||
                  ((inst->acl_table[code] & MTB_PMBUS_ACL_BIT_WRITE_ACCESS) != 0U);
    }

    mtb_pmbus_cmd_wr_protect_isr(inst, cmd_code, protect);
}


void mtb_pmbus_apply_write_protect_isr(mtb_pmbus_stc_t *inst, uint8_t value)
{
    /* Store the new value for read-back in the user callback */
    inst->write_protect_val = value;

    /* Apply IS_WR_PROTECTED flag to every command in the main table. */
    for (uint16_t i = 0U; i < inst->cfg->cmd_num; i++)
    {
        mtb_pmbus_int_wr_protect_sync(inst, (uint32_t)inst->cfg->cmd_table[i].cmd_code);
    }

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
    /* Apply IS_WR_PROTECTED to pre-implemented commands that support write direction.
     * These are not in cmd_table so the loop above does not cover them. */
    for (uint8_t i = 0U; i < MTB_PMBUS_IMPL_CMD_NUM; i++)
    {
        if ((inst->pre_impl_cmd_lookup_tbl[i].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U)
        {
            uint8_t code = inst->pre_impl_cmd_table[i].cmd_code;
            uint32_t cap = inst->pre_impl_cmd_table[i].cmd_cap;
            if ((cap & (MTB_PMBUS_CMD_CAP_DIR_WR | MTB_PMBUS_CMD_CAP_DIR_PROCESS_CALL)) != 0U)
            {
                bool protect = (!mtb_pmbus_int_is_wp_unprotected(code, value) &&
                                !mtb_pmbus_int_is_preimpl_wp_exempt_code(code)) ||
                               ((inst->acl_table[code] & MTB_PMBUS_ACL_BIT_WRITE_ACCESS) != 0U);
                if (protect)
                {
                    inst->pre_impl_cmd_lookup_tbl[i].flags |= MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED;
                }
                else
                {
                    inst->pre_impl_cmd_lookup_tbl[i].flags &=
                        (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_WR_PROTECTED);
                }
            }
        }
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    if (inst->cfg->enable_ext_cmd)
    {
        for (uint16_t i = 0U; i < inst->cfg->ext_cmd_num; i++)
        {
            uint32_t ext_code = ((uint32_t)inst->cfg->ext_cmd_table[i].cmd_code
                                 << MTB_PMBUS_CMD_EXT_POS) | MTB_PMBUS_CMD_CODE_EXT;
            mtb_pmbus_int_wr_protect_sync(inst, ext_code);
        }
    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
}


mtb_pmbus_status_t mtb_pmbus_apply_write_protect(mtb_pmbus_stc_t *inst, uint8_t value)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_IS_BUSY;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        mtb_pmbus_apply_write_protect_isr(inst, value);
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_set_write_protect_isr(mtb_pmbus_stc_t *inst, uint8_t value)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;

    CY_ASSERT(NULL != inst);

    if (mtb_pmbus_int_wp_value_is_valid(value))
    {
        mtb_pmbus_apply_write_protect_isr(inst, value);
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_set_write_protect(mtb_pmbus_stc_t *inst, uint8_t value)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;

    CY_ASSERT(NULL != inst);

    if (mtb_pmbus_int_wp_value_is_valid(value))
    {
        ret_status = mtb_pmbus_apply_write_protect(inst, value);
    }

    return ret_status;
}
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */


/*******************************************************************************
* ACCESS_CONTROL ACL helpers
*******************************************************************************/
#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
/* Bits that the Secure Device Application Profile fixes for a command once
 * mtb_pmbus_sec_apply_default_acl_isr() has been called (Profile 10.1): [5], [4] and [3] for every
 * command, the whole default byte for STORE_* and RESTORE_*. */
static uint8_t mtb_pmbus_int_acl_fixed_bits(const mtb_pmbus_stc_t *inst, uint32_t cmd_code)
{
    uint8_t fixed = 0U;

    if (inst->acl_profile_defaults)
    {
        /* cmd_code of an extended command is encoded; only the standard codes 0x11-0x18 are STORE_*
           and RESTORE_* */
        bool is_ext_cmd = false;

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
        is_ext_cmd = (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & cmd_code));
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */

        fixed = MTB_PMBUS_ACL_PROFILE_FIXED_BITS;
        if (!is_ext_cmd && (cmd_code >= MTB_PMBUS_STORE_RESTORE_FIRST_CODE) &&
            (cmd_code <= MTB_PMBUS_STORE_RESTORE_LAST_CODE))
        {
            fixed = MTB_PMBUS_ACL_PROFILE_NVM_CMD_BYTE;
        }
    }

    return fixed;
}


uint8_t mtb_pmbus_get_acl(const mtb_pmbus_stc_t *inst, uint32_t cmd_code)
{
    uint8_t acl_byte = 0x00U;

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    if (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & cmd_code))
    {
        if (inst->cfg->ext_acl_table != NULL)
        {
            uint8_t ext_code = (uint8_t)((cmd_code >> MTB_PMBUS_CMD_EXT_POS) & 0xFFU);
            if ((inst->ext_cmd_lookup_tbl[ext_code].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U)
            {
                acl_byte = inst->cfg->ext_acl_table[inst->ext_cmd_lookup_tbl[ext_code].cmd_pos];
            }
        }
    }
    else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    {
        acl_byte = inst->acl_table[(uint8_t)cmd_code];
    }

    return acl_byte;
}


/* A standard command code is supported when it is in the command table or a registered
 * pre-implemented command (Part II 19.2.5). */
static bool mtb_pmbus_int_acl_cmd_is_supported(const mtb_pmbus_stc_t *inst, uint8_t cmd_code)
{
    bool is_supported = ((inst->cmd_lookup_tbl[cmd_code].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U);

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
    for (uint8_t i = 0U; (i < MTB_PMBUS_IMPL_CMD_NUM) && !is_supported; i++)
    {
        is_supported = ((inst->pre_impl_cmd_lookup_tbl[i].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U) &&
                       (inst->pre_impl_cmd_table[i].cmd_code == cmd_code);
    }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

    return is_supported;
}


void mtb_pmbus_set_acl_isr(mtb_pmbus_stc_t *inst, uint32_t cmd_code, uint8_t acl_byte_in)
{
    bool rejected = false;
    /* The Profile bits stay set; a write that clears them is accepted without a fault (Part II
       19.2.2) */
    uint8_t acl_byte = (uint8_t)(acl_byte_in | mtb_pmbus_int_acl_fixed_bits(inst, cmd_code));

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    if (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & cmd_code))
    {
        uint8_t ext_code = (uint8_t)((cmd_code >> MTB_PMBUS_CMD_EXT_POS) & 0xFFU);

        if ((inst->cfg->ext_acl_table == NULL) ||
            ((inst->ext_cmd_lookup_tbl[ext_code].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U))
        {
            /* Part II 19.2.5: an unsupported command (or one without an ACL byte) is invalid data
             */
            inst->errors |= MTB_PMBUS_ERR_ACL_WR_REJECTED;
            MTB_PMBUS_LOG_WRN("ACL update for ext cmd [%x] rejected: command is not supported", ext_code);
            rejected = true;
        }
        else
        {
            uint8_t pos = inst->ext_cmd_lookup_tbl[ext_code].cmd_pos;
            uint8_t current = inst->cfg->ext_acl_table[pos];
            if ((current & MTB_PMBUS_ACL_BIT_NEVER_AGAIN) != 0U)
            {
                inst->errors |= MTB_PMBUS_ERR_ACL_WR_REJECTED;
                MTB_PMBUS_LOG_WRN("ACL update for ext cmd [%x] rejected: Never Again bit set", ext_code);
                rejected = true;
            }
            else if ((current & MTB_PMBUS_ACL_BIT_NO_MORE) != 0U)
            {
                inst->errors |= MTB_PMBUS_ERR_ACL_WR_REJECTED;
                MTB_PMBUS_LOG_WRN("ACL update for ext cmd [%x] rejected: No More bit set", ext_code);
                rejected = true;
            }
            else
            {
                inst->cfg->ext_acl_table[pos] = acl_byte;
            }
        }
    }
    else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    {
        uint8_t idx = (uint8_t)cmd_code;
        uint8_t current = inst->acl_table[idx];

        if (!mtb_pmbus_int_acl_cmd_is_supported(inst, idx))
        {
            /* Part II 19.2.5: an unsupported command is invalid data; nothing is stored */
            inst->errors |= MTB_PMBUS_ERR_ACL_WR_REJECTED;
            MTB_PMBUS_LOG_WRN("ACL update for cmd [%x] rejected: command is not supported", idx);
            rejected = true;
        }
        /* Never Again [0]: permanently locked */
        else if ((current & MTB_PMBUS_ACL_BIT_NEVER_AGAIN) != 0U)
        {
            inst->errors |= MTB_PMBUS_ERR_ACL_WR_REJECTED;
            MTB_PMBUS_LOG_WRN("ACL update for cmd [%x] rejected: Never Again bit set", idx);
            rejected = true;
        }
        /* No More [1]: not alterable even when PASSKEY is unlocked */
        else if ((current & MTB_PMBUS_ACL_BIT_NO_MORE) != 0U)
        {
            inst->errors |= MTB_PMBUS_ERR_ACL_WR_REJECTED;
            MTB_PMBUS_LOG_WRN("ACL update for cmd [%x] rejected: No More bit set", idx);
            rejected = true;
        }
        else
        {
            inst->acl_table[idx] = acl_byte;
        }
    }

    if (!rejected)
    {
        mtb_pmbus_int_wr_protect_sync(inst, cmd_code);
    }
}


mtb_pmbus_status_t mtb_pmbus_set_acl(mtb_pmbus_stc_t *inst, uint32_t cmd_code, uint8_t acl_byte)
{
    mtb_pmbus_status_t status;

    CY_ASSERT(NULL != inst);

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    if (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & cmd_code))
    {
        if (inst->cfg->ext_acl_table == NULL)
        {
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
        else
        {
            uint8_t ext_code = (uint8_t)((cmd_code >> MTB_PMBUS_CMD_EXT_POS) & 0xFFU);
            if ((inst->ext_cmd_lookup_tbl[ext_code].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
            {
                status = MTB_PMBUS_STATUS_BAD_PARAM;
            }
            else
            {
                status = MTB_PMBUS_STATUS_IS_BUSY;
            }
        }
    }
    else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    {
        /* Validate that the standard command code is registered */
        status = mtb_pmbus_int_cmd_arg_is_valid(inst, cmd_code,
                                                MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE,
                                                0U, true);
        if (status == MTB_PMBUS_STATUS_SUCCESS)
        {
            status = MTB_PMBUS_STATUS_IS_BUSY;
        }
    }

    if (status == MTB_PMBUS_STATUS_IS_BUSY)
    {
        if (!mtb_pmbus_is_busy(inst))
        {
            inst->cfg->hw_config->disable_hw_irq_callback();
            mtb_pmbus_set_acl_isr(inst, cmd_code, acl_byte);
            inst->cfg->hw_config->enable_hw_irq_callback();
            status = MTB_PMBUS_STATUS_SUCCESS;
        }
    }

    return status;
}


void mtb_pmbus_set_acl_from_nvm(mtb_pmbus_stc_t *inst, const uint8_t *nvm_acl, uint16_t count)
{
    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != nvm_acl);

    uint16_t limit = (count > (uint16_t)MTB_PMBUS_CMD_MAX_NUM)
                     ? (uint16_t)MTB_PMBUS_CMD_MAX_NUM
                     : count;

    for (uint16_t i = 0U; i < limit; i++)
    {
        /* Write directly — NVM image is authoritative at power-on;
         * Never Again / No More guards are intentionally bypassed. */
        inst->acl_table[i] = (uint8_t)(nvm_acl[i] | mtb_pmbus_int_acl_fixed_bits(inst, (uint32_t)i));

        mtb_pmbus_int_wr_protect_sync(inst, (uint32_t)i);
    }
}


/* Command code ranges of the Profile Table 9-3 groups that have a recommended default
* (Profile Rev 1.1 Table 9-2 and section 10.1); the flag is the matching policy bit */
typedef struct
{
    uint8_t first;
    uint8_t last;
    uint32_t flag;
} mtb_pmbus_acl_group_range_t;

static const mtb_pmbus_acl_group_range_t mtb_pmbus_acl_group_ranges[] =
{
    /* Protect Locks: PASSKEY, ACCESS_CONTROL, WRITE_PROTECT */
    { 0x0EU, 0x10U, MTB_PMBUS_ACL_DEFAULT_PROTECT_LOCKS     },
    /* Voltage Dynamics */
    { 0x01U, 0x02U, MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  },
    { 0x20U, 0x23U, MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  },
    { 0x25U, 0x2AU, MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  },
    { 0x31U, 0x37U, MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  },
    { 0x60U, 0x61U, MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  },
    { 0x64U, 0x65U, MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS  },
    /* Device Attributes */
    { 0x24U, 0x24U, MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES },
    { 0x2BU, 0x2BU, MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES },
    { 0x38U, 0x39U, MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES },
    { 0x99U, 0xAEU, MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES },
    { 0xC0U, 0xC2U, MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES },
};

#define MTB_PMBUS_ACL_DEFAULT_POLICY_ALL \
    (MTB_PMBUS_ACL_DEFAULT_VOLTAGE_DYNAMICS | MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES | \
     MTB_PMBUS_ACL_DEFAULT_PROTECT_LOCKS)

/* Bits the default adds to a standard command: the mandatory ones, plus the recommended group bits
 * selected by policy */
static uint8_t mtb_pmbus_int_acl_default_bits(uint8_t code, uint32_t policy)
{
    uint8_t bits = MTB_PMBUS_ACL_PROFILE_FIXED_BITS;

    if ((code >= MTB_PMBUS_STORE_RESTORE_FIRST_CODE) && (code <= MTB_PMBUS_STORE_RESTORE_LAST_CODE))
    {
        bits = MTB_PMBUS_ACL_PROFILE_NVM_CMD_BYTE;
    }
    else
    {
        for (uint32_t i = 0U; i < (sizeof(mtb_pmbus_acl_group_ranges) / sizeof(mtb_pmbus_acl_group_ranges[0])); i++)
        {
            const mtb_pmbus_acl_group_range_t *range = &mtb_pmbus_acl_group_ranges[i];

            if ((code >= range->first) && (code <= range->last) && ((policy & range->flag) != 0U))
            {
                bits |= MTB_PMBUS_ACL_BIT_WRITE_ACCESS;
                if (range->flag != MTB_PMBUS_ACL_DEFAULT_DEVICE_ATTRIBUTES)
                {
                    bits |= MTB_PMBUS_ACL_BIT_NO_MORE;
                }
            }
        }
    }

    return bits;
}


mtb_pmbus_status_t mtb_pmbus_sec_apply_default_acl_isr(mtb_pmbus_stc_t *inst, uint32_t policy)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    if ((NULL == inst) || ((policy & ~(uint32_t)MTB_PMBUS_ACL_DEFAULT_POLICY_ALL) != 0U))
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else if (!inst->cfg->enable_security)
    {
        /* The Profile applies to a secured instance only (STORE_* codes may be application
           commands) */
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
    else if (inst->cfg->enable_ext_cmd && (inst->cfg->ext_cmd_num > 0U) && (inst->cfg->ext_acl_table == NULL))
    {
        /* The Profile bits are required for every command, so extended commands need a store */
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    else
    {
        inst->acl_profile_defaults = true;

        for (uint16_t i = 0U; i < inst->cfg->cmd_num; i++)
        {
            uint8_t code = inst->cfg->cmd_table[i].cmd_code;

            inst->acl_table[code] |= mtb_pmbus_int_acl_default_bits(code, policy);
            mtb_pmbus_int_wr_protect_sync(inst, (uint32_t)code);
        }

#if (MTB_PMBUS_IMPL_CMD_NUM != 0U)
        for (uint8_t i = 0U; i < MTB_PMBUS_IMPL_CMD_NUM; i++)
        {
            if ((inst->pre_impl_cmd_lookup_tbl[i].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U)
            {
                uint8_t code = inst->pre_impl_cmd_table[i].cmd_code;

                inst->acl_table[code] |= mtb_pmbus_int_acl_default_bits(code, policy);
                mtb_pmbus_int_wr_protect_sync(inst, (uint32_t)code);
            }
        }
#endif /* #if (MTB_PMBUS_IMPL_CMD_NUM != 0U) */

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
        if (inst->cfg->enable_ext_cmd)
        {
            for (uint16_t i = 0U; i < inst->cfg->ext_cmd_num; i++)
            {
                uint32_t ext_code = ((uint32_t)inst->cfg->ext_cmd_table[i].cmd_code << MTB_PMBUS_CMD_EXT_POS) |
                                    MTB_PMBUS_CMD_CODE_EXT;

                inst->cfg->ext_acl_table[i] |= MTB_PMBUS_ACL_PROFILE_FIXED_BITS;
                mtb_pmbus_int_wr_protect_sync(inst, ext_code);
            }
        }
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_sec_apply_default_acl(mtb_pmbus_stc_t *inst, uint32_t policy)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_BAD_PARAM;

    if (NULL != inst)
    {
        status = MTB_PMBUS_STATUS_IS_BUSY;
        inst->cfg->hw_config->disable_hw_irq_callback();

        if (!mtb_pmbus_is_busy(inst))
        {
            status = mtb_pmbus_sec_apply_default_acl_isr(inst, policy);
        }

        inst->cfg->hw_config->enable_hw_irq_callback();
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_acl_read_isr(const mtb_pmbus_stc_t *inst, uint8_t cmd_code,
                                          uint8_t read_option, uint8_t *response)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    if ((NULL == inst) || (NULL == response) ||
        ((MTB_PMBUS_ACL_READ_OPT_CURRENT != read_option) &&
         (MTB_PMBUS_ACL_READ_OPT_SETTABLE != read_option) &&
         (MTB_PMBUS_ACL_READ_OPT_STORABLE != read_option)))
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
        if (NULL != response)
        {
            /* PMBus Part II Section 10.9.3: a read of invalid data returns all ones */
            response[0U] = MTB_PMBUS_ACL_INVALID_READ_VAL;
            response[1U] = MTB_PMBUS_ACL_INVALID_READ_VAL;
        }
    }
    else
    {
        bool is_supported = mtb_pmbus_int_acl_cmd_is_supported(inst, cmd_code);
        uint8_t acl_byte = mtb_pmbus_get_acl(inst, (uint32_t)cmd_code);
        uint8_t value;

        if (!is_supported)
        {
            value = (MTB_PMBUS_ACL_READ_OPT_CURRENT == read_option) ? MTB_PMBUS_ACL_UNSUPPORTED_CMD_VAL : 0U;
            status = MTB_PMBUS_STATUS_INVALID_CMD_CODE;
        }
        else if (MTB_PMBUS_ACL_READ_OPT_CURRENT == read_option)
        {
            value = acl_byte;
        }
        else
        {
            bool is_locked = ((acl_byte & (MTB_PMBUS_ACL_BIT_NO_MORE | MTB_PMBUS_ACL_BIT_NEVER_AGAIN)) != 0U);

            if ((MTB_PMBUS_ACL_READ_OPT_SETTABLE == read_option) && is_locked)
            {
                value = 0U;
            }
            else
            {
                value = MTB_PMBUS_ACL_ALL_BITS;
                if (MTB_PMBUS_ACL_READ_OPT_SETTABLE == read_option)
                {
                    value = (uint8_t)(value & (uint8_t)(~mtb_pmbus_int_acl_fixed_bits(inst, (uint32_t)cmd_code)));
                }
            }
        }

        response[0U] = cmd_code;
        response[1U] = value;
    }

    return status;
}


void mtb_pmbus_int_acl_write_once_isr(mtb_pmbus_stc_t *inst)
{
    uint32_t cmd_code = inst->cmd_code_full;
    uint8_t acl_byte = mtb_pmbus_get_acl(inst, cmd_code);

    if ((inst->errors == 0U) && ((acl_byte & MTB_PMBUS_ACL_BIT_WRITE_ONCE) != 0U))
    {
        acl_byte |= MTB_PMBUS_ACL_BIT_WRITE_ACCESS;

#if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U))
        if (MTB_PMBUS_CMD_CODE_EXT == (MTB_PMBUS_CMD_EXT_MASK & cmd_code))
        {
            uint8_t ext_code = (uint8_t)((cmd_code >> MTB_PMBUS_CMD_EXT_POS) & MTB_PMBUS_BYTE_MASK);
            inst->cfg->ext_acl_table[inst->ext_cmd_lookup_tbl[ext_code].cmd_pos] = acl_byte;
        }
        else
#endif /* #if (defined(MTB_PMBUS_SUPPORT_EXT_CMD) && (MTB_PMBUS_SUPPORT_EXT_CMD != 0U)) */
        {
            inst->acl_table[(uint8_t)cmd_code] = acl_byte;
        }

        mtb_pmbus_int_wr_protect_sync(inst, cmd_code);
        MTB_PMBUS_LOG_DBG("Write Once: cmd [%x] write-locked", (uint8_t)cmd_code);
    }
}


/*******************************************************************************
* PASSKEY helpers
*******************************************************************************/
mtb_pmbus_passkey_state_t mtb_pmbus_get_passkey_state_isr(const mtb_pmbus_stc_t *inst)
{
    CY_ASSERT(NULL != inst);
    return inst->passkey_state;
}


uint8_t mtb_pmbus_get_passkey_read_byte_isr(const mtb_pmbus_stc_t *inst)
{
    CY_ASSERT(NULL != inst);
    uint8_t result;

    switch (inst->passkey_state)
    {
        case MTB_PMBUS_PASSKEY_ST_LOCKED:
            result = (uint8_t)(MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE |
                               (inst->passkey_fail_cnt & MTB_PMBUS_PASSKEY_FAIL_CNT_MASK));
            break;

        case MTB_PMBUS_PASSKEY_ST_LOCKED_OUT:
            result = MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_OUT;
            break;

        case MTB_PMBUS_PASSKEY_ST_UNLOCKED:
            result = 0x00U;
            break;

        case MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED:
            result = 0x00U;
            break;

        default:
            result = 0x00U;
            break;
    }

    return result;
}


void mtb_pmbus_passkey_transition_isr(mtb_pmbus_stc_t *inst, bool key_matched, bool is_zero_key)
{
    bool matched = key_matched;
    bool zero = is_zero_key;

    CY_ASSERT(NULL != inst);

    if (MTB_PMBUS_PASSKEY_RX_NONE != inst->passkey_rx_result)
    {
        /* The Middleware compared the value at the last data byte */
        matched = (MTB_PMBUS_PASSKEY_RX_MATCH == inst->passkey_rx_result);
        zero = (MTB_PMBUS_PASSKEY_RX_ZERO == inst->passkey_rx_result);
        inst->passkey_rx_result = MTB_PMBUS_PASSKEY_RX_NONE;
    }

    switch (inst->passkey_state)
    {
        case MTB_PMBUS_PASSKEY_ST_UNLOCKED:
            if (!zero)
            {
                /* First passkey write — move to SetNotLocked; application stores key */
                inst->passkey_state = MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED;
            }
            /* Writing zero passkey when Unlocked has no defined effect; ignore */
            break;

        case MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED:
            if (zero)
            {
                /* Cancel — return to Unlocked */
                inst->passkey_state = MTB_PMBUS_PASSKEY_ST_UNLOCKED;
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
                inst->passkey_unlocking = false;
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
            }
            else if (matched)
            {
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
                if (inst->passkey_unlocking)
                {
                    /* Part II 19.3.10: the dynamic passkey completes the unlock */
                    inst->passkey_state = MTB_PMBUS_PASSKEY_ST_UNLOCKED;
                    inst->passkey_unlocking = false;
                }
                else
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
                {
                    /* Confirmation write matches — transition to Locked */
                    inst->passkey_state    = MTB_PMBUS_PASSKEY_ST_LOCKED;
                    inst->passkey_fail_cnt = 0U;
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
                    if (inst->dyn_active)
                    {
                        /* The passkey changed: prepare the dynamic passkey for the new value */
                        mtb_pmbus_int_dyn_invalidate(inst);
                    }
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
                }
            }
            else
            {
                /* Non-matching non-zero write in SetNotLocked state.
                 * This branch is unreachable in normal usage: the MW (passkey_match_cb) or the
                 * application (return false from MTB_PMBUS_CMD_WRITE_BYTE on the last data byte)
                 * NACKs the last data byte; the MW then sets errors and suppresses
                 * CMD_WRITE_DONE, so this function is never called for the mismatch path. */
            }
            break;

        case MTB_PMBUS_PASSKEY_ST_LOCKED:
            if (matched && !zero)
            {
                /* Matching NVM passkey — first step of unlock (-> SetNotLocked) */
                inst->passkey_state = MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED;
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
                inst->passkey_unlocking = inst->dyn_active;
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
            }
            else
            {
                /* Non-matching — stealth; increment fail counter */
                inst->passkey_fail_cnt++;
                if (inst->passkey_fail_cnt >= MTB_PMBUS_PASSKEY_MAX_FAIL_CNT)
                {
                    inst->passkey_state = MTB_PMBUS_PASSKEY_ST_LOCKED_OUT;
                    inst->errors |= MTB_PMBUS_ERR_PASSKEY_LOCKED_OUT;
                }
            }
            break;

        case MTB_PMBUS_PASSKEY_ST_LOCKED_OUT:
            /* All writes silently accepted; no state changes */
            break;

        default:
            /* Unreachable: passkey_state is only assigned from mtb_pmbus_passkey_state_t values */
            break;
    }
}


uint8_t mtb_pmbus_int_passkey_last_byte_isr(mtb_pmbus_stc_t *inst)
{
    uint8_t decision = MTB_PMBUS_PASSKEY_DECISION_NONE;

    /* A result of an earlier write that did not end with WRITE_DONE must not reach this one */
    inst->passkey_rx_result = MTB_PMBUS_PASSKEY_RX_NONE;

#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
    if (inst->dyn_active)
    {
        decision = mtb_pmbus_int_dyn_passkey_last_byte_isr(inst);
    }
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */

    if ((MTB_PMBUS_PASSKEY_DECISION_NONE == decision) &&
        (MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED == inst->passkey_state) &&
        (NULL != inst->cfg->passkey_match_cb))
    {
        /* int_buff holds the count byte and the data bytes up to this last one */
        uint8_t count = inst->int_buff[0U];
        const uint8_t *data = &inst->int_buff[1U];
        uint8_t or_acc = 0U;

        for (uint8_t i = 0U; i < count; i++)
        {
            or_acc |= data[i];
        }

        /* Part II 19.3.4: an all-zero value or a match is valid, anything else is Invalid Data */
        if (0U == or_acc)
        {
            inst->passkey_rx_result = MTB_PMBUS_PASSKEY_RX_ZERO;
        }
        else
        {
            inst->passkey_rx_result = inst->cfg->passkey_match_cb(inst, data, count) ?
                                      MTB_PMBUS_PASSKEY_RX_MATCH : MTB_PMBUS_PASSKEY_RX_MISMATCH;
        }

        decision = (MTB_PMBUS_PASSKEY_RX_MISMATCH == inst->passkey_rx_result) ?
                   MTB_PMBUS_PASSKEY_DECISION_NACK : MTB_PMBUS_PASSKEY_DECISION_ACK;
    }

    return decision;
}


void mtb_pmbus_passkey_force_locked_isr(mtb_pmbus_stc_t *inst, uint8_t fail_cnt)
{
    CY_ASSERT(NULL != inst);
    inst->passkey_state    = MTB_PMBUS_PASSKEY_ST_LOCKED;
    inst->passkey_fail_cnt = (fail_cnt >= MTB_PMBUS_PASSKEY_MAX_FAIL_CNT)
                              ? (MTB_PMBUS_PASSKEY_MAX_FAIL_CNT - 1U)
                              : fail_cnt;
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
    inst->passkey_unlocking = false;
    if (inst->dyn_active)
    {
        /* The stored passkey is the one the dynamic passkey has to be calculated from */
        mtb_pmbus_int_dyn_invalidate(inst);
    }
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
}


mtb_pmbus_status_t mtb_pmbus_passkey_force_locked(mtb_pmbus_stc_t *inst, uint8_t fail_cnt)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_IS_BUSY;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        mtb_pmbus_passkey_force_locked_isr(inst, fail_cnt);
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


void mtb_pmbus_passkey_restore_state_isr(mtb_pmbus_stc_t *inst, uint8_t state_byte)
{
    CY_ASSERT(NULL != inst);

    if (MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_OUT == state_byte)
    {
        /* Locked first: it also invalidates the dynamic passkey state */
        mtb_pmbus_passkey_force_locked_isr(inst, 0U);
        inst->passkey_state    = MTB_PMBUS_PASSKEY_ST_LOCKED_OUT;
        inst->passkey_fail_cnt = MTB_PMBUS_PASSKEY_MAX_FAIL_CNT;
    }
    else if ((state_byte >= MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE) &&
             (state_byte < (MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE + MTB_PMBUS_PASSKEY_MAX_FAIL_CNT)))
    {
        mtb_pmbus_passkey_force_locked_isr(inst, (uint8_t)(state_byte - MTB_PMBUS_PASSKEY_STATE_BYTE_LOCKED_BASE));
    }
    else
    {
        /* 0x00 or a value that is not a Locked state: nothing to restore */
    }
}


mtb_pmbus_status_t mtb_pmbus_passkey_restore_state(mtb_pmbus_stc_t *inst, uint8_t state_byte)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_IS_BUSY;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        mtb_pmbus_passkey_restore_state_isr(inst, state_byte);
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}
#endif /* #if MTB_PMBUS_SUPPORT_SECURITY */


mtb_pmbus_status_t mtb_pmbus_cmd_process_call_wr_done(mtb_pmbus_stc_t *inst, bool *status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;

    CY_ASSERT(NULL != inst);

    if (NULL != status)
    {
        *status = inst->is_pause_allowed;
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_cmd_exit_isr(mtb_pmbus_stc_t *inst)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_BAD_PARAM;

    CY_ASSERT(NULL != inst);

    if (inst->is_pause_allowed)
    {
        if (mtb_pmbus_hal_pause_tx(inst))
        {
            /* Enable communication pause flag */
            inst->active_lookup_tbl[inst->cmd_code].flags |= MTB_PMBUS_CMD_FLAG_IS_PAUSED;
            status = MTB_PMBUS_STATUS_SUCCESS;
        }
    }
    else
    {
        /* The requested action is aborted as the function called outside of WRITE_DONE event for
           Process Call */
        MTB_PMBUS_LOG_WRN("Pause is not allowed at current moment");
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_cmd_complete_transfer(mtb_pmbus_stc_t *inst, uint32_t code)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_BAD_PARAM;
    mtb_pmbus_stc_config_cmd_t *cmd_table_ptr = NULL;
    mtb_pmbus_cmd_lookup_tbl_t *cmd_lookup_tbl = NULL;
    uint32_t code_tmp = code;

    CY_ASSERT(NULL != inst);

    mtb_pmbus_int_get_table(inst, &code_tmp, &cmd_table_ptr, &cmd_lookup_tbl);

    status = mtb_pmbus_int_cmd_arg_is_valid(inst, code, MTB_PMBUS_NO_PAGE_PHASE, MTB_PMBUS_NO_PAGE_PHASE, 0U, true);
    if (status == MTB_PMBUS_STATUS_SUCCESS)
    {
        if (0U != (cmd_lookup_tbl[code_tmp].flags & MTB_PMBUS_CMD_FLAG_IS_PAUSED))
        {
            if (0U == inst->errors)
            {
                mtb_pmbus_int_cmd_handle_tx(inst);
            }
            inst->cfg->hw_config->disable_hw_irq_callback();
            /* Disable I2C interrupt to ensure that status will be updated before TX response */
            if (mtb_pmbus_hal_resume_tx(inst))
            {
                cmd_lookup_tbl[code_tmp].flags &= (uint8_t)(~MTB_PMBUS_CMD_FLAG_IS_PAUSED);
            }
            else
            {
                MTB_PMBUS_LOG_ERR("Failed to resume TX transfer");
                status = MTB_PMBUS_STATUS_BAD_PARAM;
            }
            inst->cfg->hw_config->enable_hw_irq_callback();
        }
    }

    return status;
}


#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 0U))
/*******************************************************************************
* Function Name: mtb_pmbus_sec_get_level
********************************************************************************
* Returns the encoded Security Level compiled into the Middleware.
*******************************************************************************/
uint8_t mtb_pmbus_sec_get_level(void)
{
    return (uint8_t)(1U << MTB_PMBUS_SEC_LEVEL);
}


/*******************************************************************************
* Function Name: mtb_pmbus_sec_check_l0_cmds
********************************************************************************
* Checks that all mandatory Security Level 0 commands are registered.
*******************************************************************************/
mtb_pmbus_status_t mtb_pmbus_sec_check_l0_cmds(mtb_pmbus_stc_t *inst, uint8_t *missing_mask)
{
    mtb_pmbus_status_t status;

    if (NULL == inst)
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else
    {
        uint8_t mask = 0U;

        if ((inst->cmd_lookup_tbl[MTB_PMBUS_PASSKEY_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L0_MISSING_PASSKEY;
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_ACCESS_CONTROL_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L0_MISSING_ACCESS_CONTROL;
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_WRITE_PROTECT_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L0_MISSING_WRITE_PROTECT;
        }

        if (NULL != missing_mask)
        {
            *missing_mask = mask;
        }

        status = (mask == 0U) ? MTB_PMBUS_STATUS_SUCCESS : MTB_PMBUS_STATUS_L0_CMDS_MISSING;
    }

    return status;
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) */


#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
/*******************************************************************************
* Function Name: mtb_pmbus_sec_check_l1_cmds
********************************************************************************
* Checks that all mandatory Security Level 1 commands are registered.
*******************************************************************************/
mtb_pmbus_status_t mtb_pmbus_sec_check_l1_cmds(mtb_pmbus_stc_t *inst, uint8_t *missing_mask)
{
    mtb_pmbus_status_t status;

    if (NULL == inst)
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else
    {
        uint8_t mask = 0U;

        if ((inst->cmd_lookup_tbl[MTB_PMBUS_PASSKEY_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L1_MISSING_PASSKEY;
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_ACCESS_CONTROL_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L1_MISSING_ACCESS_CONTROL;
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_WRITE_PROTECT_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L1_MISSING_WRITE_PROTECT;
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_SECURITY_BYTE_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L1_MISSING_SECURITY_BYTE;
        }
        else
        {
            /* Registered: also confirm it carries mandatory PEC support.
               A registered-but-misconfigured command is treated as missing. */
            uint8_t pos = inst->cmd_lookup_tbl[MTB_PMBUS_SECURITY_BYTE_CMD_CODE].cmd_pos;

            if (((inst->cfg->cmd_table[pos].cmd_cap & MTB_PMBUS_CMD_CAP_PEC_MANDATORY) == 0U) ||
                !inst->cfg->enable_pec)
            {
                MTB_PMBUS_LOG_ERR(
                    "SECURITY_BYTE is registered without mandatory PEC (MTB_PMBUS_CMD_CAP_PEC_MANDATORY / enable_pec)");
                mask |= MTB_PMBUS_L1_MISSING_SECURITY_BYTE;
            }
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_SECURITY_BLOCK_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L1_MISSING_SECURITY_BLOCK;
        }
        else
        {
            /* Registered: also confirm it carries mandatory PEC support.
               A registered-but-misconfigured command is treated as missing. */
            uint8_t pos = inst->cmd_lookup_tbl[MTB_PMBUS_SECURITY_BLOCK_CMD_CODE].cmd_pos;

            if (((inst->cfg->cmd_table[pos].cmd_cap & MTB_PMBUS_CMD_CAP_PEC_MANDATORY) == 0U) ||
                !inst->cfg->enable_pec)
            {
                MTB_PMBUS_LOG_ERR(
                    "SECURITY_BLOCK is registered without mandatory PEC (MTB_PMBUS_CMD_CAP_PEC_MANDATORY / enable_pec)");
                mask |= MTB_PMBUS_L1_MISSING_SECURITY_BLOCK;
            }
        }
        if ((inst->cmd_lookup_tbl[MTB_PMBUS_SECURITY_AUTOINC_CMD_CODE].flags &
             MTB_PMBUS_CMD_FLAG_IS_PRESENT) == 0U)
        {
            mask |= MTB_PMBUS_L1_MISSING_SECURITY_AUTOINC;
        }
        else
        {
            /* Registered: also confirm it carries mandatory PEC support.
               A registered-but-misconfigured command is treated as missing. */
            uint8_t pos = inst->cmd_lookup_tbl[MTB_PMBUS_SECURITY_AUTOINC_CMD_CODE].cmd_pos;

            if (((inst->cfg->cmd_table[pos].cmd_cap & MTB_PMBUS_CMD_CAP_PEC_MANDATORY) == 0U) ||
                !inst->cfg->enable_pec)
            {
                MTB_PMBUS_LOG_ERR(
                    "SECURITY_AUTOINCREMENT is registered without mandatory PEC (MTB_PMBUS_CMD_CAP_PEC_MANDATORY / enable_pec)");
                mask |= MTB_PMBUS_L1_MISSING_SECURITY_AUTOINC;
            }
        }

        if (NULL != missing_mask)
        {
            *missing_mask = mask;
        }

        status = (mask == 0U) ? MTB_PMBUS_STATUS_SUCCESS : MTB_PMBUS_STATUS_L1_CMDS_MISSING;
    }

    return status;
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) */


#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
/*******************************************************************************
* Function Name: mtb_pmbus_sec_hal_check
********************************************************************************
* Checks that the application-supplied Security HAL provides every callback
* mandated by the compiled Security Level.
*******************************************************************************/
mtb_pmbus_status_t mtb_pmbus_sec_hal_check(const mtb_pmbus_stc_t *inst)
{
    mtb_pmbus_status_t status;

    if ((NULL == inst) || (NULL == inst->cfg->sec_hal))
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else
    {
        const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;

        if ((NULL == hal->nonce_cb) || (NULL == hal->attest_cb) || (NULL == hal->psk0_state_cb) ||
            (NULL == hal->psk0_provision_cb) || (NULL == hal->region_cb) ||
            (NULL == hal->por_cb) || (NULL == hal->output_on_cb))
        {
            MTB_PMBUS_LOG_ERR("Security HAL is missing one or more Security Level 1 callbacks");
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
        else if ((0U == hal->attest_algo_sets) ||
                 ((hal->attest_algo_sets & ~MTB_PMBUS_ATTEST_SETS_VALID_MASK) != 0U))
        {
            MTB_PMBUS_LOG_ERR("attest_algo_sets must be a non-empty subset of the sets 0-7 and 20-23");
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
        else if ((NULL != hal->dyn_passkey_cb) &&
                 ((inst->cmd_lookup_tbl[MTB_PMBUS_PASSKEY_CMD_CODE].flags & MTB_PMBUS_CMD_FLAG_IS_PRESENT) != 0U) &&
                 (MTB_PMBUS_DYN_PASSKEY_SIZE >
                  mtb_pmbus_int_passkey_max_len(
                      inst->cfg->cmd_table[inst->cmd_lookup_tbl[MTB_PMBUS_PASSKEY_CMD_CODE].cmd_pos].data_size)))
        {
            /* A longer dynamic passkey could never be written: the device would stay locked */
            MTB_PMBUS_LOG_ERR("MTB_PMBUS_DYN_PASSKEY_SIZE exceeds the longest PASSKEY block");
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
        else
        {
            status = MTB_PMBUS_STATUS_SUCCESS;
        }
    }

    return status;
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) */


#if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U) && \
    defined(MTB_PMBUS_SEC_LEVEL) && (MTB_PMBUS_SEC_LEVEL >= 1U))
/*******************************************************************************
* Security Memory Map helpers
*******************************************************************************/
void mtb_pmbus_int_sec_mem_init(mtb_pmbus_stc_t *inst)
{
    (void)memset(inst->sec_mem, 0, sizeof(inst->sec_mem));
    inst->sec_rd_errors = 0U;

    /* Part IV Table 40: 01h = level 1 profile, Password/Checksum. Fixed, not derived from
     * MTB_PMBUS_SEC_LEVEL: 02h (level 2, attestation-based authentication) makes a host choose the
     * attested update flow, which needs the authenticated update (MAC verification with the PSK,
     * CMNMW-5776) and is not implemented. The attestation callback only answers the Security Action
     * 0x00 request (Part IV 8.4). MTB_PMBUS_SEC_LEVEL > 1 is rejected at compile time. */
    inst->sec_mem[MTB_PMBUS_SEC_MEM_SEC_PROFILE_0] = MTB_PMBUS_SEC_PROFILE_LEVEL1_PASSWORD;

    /* 0x06 stays 0: completion alerts need Security Action 0x0B (Security Level 3), and there is no
     * PSK iteration or authenticated update that a gauge could count (Part IV Table 43). */

    /* Basic capabilities (Part IV Table 5). SECURITY_BLOCK and SECURITY_AUTOINCREMENT are
     * mandatory at Level 1 (enforced by mtb_pmbus_sec_check_l1_cmds()); the block-size bits
     * follow the configured transfer size ranges. */
    uint8_t basic_caps = MTB_PMBUS_SEC_BASIC_CAPS_BLOCK | MTB_PMBUS_SEC_BASIC_CAPS_AUTOINC;
#if ((MTB_PMBUS_BLOCK_WRITE_SIZE_MIN <= MTB_PMBUS_SEC_BLK3_SIZE) && \
    (MTB_PMBUS_BLOCK_WRITE_SIZE_MAX >= MTB_PMBUS_SEC_BLK3_SIZE))
    basic_caps |= MTB_PMBUS_SEC_BASIC_CAPS_BLK3_WR;
#endif /* #if (MTB_PMBUS_BLOCK_WRITE_SIZE_MIN <= MTB_PMBUS_SEC_BLK3_SIZE) && ... */
#if ((MTB_PMBUS_BLOCK_WRITE_SIZE_MIN <= MTB_PMBUS_SEC_BLK4_SIZE) && \
    (MTB_PMBUS_BLOCK_WRITE_SIZE_MAX >= MTB_PMBUS_SEC_BLK4_SIZE) && \
    (MTB_PMBUS_BLOCK_READ_SIZE_MIN <= MTB_PMBUS_SEC_BLK4_SIZE) && \
    (MTB_PMBUS_BLOCK_READ_SIZE_MAX >= MTB_PMBUS_SEC_BLK4_SIZE))
    basic_caps |= MTB_PMBUS_SEC_BASIC_CAPS_BLK4;
#endif /* #if (MTB_PMBUS_BLOCK_WRITE_SIZE_MIN <= MTB_PMBUS_SEC_BLK4_SIZE) && ... */
    inst->sec_mem[MTB_PMBUS_SEC_MEM_BASIC_CAPS]   = basic_caps;
    inst->sec_mem[MTB_PMBUS_SEC_MEM_BLOCK_WR_MIN] = MTB_PMBUS_BLOCK_WRITE_SIZE_MIN;
    inst->sec_mem[MTB_PMBUS_SEC_MEM_BLOCK_WR_MAX] = MTB_PMBUS_BLOCK_WRITE_SIZE_MAX;
    inst->sec_mem[MTB_PMBUS_SEC_MEM_BLOCK_RD_MIN] = MTB_PMBUS_BLOCK_READ_SIZE_MIN;
    inst->sec_mem[MTB_PMBUS_SEC_MEM_BLOCK_RD_MAX] = MTB_PMBUS_BLOCK_READ_SIZE_MAX;
    inst->sec_mem[MTB_PMBUS_SEC_MEM_WINDOW_WIDTH] = (MTB_PMBUS_SEC_MEM_WINDOW_DATA_END -
                                                     MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE + 1U);

    /* fw_version and psk_iter_algo_support are left at 0 (nothing supported yet): the FW version
     * is set later with mtb_pmbus_sec_set_fw_version(); PSK iteration is delivered in a later
     * Security Level 2 stage. The attestation support bytes are published by
     * mtb_pmbus_int_sec_attest_init(). */

    mtb_pmbus_int_sec_act_init(inst);
}


void mtb_pmbus_int_sec_attest_init(mtb_pmbus_stc_t *inst)
{
    const uint32_t sets = inst->cfg->sec_hal->attest_algo_sets;

    for (uint8_t i = 0U; i < MTB_PMBUS_SEC_MEM_ATTEST_ALGO_SIZE; i++)
    {
        inst->sec_mem[MTB_PMBUS_SEC_MEM_ATTEST_ALGO_BASE + i] =
            (uint8_t)((sets >> ((uint32_t)i * MTB_PMBUS_BITS_IN_BYTE)) & MTB_PMBUS_BYTE_MASK);
    }
}


void mtb_pmbus_sec_set_fw_version_isr(mtb_pmbus_stc_t *inst, uint16_t version)
{
    CY_ASSERT(NULL != inst);

    inst->sec_mem[MTB_PMBUS_SEC_MEM_FW_VERSION_LO] = (uint8_t)(version & MTB_PMBUS_BYTE_MASK);
    inst->sec_mem[MTB_PMBUS_SEC_MEM_FW_VERSION_HI] =
        (uint8_t)((version >> MTB_PMBUS_BITS_IN_BYTE) & MTB_PMBUS_BYTE_MASK);
}


mtb_pmbus_status_t mtb_pmbus_sec_set_fw_version(mtb_pmbus_stc_t *inst, uint16_t version)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_IS_BUSY;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();

    if (!mtb_pmbus_is_busy(inst))
    {
        mtb_pmbus_sec_set_fw_version_isr(inst, version);
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


void mtb_pmbus_int_sec_mem_status_set(mtb_pmbus_stc_t *inst, uint8_t status)
{
    inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_STATUS] = status;
}


/* Part II Section 19.4.5: a nonce of all 0x00 or all 0xFF is invalid. */
static bool mtb_pmbus_int_nonce_is_valid(const uint8_t *nonce)
{
    uint8_t or_acc = 0U;
    uint8_t and_acc = MTB_PMBUS_BYTE_MASK;

    for (uint16_t i = 0U; i < MTB_PMBUS_NONCE_SIZE; i++)
    {
        or_acc |= nonce[i];
        and_acc &= nonce[i];
    }

    return (or_acc != 0U) && (and_acc != MTB_PMBUS_BYTE_MASK);
}


static void mtb_pmbus_int_nonce_generate(mtb_pmbus_stc_t *inst, uint8_t max_attempts)
{
    inst->nonce_valid = false;

    for (uint8_t attempt = 0U; (attempt < max_attempts) && !inst->nonce_valid; attempt++)
    {
        uint32_t actual_len = 0U;

        if ((CY_RSLT_SUCCESS ==
             inst->cfg->sec_hal->nonce_cb(MTB_PMBUS_NONCE_SIZE, inst->nonce_buf, &actual_len)) &&
            (actual_len >= MTB_PMBUS_NONCE_SIZE) && mtb_pmbus_int_nonce_is_valid(inst->nonce_buf))
        {
            inst->nonce_valid = true;
        }
    }

    if (!inst->nonce_valid)
    {
        (void)memset(inst->nonce_buf, 0, sizeof(inst->nonce_buf));
        MTB_PMBUS_LOG_WRN("Security HAL did not provide a valid READ_NONCE value");
    }
}


void mtb_pmbus_int_nonce_init(mtb_pmbus_stc_t *inst)
{
#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
    inst->dyn_active = (NULL != inst->cfg->sec_hal->dyn_passkey_cb);

    if (inst->dyn_active)
    {
        /* mtb_pmbus_passkey_dyn_process() prepares the first nonce outside of the ISR */
        mtb_pmbus_int_dyn_invalidate(inst);
    }
    else
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
    {
        mtb_pmbus_int_nonce_generate(inst, MTB_PMBUS_NONCE_GEN_ATTEMPTS_INIT);
    }
}


uint8_t mtb_pmbus_get_nonce_isr(mtb_pmbus_stc_t *inst, uint8_t *nonce_out)
{
    uint8_t len = 0U;

    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != nonce_out);

#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
    if (!inst->nonce_valid && !inst->dyn_active)
#else
    if (!inst->nonce_valid)
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
    {
        /* Part II Section 19.4.6: the value was not ready; try again before answering. */
        mtb_pmbus_int_nonce_generate(inst, MTB_PMBUS_NONCE_GEN_ATTEMPTS_ISR);
    }

    if (inst->nonce_valid)
    {
        (void)memcpy(nonce_out, inst->nonce_buf, MTB_PMBUS_NONCE_SIZE);
        len = MTB_PMBUS_NONCE_SIZE;
    }

    return len;
}


void mtb_pmbus_nonce_consume_isr(mtb_pmbus_stc_t *inst)
{
    CY_ASSERT(NULL != inst);

#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
    if (inst->dyn_active)
    {
        mtb_pmbus_int_dyn_invalidate(inst);
    }
    else
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */
    {
        inst->nonce_valid = false;
        (void)memset(inst->nonce_buf, 0, sizeof(inst->nonce_buf));
        mtb_pmbus_int_nonce_generate(inst, MTB_PMBUS_NONCE_GEN_ATTEMPTS_ISR);
    }
}


#if (defined(MTB_PMBUS_SUPPORT_DYN_PASSKEY) && (MTB_PMBUS_SUPPORT_DYN_PASSKEY != 0U))
/*******************************************************************************
* Dynamic PASSKEY (Part II Section 19.3.10)
*******************************************************************************/

/* Constant time: the time does not depend on where the values differ */
static bool mtb_pmbus_int_dyn_equal(const uint8_t *a, const uint8_t *b, uint8_t len)
{
    uint8_t diff = 0U;

    for (uint8_t i = 0U; i < len; i++)
    {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }

    return (0U == diff);
}


void mtb_pmbus_int_dyn_invalidate(mtb_pmbus_stc_t *inst)
{
    inst->nonce_valid = false;
    (void)memset(inst->nonce_buf, 0, sizeof(inst->nonce_buf));
    (void)memset(inst->dyn_key, 0, sizeof(inst->dyn_key));
    inst->dyn_key_len = 0U;
    inst->nonce_epoch++;
    inst->nonce_pending = true;
}


uint8_t mtb_pmbus_int_dyn_passkey_last_byte_isr(mtb_pmbus_stc_t *inst)
{
    uint8_t decision = MTB_PMBUS_PASSKEY_DECISION_NONE;
    bool unlocking = (MTB_PMBUS_PASSKEY_ST_SET_NOT_LOCKED == inst->passkey_state) && inst->passkey_unlocking;

    if (inst->dyn_active && ((MTB_PMBUS_PASSKEY_ST_LOCKED == inst->passkey_state) || unlocking))
    {
        /* int_buff holds the count byte and the data bytes up to this last one */
        uint8_t count = inst->int_buff[0U];
        const uint8_t *data = &inst->int_buff[1U];
        uint8_t or_acc = 0U;

        for (uint8_t i = 0U; i < count; i++)
        {
            or_acc |= data[i];
        }

        if (inst->nonce_valid)
        {
            bool match = (inst->dyn_key_len >= MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN) &&
                         (count == inst->dyn_key_len) && mtb_pmbus_int_dyn_equal(data, inst->dyn_key, count);

            /* Part II 19.4.3: the comparison uses the nonce, whatever the result */
            mtb_pmbus_int_dyn_invalidate(inst);
            inst->passkey_rx_result = match ? MTB_PMBUS_PASSKEY_RX_MATCH :
                                      ((0U == or_acc) ? MTB_PMBUS_PASSKEY_RX_ZERO : MTB_PMBUS_PASSKEY_RX_MISMATCH);
        }
        else
        {
            /* No nonce was published, so no host can hold a matching value */
            inst->passkey_rx_result = (0U == or_acc) ? MTB_PMBUS_PASSKEY_RX_ZERO : MTB_PMBUS_PASSKEY_RX_MISMATCH;
        }

        /* Part II 19.3.4 item 2: SetNotLocked takes only the all-zero value or a match. Locked
           never NACKs (Part II 19.3.5). */
        decision = (unlocking && (MTB_PMBUS_PASSKEY_RX_MISMATCH == inst->passkey_rx_result)) ?
                   MTB_PMBUS_PASSKEY_DECISION_NACK : MTB_PMBUS_PASSKEY_DECISION_ACK;
    }

    return decision;
}


bool mtb_pmbus_passkey_dyn_process(mtb_pmbus_stc_t *inst)
{
    bool ready = true;

    CY_ASSERT(NULL != inst);

    if (inst->dyn_active && inst->nonce_pending)
    {
        uint8_t nonce[MTB_PMBUS_NONCE_SIZE];
        uint8_t key[MTB_PMBUS_DYN_PASSKEY_SIZE];
        uint32_t nonce_len = 0U;
        uint32_t key_len = MTB_PMBUS_DYN_PASSKEY_SIZE;
        uint16_t epoch = inst->nonce_epoch;
        const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;

        ready = false;

        /* Part II 19.4.5: an all 0x00 or all 0xFF value is invalid */
        if ((CY_RSLT_SUCCESS == hal->nonce_cb(MTB_PMBUS_NONCE_SIZE, nonce, &nonce_len)) &&
            (nonce_len >= MTB_PMBUS_NONCE_SIZE) && mtb_pmbus_int_nonce_is_valid(nonce) &&
            (CY_RSLT_SUCCESS == hal->dyn_passkey_cb(inst, nonce, MTB_PMBUS_NONCE_SIZE, key, &key_len)) &&
            ((0U == key_len) ||
             ((key_len >= MTB_PMBUS_PASSKEY_STEALTH_MIN_LEN) && (key_len <= MTB_PMBUS_DYN_PASSKEY_SIZE))))
        {
            inst->cfg->hw_config->disable_hw_irq_callback();

            /* Publish only if the nonce was not used while the callbacks ran */
            if (epoch == inst->nonce_epoch)
            {
                (void)memcpy(inst->nonce_buf, nonce, MTB_PMBUS_NONCE_SIZE);
                (void)memcpy(inst->dyn_key, key, (size_t)key_len);
                inst->dyn_key_len = (uint8_t)key_len;
                inst->nonce_valid = true;
                inst->nonce_pending = false;
                ready = true;
            }

            inst->cfg->hw_config->enable_hw_irq_callback();
        }
        else
        {
            MTB_PMBUS_LOG_WRN("Dynamic passkey: no valid nonce or key yet");
        }

        (void)memset(nonce, 0, sizeof(nonce));
        (void)memset(key, 0, sizeof(key));
    }

    return ready;
}
#endif /* #if MTB_PMBUS_SUPPORT_DYN_PASSKEY */


/*******************************************************************************
* Security Action request engine (PMBus Part IV Section 7)
*******************************************************************************/

/* Returns true for the statuses a Security Action may finish with (PMBus Part IV Table 12). */
static bool mtb_pmbus_int_sec_act_status_is_final(uint8_t status)
{
    return ((MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED == status) ||
            ((status >= MTB_PMBUS_SEC_ACT_STATUS_MFR_FIRST) && (status <= MTB_PMBUS_SEC_ACT_STATUS_MFR_LAST)) ||
            (MTB_PMBUS_SEC_ACT_STATUS_FAILED == status) ||
            ((status >= MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED) &&
             (status < MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS)));
}


static bool mtb_pmbus_int_sec_act_opcode_is_mfr(uint8_t opcode)
{
    return ((opcode >= MTB_PMBUS_SEC_ACT_OP_MFR_FIRST) && (opcode <= MTB_PMBUS_SEC_ACT_OP_MFR_LAST));
}


static bool mtb_pmbus_int_sec_act_opcode_is_supported(const mtb_pmbus_stc_t *inst, uint8_t opcode)
{
    return ((MTB_PMBUS_SEC_ACT_OP_ATTEST == opcode) ||
            (MTB_PMBUS_SEC_ACT_OP_PSK0 == opcode) ||
            (MTB_PMBUS_SEC_ACT_OP_POR_OUTPUT_OFF == opcode) ||
            (mtb_pmbus_int_sec_act_opcode_is_mfr(opcode) && (NULL != inst->cfg->sec_hal->act_mfr_cb)));
}


static void mtb_pmbus_int_sec_act_notify(const mtb_pmbus_stc_t *inst, bool in_progress)
{
    mtb_pmbus_sec_act_state_cb_t state_cb = inst->cfg->sec_hal->act_state_cb;

    if (NULL != state_cb)
    {
        state_cb(inst->sec_act.opcode_exp, in_progress);
    }
}


/* PSK0 is readable through the data window while it sits in the region 1 (Part IV Table 10), but
 * the PSK must not be readable from outside (Part IV Section 8.1). The bytes that the PRoT wrote
 * are cleared when a PSK0 request ends, whatever the status and whether or not the application
 * was called. */
static void mtb_pmbus_int_region1_wipe(mtb_pmbus_stc_t *inst)
{
    const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;

    for (uint32_t addr = 0U; addr < inst->sec_act.region1_end; addr++)
    {
        uint8_t zero = 0U;

        (void)hal->region_cb(MTB_PMBUS_ATTEST_NONCE_REGION, addr, 1U, &zero, true);
    }

    inst->sec_act.region1_end = 0U;
}


static void mtb_pmbus_int_sec_act_finish(mtb_pmbus_stc_t *inst, uint8_t status)
{
    if (MTB_PMBUS_SEC_ACT_OP_PSK0 == inst->sec_act.opcode_exp)
    {
        mtb_pmbus_int_region1_wipe(inst);
    }

    inst->sec_act.state = MTB_PMBUS_SEC_ACT_ST_IDLE;
    mtb_pmbus_int_sec_mem_status_set(inst, status);
    mtb_pmbus_int_sec_act_notify(inst, false);
}


/* Opcode 0x07, Part IV Section 10.4.2 and Table 34: both details registers are written as 0xFF
 * and the reset is only allowed while the output is off. */
static uint8_t mtb_pmbus_int_sec_act_exec_por_output_off(const mtb_pmbus_stc_t *inst)
{
    const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;
    uint8_t status;

    if ((MTB_PMBUS_SEC_ACT_POR_DETAILS != inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0]) ||
        (MTB_PMBUS_SEC_ACT_POR_DETAILS != inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_1]))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS;
    }
    else if (hal->output_on_cb())
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_BLOCKED;
    }
    else if (CY_RSLT_SUCCESS == hal->por_cb())
    {
        /* A real reset does not return; the status is only observable with a callback that does. */
        status = MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED;
    }
    else
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }

    return status;
}


/* Region access from the engine goes byte by byte, as for the window: region_cb len is always 1. */
static cy_rslt_t mtb_pmbus_int_region_read_bytes(const mtb_pmbus_sec_hal_t *hal, uint8_t region,
                                                 uint8_t *data_out, uint32_t length)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;

    for (uint32_t offset = 0U; (offset < length) && (CY_RSLT_SUCCESS == result); offset++)
    {
        result = hal->region_cb(region, offset, 1U, &data_out[offset], false);
    }

    return result;
}


static cy_rslt_t mtb_pmbus_int_region_write_bytes(const mtb_pmbus_sec_hal_t *hal, uint8_t region,
                                                  const uint8_t *data, uint32_t length)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;

    for (uint32_t offset = 0U; (offset < length) && (CY_RSLT_SUCCESS == result); offset++)
    {
        uint8_t byte = data[offset];

        result = hal->region_cb(region, offset, 1U, &byte, true);
    }

    return result;
}


/* Opcode 0x00, Part IV Section 8.4. The details [0] is the attestation algorithm set number
 * (Table 26: 00h-07h and 14h-17h are the sets 0-7 and 20-23), the details [1] is reserved 00h and
 * the nonce is in region 1. The calculation belongs to the application: the attestation ends when
 * it calls mtb_pmbus_sec_attest_complete_isr(). */
static uint8_t mtb_pmbus_int_sec_act_exec_attest(mtb_pmbus_stc_t *inst)
{
    const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;
    const uint8_t set = inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0];
    uint8_t status = MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS;
    mtb_pmbus_sec_attest_req_t req;

    if ((set > MTB_PMBUS_ATTEST_SET_MAX_ID) || ((hal->attest_algo_sets & (1UL << set)) == 0U) ||
        (0U != inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_1]))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS;
    }
    else if (inst->sec_act.region1_len < MTB_PMBUS_ATTEST_NONCE_SIZE)
    {
        /* The PRoT did not write the whole nonce in this request: region 1 would hold an old one */
        MTB_PMBUS_LOG_WRN("Attestation rejected: the nonce was not written to the buffer region 1");
        status = MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET;
    }
    else if (CY_RSLT_SUCCESS != mtb_pmbus_int_region_read_bytes(hal, MTB_PMBUS_ATTEST_NONCE_REGION, req.nonce,
                                                                MTB_PMBUS_ATTEST_NONCE_SIZE))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }
    else
    {
        req.set       = set;
        req.prefix[0] = (uint8_t)(inst->cfg->address << 1U);
        req.prefix[1] = set;
        req.prefix[2] = inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_1];
        req.prefix[3] = inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_REQUEST];
        hal->attest_cb(inst, &req);
    }

    return status;
}


/* PSK0 length of the request: the PSK size of the attestation (Part IV Section 8 and Table 23,
 * Profile 1.1 Table 8-2): 16 bytes for Keyed Hash B, 32 bytes for the others. The sets can name
 * both sizes, so one of them is enough. A manufacturer defined set (20-23) has an unknown PSK size,
 * the application checks it. */
static bool mtb_pmbus_int_psk0_len_is_valid(uint32_t sets, uint32_t len)
{
    bool is_valid = (sets >> (MTB_PMBUS_ATTEST_SET_STD_MAX_ID + 1U)) != 0U;

    for (uint8_t set = 0U; (set <= MTB_PMBUS_ATTEST_SET_STD_MAX_ID) && !is_valid; set++)
    {
        if ((sets & (1UL << set)) != 0U)
        {
            const uint32_t expected = ((set % MTB_PMBUS_ATTEST_KEYED_HASH_NUM) == MTB_PMBUS_ATTEST_KEYED_HASH_B) ?
                                      MTB_PMBUS_ATTEST_PSK_B_SIZE : MTB_PMBUS_ATTEST_PSK_STD_SIZE;

            is_valid = (len == expected);
        }
    }

    return is_valid;
}


/* Opcode 0x05, Part IV Section 8.1.3 and Table 13. Both details are reserved and programmed to
 * 00h, PSK0 is in region 1. The key never passes the Middleware: the application reads it from the
 * region in its provisioning callback and ends the request with mtb_pmbus_sec_act_complete_isr().
 * */
static uint8_t mtb_pmbus_int_sec_act_exec_psk0(mtb_pmbus_stc_t *inst)
{
    const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;
    uint8_t status = MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS;
    bool provisioned = true;

    if ((0U != inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0]) ||
        (0U != inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_1]))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_UNSUPP_DETAILS;
    }
    else if ((0U == inst->sec_act.region1_len) || inst->sec_act.region1_gap)
    {
        MTB_PMBUS_LOG_WRN("PSK0 provisioning rejected: buffer region 1 not written from address 0 without a gap");
        status = MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET;
    }
    else if (!mtb_pmbus_int_psk0_len_is_valid(hal->attest_algo_sets, inst->sec_act.region1_len))
    {
        /* A short write leaves old region 1 data (the nonce) behind the new bytes */
        MTB_PMBUS_LOG_WRN("PSK0 provisioning rejected: the length written to buffer region 1 is not the PSK size");
        status = MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET;
    }
    else if (inst->sec_act.psk0_latched)
    {
        MTB_PMBUS_LOG_WRN("PSK0 provisioning blocked: PSK0 was provisioned since the last init");
        status = MTB_PMBUS_SEC_ACT_STATUS_BLOCKED;
    }
    else if (CY_RSLT_SUCCESS != hal->psk0_state_cb(inst, &provisioned))
    {
        status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
    }
    else if (provisioned)
    {
        MTB_PMBUS_LOG_WRN("PSK0 provisioning blocked: PSK0 is already provisioned");
        status = MTB_PMBUS_SEC_ACT_STATUS_BLOCKED;
    }
    else
    {
        hal->psk0_provision_cb(inst, inst->sec_act.region1_len);
    }

    return status;
}


/* Runs the action. Returns the final status, or In Progress if the action finishes later. */
static uint8_t mtb_pmbus_int_sec_act_run(mtb_pmbus_stc_t *inst, uint8_t opcode)
{
    uint8_t status;

    if (MTB_PMBUS_SEC_ACT_OP_ATTEST == opcode)
    {
        status = mtb_pmbus_int_sec_act_exec_attest(inst);
    }
    else if (MTB_PMBUS_SEC_ACT_OP_PSK0 == opcode)
    {
        status = mtb_pmbus_int_sec_act_exec_psk0(inst);
    }
    else if (MTB_PMBUS_SEC_ACT_OP_POR_OUTPUT_OFF == opcode)
    {
        status = mtb_pmbus_int_sec_act_exec_por_output_off(inst);
    }
    else
    {
        status = inst->cfg->sec_hal->act_mfr_cb(opcode, inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0],
                                                inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_1]);

        if ((MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS != status) && !mtb_pmbus_int_sec_act_status_is_final(status))
        {
            status = MTB_PMBUS_SEC_ACT_STATUS_FAILED;
        }
    }

    return status;
}


/* Start write (request register bit 7 set): begins a new request sequence and aborts a pending one
 * (Part IV Section 7.3). The action status does not change until the Execute write. */
static void mtb_pmbus_int_sec_act_start(mtb_pmbus_stc_t *inst, uint8_t opcode)
{
    mtb_pmbus_sec_act_ctx_t *ctx = &inst->sec_act;

    if ((MTB_PMBUS_SEC_ACT_ST_PENDING == ctx->state) && (MTB_PMBUS_SEC_ACT_OP_PSK0 == ctx->opcode_exp))
    {
        mtb_pmbus_int_region1_wipe(inst);
    }

    ctx->state          = MTB_PMBUS_SEC_ACT_ST_PENDING;
    ctx->opcode_exp     = opcode;
    ctx->order_ok       = true;
    ctx->last_region    = MTB_PMBUS_SEC_ACT_NO_REGION;
    ctx->last_address   = 0U;
    ctx->region1_len    = 0U;
    ctx->region1_gap    = false;
    ctx->wrote_details0 = false;
    ctx->wrote_details1 = false;
}


/* Execute write (request register bit 7 clear), Part IV Appendix I. */
static void mtb_pmbus_int_sec_act_execute(mtb_pmbus_stc_t *inst, uint8_t opcode)
{
    mtb_pmbus_sec_act_ctx_t *ctx = &inst->sec_act;
    const bool request_ok = (MTB_PMBUS_SEC_ACT_ST_PENDING == ctx->state) && ctx->order_ok &&
                            ctx->wrote_details0 && ctx->wrote_details1 && (opcode == ctx->opcode_exp);

    if (!request_ok)
    {
        MTB_PMBUS_LOG_WRN("Security Action [%x] rejected: ordering requirements not met", opcode);
        if ((MTB_PMBUS_SEC_ACT_OP_PSK0 == opcode) ||
            ((MTB_PMBUS_SEC_ACT_ST_PENDING == ctx->state) && (MTB_PMBUS_SEC_ACT_OP_PSK0 == ctx->opcode_exp)))
        {
            mtb_pmbus_int_region1_wipe(inst);
        }
        ctx->state = MTB_PMBUS_SEC_ACT_ST_IDLE;
        mtb_pmbus_int_sec_mem_status_set(inst, MTB_PMBUS_SEC_ACT_STATUS_ORDERING_NOT_MET);
    }
    else if (!mtb_pmbus_int_sec_act_opcode_is_supported(inst, opcode))
    {
        MTB_PMBUS_LOG_WRN("Security Action [%x] is not supported", opcode);
        ctx->state = MTB_PMBUS_SEC_ACT_ST_IDLE;
        mtb_pmbus_int_sec_mem_status_set(inst, MTB_PMBUS_SEC_ACT_STATUS_NOT_SUPPORTED);
    }
    else
    {
        uint8_t status;

        ctx->state = MTB_PMBUS_SEC_ACT_ST_RUNNING;
        mtb_pmbus_int_sec_mem_status_set(inst, MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS);
        mtb_pmbus_int_sec_act_notify(inst, true);

        status = mtb_pmbus_int_sec_act_run(inst, opcode);

        /* The handler may already have completed the action through
           mtb_pmbus_sec_act_complete_isr(). */
        if (mtb_pmbus_int_sec_act_is_running(inst) && (MTB_PMBUS_SEC_ACT_STATUS_IN_PROGRESS != status))
        {
            mtb_pmbus_int_sec_act_finish(inst, status);
        }
    }
}


void mtb_pmbus_int_sec_act_init(mtb_pmbus_stc_t *inst)
{
    (void)memset(&inst->sec_act, 0, sizeof(inst->sec_act));
    inst->sec_act.last_region = MTB_PMBUS_SEC_ACT_NO_REGION;
    inst->sec_act.state       = MTB_PMBUS_SEC_ACT_ST_IDLE;
    mtb_pmbus_int_sec_mem_status_set(inst, MTB_PMBUS_SEC_ACT_STATUS_IDLE);
}


void mtb_pmbus_int_sec_act_ctrl_write(mtb_pmbus_stc_t *inst, uint8_t addr, uint8_t value)
{
    mtb_pmbus_sec_act_ctx_t *ctx = &inst->sec_act;

    inst->sec_mem[addr] = value;

    if (MTB_PMBUS_SEC_MEM_ACTION_REQUEST == addr)
    {
        if ((value & MTB_PMBUS_SEC_ACT_REQ_START) != 0U)
        {
            mtb_pmbus_int_sec_act_start(inst, (uint8_t)(value & MTB_PMBUS_SEC_ACT_OPCODE_MASK));
        }
        else
        {
            mtb_pmbus_int_sec_act_execute(inst, (uint8_t)(value & MTB_PMBUS_SEC_ACT_OPCODE_MASK));
        }
    }
    else if (MTB_PMBUS_SEC_ACT_ST_PENDING == ctx->state)
    {
        /* Details [0] before details [1], both before any buffer region data (Appendix I). A
         * repeat of the most recent details write stays valid (Part IV Section 7.4, Table 11). */
        if (MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0 == addr)
        {
            if (ctx->wrote_details1 || (ctx->last_region < MTB_PMBUS_SEC_ACT_NO_REGION))
            {
                ctx->order_ok = false;
            }
            ctx->wrote_details0 = true;
        }
        else
        {
            if (!ctx->wrote_details0 || (ctx->last_region < MTB_PMBUS_SEC_ACT_NO_REGION))
            {
                ctx->order_ok = false;
            }
            ctx->wrote_details1 = true;
        }
    }
    else
    {
        /* No request sequence is pending: the Execute write will be rejected. */
    }
}


/* Success codes: an attestation must not end with one through the generic completion. */
static bool mtb_pmbus_int_sec_act_status_is_success(uint8_t status)
{
    return (MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED == status) ||
           ((status >= MTB_PMBUS_SEC_ACT_STATUS_MFR_FIRST) && (status <= MTB_PMBUS_SEC_ACT_STATUS_MFR_OK_LAST));
}


void mtb_pmbus_int_sec_act_buffer_written(mtb_pmbus_stc_t *inst, uint8_t region,
                                          uint32_t first_addr, uint8_t count)
{
    mtb_pmbus_sec_act_ctx_t *ctx = &inst->sec_act;

    if (MTB_PMBUS_ATTEST_NONCE_REGION == region)
    {
        const uint32_t end = first_addr + (uint32_t)count;

        if (end > ctx->region1_end)
        {
            ctx->region1_end = end;
        }
    }

    if (MTB_PMBUS_SEC_ACT_ST_PENDING != ctx->state)
    {
        /* Part IV Section 7.1: any buffer region write outside of a request sequence clears the
         * status to Idle, whatever it was. */
        mtb_pmbus_int_sec_mem_status_set(inst, MTB_PMBUS_SEC_ACT_STATUS_IDLE);
    }
    else if ((region > ctx->last_region) ||
             ((region == ctx->last_region) && (first_addr <= ctx->last_address)) ||
             !ctx->wrote_details0 || !ctx->wrote_details1)
    {
        ctx->order_ok = false;
    }
    else
    {
        ctx->last_region  = region;
        ctx->last_address = first_addr + (uint32_t)count - 1U;

        /* Region 1 holds the nonce of the attestation and PSK0 (same region number). */
        if (MTB_PMBUS_ATTEST_NONCE_REGION == region)
        {
            if (first_addr == ctx->region1_len)
            {
                ctx->region1_len += count;
            }
            else
            {
                ctx->region1_gap = true;
            }
        }
    }
}


uint8_t mtb_pmbus_sec_act_get_status(const mtb_pmbus_stc_t *inst)
{
    CY_ASSERT(NULL != inst);

    return inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_STATUS];
}


/* A success needs the MAC for the attestation and is the plain Succeeded code for PSK0. */
static bool mtb_pmbus_int_sec_act_complete_is_accepted(const mtb_pmbus_stc_t *inst, uint8_t status)
{
    const uint8_t opcode = inst->sec_act.opcode_exp;
    const bool is_success = mtb_pmbus_int_sec_act_status_is_success(status);

    return mtb_pmbus_int_sec_act_status_is_final(status) &&
           !((MTB_PMBUS_SEC_ACT_OP_ATTEST == opcode) && is_success) &&
           !((MTB_PMBUS_SEC_ACT_OP_PSK0 == opcode) && is_success &&
             (MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED != status));
}


mtb_pmbus_status_t mtb_pmbus_sec_act_complete_isr(mtb_pmbus_stc_t *inst, uint8_t status)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;

    CY_ASSERT(NULL != inst);

    if (mtb_pmbus_int_sec_act_is_running(inst) && mtb_pmbus_int_sec_act_complete_is_accepted(inst, status))
    {
        if ((MTB_PMBUS_SEC_ACT_OP_PSK0 == inst->sec_act.opcode_exp) &&
            (MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED == status))
        {
            inst->sec_act.psk0_latched = true;
        }

        mtb_pmbus_int_sec_act_finish(inst, status);
        ret_status = MTB_PMBUS_STATUS_SUCCESS;
    }

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_sec_act_complete(mtb_pmbus_stc_t *inst, uint8_t status)
{
    mtb_pmbus_status_t ret_status;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();
    ret_status = mtb_pmbus_sec_act_complete_isr(inst, status);
    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


static void mtb_pmbus_int_attest_put_u16(uint8_t *out, uint16_t value)
{
    out[0U] = (uint8_t)(value >> MTB_PMBUS_BITS_IN_BYTE);
    out[1U] = (uint8_t)(value & MTB_PMBUS_BYTE_MASK);
}


void mtb_pmbus_sec_attest_kdf_input_a(const uint8_t *nonce, uint8_t *x_out)
{
    uint32_t pos = 0U;

    CY_ASSERT(NULL != nonce);
    CY_ASSERT(NULL != x_out);

    mtb_pmbus_int_attest_put_u16(&x_out[pos], MTB_PMBUS_ATTEST_KDF_COUNTER);
    pos += sizeof(uint16_t);
    (void)memcpy(&x_out[pos], MTB_PMBUS_ATTEST_KDF_LABEL, MTB_PMBUS_ATTEST_KDF_LABEL_LEN);
    pos += MTB_PMBUS_ATTEST_KDF_LABEL_LEN;
    x_out[pos] = MTB_PMBUS_ATTEST_KDF_SEPARATOR;
    pos++;
    (void)memcpy(&x_out[pos], nonce, MTB_PMBUS_ATTEST_NONCE_SIZE);
    pos += MTB_PMBUS_ATTEST_NONCE_SIZE;
    mtb_pmbus_int_attest_put_u16(&x_out[pos], MTB_PMBUS_ATTEST_KDF_LENGTH_BITS);
}


/* MAC length of the set (Part IV Table 24): 16 bytes for Keyed Hash B, 32 bytes for the other
 * keyed hashes of the sets 0-7. The manufacturer defined sets accept up to the maximum. */
static bool mtb_pmbus_int_attest_mac_len_is_valid(uint8_t set, const uint8_t *mac, uint8_t mac_len)
{
    bool is_valid = (NULL != mac) && (mac_len > 0U) && (mac_len <= MTB_PMBUS_ATTEST_MAC_MAX_SIZE);

    if (is_valid && (set <= MTB_PMBUS_ATTEST_SET_STD_MAX_ID))
    {
        const uint8_t expected = ((set % MTB_PMBUS_ATTEST_KEYED_HASH_NUM) == MTB_PMBUS_ATTEST_KEYED_HASH_B) ?
                                 MTB_PMBUS_ATTEST_MAC_B_SIZE : MTB_PMBUS_ATTEST_MAC_STD_SIZE;

        is_valid = (mac_len == expected);
    }

    return is_valid;
}


mtb_pmbus_status_t mtb_pmbus_sec_attest_complete_isr(mtb_pmbus_stc_t *inst, uint8_t status,
                                                     const uint8_t *mac, uint8_t mac_len)
{
    mtb_pmbus_status_t ret_status = MTB_PMBUS_STATUS_BAD_PARAM;

    CY_ASSERT(NULL != inst);

    if (mtb_pmbus_int_sec_act_is_running(inst) && (MTB_PMBUS_SEC_ACT_OP_ATTEST == inst->sec_act.opcode_exp))
    {
        if (MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED == status)
        {
            bool is_stored = false;

            if (mtb_pmbus_int_attest_mac_len_is_valid(inst->sec_mem[MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0], mac,
                                                      mac_len))
            {
                is_stored = (CY_RSLT_SUCCESS == mtb_pmbus_int_region_write_bytes(inst->cfg->sec_hal,
                                                                                 MTB_PMBUS_ATTEST_MAC_REGION,
                                                                                 mac, mac_len));
            }

            if (is_stored)
            {
                mtb_pmbus_int_sec_act_finish(inst, MTB_PMBUS_SEC_ACT_STATUS_SUCCEEDED);
                ret_status = MTB_PMBUS_STATUS_SUCCESS;
            }
            else
            {
                mtb_pmbus_int_sec_act_finish(inst, MTB_PMBUS_SEC_ACT_STATUS_FAILED);
            }
        }
        else if (!mtb_pmbus_int_sec_act_status_is_success(status) && mtb_pmbus_int_sec_act_status_is_final(status))
        {
            mtb_pmbus_int_sec_act_finish(inst, status);
            ret_status = MTB_PMBUS_STATUS_SUCCESS;
        }
        else
        {
            /* IDLE, IN_PROGRESS and the manufacturer success codes are no final attestation result
             */
        }
    }

    return ret_status;
}


mtb_pmbus_status_t mtb_pmbus_sec_attest_complete(mtb_pmbus_stc_t *inst, uint8_t status,
                                                 const uint8_t *mac, uint8_t mac_len)
{
    mtb_pmbus_status_t ret_status;

    CY_ASSERT(NULL != inst);

    inst->cfg->hw_config->disable_hw_irq_callback();
    ret_status = mtb_pmbus_sec_attest_complete_isr(inst, status, mac, mac_len);
    inst->cfg->hw_config->enable_hw_irq_callback();

    return ret_status;
}


uint8_t mtb_pmbus_sec_mem_read_isr(mtb_pmbus_stc_t *inst, uint8_t addr)
{
    uint8_t value;

    CY_ASSERT(NULL != inst);

    if ((addr >= MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE) && (addr <= MTB_PMBUS_SEC_MEM_WINDOW_DATA_END))
    {
        if (MTB_PMBUS_STATUS_SUCCESS !=
            mtb_pmbus_int_window_read(inst, addr - MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE, &value))
        {
            /* Non-existent or out-of-bounds buffer region: per the documented
             * contract, unreadable window bytes read as 0xFF. */
            value = MTB_PMBUS_SEC_MEM_UNREADABLE_VAL;
            inst->sec_rd_errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
            MTB_PMBUS_LOG_WRN("Security Memory Map window read of [%x] failed: region out of bounds", addr);
        }
    }
    else if (addr >= MTB_PMBUS_SEC_MEM_MFR_BASE)
    {
        mtb_pmbus_sec_mem_mfr_cb_t mfr_cb = inst->cfg->sec_hal->sec_mem_mfr_cb;

        if ((NULL == mfr_cb) || (CY_RSLT_SUCCESS != mfr_cb(addr, false, &value)))
        {
            /* No manufacturer area handler installed, or the callback failed:
             * per the documented contract, unreadable manufacturer bytes read as 0xFF. */
            value = MTB_PMBUS_SEC_MEM_UNREADABLE_VAL;
            inst->sec_rd_errors |= MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR;
            MTB_PMBUS_LOG_WRN("Security Memory Map manufacturer read of [%x] failed", addr);
        }
    }
    else if (addr >= MTB_PMBUS_SEC_MEM_RESERVED_BASE)
    {
        /* Not implemented: Part IV Table 3 */
        value = MTB_PMBUS_SEC_MEM_UNREADABLE_VAL;
        inst->sec_rd_errors |= MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR;
        MTB_PMBUS_LOG_WRN("Security Memory Map read of reserved address [%x]", addr);
    }
    else
    {
        value = inst->sec_mem[addr];
    }

    return value;
}


/* N must be within the read size limits and the window width (Part IV Table 9). */
static bool mtb_pmbus_int_sec_read_len_is_valid(const mtb_pmbus_stc_t *inst, uint8_t length)
{
    return ((length >= MTB_PMBUS_BLOCK_READ_SIZE_MIN) && (length <= MTB_PMBUS_BLOCK_READ_SIZE_MAX) &&
            (length <= inst->sec_mem[MTB_PMBUS_SEC_MEM_WINDOW_WIDTH]));
}


mtb_pmbus_status_t mtb_pmbus_sec_mem_write_isr(mtb_pmbus_stc_t *inst, uint8_t addr, uint8_t value)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);

    if (mtb_pmbus_int_sec_act_is_running(inst) && mtb_pmbus_int_sec_act_addr_is_guarded(addr))
    {
        inst->errors |= MTB_PMBUS_ERR_SEC_ACT_BUSY;
        MTB_PMBUS_LOG_WRN("Security Memory Map write to [%x] rejected: Security Action in progress", addr);
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else if (mtb_pmbus_int_sec_mem_addr_is_ro(addr))
    {
        /* The sticky error bit surfaces this rejection to the application via
         * errors_callback()/STATUS_CML regardless of which command
         * (SECURITY_BYTE/BLOCK/AUTOINCREMENT) triggers it; the return value lets
         * the immediate caller abort the in-flight transfer. Both mechanisms are
         * intentionally kept, matching every other rejected-write path in the
         * target (ACL, WRITE_PROTECT, PASSKEY). */
        inst->errors |= MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR;
        MTB_PMBUS_LOG_WRN("Security Memory Map write to read-only address [%x] rejected", addr);
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else if ((addr >= MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE) && (addr <= MTB_PMBUS_SEC_MEM_WINDOW_DATA_END))
    {
        if (MTB_PMBUS_STATUS_SUCCESS !=
            mtb_pmbus_int_window_write(inst, addr - MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE, value))
        {
            inst->errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
            MTB_PMBUS_LOG_WRN("Security Memory Map window write to [%x] rejected: region out of bounds",
                              addr);
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
    }
    else if ((MTB_PMBUS_SEC_MEM_READ_LENGTH == addr) && !mtb_pmbus_int_sec_read_len_is_valid(inst, value))
    {
        inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
        MTB_PMBUS_LOG_WRN("Security Memory Map write of unsupported read length [%x] rejected", value);
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else if (addr >= MTB_PMBUS_SEC_MEM_MFR_BASE)
    {
        mtb_pmbus_sec_mem_mfr_cb_t mfr_cb = inst->cfg->sec_hal->sec_mem_mfr_cb;
        uint8_t mfr_byte = value;

        if ((NULL == mfr_cb) || (CY_RSLT_SUCCESS != mfr_cb(addr, true, &mfr_byte)))
        {
            inst->errors |= MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR;
            MTB_PMBUS_LOG_WRN("Security Memory Map manufacturer write to [%x] rejected", addr);
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
    }
    else if ((addr >= MTB_PMBUS_SEC_MEM_ACTION_DETAILS_0) && (addr <= MTB_PMBUS_SEC_MEM_ACTION_REQUEST))
    {
        mtb_pmbus_int_sec_act_ctrl_write(inst, addr, value);
    }
    else
    {
        inst->sec_mem[addr] = value;
    }

    return status;
}


static uint8_t mtb_pmbus_int_window_write_block(mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                                const uint8_t *data, uint8_t length);
static uint8_t mtb_pmbus_int_window_read_block(const mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                               uint8_t *data_out, uint8_t length);


/* Number of bytes of the span [addr, addr + remaining) that lie in the data window; 0 if addr is
   outside it. */
static uint8_t mtb_pmbus_int_window_span(uint8_t addr, uint8_t remaining)
{
    uint8_t span = 0U;

    if ((addr >= MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE) && (addr <= MTB_PMBUS_SEC_MEM_WINDOW_DATA_END))
    {
        span = (uint8_t)((MTB_PMBUS_SEC_MEM_WINDOW_DATA_END - addr) + 1U);

        if (remaining < span)
        {
            span = remaining;
        }
    }

    return span;
}


mtb_pmbus_status_t mtb_pmbus_sec_block_read_isr(mtb_pmbus_stc_t *inst, uint8_t addr,
                                                uint8_t length, uint8_t *data_out)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != data_out);

    if ((NULL == data_out) || !mtb_pmbus_int_sec_read_len_is_valid(inst, length))
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
        inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
    }
    else
    {
        /* Bytes past the end of the map read as 0xFF and are reported (Part II 19.6.2, Part IV
           Table 3). */
        const uint8_t in_map = ((uint16_t)addr + (uint16_t)length > MTB_PMBUS_SEC_MEM_MAP_SIZE) ?
                               (uint8_t)(MTB_PMBUS_SEC_MEM_MAP_SIZE - (uint16_t)addr) : length;
        uint8_t offset = 0U;

        while (offset < in_map)
        {
            uint8_t current_addr = (uint8_t)(addr + offset);
            uint8_t window_len = mtb_pmbus_int_window_span(current_addr, (uint8_t)(in_map - offset));

            if (window_len > 0U)
            {
                if (0U != mtb_pmbus_int_window_read_block(inst,
                                                          (uint8_t)(current_addr - MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE),
                                                          &data_out[offset], window_len))
                {
                    inst->sec_rd_errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
                    MTB_PMBUS_LOG_WRN("Security Memory Map window read at [%x] failed: region out of bounds",
                                      current_addr);
                }
                offset += window_len;
            }
            else
            {
                data_out[offset] = mtb_pmbus_sec_mem_read_isr(inst, current_addr);
                offset++;
            }
        }

        if (in_map < length)
        {
            (void)memset(&data_out[in_map], (int32_t)MTB_PMBUS_SEC_MEM_UNREADABLE_VAL, (size_t)(length - in_map));
            inst->sec_rd_errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
            MTB_PMBUS_LOG_WRN("Security Memory Map block read at [%x] runs past the end of the map", addr);
        }

        /* The Primary Read Length sets the block length of the following SECURITY_AUTOINCREMENT
         * reads (Part II 19.6.2). */
        inst->sec_mem[MTB_PMBUS_SEC_MEM_READ_LENGTH] = length;
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_sec_block_write_isr(mtb_pmbus_stc_t *inst, uint8_t addr,
                                                 uint8_t length, const uint8_t *data)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != data);

    if ((NULL == data) || (((uint16_t)length + 1U) < MTB_PMBUS_BLOCK_WRITE_SIZE_MIN) ||
        (((uint16_t)length + 1U) > MTB_PMBUS_BLOCK_WRITE_SIZE_MAX))
    {
        inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else if (((uint16_t)addr + (uint16_t)length) > MTB_PMBUS_SEC_MEM_MAP_SIZE)
    {
        inst->errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else
    {
        /* Validate the complete span before touching the map. */
        for (uint8_t offset = 0U; offset < length; offset++)
        {
            uint8_t current_addr = (uint8_t)(addr + offset);

            if (mtb_pmbus_int_sec_act_is_running(inst) && mtb_pmbus_int_sec_act_addr_is_guarded(current_addr))
            {
                inst->errors |= MTB_PMBUS_ERR_SEC_ACT_BUSY;
                MTB_PMBUS_LOG_WRN("Security Memory Map block write rejected: Security Action in progress");
                status = MTB_PMBUS_STATUS_BAD_PARAM;
                break;
            }
            else if (mtb_pmbus_int_sec_mem_addr_is_ro(current_addr))
            {
                inst->errors |= MTB_PMBUS_ERR_SEC_MEM_BAD_ADDR;
                status = MTB_PMBUS_STATUS_BAD_PARAM;
                break;
            }
            else if ((MTB_PMBUS_SEC_MEM_READ_LENGTH == current_addr) &&
                     !mtb_pmbus_int_sec_read_len_is_valid(inst, data[offset]))
            {
                inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
                status = MTB_PMBUS_STATUS_BAD_PARAM;
                break;
            }
            else
            {
                /* Address accepted */
            }
        }
    }

    if (MTB_PMBUS_STATUS_SUCCESS == status)
    {
        uint8_t offset = 0U;

        while ((offset < length) && (MTB_PMBUS_STATUS_SUCCESS == status))
        {
            uint8_t current_addr = (uint8_t)(addr + offset);
            uint8_t window_len = mtb_pmbus_int_window_span(current_addr, (uint8_t)(length - offset));

            if (window_len > 0U)
            {
                uint8_t written = mtb_pmbus_int_window_write_block(
                    inst, (uint8_t)(current_addr - MTB_PMBUS_SEC_MEM_WINDOW_DATA_BASE), &data[offset], window_len);

                if (0U == written)
                {
                    /* A block that runs past the region end keeps the bytes that fit and raises no
                     * fault (Part IV 6.4.3); only an invalid start index or region is rejected. */
                    inst->errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
                    MTB_PMBUS_LOG_WRN("Security Memory Map window write to [%x] rejected: region out of bounds",
                                      current_addr);
                    status = MTB_PMBUS_STATUS_BAD_PARAM;
                }

                offset += window_len;
            }
            else
            {
                status = mtb_pmbus_sec_mem_write_isr(inst, current_addr, data[offset]);
                offset++;
            }
        }
    }

    return status;
}


/* Window Low Byte Index [2:0] is stored most significant byte first: 0x1D = [2] ... 0x1F = [0]
 * (PMBus Part IV, Table 4). */
static uint32_t mtb_pmbus_int_window_cursor_get(const mtb_pmbus_stc_t *inst)
{
    uint32_t cursor = 0U;

    for (uint8_t index = 0U; index < MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_SIZE; index++)
    {
        cursor = (cursor << MTB_PMBUS_BITS_IN_BYTE) |
                 (uint32_t)inst->sec_mem[MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE + index];
    }

    return cursor;
}


/* Advances the 24-bit window low byte index (0x1D-0x1F) by count bytes, modulo 2^24. */
static void mtb_pmbus_int_window_cursor_advance(mtb_pmbus_stc_t *inst, uint8_t count)
{
    uint32_t cursor = (mtb_pmbus_int_window_cursor_get(inst) + (uint32_t)count) &
                      MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_MASK;

    for (uint8_t index = MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_SIZE; index > 0U; index--)
    {
        inst->sec_mem[MTB_PMBUS_SEC_MEM_WINDOW_LO_IDX_BASE + index - 1U] =
            (uint8_t)(cursor & MTB_PMBUS_BYTE_MASK);
        cursor >>= MTB_PMBUS_BITS_IN_BYTE;
    }
}


/* Writes length bytes through the window at the current window low byte index. The region and the
 * index are looked up once for the whole block. Returns the number of bytes the region callback
 * accepted. */
static uint8_t mtb_pmbus_int_window_write_block(mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                                const uint8_t *data, uint8_t length)
{
    const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;
    const uint8_t region = inst->sec_mem[MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET];
    const uint32_t start = mtb_pmbus_int_window_cursor_get(inst) + (uint32_t)window_offset;
    uint8_t written = 0U;
    uint8_t byte;

    CY_ASSERT(NULL != hal);
    CY_ASSERT(NULL != hal->region_cb);

    while (written < length)
    {
        byte = data[written];

        if (CY_RSLT_SUCCESS != hal->region_cb(region, start + (uint32_t)written, 1U, &byte, true))
        {
            break;
        }

        written++;
    }

    if (written > 0U)
    {
        mtb_pmbus_int_sec_act_buffer_written(inst, region, start, written);
    }

    return written;
}


/* Reads length bytes through the window, starting at the window byte window_offset. The region and
 * the index are looked up once for the whole block. A byte the region callback cannot provide reads
 * as MTB_PMBUS_SEC_MEM_UNREADABLE_VAL. Returns the number of such bytes. */
static uint8_t mtb_pmbus_int_window_read_block(const mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                               uint8_t *data_out, uint8_t length)
{
    const mtb_pmbus_sec_hal_t *hal = inst->cfg->sec_hal;
    const uint8_t region = inst->sec_mem[MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET];
    const uint32_t start = mtb_pmbus_int_window_cursor_get(inst) + (uint32_t)window_offset;
    uint8_t failed = 0U;

    CY_ASSERT(NULL != hal);
    CY_ASSERT(NULL != hal->region_cb);

    for (uint8_t offset = 0U; offset < length; offset++)
    {
        if (CY_RSLT_SUCCESS != hal->region_cb(region, start + (uint32_t)offset, 1U, &data_out[offset], false))
        {
            data_out[offset] = MTB_PMBUS_SEC_MEM_UNREADABLE_VAL;
            failed++;
        }
    }

    return failed;
}


mtb_pmbus_status_t mtb_pmbus_sec_autoinc_write_isr(mtb_pmbus_stc_t *inst, uint8_t length,
                                                   const uint8_t *data)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != data);

    if (mtb_pmbus_int_sec_act_is_running(inst))
    {
        inst->errors |= MTB_PMBUS_ERR_SEC_ACT_BUSY;
        MTB_PMBUS_LOG_WRN("SECURITY_AUTOINCREMENT write rejected: Security Action in progress");
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else if ((NULL == data) || (length < MTB_PMBUS_BLOCK_WRITE_SIZE_MIN) ||
             (length > MTB_PMBUS_BLOCK_WRITE_SIZE_MAX) ||
             (length > inst->sec_mem[MTB_PMBUS_SEC_MEM_WINDOW_WIDTH]))
    {
        inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else
    {
        uint8_t written = mtb_pmbus_int_window_write_block(inst, 0U, data, length);

        if (0U == written)
        {
            /* Undefined region or invalid window low byte index (Part IV 6.4.3). */
            inst->errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
            MTB_PMBUS_LOG_WRN("SECURITY_AUTOINCREMENT write rejected: region/cursor out of bounds");
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
        /* A block that runs past the end of the region keeps the bytes that fit: the remaining
           bytes
         * are discarded without an error (Part IV 6.4.3). */

        if (MTB_PMBUS_STATUS_SUCCESS == status)
        {
            mtb_pmbus_int_window_cursor_advance(inst, length);
        }
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_sec_autoinc_read_isr(mtb_pmbus_stc_t *inst, uint8_t *data_out,
                                                  uint8_t *length_out)
{
    mtb_pmbus_status_t status = MTB_PMBUS_STATUS_SUCCESS;

    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != data_out);
    CY_ASSERT(NULL != length_out);

    if ((NULL == data_out) || (NULL == length_out))
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }
    else
    {
        uint8_t length = inst->sec_mem[MTB_PMBUS_SEC_MEM_READ_LENGTH];

        *length_out = 0U;

        if (!mtb_pmbus_int_sec_read_len_is_valid(inst, length))
        {
            inst->errors |= MTB_PMBUS_ERR_SEC_BLOCK_SIZE;
            status = MTB_PMBUS_STATUS_BAD_PARAM;
        }
        else
        {
            if (0U != mtb_pmbus_int_window_read_block(inst, 0U, data_out, length))
            {
                inst->sec_rd_errors |= MTB_PMBUS_ERR_SEC_MEM_OOB;
                MTB_PMBUS_LOG_WRN("SECURITY_AUTOINCREMENT read: region/cursor out of bounds");
            }
            mtb_pmbus_int_window_cursor_advance(inst, length);
            *length_out = length;
        }
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_int_window_read(const mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                             uint8_t *out)
{
    mtb_pmbus_status_t status;
    const mtb_pmbus_sec_hal_t *hal;
    uint8_t region;
    uint32_t cursor;

    CY_ASSERT(NULL != inst);
    CY_ASSERT(NULL != out);

    hal    = inst->cfg->sec_hal;
    CY_ASSERT(NULL != hal);
    CY_ASSERT(NULL != hal->region_cb);
    region = inst->sec_mem[MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET];
    cursor = mtb_pmbus_int_window_cursor_get(inst);

    if (CY_RSLT_SUCCESS == hal->region_cb(region, cursor + (uint32_t)window_offset, 1U, out, false))
    {
        status = MTB_PMBUS_STATUS_SUCCESS;
    }
    else
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }

    return status;
}


mtb_pmbus_status_t mtb_pmbus_int_window_write(mtb_pmbus_stc_t *inst, uint8_t window_offset,
                                              uint8_t value)
{
    mtb_pmbus_status_t status;
    const mtb_pmbus_sec_hal_t *hal;
    uint8_t region;
    uint32_t cursor;
    uint8_t byte = value;

    CY_ASSERT(NULL != inst);

    hal    = inst->cfg->sec_hal;
    CY_ASSERT(NULL != hal);
    CY_ASSERT(NULL != hal->region_cb);
    region = inst->sec_mem[MTB_PMBUS_SEC_MEM_BUFFER_REGION_TARGET];
    cursor = mtb_pmbus_int_window_cursor_get(inst);

    if (CY_RSLT_SUCCESS == hal->region_cb(region, cursor + (uint32_t)window_offset, 1U, &byte, true))
    {
        mtb_pmbus_int_sec_act_buffer_written(inst, region, cursor + (uint32_t)window_offset, 1U);
        status = MTB_PMBUS_STATUS_SUCCESS;
    }
    else
    {
        status = MTB_PMBUS_STATUS_BAD_PARAM;
    }

    return status;
}
#endif /* #if (defined(MTB_PMBUS_SUPPORT_SECURITY) && (MTB_PMBUS_SUPPORT_SECURITY != 0U)) */
