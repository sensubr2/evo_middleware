/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - TV pay plugin
*  File Name           :  nfp_dtvbank.c
*  Author              :  shivkumara
*
*  Description         : This Plugin exposes secured TV PAY Banking related methods.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apicontext.h"
#include "coresock.h"
#include "apidld.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "device.h"
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "appams.h"
#include "appevent.h"

/* NetFront Engine specific headers */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfplugin.h"
#include "nfmem.h"
#include "netfrontpeernet.h"
#include "netfunctdec.h"
#include "netfrontdebug.h"
#ifdef ENABLE_PLUGIN_DTVBANK
#include "CRC8.h"
#include "TVPayTypes.h"
#endif /* ENABLE_PLUGIN_DTVBANK */


/**********************************Defines****************************************************/

#ifdef ENABLE_PLUGIN_DTVBANK

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define DTVBANK_PLUGIN_VERSION                (0)
#define DTVBANK_TRANSINFO_DATA_NUM_OF_ARG     (11)
#define DTVBANK_BUFFER_READ_LENGTH            (128)
#define DTVBANK_RESULT                     "result"
#define DTVBANK_RESPONSE_CODE              "response_code"
#define DTVBANK_XML_RES                    "trans_out_xml"
#define DTVBANK_ORG_STR                    "\""
#define DTVBANK_REPLACE_STR                "\\\""

typedef enum DTVBANK_METHOD_
{
    DTVBANK_METHOD_INITIATE_TRANSACT,
    DTVBANK_METHOD_MAX
} DTVBANK_METHOD;

/*********************************static declarations******************************************/

static slim_bool DTVBank_InitializeClass(TNSPlugin *self, slim_pix class_pix,TNSPlugin_Class *class);

static void DTVBank_FinalizeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class);

static NPError DTVBank_GetValue( NPP instance,NPPVariable variable,void *ret_value);

static NPError DTVBank_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
               char* argv[], NPSavedData* saved);

static slim_int DTVBank_Transact(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static NPError DTVBank_Destroy(NPP instance, NPSavedData** save);

static NPError DTVBank_SetWindow(NPP instance, NPWindow* window);

static int16 DTVBank_HandleEvent(NPP instance, void* event);

static LONG HandleTvpaySocketTransaction(TVP_MSG_TRANS_REQUEST* dtvbank_transactreq, BOOLEAN* is_valid,
    TVP_MSG_TRANS_RESPONSE *dtvbank_transact_resp);

static LONG ReadTvpaySocket(ULONG desc, sal_sockaddr_in* server_addr, BOOLEAN* is_valid,
    TVP_MSG_TRANS_RESPONSE *dtvbank_transact_response);

static UBYTE* AddEscapeCharacter(UBYTE* src_str, BOOLEAN* is_free);

static NF_PLUGIN_METH_FORMAT f_dtvbank_meth[] =
    {
     {(BYTE*)"transact", DTVBANK_METHOD_INITIATE_TRANSACT, DTVBank_Transact, DTVBANK_TRANSINFO_DATA_NUM_OF_ARG}
    };

slim_bool NDS_NF_RegisterDTVBank(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status   = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterDTVBank"));
    NF_PARAM_DBG(("NDS_NF_RegisterDTVBank: self[%p]", self));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (slim_nil != self)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;

        plugin_class.fName         = String_NewCS(SLIM_T(PLUGIN_NAME_DTVBANK));
        plugin_class.fDescription  = String_NewCS(SLIM_T("handles dtvbank plugin methods"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_DTVBANK));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_DTVBANK));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_DTVBANK));

        plugin_class.fClassInitProc      = DTVBank_InitializeClass;
        plugin_class.fClassFinProc       = DTVBank_FinalizeClass;

        plugin_class.fNPPFuncs.version   = DTVBANK_PLUGIN_VERSION;
        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);

        plugin_class.fNPPFuncs.newp      = DTVBank_New;
        plugin_class.fNPPFuncs.destroy   = DTVBank_Destroy;

        plugin_class.fNPPFuncs.getvalue  = DTVBank_GetValue;
        plugin_class.fNPPFuncs.event     = DTVBank_HandleEvent;
        plugin_class.fNPPFuncs.setwindow = DTVBank_SetWindow;

        plugin_class.fNPPFuncs.newstream     = slim_nil;
        plugin_class.fNPPFuncs.destroystream = slim_nil;

        plugin_class.fNPPFuncs.asfile     = slim_nil;
        plugin_class.fNPPFuncs.write      = slim_nil;
        plugin_class.fNPPFuncs.writeready = slim_nil;

        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                nfp_status = slim_true;
            }
            else
            {
                NF_ERROR_DBG(("NDS_NF_RegisterDTVBank: TNSPlugin_RegisterClass failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterDTVBank: NULL value passed to plugin_class member(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterDTVBank: self is NULL"));
    }

    NF_DBG(("NDS_NF_RegisterDTVBank: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterDTVBank"));
    return(nfp_status);
}

