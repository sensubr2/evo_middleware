/*****************************************************************************
*  Copyright (c) 2013  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  PINYIN RPC Client
*  File Name           :
*  Author              :  Murali M
*  Originated          :
*
*  Description         :  Generic interface between the applications(EPG/ITV/BROWSER/NF)
*                         and engine for pinyin support.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"

/* AppEngine */
#include "ChinesePinyinTypes.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinAPI.h"

#include "appengrpc.h"
#include "appengrpcclient.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif


/******************************** Definitions ******************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInitPinyin(void)
{
    IPCUtil_Message   msg    = {0};
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG(("ENGAPIPinyinIMEInitPinyin Entry"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_PINYIN_IME_INIT;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    if (PINYIN_IME_STATUS_OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIPinyinIMEInitPinyin: IPC Send Sync Message Failed Status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPIPinyinIMEInitPinyin Exit"));
    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEGetInformation(PINYIN_IME_STAT_INFO *pinyin_stat_info)
{
    IPCUtil_Message msg      = {0};
    uint32_t out_len         = 0;
    const uint8_t *args      = NULL;
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG(("ENGAPIPinyinIMEGetInformation Enter"));

    if (NULL != pinyin_stat_info)
    {
        out_len += sizeof(PINYIN_IME_STAT_INFO);

        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PINYIN_IME_GET_INFORMATION;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (PINYIN_IME_STATUS_OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)(&(pinyin_stat_info->max_pinyin_str_len)));
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)(&(pinyin_stat_info->max_pinyin_cnt_for_each_num_str)));
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)(&(pinyin_stat_info->max_chinese_chars_str_len)));

            EPGE_DBG(("Out::PinyinStrlen[%d] CntofPinyinStr[%d] MaxlengthofChineseStr[%d]",
                            pinyin_stat_info->max_pinyin_str_len,
                            pinyin_stat_info->max_pinyin_cnt_for_each_num_str,
                            pinyin_stat_info->max_chinese_chars_str_len));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPinyinIMEGetInformation: IPC Send Sync Message Failed status[%d]", status));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIPinyinIMEGetInformation Exit"));
    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputNumber(UBYTE *number_str,
                                                        PINYIN_IME_SIZE_TYPE number_str_len,
                                                        UBYTE **pinyin_str_array,
                                                        PINYIN_IME_SIZE_TYPE *pinyin_str_count)
{
    IPCUtil_Message msg      = {0};
    SYSTEM_STATUS   stat     = SERIALIZE_FAILURE;
    uint32_t msg_len         = 0;
    uint32_t out_len         = 0;
    const uint8_t *args      = NULL;
    uint32_t pinyin_index    = 0;
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG(("ENGAPIPinyinIMEInputNumber Enter"));

    if ((NULL != number_str) && (NULL != pinyin_str_array) && (NULL != pinyin_str_count))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += number_str_len + 1;

        out_len += IPCUtil_SizeofUint32();
        out_len += *pinyin_str_count+1;

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PINYIN_IME_INPUT_NUMBER;

        EPGE_DBG(("In::NumberStr[%s] NumberStrlen[%d] PinyinStrCnt[%d]",
                                           number_str,
                                           number_str_len,
                                           *pinyin_str_count));

        stat = IPCUtil_SerializeUint32(&msg, number_str_len);
        stat |= IPCUtil_SerializeUint32(&msg, *pinyin_str_count);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t*)number_str, (number_str_len+1));
        if (SERIALIZE_OK == stat)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (PINYIN_IME_STATUS_OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)pinyin_str_count);

                EPGE_DBG(("out: Pinyin String Count[%d]", *pinyin_str_count));

                for (pinyin_index = 0; pinyin_index < *pinyin_str_count; pinyin_index++)
                {
                    args = IPCUtil_DeSerializeString(args, *(pinyin_str_array+pinyin_index));
                    EPGE_DBG(("out: Pinyin Strings[%s]", *(pinyin_str_array+pinyin_index)));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIPinyinIMEInputNumber: IPC SendSyncMsg FailedStatus[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPinyinIMEInputNumber:SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIPinyinIMEInputNumber Exit"));
    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputPinyin(UBYTE *pinyin_str,
                                                        PINYIN_IME_SIZE_TYPE pinyin_str_len,
                                                        UBYTE *chinese_candidates_str,
                                                        PINYIN_IME_SIZE_TYPE *chinese_candidates_str_len)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0;
    uint32_t out_len        = 0;
    const uint8_t *args     = NULL;
    PINYIN_IME_STATUS status= PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG(("ENGAPIPinyinIMEInputPinyin Enter"));

    if ((NULL != pinyin_str) && (NULL != chinese_candidates_str) && (NULL != chinese_candidates_str_len))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += pinyin_str_len + 1;

        out_len += IPCUtil_SizeofUint32();
        out_len += *chinese_candidates_str_len+1;

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PINYIN_IME_INPUT_PINYIN;

        EPGE_DBG(("In::PinyinStr[%s] Pinyin Strlen[%d] Chinese Strlen[%d]",
                                           pinyin_str,
                                           pinyin_str_len,
                                           *chinese_candidates_str_len));

        stat = IPCUtil_SerializeUint32(&msg, pinyin_str_len);
        stat |= IPCUtil_SerializeUint32(&msg, *chinese_candidates_str_len);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t*)pinyin_str, (pinyin_str_len+1));
        if (SERIALIZE_OK == stat)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (PINYIN_IME_STATUS_OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)chinese_candidates_str_len);
                args = IPCUtil_DeSerializeString(args, chinese_candidates_str);

                EPGE_DBG(("out: chinese Str len[%d] str[%s]",
                                            *chinese_candidates_str_len,
                                            chinese_candidates_str));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIPinyinIMEInputPinyin: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPinyinIMEInputPinyin:SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIPinyinIMEInputPinyin Exit"));
    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEDestroyPinyin(void)
{
    IPCUtil_Message   msg    = {0};
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG(("ENGAPIPinyinIMEDestroyPinyin Entry"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_PINYIN_IME_DESTROY;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    if (PINYIN_IME_STATUS_OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIPinyinIMEDestroyPinyin: IPC Send Sync Message Failed Status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPIPinyinIMEDestroyPinyin Exit"));
    return status;
}

