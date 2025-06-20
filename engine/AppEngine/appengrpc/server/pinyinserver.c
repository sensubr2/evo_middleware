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
*  Task/Module Name    :  PINYIN RPC Server
*  File Name           :
*  Author              :  Murali M
*  Originated          :
*
*  Description         :  Generic interface between the applications(EPG/ITV/BROWSER/NF)
*                         and engine for pinyin.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "nds/xstd.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"
#include "api_cmm.h"

/* AppEngine */
#include "ChinesePinyinTypes.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinAPI.h"
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "pinyinserver.h"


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


/*****************************************************************************/
static UBYTE** AllocateMemoryForPinyinInfo(void);
static void    ReleaseMemoryForPinyinInfo(UBYTE** pinyin_str);


/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInitPinyin_Stub(uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS     status     = SERIALIZE_FAILURE;
    PINYIN_IME_STATUS api_status = PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG((" ENGAPIPinyinIMEInitPinyin_Stub Entry"));

    api_status = ENGAPIPinyinIMEInitPinyin();
    if (PINYIN_IME_STATUS_OK != api_status)
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEInitPinyin Failed and retstatus %d", api_status));
    }

    IPCUtil_AllocateMessage(msg, IPCUtil_SizeofUint32(), 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_EXIT_DBG((" ENGAPIPinyinIMEInitPinyin_Stub Exit"));
    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEGetInformation_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    PINYIN_IME_STAT_INFO pinyin_stat_info = {0};
    PINYIN_IME_STATUS api_status = PINYIN_IME_STATUS_INVALID_ARG;
    SYSTEM_STATUS status         = SERIALIZE_FAILURE;
    uint32_t msg_len             = 0;

    EPGE_ENTRY_DBG((" ENGAPIPinyinIMEGetInformation_Stub Entry"));

    api_status = ENGAPIPinyinIMEGetInformation(&pinyin_stat_info);
    if (PINYIN_IME_STATUS_OK != api_status)
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEGetInformation Failed and status %d", api_status));
    }

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PINYIN_IME_STAT_INFO);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, pinyin_stat_info.max_pinyin_str_len);
    status |= IPCUtil_SerializeUint32(msg, pinyin_stat_info.max_pinyin_cnt_for_each_num_str);
    status |= IPCUtil_SerializeUint32(msg, pinyin_stat_info.max_chinese_chars_str_len);

    EPGE_DBG(("Out::PinyinStrlen[%d] CntofPinyinStr[%d] MaxlengthofChineseStr[%d]",
                    pinyin_stat_info.max_pinyin_str_len,
                    pinyin_stat_info.max_pinyin_cnt_for_each_num_str,
                    pinyin_stat_info.max_chinese_chars_str_len));

    EPGE_EXIT_DBG((" ENGAPIPinyinIMEGetInformation_Stub Exit"));

    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputNumber_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status                  = SERIALIZE_FAILURE;
    PINYIN_IME_STATUS api_status          = PINYIN_IME_STATUS_INVALID_ARG;
    UBYTE *number_str                     = NULL;
    uint32_t msg_len                      = 0;
    PINYIN_IME_SIZE_TYPE number_str_len   = 0;
    PINYIN_IME_SIZE_TYPE pinyin_str_count = 0;
    UBYTE **pinyin_str_array              = NULL;
    uint32_t pinyin_index                 = 0;

    EPGE_ENTRY_DBG((" ENGAPIPinyinIMEInputNumber_Stub Entry"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&number_str_len);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&pinyin_str_count);
    /* DeSerialize manually to avoid copying. */
    number_str = (UBYTE *)pl;
    pl= pl + number_str_len + 1; /* Include null terminator */

    EPGE_DBG(("In::NumberStr[%s] NumberStrlen[%d] PinyinStrCnt[%d]",
                                       number_str,
                                       number_str_len,
                                       pinyin_str_count));

    pinyin_str_array = AllocateMemoryForPinyinInfo();

    if (pinyin_str_array)
    {
        api_status = ENGAPIPinyinIMEInputNumber(number_str,
                                                number_str_len,
                                                pinyin_str_array,
                                                &pinyin_str_count);
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEInputPinyin_Stub memory alloc failure"));
        api_status = PINYIN_IME_STATUS_INVALID_ARG;
    }

    msg_len += IPCUtil_SizeofUint32();

    if (PINYIN_IME_STATUS_OK == api_status)
    {
        EPGE_DBG((" ENGAPIPinyinIMEInputNumber Fun called and status %d pinyinstring cunt[%d]",
                                                            api_status,
                                                            pinyin_str_count));

        msg_len += IPCUtil_SizeofUint32();
        for (pinyin_index = 0; pinyin_index < pinyin_str_count; pinyin_index++)
        {
            msg_len += strlen((char *)*(pinyin_str_array+pinyin_index)) + 1;
        }

        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status = IPCUtil_SerializeUint32(msg, api_status);
        status |= IPCUtil_SerializeUint32(msg, pinyin_str_count);
        for (pinyin_index = 0; pinyin_index < pinyin_str_count; pinyin_index++)
        {
            EPGE_DBG((" ENGAPIPinyinIMEInputNumber: string No[%d] String[%s]",
                                            pinyin_index,
                                            *(pinyin_str_array+pinyin_index)));

            status |= IPCUtil_SerializeString(msg, *(pinyin_str_array+pinyin_index));
        }
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEInputNumber Failed and status[%d]", api_status));
        IPCUtil_AllocateMessage(msg, msg_len, 0);
        status = IPCUtil_SerializeUint32(msg, api_status);
    }

    ReleaseMemoryForPinyinInfo(pinyin_str_array);

    EPGE_EXIT_DBG((" ENGAPIPinyinIMEInputNumber_Stub Exit"));

    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputPinyin_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status                    = SERIALIZE_FAILURE;
    uint32_t msg_len                        = 0;
    PINYIN_IME_STATUS api_status            = PINYIN_IME_STATUS_INVALID_ARG;
    const uint8_t *arg                      = pl;
    UBYTE *pinyin_str                       = NULL;
    PINYIN_IME_SIZE_TYPE pinyin_str_len     = 0;
    PINYIN_IME_SIZE_TYPE chinese_candidates_str_len  = 0;
    UBYTE *chinese_candidates_str           = NULL;

    EPGE_ENTRY_DBG((" ENGAPIPinyinIMEInputPinyin_Stub Entry"));

    arg = (uint8_t *)IPCUtil_DeserializeUint32(arg, (uint32_t *)&pinyin_str_len);
    arg = (uint8_t *)IPCUtil_DeserializeUint32(arg, (uint32_t *)&chinese_candidates_str_len);
    /* DeSerialize manually to avoid copying. */
    pinyin_str = (UBYTE *)arg;
    arg = arg + pinyin_str_len + 1; /* Include null terminator */

    EPGE_DBG(("In::PinyinStr[%s] Pinyin Strlen[%d] Chinese Strlen[%d]",
                                       pinyin_str,
                                       pinyin_str_len,
                                       chinese_candidates_str_len));

    chinese_candidates_str = APIMalloc(chinese_candidates_str_len+1);

    if (chinese_candidates_str)
    {
        api_status = ENGAPIPinyinIMEInputPinyin(pinyin_str,
                                                pinyin_str_len,
                                                chinese_candidates_str,
                                                &chinese_candidates_str_len);
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEInputPinyin_Stub memory alloc failure alloc[%d]",
                                                                (chinese_candidates_str_len+1)));
        api_status = PINYIN_IME_STATUS_INVALID_ARG;
    }

    msg_len += IPCUtil_SizeofUint32();

    if (PINYIN_IME_STATUS_OK == api_status)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += chinese_candidates_str_len+1;

        IPCUtil_AllocateMessage(msg, msg_len, 0);

        /* serialize the parameters into the serialized message object */
        status = IPCUtil_SerializeUint32(msg, api_status);
        status |= IPCUtil_SerializeUint32(msg, chinese_candidates_str_len);
        status |= IPCUtil_SerializeString(msg, chinese_candidates_str);

        EPGE_DBG((" ENGAPIPinyinIMEInputPinyin_Stub: chinese strlen[%d] string[%s]",
                                            chinese_candidates_str_len,
                                            chinese_candidates_str));
    }
    else
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEInputPinyin_Stub Failed and status[%d]", api_status));
        IPCUtil_AllocateMessage(msg, msg_len, 0);
        status = IPCUtil_SerializeUint32(msg, api_status);
    }

    if (chinese_candidates_str)
    {
        APIFree(chinese_candidates_str);
    }

    EPGE_EXIT_DBG((" ENGAPIPinyinIMEInputPinyin_Stub Exit"));

    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEDestroyPinyin_Stub(uint32_t msg_id,
                                                               uint8_t *pl,
                                                               uint32_t pl_sz,
                                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status         = SERIALIZE_FAILURE;
    PINYIN_IME_STATUS api_status = PINYIN_IME_STATUS_INVALID_ARG;

    EPGE_ENTRY_DBG((" ENGAPIPinyinIMEDestroyPinyin_Stub Entry"));

    api_status = ENGAPIPinyinIMEDestroyPinyin();
    if (PINYIN_IME_STATUS_OK != api_status)
    {
        EPGE_ERROR_DBG((" ENGAPIPinyinIMEDestroyPinyin_Stub Failed and retstatus %d", api_status));
    }

    IPCUtil_AllocateMessage(msg, IPCUtil_SizeofUint32(), 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_EXIT_DBG((" ENGAPIPinyinIMEDestroyPinyin_Stub Exit"));

    return status;
}


/**********************Static functions ********************************************/
static UBYTE** AllocateMemoryForPinyinInfo(void)
{
    PINYIN_IME_STAT_INFO pinyin_stat_info = {0};
    UBYTE **out_pinyin      = NULL;
    UBYTE  *pinyin_str      = NULL;
    ULONG  pinyin_length    = 0,
           pinyin_str_len   = 0;
    uint32_t pinyin_index   = 0;

    ENGAPIPinyinIMEGetInformation(&pinyin_stat_info);

    /* Allocating the memory for rows and columns for 2D array
       out_pinyin[max_pinyin_cnt_for_each_num_str][max_pinyin_str_len + 1] */
    pinyin_length = (pinyin_stat_info.max_pinyin_cnt_for_each_num_str * sizeof(UBYTE *));
    out_pinyin    = (UBYTE **)APIMalloc(pinyin_length);

    if (out_pinyin)
    {
        pinyin_str_len = (((pinyin_stat_info.max_pinyin_str_len + 1) * sizeof(UBYTE)) * pinyin_stat_info.max_pinyin_cnt_for_each_num_str);
        pinyin_str     = (UBYTE *)APIMalloc(pinyin_str_len);

        if (pinyin_str)
        {
            for (pinyin_index = 0; pinyin_index < pinyin_stat_info.max_pinyin_cnt_for_each_num_str; pinyin_index++)
            {
                out_pinyin[pinyin_index] = pinyin_str + pinyin_index * ((pinyin_stat_info.max_pinyin_str_len + 1) * sizeof(UBYTE));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AllocateMemoryForPinyinInfo: pinyin_str memory allocation failed for [%d] bytes",
                                                              pinyin_str_len));
            APIFree(out_pinyin);
            out_pinyin = NULL;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AllocateMemoryForPinyinInfo: out_pinyin memory allocation failed for [%d] bytes",
                                                              pinyin_length));
    }

    return out_pinyin;
}

static void ReleaseMemoryForPinyinInfo(UBYTE** pinyin_str)
{
    if (pinyin_str)
    {
        if (*pinyin_str)
        {
            APIFree(*pinyin_str);
            *pinyin_str = NULL;
        }
        APIFree(pinyin_str);
        pinyin_str = NULL;
    }
}