static slim_bool DTVBank_InitializeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class)
{
   NF_ENTRY_DBG(("DTVBank_InitializeClass"));

   NF_EXIT_DBG(("DTVBank_InitializeClass"));
   return slim_true;
}

static void DTVBank_FinalizeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("DTVBank_FinalizeClass"));

    NF_EXIT_DBG(("DTVBank_FinalizeClass"));
}

static NPError DTVBank_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
    char* argv[], NPSavedData* saved)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;

    NF_ENTRY_DBG(("DTVBank_New"));
    if (instance != slim_nil)
    {
        ret = NPERR_NO_ERROR;
    }
    NF_EXIT_DBG(("DTVBank_New"));
    return ret;
}

static NPError DTVBank_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("DTVBank_Destroy"));

    NF_EXIT_DBG(("DTVBank_Destroy"));
    return ret;
}

static NPError DTVBank_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("DTVBank_SetWindow"));

    NF_EXIT_DBG(("DTVBank_SetWindow"));
    return ret;
}

static int16 DTVBank_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("DTVBank_HandleEvent"));

    NF_EXIT_DBG(("DTVBank_HandleEvent"));
    return slim_true;
}

static slim_int DTVBank_Transact(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    TVP_MSG_TRANS_REQUEST *dtvbank_transact_info      = NULL;
    TVP_MSG_TRANS_RESPONSE *dtvbank_transact_response = NULL;
    UBYTE* res_str        = NULL;
    TString str           = NULL;
    UBYTE *buffer         = NULL;
    LONG ret_val          = -1;
    STATUS ret_status     = ERROR;
    slim_int ret          = SLIM_E_OK;
    USHORT len            = 0,
           buffer_len     = 0,
           index_val      = 0;
    USHORT len_array[DTVBANK_TRANSINFO_DATA_NUM_OF_ARG] = {16, 6, 3, 29, 29, 9, 5, 9, 7, 4, 4096};
    BOOLEAN is_valid      = TRUE;
    BOOLEAN is_response_valid = FALSE;
    BOOLEAN is_free_required  = FALSE;

    NF_ENTRY_DBG(("DTVBank_Transact"));
    if ((slim_nil != instance) && (slim_nil != out_result)
        && NFPLUGIN_IsValidJsParams(f_dtvbank_meth[DTVBANK_METHOD_INITIATE_TRANSACT].argc, in_argc, in_argv))
    {
        /* Validating the input transaction parameters */
        for (index_val = 0; index_val < DTVBANK_TRANSINFO_DATA_NUM_OF_ARG; index_val++)
        {
            APIStrLen((const UBYTE*)in_argv[index_val], &len);
            if (len > len_array[index_val])
            {
                is_valid = FALSE;
                NF_ERROR_DBG(("DTVBank_Transact: validation failed for in_argv[%d]", index_val));
                break;
            }
        }
        if (is_valid)
        {
            dtvbank_transact_info = (TVP_MSG_TRANS_REQUEST*)NFMEM_Malloc(sizeof(TVP_MSG_TRANS_REQUEST));
            if (NULL != dtvbank_transact_info)
            {
                memset(dtvbank_transact_info, 0, sizeof(dtvbank_transact_info));
                dtvbank_transact_info->request.tpp_port = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);
                dtvbank_transact_info->request.time_out = slim_ss_atoi(in_argv[2], slim_strlen(in_argv[2]), slim_nil, slim_nil);
                APIStrnCpy((UBYTE*)dtvbank_transact_info->request.tpp_addr, (const UBYTE*)in_argv[0], slim_strlen(in_argv[0])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucAccountOut, (const UBYTE*)in_argv[3], slim_strlen(in_argv[3])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucAccountIn, (const UBYTE*)in_argv[4], slim_strlen(in_argv[4])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucTransPassword, (const UBYTE*)in_argv[5],  slim_strlen(in_argv[5])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucCardValidDate, (const UBYTE*)in_argv[6],  slim_strlen(in_argv[6])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucDynamicPassword, (const UBYTE*)in_argv[7], slim_strlen(in_argv[7])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucRandomNum, (const UBYTE*)in_argv[8],  slim_strlen(in_argv[8])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_info.aucCVN2, (const UBYTE*)in_argv[9],  slim_strlen(in_argv[9])+1);
                APIStrnCpy(dtvbank_transact_info->request.trans_in_xml, (const UBYTE*)in_argv[10], slim_strlen(in_argv[10])+1);

                /* magic_num has two fields
                    "request" - (0 - 8) bits
                    "version" - (9 - 16)bits */
                dtvbank_transact_info->magic_num= (TVPAY_MSG_MAGIC_REQUEST << TVPAY_MSG_MAGIC_SHIFT_BITS) | (0x01 << TVPAY_MSG_VERSION_SHIFT_BITS);
                dtvbank_transact_response = (TVP_MSG_TRANS_RESPONSE*)NFMEM_Malloc(sizeof(TVP_MSG_TRANS_RESPONSE));
                if (NULL != dtvbank_transact_response)
                {
                    memset(dtvbank_transact_response, 0, sizeof(dtvbank_transact_response));
                    ret_val = HandleTvpaySocketTransaction(dtvbank_transact_info, &is_response_valid, dtvbank_transact_response);
                    if ((ret_val > 0) && (is_response_valid == TRUE))
                    {
                        res_str = AddEscapeCharacter(dtvbank_transact_response->response.trans_out_xml, &is_free_required);
                        if (NULL != res_str )
                        {
                            buffer_len = (sizeof(dtvbank_transact_response->response.trans_out_xml) + DTVBANK_BUFFER_READ_LENGTH);
                            buffer = (UBYTE*)NFMEM_Malloc(buffer_len);
                            if (NULL != buffer)
                            {
                                memset(buffer, 0, buffer_len);

                                /* APISprintf() was removed because it was not handled for signed values */
                                sprintf((char*)buffer, (const char*)"({\"%s\":\"%d\",\"%s\":\"%s\",\"%s\":\"%s\"})",
                                    DTVBANK_RESULT, dtvbank_transact_response->lib_fn_ret_val,
                                    DTVBANK_RESPONSE_CODE, dtvbank_transact_response->response.response_code,
                                    DTVBANK_XML_RES, res_str);
                                NF_DBG(("DTVBank_Transact: output buffer JSON :[%s]", buffer));
                                ret_status = OK;
                                str = String_NewCS(SLIM_T(buffer));
                                out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                                out_result->uString.fString = str;
                                NFMEM_Free(buffer);
                                buffer = NULL;
                            }
                            else
                            {
                                NF_ERROR_DBG(("DTVBank_Transact: buffer is NULL"));
                            }
                            if (is_free_required)
                            {
                                NFMEM_Free(res_str);
                                res_str = NULL;
                            }
                        }
                        else
                        {
                            NF_ERROR_DBG(("DTVBank_Transact: AddEscapeCharacter res_str is NULL"));
                        }
                    }
                    else
                    {
                        NF_ERROR_DBG(("DTVBank_Transact: HandleTvpaySocketTransaction status:[%ld] is_reponse_valid:[%d]", ret_val, is_response_valid));
                    }
                    NFMEM_Free(dtvbank_transact_response);
                    dtvbank_transact_response = NULL;
                }
                else
                {
                    NF_DBG(("DTVBank_Transact: dtvbank_transact_response is NULL"));
                }
                NFMEM_Free(dtvbank_transact_info);
                dtvbank_transact_info = NULL;
            }
            else
            {
                NF_DBG(("DTVBank_Transact: dtvbank_transact_info is NULL"));
            }
         }
         else
         {
             NF_ERROR_DBG(("DTVBank_Transact: is_valid failed, invalid parameters"));
         }
    }
    else
    {
        NF_ERROR_DBG(("DTVBank_Transact: invalid number of in_argc[%d]", in_argc));
    }
    if (ret_status != OK)
    {
        out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
    }
    NF_EXIT_DBG(("DTVBank_Transact"));
    return ret;
}

