/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 8/5/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef __CAL_CMDC_COMMON_PB__
#define  __CAL_CMDC_COMMON_PB__

#include "mem_obj.h"
#include "provmgr.h"
#include "ca_core.h"

/* CQ1266623 */
#define CMDC_MAX_ADDRESS_LENGTH 255

#ifdef CORE_CONFIG_MAX_INBAND_RETRY_COUNT
#define MAX_INBAND_RETRY_COUNT (CORE_CONFIG_MAX_INBAND_RETRY_COUNT)
#else
#define MAX_INBAND_RETRY_COUNT 3
#endif

#define DVB_URL_MAX 30
/*Last entry matches to NULL in array of function pointers*/
typedef enum usage
{
    CAL_OOB_TUNNEL_I_USAGE_UNDEF,
    CAL_OOB_TUNNEL_I_USAGE_MHSI,
    CAL_OOB_TUNNEL_I_USAGE_SI,
    CAL_OOB_TUNNEL_I_USAGE_SWDL,
    CAL_OOB_TUNNEL_I_USAGE_EMM
}USAGE;

typedef enum mode
{
    CAL_OOB_TUNNEL_I_MODE_UNDEF,
    CAL_OOB_TUNNEL_I_MODE_IP,
    CAL_OOB_TUNNEL_I_MODE_DSG
}MODE;

typedef enum address_type
{
    CAL_IPADDRESS_I_ADDRESSTYPE_UNDEF,
    CAL_IPADDRESS_I_ADDRESSTYPE_IPV4,
    CAL_IPADDRESS_I_ADDRESSTYPE_IPV6,
    CAL_IPADDRESS_I_ADDRESSTYPE_FQDN
}ADDRESS_TYPE;

typedef struct address
{
    ADDRESS_TYPE address_type;
    UBYTE address[CMDC_MAX_ADDRESS_LENGTH];
    uint32_t addr_size;
    uint16_t port;
}ADDRESS;

typedef struct oobtunnel
{
    USAGE usage;
    MODE mode;
    ULONG caSystemId;
    ULONG hardwareId;
    ULONG manufacturerId;
    ULONG modelId;
    union
    {
        ADDRESS src_address;
        ADDRESS dest_address;
    }addr;
}OOBTUNNEL;
/*mpeg table field is not added . Not in scope */

typedef struct CMDC_Response_pl
{
    CMDC_API_Request_Handle     request_handle;
    CMDC_API_Object_Handle  response_handle;
    SYSTEM_STATUS      status;
    CMDC_API_UserTag      user_tag;
    CMDC_API_Error_Response_t   *error_response;
    uint32_t total;
}CAL_CMDC_RESPONSE_PL;

 typedef struct CMDC_Response_Object
 {
    CMDC_API_Object_Handle response_handle;
    CMDC_API_Object_Handle object_handle;
    uint32_t total ;
 }CAL_CMDC_RESPONSE_OBJECT;

typedef struct CAL_SYNOPSIS_PARAMS
{
    UBYTE *buffer ;
    ULONG bufferLength ;
    MEMORY_OBJECT *synopsisMemBlock;
    ULONG *actualSynopsisLength ;
}CAL_SYNOPSIS_PARAMS;

 void GetStatusFromCMDCStatus(SYSTEM_STATUS cmdc_status, STATUS *ret_status, char *FileName, ULONG lineNo);

STATUS Process_ConfigDoc(CAL_CMDC_RESPONSE_OBJECT *current_response);
STATUS set_si_emm_info(OOBTUNNEL *oob_tunnel, PRIV_PROV_INFO_TYPE prov_type);
STATUS retrieve_CA_System_ID(CA_ATTRIBUTE *ca_attr);


void GetPreferredLanguage(ISO639 *pref_lang);

SYSTEM_STATUS CAL_Get_PropertyLang(CMDC_API_Object_Handle object_handle,
                ULONG prop_id,
                SYSTEMLANG_ISO639 *result) ;

SYSTEM_STATUS CAL_Get_PropertyTime(CMDC_API_Object_Handle object_handle,
                ULONG prop_id,
                SYSTEMTIME_TIMEDATE *result) ;

void DestroyCMDCResponseHandle(CAL_CMDC_RESPONSE_OBJECT * current_response);

void Cal_InitServiceListArray(void);

void GetParentalRating(CMDC_API_Object_Handle *object_handle, UBYTE *parental_rating);

void Cal_CreateSIProtectionSemaphores(void);
#endif


