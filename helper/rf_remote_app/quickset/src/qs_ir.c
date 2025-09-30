/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  Quickset
*  File Name           :  qs_ir.c
*  Author              :  sabthang
*
*  Description         :  Registering & Handling IR remote callbacks from quickset library
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* General includes */
#include "type.h"
#include "stdint.h"

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <poll.h>
#include <errno.h>
#include "uapi.h"
#include <fcntl.h>
#include <stdio.h>
#include "qs_type.h"
#include "qs.h"

/*module internal includes*/
#include "qs_int.h"
#include "qs_debug.h"
#include "qs_payload.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"

#include "uei_ir_interface.h"
#include "qsp_control.h"
#include "uei_ir_interface_types.h"
#include "qs_ir.h"

static QS_UINT8 tv_volumelock_buffer_default[QS_TV_VOLUME_LOCK_BUFFER_LENGTH] =   {0x00,0x00,0x00,0x10,0x00,0xFF,0x01,0x00,0x01,0x03,0x2A,0xFF,0x01,0xFF,0xFF,0xFF,0xFF,0xFF};
static QS_UINT8 amp_volumelock_buffer_default[QS_AMP_VOLUME_LOCK_BUFFER_LENGTH] = {0x00,0x00,0x00,0x10,0x00,0xFF,0x15,0x00,0x02,0x0D,0x13,0xFF,0x15,0xFF,0xFF,0xFF,0xFF,0xFF};
static QS_UINT8 stb_volumelock_buffer_default[QS_STB_VOLUME_LOCK_BUFFER_LENGTH] = {0x00,0x00,0x00,0x10,0x00,0xFF,0x0B,0x00,0x00,0x08,0xA7,0xFF,0x01,0x0B,0x0B,0x0B,0x0B,0x0B};

static UEI_result_t moduleDownloadIRCodesetBinary(UEI_name_t codeset_name, const UEI_u8 *image, UEI_u32 image_len);

/******************************************************************************************
* Function: QSIR_RegisterModuleSetup
******************************************************************************************/
/*!
*
* \brief      This API will register IR callbacks in Qucikset library
*
* \param[in]  None
* \param[out] None
*
*
* \return     UEI_result_t
******************************************************************************************/
QS_API_STATUS  QSIR_RegisterModuleSetup(void)
{
    UEI_ir_module_register_t  ir_reg;
    UEI_result_t uei_result = ueic_success;
    QS_API_STATUS uei_status = QS_API_STATUS_SUCCESS;

    QS_DBG_ENTRY_EXIT("Entry");

    memset(&ir_reg, 0, sizeof(ir_reg));
    ir_reg.cb_init = NULL;
    ir_reg.cb_setup_activities = NULL;
    ir_reg.cb_blast_key = NULL;
    ir_reg.cb_blast_pattern = NULL;
    ir_reg.cb_download_codeset = NULL; //qsp_ir_module_download_codeset
    ir_reg.cb_download_codeset_binary = moduleDownloadIRCodesetBinary;
    ir_reg.cb_codeset_get_keys = NULL;
    ir_reg.cb_stop_ir = NULL;
    ir_reg.cb_delete_codeset = NULL;
    ir_reg.cb_custom_command = NULL;
    ir_reg.cb_learn_key = NULL;
    ir_reg.cb_release = NULL;
    ir_reg.cb_zipir_setup_activities = NULL;

    uei_result = UEI_register_ir_callbacks(&ir_reg);
    if( ueic_success != uei_result )
    {
        QS_DBG_ERROR("uei_result ", uei_result);
        uei_status = QS_API_STATUS_FAILED;
    }

    QS_DBG_ENTRY_EXIT("Exit");
    return uei_status;
}