static NPError DTVBank_GetValue( NPP instance, NPPVariable variable, void *ret_value)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("DTVBank_GetValue"));
    NF_PARAM_DBG(("DTVBank_GetValue: instance[%p] variable[%d]", instance, variable));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        nfp_error = NFPLUGIN_RegisterNdcObject(instance, NULL, 0,
            f_dtvbank_meth, DTVBANK_METHOD_MAX, (slim_opaque)SLIM_T("dtvbank userdata"),
            NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != nfp_error)
        {
            NF_ERROR_DBG(("DTVBank_GetValue: NFPLUGIN_RegisterNdcObject failed, "
                "nfp_error[%d]", nfp_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("DTVBank_GetValue: variable[%d] is invalid", variable));
    }
    NF_DBG(("DTVBank_GetValue : err:%d Exit", nfp_error));
    NF_EXIT_DBG(("DTVBank_GetValue"));
    return nfp_error;
}

static LONG HandleTvpaySocketTransaction(TVP_MSG_TRANS_REQUEST* dtvbank_transactreq, BOOLEAN* is_valid, TVP_MSG_TRANS_RESPONSE *dtvbank_transact_resp)
{
    sal_sockaddr_in client_addr = {0},
                    server_addr = {0};
    sal_timeval socket_timeout;
    LONG    status = -1;
    ULONG   desc = 0;

    /* Creating the Tvpay UDP blocking socket */
    desc = sal_socket(SAL_AF_INET, SAL_SOCK_DGRAM, SAL_IP_PROTOUDP);
    if (desc != -1)
    {
        server_addr.sin_family = SAL_AF_INET;
        server_addr.sin_port = sal_htons(TVPAY_IPC_PARAM_SERVER_PORT);
        server_addr.sin_addr = sal_inet_addr(TVPAY_IPC_PARAM_SERVER_ADDR);

        client_addr.sin_family = SAL_AF_INET;
        client_addr.sin_port = sal_htons(TVPAY_IPC_PARAM_CLIENT_PORT);
        client_addr.sin_addr = sal_inet_addr(TVPAY_IPC_PARAM_CLIENT_ADDR);

        socket_timeout.tv_sec  = NETFRONT_DTVBANK_TRANSACT_TIMEOUT_SEC;
        socket_timeout.tv_usec = 0;

        /* setting the socket option with configurable Timeout value */
        sal_setsockopt(desc, SAL_SOL_SOCKET, SAL_SO_RCVTIMEO, (char*)&socket_timeout, sizeof(socket_timeout));

        status = sal_bind(desc, (SAL_PCSOCKADDR)&client_addr, sizeof(client_addr));
        if (status != -1)
        {
            dtvbank_transactreq->check_sum = CRC8_CalcCheckSum((unsigned char*)&dtvbank_transactreq->request, sizeof(dtvbank_transactreq->request));
            status = sal_sendto(desc, (char*)dtvbank_transactreq, sizeof(TVP_MSG_TRANS_REQUEST), 0,
                                        (SAL_PCSOCKADDR)&server_addr, sizeof(server_addr));
            if (status != -1)
            {
                status = ReadTvpaySocket(desc, &server_addr, is_valid, dtvbank_transact_resp);
                NF_DBG(("HandleTvpaySocketTransaction: ReadTvpaySocket status:[%ld]", status));
            }
            else
            {
                NF_DBG(("HandleTvpaySocketTransaction: sal_sendto failed status:[%ld]", status));
            }
        }
        else
        {
            NF_DBG(("HandleTvpaySocketTransaction: sal_bind Socket Binding failed status:[%ld]", status));
        }
        /* Closing the socket */
        sal_closesocket(desc);
        desc = 0;
    }
    else
    {
        NF_ERROR_DBG(("HandleTvpaySocketTransaction: sal_socket Socket Creation failed"));
    }
    return status;
}

