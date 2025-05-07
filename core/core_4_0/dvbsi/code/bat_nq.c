/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: BAT-API
*  File Name           : BAT_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : API functions to access BAT information.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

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
#include "apirtc.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "coredbg.h"
#include "rtc.h"
#include "dvb.h"
#include "oob.h"
#include "cal_sienq.h"


/* Function declarations */
static STATUS BouquetTableEnquiry(TABLE_ACCESS table_use);
static STATUS BatServiceVolume(UBYTE *section, const SERVICE_REF *service_reference, BYTE *volume_adjust);

/*******************************************************************************
 *
 *  Function Name : APICommenceBouquetEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommenceBouquetEnquiry(void)
{
    STATUS status ;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceBouquetEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = BouquetTableEnquiry(COMMENCE);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceBouquetEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIFinishBouquetEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishBouquetEnquiry(void)
{
    STATUS status ;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishBouquetEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = BouquetTableEnquiry(FINISH);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishBouquetEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APINumBouquetServices
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumBouquetServices(UBYTE service_type, USHORT bouquet_id, USHORT *service_count)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    BOUQUET_INFO *bouquet_info = NULL;
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumBouquetServices", "Called by task %03lu", CORE_GET_TASK_ID));

    if(NULL != service_count)
    {
        service_count[0] = 0;

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        bouquet_info = GetBouquetInfo(bouquet_id);

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "APINumBouquetServices",
                 "service_type %u bouquet_id %u",
                 service_type, bouquet_id));

        if((NULL != bouquet_info) && (IP_FRONTEND == bouquet_info->bouquet.source))
        {
            *service_count = Cal_GetNumServices(service_type);

            status = OK;
        }
        else if(bouquet_info != NULL)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

        {
            /* BAT is a common table, no xconnection given */
            status = InitTableAccess(&access, &section, BAT, bouquet_id, XCONNECTION_INVALID);

            if(status == OK)
            {
                do
                {
                    (void) BatNitCountNumServices(section, service_type, service_count);
                    status = LocateNextSection(&access, &section);
                }while(status == OK);

                if(status == DB_SECTION_UNAVAILABLE)
                {
                    status = OK;
                }

                CloseTable(&access);
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumBouquetServices", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIBouquetServiceRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIBouquetServiceRef(UBYTE service_type, USHORT bouquet_id, USHORT service_number, SERVICE_REF *service_ref)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    USHORT service_count = 0;
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    BOUQUET_INFO *bouquet_info = NULL;
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIBouquetServiceRef", "Called by task %03lu", CORE_GET_TASK_ID));

    if(NULL != service_ref)
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        bouquet_info = GetBouquetInfo(bouquet_id);

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "APIBouquetServiceRef",
                 "bouquet_id %u service_type %u service_number %u",
                 bouquet_id, service_type, service_number));

        if((NULL != bouquet_info) && (IP_FRONTEND == bouquet_info->bouquet.source))
        {
            status = Cal_GetServiceRef(service_type, service_number, service_ref);
        }
        else if(bouquet_info != NULL)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            /* BAT is a common table, no xconnection given */
            status = InitTableAccess(&access, &section, BAT, bouquet_id, XCONNECTION_INVALID);

            if(status == OK)
            {
                do
                {
                    status = BatNitServiceRef(section, service_number, service_type, service_ref, &service_count);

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
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIBouquetServiceRef", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIBouquetServiceType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIBouquetServiceType(USHORT bouquet_id, const SERVICE_REF *service_ref, UBYTE *service_type)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    BOUQUET_INFO *bouquet_info = NULL;
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIBouquetServiceType", "Called by task %03lu", CORE_GET_TASK_ID));

    if((NULL != service_ref) && (NULL != service_type))
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        bouquet_info = GetBouquetInfo(bouquet_id);

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "APIBouquetServiceType",
                 "service_ref 0x%x 0x%x 0x%x bouquet_id %u",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id,
                 bouquet_id));

        if((NULL != bouquet_info) && (IP_FRONTEND == bouquet_info->bouquet.source))
        {
            status = Cal_GetServiceType(service_ref, service_type);
        }
        else if(NULL != bouquet_info)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            /* BAT is a common table, no xconnection given */
            status = InitTableAccess(&access, &section, BAT, bouquet_id, XCONNECTION_INVALID);

            if(status == OK)
            {
                do
                {
                    status = BatNitServiceType(section, (SERVICE_REF *)service_ref, service_type);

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
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIBouquetServiceType", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : BouquetTableEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS BouquetTableEnquiry(TABLE_ACCESS table_use)
{
  static DB_ACCESS_CONTROL access;
  STATUS status;

  if(table_use == COMMENCE)
  {
    status = OpenTable(&access, BAT, BAT_TIMEOUT, XCONNECTION_INVALID);
  }
  else
  {
    status = CloseTable(&access);
  }
  return(status);
}

/****************************************************************************
 *
 *  Function Name : APIGetReplacementServiceBATLinkage
 *  Description   : This function looks up the specified service in the
 *                  BAT and then parses the linkage descriptor, if one is
 *                  present, and returns the contained service.
 *
 *  Arguments In  : bouquet_id - bouquet to look up in the BAT
 *                  linkage_type - linkage type to look for
 *                  private_data_buffer - buffer to receive any private data
 *                                        or NULL to ignore any private data
 *                  private_data_len - length of buffer
 *
 *  Modifies      : linkage_service - service specified in linkage descriptor
 *                  private_data_buffer - updated with any private data found
 *                  private_data_len - updated with actual number of bytes found
 *
 *  Returns       : OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/

STATUS APIGetReplacementServiceBATLinkage(USHORT       bouquet_id,
                                          UBYTE        linkage_type,
                                          UBYTE*       private_data_buffer,
                                          USHORT*      private_data_len,
                                          SERVICE_REF* linkage_service)
{
    STATUS status = ERROR;
    UBYTE *section;
    DB_ACCESS_CONTROL access;


    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetReplacementServiceBATLinkage", "Called by task %03lu", CORE_GET_TASK_ID));

    /* locate BAT sub-table based on bouquet id */
    status = InitTableAccess(&access, &section, BAT, bouquet_id, GetCommonXconnectionNumber());
    if (status == OK)
    {
        do
        {
            status = ProcessBATNITLinkageDescriptor(section, linkage_type, private_data_buffer, private_data_len, linkage_service);

            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }

    if (status != OK)
    {
        status = ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetReplacementServiceBATLinkage", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : BatServiceVolume
 *  Description   : Given a service_reference, finds the corresponding volume_adjustment
 *                  private descriptor in the BAT.
 *
 *  Parameters    : section - the BAT section to search.
 *                  service_reference - the service to look for (usually the currently selected service).
 *                  volume_adjust - pointer to where to put the adjustment if found.
 *  Changes       : volume_adjust
 *  Returns       : OK if descriptor found, error code otherwise.
 *
 ******************************************************************************/
static STATUS BatServiceVolume(UBYTE *section, const SERVICE_REF *service_reference, BYTE *volume_adjust)
{
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    STATUS status = ERR_NO_TRANSPORT_STREAM;
    USHORT bits_processed = 0;
    USHORT service_id;

    (void)ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (BITS_RESERVED_4 + BITS_ES_INFO_LENGTH);
    while ((bits_processed < b_n_head.end_of_section) && (status != OK))
    {
        (void)ExtractTransportStreamHeader(section, &bits_processed, &ts_head);
        if ((ts_head.transport_stream_id == service_reference->transport_stream_id)
            && ( ts_head.original_network_id == service_reference->original_network_id))
        {
            status = ERR_NO_DESCRIPTOR;
            while ((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if (desc.tag == DT_PRIVATE_VOLUME_ADJUST)
                {
                    status = ERR_NOT_AVAILABLE;
                    while ((bits_processed < desc.end_of_descriptor) && (status != OK))
                    {
                        service_id = RetrieveShortFromSection(section, &bits_processed);
                        if (service_id == service_reference->service_id)
                        {
                            volume_adjust[0] = (BYTE)RetrieveByteFromSection(section, &bits_processed);
                            status = OK;
                            break;
                        }
                        else
                        {
                            bits_processed += BITS_IN_BYTE;
                        }
                    }
                }
                bits_processed = desc.end_of_descriptor;
            }
        }
        else
        {
            bits_processed = ts_head.end_of_ts_descriptor;
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetBatVolumeAdjust
 *  Description   : Searches the BAT for the private 'CompensativeVolumeDescriptor'
 *
 *  Parameters    : bouquet_id - set from APICoreConfigParam (currently 0x7011)
 *                         service_ref - the service whose volume we want (usually the current service)
 *                        volume_adjust - the signed byte read from the descriptor
 *  Changes       : volume_adjust if the descriptor found
 *  Returns       : OK if found, an error code otherwise
 *
 ******************************************************************************/
STATUS GetBatVolumeAdjust(USHORT bouquet_id, const SERVICE_REF *service_reference, BYTE *volume_adjust)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;

    status = InitTableAccess(&access, &section, BAT, bouquet_id, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = BatServiceVolume(section, service_reference, volume_adjust);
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

/*******************************************************************************
 *
 *  Function Name : APIGetServiceRefFromSubBouquetByServiceKey
 *  Description   : Retrieve service ref from service key from
 *                  SKY_sub_bouquet_descriptor
 *
 *  Parameters    : service_key - service key for which service ref has to be found
 *                  service_ref - returned once service found
 *  Changes       :
 *  Returns       : OK if service ref is found else error
 *
 ******************************************************************************/
STATUS APIGetServiceRefFromSubBouquetByServiceKey(USHORT service_key, SERVICE_REF *service_ref)
{
    STATUS status = NOT_OK;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    UBYTE *section;
    DB_ACCESS_CONTROL access;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetServiceRefFromSubBouquetByServiceKey", "Called by task %03lu", CORE_GET_TASK_ID));

    if(NULL != service_ref)
    {
        /* BAT is a common table, no xconnection given */
        status = OpenTable(&access, BAT, BAT_TIMEOUT, XCONNECTION_INVALID);

        if(status == OK)
        {
            status = LocateFirstSection(&access, &section);

            if(status != OK)
            {
                CloseTable(&access);
            }
        }

        if(status == OK)
        {
            do
            {
                status = BatGetServiceRefByServiceKey(section, service_key, service_ref);

                if(status == OK)
                {
                    break;
                }

                status = LocateNextSection(&access, &section);
            }while(status == OK);

            CloseTable(&access);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetServiceRefFromSubBouquetByServiceKey", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#else
    status = FEATURE_NOT_SUPPORTED;
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */
    return(status);
}