/******************************************************************************************
* Function: moduleDownloadIRCodesetBinary
******************************************************************************************/
/*!
*
* \brief      This callback will give the codeset for TV/AMP from Qucikset library
*
* \param[in]  codeset_name
* \param[in]  image
* \param[in]  image_len

* \param[out] None
*
*
* \return     UEI_result_t
******************************************************************************************/
static UEI_result_t moduleDownloadIRCodesetBinary(UEI_name_t codeset_name, const UEI_u8 *image, UEI_u32 image_len)
{
    UEI_result_t uei_result = ueic_success;
    QS_PAYLOAD_IR_CB qs_ircbinfo = {0};
    errno_t error_status = EOK;
    STATUS status = ERROR_CODE_FAILED;

    QS_DBG_ENTRY_EXIT("Entry");

    if( (NULL != codeset_name) && (NULL != image) && image_len )
    {
        QS_DBG_INFO("Load binary to blaster, codeset %s, size = %d\n", codeset_name, image_len);
        switch(codeset_name[CODESET_IDENDIFIER_OFFSET_IN_CODESET_NAME])
        {
            case QS_CODESET_IDENDIFIER_TV_NORMAL_MODE:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_R:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_A:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_M:
            {
                qs_ircbinfo.image = RF4CEAPP_Allocate(image_len);
                if( NULL == qs_ircbinfo.image )
                {
                    uei_result = ueic_general_error;
                    QS_DBG_ERROR("Calloc error of size[%d]", image_len);
                    break;
                }

                error_status = strncpy_s(qs_ircbinfo.codeset_name, QS_CODESET_NAME_MAX_LENGTH, codeset_name, strlen(codeset_name));
                if(error_status != EOK)
                {
                    QS_DBG_ERROR("strncpy db Failed", error_status);
                }

                error_status = memcpy_s(qs_ircbinfo.image, image_len, image, image_len);
                if(error_status != EOK)
                {
                    QS_DBG_ERROR("memcpy target device Failed", error_status);
                }

                qs_ircbinfo.image_len = image_len;

                status = QS_SendSelfPostEventAsync(QS_EV_INT_IR_CB_CODESET_BINARY, (void*)&qs_ircbinfo, sizeof(qs_ircbinfo));
                if(status != ERROR_CODE_SUCCESS)
                {
                    uei_result = ueic_general_error;
                    QS_DBG_ERROR("QS Post event Failed", status);
                    break;
                }
            }
            break;

            case QS_CODESET_IDENDIFIER_TV_DISCRETE_MODE:
            case QS_CODESET_IDENDIFIER_AMP_DISCRETE_MODE:
            case QS_CODESET_IDENDIFIER_STB_DISCRETE_MODE:
            {
                /*For discrete no need to do post event to notify IR callback because discrete not supported */
            }
            break;
            default:
            {
                QS_DBG_INFO("Invalid codeset type = %c\n", codeset_name[0]);
            }
            break;
        }

    }
    else
    {
        uei_result = ueic_general_error;
        QS_DBG_INFO("Invald Params codeset[%x] image[%x] size[%d]\n", codeset_name, image, image_len);
    }

    if(ueic_general_error == uei_result)
    {
        //TODO Need to call final status call back here if failed any case
        //QNOTIFY_Signal(qs_session->session_handle, QS_SIGNAL_TYPE_STATUS, &payload);
        RF4CEAPP_Free(qs_ircbinfo.image);
    }

    QS_DBG_ERROR("result ", uei_result);
    QS_DBG_ENTRY_EXIT("Exit");

    return uei_result;
}

/******************************************************************************************
* Function: QSIR_GetVolumeLockBuffers
******************************************************************************************/
/*!
*
* \brief      This API will give volume lock buffers to Quickset session
*
* \param[in]  codeset_name
* \param[out] volumelock_buffer
* \param[out] stb_volumelock_buffer
*
*
* \return     QS_API_STATUS
******************************************************************************************/
QS_API_STATUS  QSIR_GetVolumeLockBuffers(_in_ QS_INT8 *codeset_name, _in_ QS_VOLUME_LOCK_KEY_VALUE lock_key, _out_ QS_UINT8 *volumelock_buffer, _out_ QS_UINT8 *stb_volumelock_buffer)
{
    QS_API_STATUS uei_status = QS_API_STATUS_SUCCESS;
    errno_t error_status = EOK;
    QS_INT32 volumelock_value = 0;

    QS_DBG_ENTRY_EXIT("Entry");

    if( (NULL != codeset_name) && (NULL != volumelock_buffer) && (NULL != stb_volumelock_buffer) )
    {
        volumelock_value = atoi(&codeset_name[VOLUME_LOCK_NUM_OFFSET_IN_CODESET_NAME]);

        QS_DBG_INFO("Volume buffer codeset %s volumelock_value %d\n", codeset_name, volumelock_value);
        switch(codeset_name[CODESET_IDENDIFIER_OFFSET_IN_CODESET_NAME])
        {
            case QS_CODESET_IDENDIFIER_TV_NORMAL_MODE:
            {
                error_status = memcpy_s(volumelock_buffer, QS_TV_VOLUME_LOCK_BUFFER_LENGTH, tv_volumelock_buffer_default, QS_TV_VOLUME_LOCK_BUFFER_LENGTH);
                if(error_status != EOK)
                {
                    uei_status = QS_API_STATUS_FAILED;
                    QS_DBG_ERROR("memcpy target device Failed", error_status);
                    break;
                }

                volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_MSB] = (volumelock_value >> 8) & 0xFF;
                volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_LSB] = ((volumelock_value << 8) & 0xFF00) >> 8;
                volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_CODESET_MODE_MASK] = lock_key;

                QS_DBG_INFO("TV Volume Lock value[%d] Codeset ID 0X[%x] 0X[%x] Mode 0X[%x]",
                                volumelock_value,
                                volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_MSB],
                                volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_LSB],
                                volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_CODESET_MODE_MASK]);

                error_status = memcpy_s(stb_volumelock_buffer,
                                        QS_STB_VOLUME_LOCK_BUFFER_LENGTH,
                                        stb_volumelock_buffer_default,
                                        QS_STB_VOLUME_LOCK_BUFFER_LENGTH);
                if(error_status != EOK)
                {
                    uei_status = QS_API_STATUS_FAILED;
                    QS_DBG_ERROR("memcpy target device Failed", error_status);
                    break;
                }
                stb_volumelock_buffer[QS_TV_VOLUME_LOCK_OFFSET_MODE_KEY_MASK] = lock_key;

            }
            break;

            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_R:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_A:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_M:
            {
                error_status = memcpy_s(volumelock_buffer, QS_AMP_VOLUME_LOCK_BUFFER_LENGTH, amp_volumelock_buffer_default, QS_AMP_VOLUME_LOCK_BUFFER_LENGTH);
                if(error_status != EOK)
                {
                    uei_status = QS_API_STATUS_FAILED;
                    QS_DBG_ERROR("memcpy target device Failed", error_status);
                    break;
                }

                volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_MSB] = (volumelock_value >> 8) & 0xFF;
                volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_LSB] = ((volumelock_value << 8) & 0xFF00) >> 8;
                volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_CODESET_MODE_MASK] = lock_key;

                QS_DBG_INFO("AMP Volume Lock value[%d] Codeset ID 0X[%x] 0X[%x] Mode 0X[%x]", volumelock_value,volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_MSB]
                                ,volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_CODESET_ID_MASK_LSB], volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_CODESET_MODE_MASK]);

                error_status = memcpy_s(stb_volumelock_buffer, QS_STB_VOLUME_LOCK_BUFFER_LENGTH, stb_volumelock_buffer_default, QS_STB_VOLUME_LOCK_BUFFER_LENGTH);
                if(error_status != EOK)
                {
                    uei_status = QS_API_STATUS_FAILED;
                    QS_DBG_ERROR("memcpy target device Failed", error_status);
                    break;
                }

                stb_volumelock_buffer[QS_AMP_VOLUME_LOCK_OFFSET_MODE_KEY_MASK] = lock_key;
            }
            break;

            case QS_CODESET_IDENDIFIER_TV_DISCRETE_MODE:
            case QS_CODESET_IDENDIFIER_AMP_DISCRETE_MODE:
            case QS_CODESET_IDENDIFIER_STB_DISCRETE_MODE:
            {
                /*For discrete no need to do volume buffer handling because discrete not supported */
                uei_status = QS_API_STATUS_FAILED;
            }
            break;
            default:
            {
                QS_DBG_INFO("Invalid codeset type = %c\n", codeset_name[0]);
            }
            break;
        }
    }
    else
    {
        uei_status = QS_API_STATUS_INVALID_PARAMETER;
        QS_DBG_INFO("Invald Params codesetname[%x] volumelock_buffer[%x] stb_volumelock_buffer[%x]\n", codeset_name, volumelock_buffer, stb_volumelock_buffer);
    }

    QS_DBG_ERROR("result ", uei_status);
    QS_DBG_ENTRY_EXIT("Exit");
    return uei_status;
}

