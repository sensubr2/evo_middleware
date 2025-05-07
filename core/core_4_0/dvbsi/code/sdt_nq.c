/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: SDT API enquiry functions
*  File Name           : SDT_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apirtc.h"
#include "locator.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"
#include "rtc.h"
#include "oob.h"
#include "cal_sienq.h"
#include "nwplbsi.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#include "core_cfg.h"

/* Function declarations */
static STATUS ServiceTableEnquiry(TABLE_ACCESS commence_finish);
static STATUS ExtractServiceInfo(UBYTE *section, const SERVICE_REF *service_ref, SERV_INFO *service_info);
static STATUS ExtractDataBroadcastDesc(UBYTE *section, SERVICE_REF *p_service_ref, ULONG *p_dsi_trans_id, UBYTE *obj_name, UBYTE *p_obj_name_len, UBYTE max_name_len);
STATUS ExtractServiceName(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size);
STATUS AccessSdt(SERVICE_REF *service_ref, TABLE_TYPE table_type, DB_ACCESS_CONTROL *access, UBYTE **section, XCONNECTION xconnection);
STATUS InitSdtaAccess(SERVICE_REF *service_ref, TABLE_TYPE table_type, DB_ACCESS_CONTROL *access, UBYTE **section);
extern STATUS XCGetXconnOfServiceByType (XCONNECTION *xconnection, SERVICE_REF* serv_ref, XCONNTYPE xconn_type);

#ifdef VOLUME_COMPENSATION_SDT
static STATUS SDTServiceVolume(UBYTE *section, const SERVICE_REF *service_ref, BYTE *volume_adjust);
#endif /* VOLUME_COMPENSATION_SDT */

#define MAX_TABLE_LOCK_RETRIES 3