static LONG ReadTvpaySocket(ULONG desc, sal_sockaddr_in* server_addr, BOOLEAN* is_valid, TVP_MSG_TRANS_RESPONSE* dtvbank_transact_response)
{
    LONG recv           = -1,
         error_code     = 0;
    UBYTE check_sum     = 0;
    ULONG magic_num     = 0;
    LONG server_addr_len  = sizeof(*server_addr);

    if (NULL != dtvbank_transact_response)
    {
        /* This is blocking call and will return only after timeout if data is not available to read */
        recv = sal_recvfrom(desc, (char*)dtvbank_transact_response, sizeof(TVP_MSG_TRANS_RESPONSE), 0,
                            (SAL_PCSOCKADDR)server_addr, (SAL_PFINT)&server_addr_len);
        if (recv > 0)
        {
            check_sum = CRC8_CalcCheckSum(( UBYTE *)&dtvbank_transact_response->response, sizeof(dtvbank_transact_response->response));
            magic_num = (TVPAY_MSG_MAGIC_RESPONSE << TVPAY_MSG_MAGIC_SHIFT_BITS) | (0x01 << TVPAY_MSG_VERSION_SHIFT_BITS);

            /* Validating the response parameters */
            if ((dtvbank_transact_response->ipc_status == TVPAY_IPC_STAT_OK) && (check_sum == dtvbank_transact_response->check_sum)
                    && magic_num == dtvbank_transact_response->magic_num)
            {
               *is_valid = TRUE;
            }
            NF_DBG(("ReadTvpaySocket:dtvbank_transact_response->ipc_status:[%d]", dtvbank_transact_response->ipc_status));
        }
        else if (recv == 0)
        {
            NF_ERROR_DBG(("ReadTvpaySocket: Remote Socket Shutdown"));
        }
        else
        {
            error_code = sal_getlasterror();
            NF_DBG(("ReadTvpaySocket: sal_recvfrom() failed ,sal_getlasterror error_code:[%ld]", error_code));
        }
    }
    else
    {
        NF_ERROR_DBG(("ReadTvpaySocket: memory allocation failed dtvbank_transact_response is NULL"));
    }
    return recv;
}