QS_VOLUME_LOCK_KEY_VALUE QSIR_GetKeyValueFromCodeset(QS_INT8 *codeset_name)
{
    QS_VOLUME_LOCK_KEY_VALUE key_value = QS_VOLUME_LOCK_KEY_VALUE_TV;
    QS_UINT32 codeset = 0;

    if (NULL != codeset_name)
    {
        codeset = atoi(&codeset_name[VOLUME_LOCK_NUM_OFFSET_IN_CODESET_NAME]);

        QS_DBG_INFO("Codeset S[%s] D[%d]\n", codeset_name, codeset);

        switch (codeset_name[CODESET_IDENDIFIER_OFFSET_IN_CODESET_NAME])
        {
            case QS_CODESET_IDENDIFIER_TV_NORMAL_MODE:
            {
                key_value = QS_VOLUME_LOCK_KEY_VALUE_TV;
            }
            break;

            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_R:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_A:
            case QS_CODESET_IDENDIFIER_AMP_NORMAL_MODE_TYPE_M:
            {
                key_value = QS_VOLUME_LOCK_KEY_VALUE_AMP;
            }
            break;

            case QS_CODESET_IDENDIFIER_TV_DISCRETE_MODE:
            case QS_CODESET_IDENDIFIER_AMP_DISCRETE_MODE:
            case QS_CODESET_IDENDIFIER_STB_DISCRETE_MODE:
            default:
            {
                QS_DBG_INFO("Invalid codeset type = %c\n", codeset_name[0]);
            }
            break;
        }
    }

    return key_value;
}

QS_VOLUME_LOCK_KEY_VALUE QSIR_GetVolumeKeyLockFromDeviceType(QS_DEVICE_TYPE device_type)
{
    QS_VOLUME_LOCK_KEY_VALUE key_value = QS_VOLUME_LOCK_KEY_VALUE_STB;

    switch (device_type)
    {
        case QS_DEVICE_TYPE_TV:
            key_value = QS_VOLUME_LOCK_KEY_VALUE_TV;
        break;

        case QS_DEVICE_TYPE_AMP:
            key_value = QS_VOLUME_LOCK_KEY_VALUE_AMP;
        break;

        case QS_DEVICE_TYPE_INVALID:
        default:
            key_value = QS_VOLUME_LOCK_KEY_VALUE_STB;
        break;
    }

    return key_value;
}