/*******************************************************************************
 *
 *  Function Name : APICommenceServiceEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommenceServiceEnquiry(void)
{
    STATUS status = NOT_OK;
    UBYTE num_of_retries = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceServiceEnquiry", "Called by task :%03lu", CORE_GET_TASK_ID));

    /*
     * CQ 1257926 - [IL] Box stuck on radio select app
     */

    while((status != OK) && (num_of_retries < MAX_TABLE_LOCK_RETRIES))
    {
        status = ServiceTableEnquiry(COMMENCE);
        num_of_retries ++;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceServiceEnquiry", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIFinishServiceEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishServiceEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishServiceEnquiry", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = ServiceTableEnquiry(FINISH);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishServiceEnquiry", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ServiceTableEnquiry
 *  Description   : Lock/Unlock SDTs. We lock both SDT-Actual and SDT-Others.
 *                  If any of them fails, we close also the other one
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ServiceTableEnquiry(TABLE_ACCESS commence_finish)
{
  static DB_ACCESS_CONTROL access_sdt;
  static DB_ACCESS_CONTROL access_sdta;
  STATUS status;

  if(commence_finish == COMMENCE)
  {
    status = OpenTable(&access_sdt, SDT, API_SDT_TIMEOUT, XCONNECTION_INVALID);
    if (status == OK)
    {
        status = OpenTable(&access_sdta, SDTA, API_SDT_TIMEOUT, XCONNECTION_INVALID);
        if (status != OK)
        {
            CloseTable(&access_sdt);
        }
    }
  }
  else
  {
    status = CloseTable(&access_sdt);
    status |= CloseTable(&access_sdta);
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIServiceName
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIServiceName", "Called by task :%03lu", CORE_GET_TASK_ID));

    if((NULL != service_ref) && (NULL != name))
    {
        /*ULive01714374*/
        status = ExtractServiceName((SERVICE_REF *)service_ref,
                                                name,
                                                max_size);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIServiceName", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIServiceProvider
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIServiceProvider(const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    if((NULL != service_ref) && (NULL != provider))
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        if(OK == IsServiceAvailableInCAL(service_ref))
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "APIServiceProvider",
                     "service_ref 0x%x 0x%x 0x%x",
                     service_ref->service_id,
                     service_ref->transport_stream_id,
                     service_ref->original_network_id));

            status = Cal_GetServiceProvider(service_ref, provider, max_size);
        }
        else
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            /* SDT is a common table, given xconnection is not used */

            API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIServiceProvider", "Called by task :%03lu", CORE_GET_TASK_ID));

            /* Try SDT-Actual first */
            status = InitSdtAccess((SERVICE_REF *)service_ref, SDTA, &access, &section);

            if(status == OK)
            {
                do
                {
                    status = ProcessServiceTitles(section,
                                                (SERVICE_REF *)service_ref,
                                                provider,
                                                max_size,
                                                (BOOLEAN)SERVICE_PROVIDER);
                    if(status == OK)
                    {
                        break;
                    }
                    status = LocateNextSection(&access, &section);
                }while(status == OK);

                CloseTable(&access);
            }

            if (status != OK)     /* Re-try in SDT-Others */
            {
                status = InitSdtAccess((SERVICE_REF *)service_ref, SDT, &access, &section);

                if(status == OK)
                {
                    do
                    {
                        status = ProcessServiceTitles(section,
                                                      (SERVICE_REF *)service_ref,
                                                      provider,
                                                      max_size,
                                                      (BOOLEAN)SERVICE_PROVIDER);
                        if(status == OK)
                        {
                            break;
                        }
                        status = LocateNextSection(&access, &section);
                    }while(status == OK);

                    CloseTable(&access);
                }
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIServiceProvider", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetActualTransportRef
 *  Description   : Gets the transport ref based on SDTA.
 *
 *  Parameters    : XCONNECTION xconnection,
 *                  TRANSPORT_REF *transport_ref
 *  Changes       : TRANSPORT_REF *transport_ref
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS GetActualTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  STATUS status = NOT_OK;
  USHORT bits_processed=0;
  SDT_HEADER sdthead;

  status = InitTableAccess(&access,
                           &section,
                           SDTA,
                           UNUSED_EXTENSION,
                           xconnection);

  if(status == OK)
  {
    do
    {
      status = ExtractSdtHeader(section, &bits_processed, &sdthead);

      if(status == OK)
      {
        transport_ref->transport_stream_id = sdthead.transport_stream_id;
        transport_ref->original_network_id = sdthead.original_network_id;
        transport_ref->valid = TRUE;
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessServiceTitles
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessServiceTitles(UBYTE *section, SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size, BOOLEAN title)
{
  STATUS status;
  UBYTE language_status, current_language = 0;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;
  DESCRIPTOR_HEAD desc;
  UBYTE name_length;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    status = NOT_AVAILABLE;

    while(bits_processed < sdthead.end_of_section)
    {
      ExtractServiceHeader(section, &bits_processed, &service_head);

      if(service_head.service_id == service_ref->service_id)
      {
        status = ERR_NOT_AVAILABLE;

        while(bits_processed < service_head.end_of_service)
        {
          ExtractDescriptorHeader(section, &bits_processed, &desc);

          if(desc.tag == (UBYTE)DT_SERVICE)
          {
            bits_processed += BITS_SERVICE_TYPE;
            name_length = RetrieveByteFromSection(section, &bits_processed);

            if(title == (BOOLEAN)SERVICE_NAME)
            {
              bits_processed += (name_length * (USHORT)BITS_IN_BYTE);
              name_length = RetrieveByteFromSection(section, &bits_processed);
            }

            CopyDvbStringToBuffer(name, &section[bits_processed >> BITS_TO_BYTES], name_length, max_size);
            status = WARN_DEFAULT_NAME;
          }
          if(desc.tag == (UBYTE)DT_MULTILINGUAL_SERVICE_NAME)
          {
            while(bits_processed < desc.end_of_descriptor)
            {
/* adding default language*/
              language_status = TextLanguageMatch(RetrieveThreeBytesFromSection(section, &bits_processed));

              if(language_status > current_language)
              {
                current_language = language_status;
                status = ENQ_DEFAULT_LANGUAGE;

                name_length = RetrieveByteFromSection(section, &bits_processed);

                if(title == (BOOLEAN)SERVICE_NAME)
                {
                  bits_processed += (name_length * (USHORT)BITS_IN_BYTE);
                  name_length = RetrieveByteFromSection(section, &bits_processed);
                  CopyDvbStringToBuffer(  name,
                              &section[bits_processed >> BITS_TO_BYTES],
                              name_length,
                              max_size);
                }
                else
                {
                  CopyDvbStringToBuffer(name,
                                        &section[bits_processed >> BITS_TO_BYTES],
                                        name_length,
                                        max_size);

                  bits_processed += (name_length * (USHORT)BITS_IN_BYTE);
                  name_length = RetrieveByteFromSection(section, &bits_processed);
                }
                bits_processed += (name_length * (USHORT)BITS_IN_BYTE);
              }
              else
              {
                name_length = RetrieveByteFromSection(section, &bits_processed);
                bits_processed += (name_length * (USHORT)BITS_IN_BYTE);
                name_length = RetrieveByteFromSection(section, &bits_processed);
                bits_processed += (name_length * (USHORT)BITS_IN_BYTE);
              }

              if(current_language == ENQ_PREFERRED_LANGUAGE)
              {
                status = OK;
                break;
              }

            }

            /* out of loop , If status = default language then status = ok */
            if(status == ENQ_DEFAULT_LANGUAGE)
            {
              status = OK;
            }

          }
          bits_processed = desc.end_of_descriptor;

          if(status == WARN_DEFAULT_NAME)
          {
            status = OK;
          }
        }
        break;
      }
      bits_processed = service_head.end_of_service;
    }
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractSdtHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractSdtHeader(UBYTE *section, USHORT *bits_processed, SDT_HEADER *sdthead)
{
  bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
  sdthead->end_of_section = (USHORT)(((RetrieveThreeNibblesFromSection(section, bits_processed)) - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
  sdthead->transport_stream_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT + BITS_SECTION_NUMBER +BITS_LAST_SECTION_NUM);
  sdthead->original_network_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += BITS_RESERVED_8;
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ExtractServiceHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractServiceHeader(UBYTE *section, USHORT *bits_processed, SERVICE_HEADER *servicehead)
{
  servicehead->service_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += (BITS_RESERVED_4 + BITS_RESERVED_2);
  servicehead->eit_schedule_flag = RetrieveByteBitsFromSection(section, bits_processed, 1);
  servicehead->eit_present_following_flag = RetrieveByteBitsFromSection(section, bits_processed, 1);
  servicehead->running_status = RetrieveByteBitsFromSection(section, bits_processed, 3);
  servicehead->free_ca_mode = RetrieveByteBitsFromSection(section, bits_processed, 1);
  servicehead->end_of_service = RetrieveThreeNibblesFromSection(section, bits_processed);
  servicehead->end_of_service = (USHORT)((servicehead->end_of_service * BITS_IN_BYTE) + bits_processed[0]);
  return(OK);
}


/*******************************************************************************
 *
 *  Function Name : DVBSI_GetServiceInfo
 *  Description   : Extracts the service info. out of the SDT for the specified
 *                  service.
 *
 *  Parameters    : SERVICE_REF service_reference - service
 *  Changes       : SERV_INFO *service_info - service info extracted from SDT
 *  Returns       : OK or error status
 *
 ******************************************************************************/
STATUS DVBSI_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = NOT_OK;

    /* Try SDT-Actual first */
    status = InitSdtAccess((SERVICE_REF *)service_ref, SDTA, &access, &section);
    if (status == OK)
    {
        do
        {
            status = ExtractServiceInfo(section, service_ref, service_info);

            if(status == OK)
            {
                break;
            }

            status = LocateNextSection(&access, &section);
        }while(status == OK);
        CloseTable(&access);
    }

    if (status != OK) /* Re-try in SDT-Others */
    {
        status = InitSdtAccess((SERVICE_REF *)service_ref, SDT, &access, &section);

        if(status == OK)
        {
            do
            {
                status = ExtractServiceInfo(section, service_ref, service_info);

                if (status == OK)
                  {
                      break;
                  }

                status = LocateNextSection(&access, &section);
            } while(status == OK);
            CloseTable(&access);
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIServiceInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIServiceInfo", "Called by task :%03lu", CORE_GET_TASK_ID));

    if((NULL != service_ref) && (NULL != service_info))
    {
#if defined (IP_CMDC_SI_CLIENT)
        if (OK == IsServiceAvailableInCAL(service_ref))
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "APIServiceInfo",
                     "service_ref 0x%x 0x%x 0x%x",
                     service_ref->service_id,
                     service_ref->transport_stream_id,
                     service_ref->original_network_id));

            status = Cal_GetServiceInfo(service_ref, service_info);
        }
        else
#endif /* IP_CMDC_SI_CLIENT */
        {
            status = DVBSI_GetServiceInfo(service_ref, service_info);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIServiceInfo", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

#ifdef IP_CMDC_SI_CLIENT
static void ConvertCalDelTypeToAPIType(CAL_SERVICE_DELIVERY_TYPE del_type,SERVICE_DEL_SUB_TYPE *sub_type)
{
    switch(del_type)
    {
        case CAL_SERVICE_DEL_ABR:
            *sub_type = SERVICE_DEL_SUB_TYPE_ABR;
            break;
        case CAL_SERVICE_DEL_MULTICAST:
            *sub_type = SERVICE_DEL_SUB_TYPE_MULITCAST;
            break;
        default:
            break;
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : APIGetServiceDeliverySubType
 *  Description   : This API fetches the sub type of the delivery type of a
 *                  particular service. This currently makes sense only for IP
 *                  services, where we can have multiple types of delivering the
 *                  service. Known ones being are IP Multicast and OTT. Subtype
 *                  here denotes further classifications of specific delivery type
 *
 *  Parameters    : [IN] SERVICE_REF *service_ref -> service reference
 *                : [OUT] SERVICE_DEL_SUB_TYPE *sub_type -> delivery sub type
 *  Changes       :
 *  Returns       : OK on succesful
 *                : NOT_OK on NULL structure address pointer, or
 *                :        failed to get the sub type of the specified service
 *
 ******************************************************************************/
STATUS APIGetServiceDeliverySubType(const SERVICE_REF *service_ref,SERVICE_DEL_SUB_TYPE *sub_type)
{
    STATUS status = NOT_OK;
#ifdef IP_CMDC_SI_CLIENT
    CAL_SERVICE_DELIVERY_TYPE del_type;
#endif

    if((service_ref != NULL)&&(sub_type != NULL))
    {
#ifdef IP_CMDC_SI_CLIENT
        if(IsServiceAvailableInCAL(service_ref) == OK)
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "APIGetServiceDeliverySubType",
                     "service_ref 0x%x 0x%x 0x%x",
                     service_ref->service_id,
                     service_ref->transport_stream_id,
                     service_ref->original_network_id));

            status = Cal_GetServiceDeliveryType(service_ref,&del_type);
            if(status == OK)
            {
                ConvertCalDelTypeToAPIType(del_type,sub_type);
            }
        }
#endif
        /*TODO: Add coverage for NIT*/
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : ExtractServiceInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractServiceInfo(UBYTE *section, const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
  STATUS status;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    status = NOT_AVAILABLE;

    while(bits_processed < sdthead.end_of_section)
    {
      ExtractServiceHeader(section, &bits_processed, &service_head);

      if(service_head.service_id == service_ref->service_id)
      {
        service_info->eitsc_flag = service_head.eit_schedule_flag;
        service_info->eitpf_flag = service_head.eit_present_following_flag;
        service_info->free_ca_mode = service_head.free_ca_mode;
        service_info->running_status = service_head.running_status;
        status = OK;
        break;
      }
      bits_processed = service_head.end_of_service;
    }
  }
  return(status);
}
/*******************************************************************************
 *
 *  Function Name : AccessSdt
 *  Description   : It accesses the SDTA or SDT table corresponding to the table type passed
 *
 *  Parameters    : service_ref
                 table_type
                 access
                 section
                 xconnection
 *  Changes       : none
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS AccessSdt(SERVICE_REF *service_ref, TABLE_TYPE table_type, DB_ACCESS_CONTROL *access, UBYTE **section, XCONNECTION xconnection)
{
    TID_EXTENSIONS tid_extensions;
    STATUS status;

    tid_extensions.table_id_extension_1 = service_ref->transport_stream_id;
    tid_extensions.table_id_extension_2 = service_ref->original_network_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_12;

    status = OpenTable(access, table_type, SDT_TIMEOUT, xconnection);

    if(status == OK)
    {
        status = LocateSubTable(access, &tid_extensions);

        if(status == OK)
        {
            status = LocateFirstSection(access, section);
        }

        if(status != OK)
        {
            CloseTable(access);
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : InitSdtaAccess
 *  Description   : It accesses the SDTA table
 *
 *  Parameters    : service_ref
                    table_type
                    access
                    section
 *  Changes       : none
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS InitSdtaAccess(SERVICE_REF *service_ref, TABLE_TYPE table_type, DB_ACCESS_CONTROL *access, UBYTE **section)
{
    STATUS status           = NOT_OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    /* ULive01717118 - CLONE of 1715628: In IP mode Service name is not
     * displayed to the tuned service.
     */
    if (OK == XCGetXconnOfServiceByType (&xconnection, service_ref, XCONNTYPE_LIVE_VIEWING))
    {
        status = AccessSdt(service_ref, table_type, access, section, xconnection);
    }
    if(status != OK)
    {
        if (OK == XCGetXconnOfServiceByType (&xconnection, service_ref, XCONNTYPE_SCHEDULED_RECORD))
        {
            status = AccessSdt(service_ref, table_type, access, section, xconnection);
        }
        if(status != OK)
        {
            xconnection = GetCommonXconnectionNumber();
            status = AccessSdt(service_ref, table_type, access, section, xconnection);
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : InitSdtAccess
 *  Description   : It accesses the SDTA or SDT table corresponding to the table type passed
 *
 *  Parameters    : service_ref
                 table_type
                 access
                 section
 *  Changes       :none
 *  Returns       :OK or NOT_OK
 *
 ******************************************************************************/
STATUS InitSdtAccess(SERVICE_REF *service_ref, TABLE_TYPE table_type, DB_ACCESS_CONTROL *access, UBYTE **section)
{
    STATUS status;

    if(table_type == SDTA)
    {
        status = InitSdtaAccess(service_ref, table_type, access, section);
    }
    else
    {
        /* SDT is a common table, no xconnection given */
        status = AccessSdt(service_ref, table_type, access, section, XCONNECTION_INVALID);
    }
    return(status);
}

/******************************DSMCC related SDT enquirires***********************************/
/*************************************************************************************/

/*******************************************************************************
 *
 *  Function Name : GetObjCarouselDetails
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetObjCarouselDetails(SERVICE_REF *p_service_ref, ULONG *p_dsi_trans_id, UBYTE *obj_name, UBYTE *p_obj_name_len, UBYTE max_name_len)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  STATUS status;

  /* Try SDT-Actual first */
  status = InitSdtAccess(p_service_ref, SDTA, &access, &section);

  if(status == OK)
  {
    do
    {
      status = ExtractDataBroadcastDesc(section,
                                        p_service_ref,
                                        p_dsi_trans_id,
                                        obj_name,
                                        p_obj_name_len,
                                        max_name_len);

      if(status == OK)
      {
        break;
      }

      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }

  if (status != OK) /* Re-try with the SDT-Others */
  {
      status = InitSdtAccess(p_service_ref, SDT, &access, &section);

      if(status == OK)
      {
        do
        {
          status = ExtractDataBroadcastDesc(section,
                                            p_service_ref,
                                            p_dsi_trans_id,
                                            obj_name,
                                            p_obj_name_len,
                                            max_name_len);

          if(status == OK)
          {
            break;
          }

          status = LocateNextSection(&access, &section);
        }while(status == OK);

        CloseTable(&access);
      }
  }

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractDataBroadcastDesc
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractDataBroadcastDesc(UBYTE *section, SERVICE_REF *p_service_ref, ULONG *p_dsi_trans_id,
                                       UBYTE *obj_name, UBYTE *p_obj_name_len, UBYTE max_name_len)
{
  STATUS status;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;
  DESCRIPTOR_HEAD desc;
  UBYTE selector_len;
  UBYTE object_name_len;
  USHORT indx;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    status = ERR_NO_DESCRIPTOR;

    while(bits_processed < sdthead.end_of_section)
    {
      ExtractServiceHeader(section, &bits_processed, &service_head);

      if(service_head.service_id == p_service_ref->service_id)
      {

        while(bits_processed < service_head.end_of_service)
        {
          ExtractDescriptorHeader(section, &bits_processed, &desc);

          if(desc.tag == (UBYTE)DT_DATA_BROADCAST)
          {
            status = ERR_NOT_AVAILABLE;

            bits_processed += BITS_DATA_BROADCAST_ID +
                              BITS_DBD_COMPONENT_TAG;

            selector_len = RetrieveByteFromSection(section, &bits_processed);

            if(selector_len != 0)
            {
              bits_processed += BITS_CAROUSEL_TYPE_ID +
                                BITS_RESERVED_6;

              *p_dsi_trans_id = RetrieveLongFromSection(section, &bits_processed);

              bits_processed += BITS_TIMEOUT_DSI +
                                BITS_TIMEOUT_DII +
                                BITS_RESERVED_2 +
                                BITS_LEAK_RATE +
                                BITS_ISO639LANG;

              object_name_len = RetrieveByteFromSection( section, &bits_processed);

              *p_obj_name_len = object_name_len;

              if(object_name_len <= max_name_len)
              {
                /*Store Object name*/
                for (indx = 0; indx < object_name_len; indx++)
                {
                  *obj_name = RetrieveByteFromSection(section, &bits_processed);
                  obj_name++;
                }
                status = OK;
              }
            }
          }
          bits_processed = desc.end_of_descriptor;
        }
        break;
      }
      bits_processed = service_head.end_of_service;
    }
  }

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractServiceName
 *  Description   : This function will extract the service name from the SDT
 *
 *  Parameters    : SERVICE_REF *service_ref  IN
 *                : UBYTE *name               OUT
 *                : UBYTE max_size            IN
 *  Changes       : name
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ExtractServiceName(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    DB_ACCESS_CONTROL access;
    STATUS status;
    UBYTE *section;

    /* SDT is a common table, not xconnection dependant */

    if((status = InitSdtAccess(service_ref, SDTA, &access, &section)) == OK)
    {
      do
      {
          if((status = ProcessServiceTitles(section,
                                            service_ref,
                                            name,
                                            max_size,
                                            (BOOLEAN)SERVICE_NAME)) == OK)
          {
              break;
          }
          status = LocateNextSection(&access, &section);
        }while(status == OK);

        CloseTable(&access);
    }

    /* If service_ref is not in SDT-Actual, try SDT others */
    if (status != OK)
    {
        if((status = InitSdtAccess(service_ref, SDT, &access, &section)) == OK)
        {
          do
          {
              if((status = ProcessServiceTitles(section,
                                                service_ref,
                                                name,
                                                max_size,
                                                (BOOLEAN)SERVICE_NAME)) == OK)
              {
                  break;
              }
              status = LocateNextSection(&access, &section);
            }while(status == OK);

            CloseTable(&access);
        }
    }

    #ifdef IP_CMDC_SI_CLIENT
    /*ULive01714374*/
    if (status != OK)
    {
     status = Cal_GetServiceName(service_ref, name, max_size);

     CAL_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         "ExtractServiceName",
                         "service_ref 0x%x 0x%x 0x%x status %d",
                         service_ref->service_id,
                         service_ref->transport_stream_id,
                         service_ref->original_network_id,
                         status));

    }
#endif /* IP_CMDC_SI_CLIENT */


    return(status);
}
/*******************************************************************************
 *
 *  Function Name : SdtServiceRefToPseudoCh
 *  Description   : This function parses the DT_LOGICAL_CHANNEL Descriptor for
 *                   pseudo channel for the Service Ref sent.
 *
 *  Parameters    : UBYTE       *section     IN
 *                  SERVICE_REF *service_ref IN
 *                  USHORT      *ch_no       OUT
 *  Changes       : ch_no
 *  Returns       : STATUS ->   OK - channel number found
 *                              ERR_NOT_AVAILABLE  - channel number not found
 *
 ******************************************************************************/
STATUS SdtServiceRefToPseudoCh(UBYTE *section, SERVICE_REF *service_ref, USHORT *ch_no)
{
    STATUS status = ERR_NOT_AVAILABLE;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;

    /**********************************************************************
     * SCN_CHANNEL_NUMBER_DESCRIPTOR format
     * Syntax                                   No of bits   Identifier
     * scn_channel_number_descriptor(){
     * descriptor_tag                                8        Uimsbf
     * descriptor_length                             8        Uimsbf
     * scn_channel_nymber                            16       Uimsbf
     * subscribed_only_flag                          1        Uimsbf
     * force_hidden_flag                             1        Uimsbf
     * reserved                                      6        Uimsbf
     *
     * NOTE: No need to us subscribed_only_flag and force_hidden_flags
    *********************************************************************/

    if(ExtractSdtHeader(section, &bits_processed, &sdthead) == OK)
    {
        if((sdthead.transport_stream_id == service_ref->transport_stream_id)
        && ( sdthead.original_network_id == service_ref->original_network_id))
        {
            while( (bits_processed < sdthead.end_of_section) && ( status != OK))
            {
                (void)ExtractServiceHeader(section, &bits_processed, &service_head);
                if( service_head.service_id == service_ref->service_id)
                {
                    while( bits_processed < service_head.end_of_service)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        if(desc.tag == (UBYTE)DT_SCN_CHANNEL_NUMBER_DESCRIPTOR)
                        {
                            ch_no[0] = RetrieveShortFromSection(section, &bits_processed);
                            status = OK;
                            break;
                        }
                        else
                        {
                            bits_processed = desc.end_of_descriptor;
                        }
                    }
                }
                else
                {
                    bits_processed = service_head.end_of_service;
                }
            }
        }
     }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SdtPseudoChToServiceRef
 *  Description   : This function parses the DT_LOGICAL_CHANNEL descriptor
 *                   for the channel no sent and updtes the SERVICE_REF
 *                    for the matching channel number
 *
 *  Parameters    : UBYTE * section      IN
 *                  USHORT  ch_no        IN
 *                  SERVICE_REF *service OUT
 *  Changes       :
 *  Returns       : STATUS -> ERR_NOT_AVAILABLE - Service ref not found
 *                            OK - Service ref found for the ch_no sent
 *
 ******************************************************************************/
STATUS SdtPseudoChToServiceRef(UBYTE *section, USHORT ch_no, SERVICE_REF *service)
{
    STATUS status = ERR_NOT_AVAILABLE;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    USHORT logical_number;

    if(ExtractSdtHeader(section, &bits_processed, &sdthead) == OK)
    {
        while( (bits_processed < sdthead.end_of_section) && ( status != OK))
        {
            (void)ExtractServiceHeader(section, &bits_processed, &service_head);
             while( (bits_processed < service_head.end_of_service) && (status != OK ))
             {
                 ExtractDescriptorHeader(section, &bits_processed, &desc);
                 if(desc.tag == (UBYTE)DT_SCN_CHANNEL_NUMBER_DESCRIPTOR)
                 {
                     logical_number = RetrieveShortFromSection(section, &bits_processed);
                     if(logical_number == ch_no)
                     {
                         service->transport_stream_id = sdthead.transport_stream_id;
                         service->original_network_id = sdthead.original_network_id;
                         service->service_id = service_head.service_id;
                         status = OK;
                         break;
                     }
                 }
                 bits_processed = desc.end_of_descriptor;
             }
             bits_processed = service_head.end_of_service;
         }
    }
    return(status);
}


#ifdef NORTH_AMERICAN_CABLE

/****************************************************************************
 *
 *  Function Name : ProcessLocateTs
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessLocateTs(UBYTE *section, SERVICE_REF *service)
{
    STATUS status;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;

    status = ExtractSdtHeader(section, &bits_processed, &sdthead);
    if (status == OK)
    {
        status = WARN_SERVICE_NOT_AVAILABLE;
        while ((bits_processed < sdthead.end_of_section) && ( status != OK))
        {
            ExtractServiceHeader(section, &bits_processed, &service_head);
            if(service_head.service_id == service->service_id)
            {
                service->transport_stream_id = sdthead.transport_stream_id;
                status = OK;
            }
            else
            {
                bits_processed = service_head.end_of_service;
            }
        }
    }
    return (status);
}


/****************************************************************************
 *
 *  Function Name : GetTsidFromSdt
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetTsidFromSdt(SERVICE_REF *service)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section;
    BOOLEAN found_ts = FALSE;
    STATUS status;

    tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
    status = OpenTable(&access, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);
    if (status == OK)
    {
        status = LocateSubTable(&access, &tid_extensions);
        if (status == OK)
        {
            do
            {
                status = LocateFirstSection( &access, &section);
                while (status == OK)
                {
                    status = ProcessLocateTs(section, service);
                    if (status == OK)
                    {
                        found_ts = TRUE;
                        break;
                    }
                    status = LocateNextSection(&access, &section);
                }
                if (status == DB_SECTION_UNAVAILABLE)
                {
                    status = LocateNextSubTable(&access, &tid_extensions);
                }
            } while ((status == OK) && (found_ts == FALSE));

        }
        CloseTable(&access);
    }

    return (status);
}

#endif

#ifdef VOLUME_COMPENSATION_SDT

/*******************************************************************************
 *
 *  Function Name : SDTServiceVolume
 *  Description   : Given a service_reference, finds the corresponding volume_adjustment
 *                  private descriptor in the SDT.
 *
 *  Parameters    : section - the BAT section to search.
 *                  service_reference - the service to look for (usually the currently selected service).
 *                  volume_adjust - pointer to where to put the adjustment if found.
 *  Changes       : volume_adjust
 *  Returns       : OK if descriptor found, error code otherwise.
 *
 ******************************************************************************/
static STATUS SDTServiceVolume(UBYTE *section, const SERVICE_REF *service_ref, BYTE *volume_adjust)
{
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;
    STATUS status = NOT_AVAILABLE;

    status = ExtractSdtHeader(section, &bits_processed, &sdthead);

    if(status == OK)
    {
        status = NOT_AVAILABLE;

        while((bits_processed < sdthead.end_of_section) && (status != OK))
        {
            (void)ExtractServiceHeader(section, &bits_processed, &service_head);

            if(service_head.service_id == service_ref->service_id)
            {
                status = ERR_NO_DESCRIPTOR;
                while((bits_processed < service_head.end_of_service) && (status != OK))
                {
                    ExtractDescriptorHeader(section, &bits_processed, &desc);

                    if(desc.tag == DT_SDT_VOLUME_ADJUST)
                    {
                        volume_adjust[0] = (BYTE)RetrieveByteFromSection(section, &bits_processed);
                        status = OK;
                        break;
                    }
                    bits_processed = desc.end_of_descriptor;
                }
                break;
            }
            bits_processed = service_head.end_of_service;
        }
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : GetSDTVolumeAdjust
 *  Description   : Searches the SDT for the private 'CompensativeVolumeDescriptor'
 *
 *  Parameters    : service_ref - the service whose volume we want (usually the current service)
 *                          volume_adjust - the signed byte read from the descriptor
 *  Changes       : volume_adjust if the descriptor found
 *  Returns       : OK if found, an error code otherwise
 *
 ******************************************************************************/
STATUS GetSDTVolumeAdjust(const SERVICE_REF *service_reference, BYTE *volume_adjust)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    status = InitSdtAccess((SERVICE_REF *)service_reference,SDTA,&access,&section);

    if (status != OK)
    {
        /* If service_ref is not in SDT-Actual, try SDT others */
        status = InitSdtAccess((SERVICE_REF *)service_reference, SDT, &access, &section);
    }
    if( status == OK)
    {
        do
        {
            status = SDTServiceVolume(section, service_reference, volume_adjust);
            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        (void)CloseTable(&access);
    }
    return (status);
}
#endif

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : GetEitscStatusFromSDT
 *  Description   : Returns the eitsc status flag for a particular service.
 *  Parameters    : TRANSPORT_REF *transport_ref, TABLE_TYPE table_type, USHORT serv_id
 *  Changes       : None
 *  Returns       : EITSC flag status.
 *
 ******************************************************************************/
BOOLEAN GetEitscStatusFromSDT(TRANSPORT_REF *transport_ref, TABLE_TYPE table_type, USHORT serv_id)
{
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    SERVICE_HEADER service_head = {0};
    SDT_HEADER sdthead = {0};
    BOOLEAN eit_sc_avail = FALSE;
    UBYTE *section = NULL;
    DB_ACCESS_CONTROL access;
    SERVICE_REF service_ref = {0};

    service_ref.transport_stream_id = transport_ref->transport_stream_id;
    service_ref.original_network_id = transport_ref->original_network_id;

    status = InitSdtAccess(&service_ref, table_type, &access, &section);

    if (status== OK)
    {
        while((section != NULL) && (status== OK))
        {
            bits_processed = 0;

            status = ExtractSdtHeader(section, &bits_processed, &sdthead);

            if(status == OK)
            {
                while(bits_processed < sdthead.end_of_section)
                {
                    (void)ExtractServiceHeader(section, &bits_processed, &service_head);

                    /* check if the service id matches with the service_head service id*/
                    if(serv_id == service_head.service_id)
                    {
                        eit_sc_avail = (BOOLEAN)service_head.eit_schedule_flag;
                        EITSCFLG_SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEitscStatusFromSDT", "Found the subtable svc <%d %d %d> and eitsc flag is %u", serv_id, service_ref.transport_stream_id, service_ref.original_network_id, eit_sc_avail));
                        status  = FOUND;    /* status changed to break all the loops. */
                        break;
                    }
                    bits_processed = service_head.end_of_service;
                }

                if (status != FOUND)
                {
                    status = LocateNextSection(&access, &section);
                }
            }
        }
    CloseTable(&access);
    }
    return eit_sc_avail;
}
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

#ifdef ENABLE_SARFT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ProcessServiceInfo
 *  Description   : Update SDT-A data into "Service" and "ServiceHash" SQLite table
 *  Parameters    : UBYTE *section
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
static STATUS ProcessServiceInfo(UBYTE *section)
{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;
    UBYTE name_length = 0;
    UBYTE prov_name_length = 0;
    UBYTE serv_type;
    UBYTE serv_name[255] = "\0";
    UBYTE serv_prov_name[255] = "\0";
    ULONG Servhash_key = 0;
    UBYTE key[20] = {0};
    USHORT namelen_copied = 0;
    UBYTE epg_info_length = 0;
    UBYTE* epg_info_bits = NULL;

    status = ExtractSdtHeader(section, &bits_processed, &sdthead);

    if(status == OK)
    {
        while(bits_processed < sdthead.end_of_section)
        {
            ExtractServiceHeader(section, &bits_processed, &service_head);

            sprintf((char *)key, "%u,%u,%u", service_head.service_id, sdthead.transport_stream_id, sdthead.original_network_id);
            Servhash_key = GenerateHashKey(key, strlen((char *)key));

            /* Reset for every service */
            epg_info_bits       = NULL;
            serv_name[0]        = NULL;
            serv_prov_name[0]   = NULL;
            name_length         = 0;
            prov_name_length    = 0;
            serv_type           = 0;
            epg_info_length     = 0;

            while(bits_processed < service_head.end_of_service)
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == (UBYTE)DT_SERVICE)
                {
                    serv_type = RetrieveByteFromSection(section, &bits_processed);

                    /* Copy Service provider name */
                    prov_name_length = RetrieveByteFromSection(section, &bits_processed);
                    CopyDvbStringToBuffer(serv_prov_name, &section[bits_processed >> BITS_TO_BYTES], prov_name_length, 255);

                    /* Move "bits_processed" to service name length */
                    bits_processed += (prov_name_length * (USHORT)BITS_IN_BYTE);

                    /* Copy Service name */
                    name_length = RetrieveByteFromSection(section, &bits_processed);
                    namelen_copied = CopyDvbStringToBuffer(serv_name, &section[bits_processed >> BITS_TO_BYTES], name_length, 255);

                    if((name_length > 0) && (section[bits_processed >> BITS_TO_BYTES] != DVB_UNICODE_PRE) &&
                        (core_config_params.prefix_for_dvb_text != DVB_TEXT_PREFIX_DEFAULT) &&
                        (section[bits_processed >> BITS_TO_BYTES] > HIGHEST_DVB_PREFIX))
                    {

                        /* 1byte of STANDARD_TERMINATOR_LENGTH is subtracted, because while copying to SQLite DB
                         it is not necessary to provide the name string including the NULL termination */
                        name_length = (UBYTE)namelen_copied - STANDARD_TERMINATOR_LENGTH;
                    }
                }

                if ( desc.tag == (UBYTE)DT_EPG_INFORMATION)
                {
                    epg_info_bits = &(section[bits_processed >> BITS_TO_BYTES]);
                    epg_info_length = desc.length;
                }
                bits_processed = desc.end_of_descriptor;
            }

            /* Insert ServiceHashKey, SID, TSID, ONID,EIT PF/SCH Flag, FreeCAMode, servicetype,
                serv_name, service_prov_name into "Service" Table */
            UpdateServiceTable(sdthead, service_head, Servhash_key, serv_name, name_length,
                               serv_prov_name, prov_name_length, serv_type,epg_info_bits, epg_info_length);

            bits_processed = service_head.end_of_service;
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateServiceSQLTable
 *  Description   : Update SDT data into "Service" and "ServiceHash" SQLite table
 *  Parameters    : USHORT TS_ID, USHORT Orig_NetID
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateServiceSQLTable (USHORT TS_ID, USHORT Orig_NetID)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    SERVICE_REF service_ref = {0};

    SDT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceSQLTable", "Updating Service SQL table. TSID(%u) ONID(%u)",
            TS_ID,
            Orig_NetID));

    service_ref.transport_stream_id = TS_ID;
    service_ref.original_network_id = Orig_NetID;

    /* Delete the "Service" table data if available */
    DeleteServiceTable(TS_ID, Orig_NetID);

    if((status = InitSdtAccess(&service_ref, SDTA, &access, &section)) == OK)
    {
        SDT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "Updating Service table from SDTA. TSID(%u) ONID(%u)",
                TS_ID,
                Orig_NetID));
        do
        {
            (void)ProcessServiceInfo(section);
            status = LocateNextSection(&access, &section);
        }while(status == OK);

        if(status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }
        CloseTable(&access);
    }

    if (status != OK)
    {
        if((status = InitSdtAccess(&service_ref, SDT, &access, &section)) == OK)
        {
            SDT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServiceTable", "Updating Service table from SDTO. TSID(%u) ONID(%u)",
                    TS_ID,
                    Orig_NetID));
            do
            {
                (void)ProcessServiceInfo(section);
                status = LocateNextSection(&access, &section);
            }while(status == OK);

            if(status == DB_SECTION_UNAVAILABLE)
            {
                status = OK;
            }
            CloseTable(&access);
        }
    }

    return (status);
}
#endif /* ENABLE_SARFT_SUPPORT */