static UBYTE* AddEscapeCharacter(UBYTE* src_str, BOOLEAN* is_free)
{
    USHORT count   = 0,
           size    = 0,
           str_len = 0;
    USHORT org_len = 0;
    USHORT replace_len = 0;
    UBYTE* next = NULL;
    UBYTE* prev = NULL;
    UBYTE* final_str= NULL;
    UBYTE* res_str= NULL;

    org_len = strlen(DTVBANK_ORG_STR);
    replace_len = strlen(DTVBANK_REPLACE_STR);
    next = src_str;
    while (1)
    {
        /* To find number of occurances */
        next = (UBYTE*)strstr((const char*)next, (const char*)DTVBANK_ORG_STR);
        if(next != NULL)
        {
            count++;
            next++;
        }
        else
        {
            NF_DBG(("AddEscapeCharacter: No match found count:[%d]", count));
            break;
        }
    }
    if (count != 0)
    {
        APIStrLen((const UBYTE*)src_str, &str_len);
        res_str = (UBYTE*)NFMEM_Malloc(str_len + count + 1);
        if (res_str != NULL)
        {
            memset(res_str,0,(str_len + count + 1));
            *is_free = TRUE;
            final_str = res_str;
            next = src_str;
            prev = src_str;
            while (1)
            {
                /* Replace the original string with result string */
                next = (UBYTE*)strstr((const char*)next, (const char*)DTVBANK_ORG_STR);
                if(next != NULL)
                {
                    size = next - prev;
                    strncpy((char*)res_str, (char*)prev, size);
                    next += org_len;
                    prev = next;
                    res_str = res_str + size;
                    strncpy((char*)res_str, (char*)DTVBANK_REPLACE_STR, replace_len);
                    res_str += replace_len;
                }
                else
                {
                    /* Appending the remaining part of string */
                    APIStrLen((const UBYTE*)prev, &str_len);
                    strncpy((char*)res_str, (char*)prev, str_len);
                    break;
                }
            }
        }
        else
        {
            NF_ERROR_DBG(("AddEscapeCharacter: res_str is NULL"));
        }
   }
   else
   {
        *is_free = FALSE;
        final_str = src_str;
        NF_DBG(("AddEscapeCharacter: No match found "));
   }
   return final_str;
}
#endif /*  ENABLE_PLUGIN_DTVBANK */

