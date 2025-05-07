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
*  Task/Module Name    : DVBSI: Service information enquiry
*  File Name           : apiserv.c
*  Author              : M D Collyer
*  Originated          : 20 Jan 97
*
*  Description         : Service related API functions. Information extracted
*                        from SDTactual and SDTothers.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* General includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "xt_t048.h"
#include "dvb.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"
#include "rtc.h"
#include "core_cfg.h"
#include "oob.h"
#include "cal_sienq.h"
#include "nwplbsi.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "crcommon.h"
#include "mem_obj.h"
#include "cal_common.h"
#include "coretask.h"


/* Function declarations */
static STATUS ProcessNumServices(UBYTE *section, UBYTE service_type, USHORT *service_count);
static STATUS ProcessServiceRef(UBYTE *section, UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref, USHORT *service_count);
static STATUS ProcessServiceType(UBYTE *section, UBYTE *service_type, SERVICE_REF *service_ref);
static STATUS ProcessSDTEpgInformation(UBYTE *section, EPG_INFO_FROM_SDT *epg_information, SERVICE_REF *service_ref);
static STATUS ExtractServiceGenreOrder(SERVICE_REF service_ref, DESC_GENRE_INFO* desc_data, UBYTE tag);
static STATUS ProcessSDTServiceInformationDescriptor(UBYTE * section,DESC_GENRE_INFO *desc_data,USHORT service_id,UBYTE tag );

/*******************************************************************************
 *
 *  Function Name : APINumServices
 *  Description   : Get number of services form SDTactual and SDTothers.
 *
 *  Parameters    : UBYTE service_type,
 *                  USHORT *service_count
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINumServices(UBYTE service_type, USHORT *service_count )
{
  DB_ACCESS_CONTROL access;
  TID_EXTENSIONS tid_extensions;
  UBYTE *section;
  BOOLEAN found_first_section = FALSE;
  STATUS status;
  TRANSPORT_REF actual_transport_ref;
  SDT_HEADER sdthead;
  USHORT bits_processed;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumServices", "Called by task %03lu", CORE_GET_TASK_ID));

  GetActualTransportRef(XCONNECTION_INVALID, &actual_transport_ref);

  service_count[0] = 0;
  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

  /* SDT is a global table, xconnection is not given */
  /* Count services in the SDT-Actual first */
  status = OpenTable(&access, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);

  if(status == OK)
  {
    status = LocateSubTable(&access, &tid_extensions);
    if(status == OK)
    {
      do
      {
        status = LocateFirstSection( &access, &section);
        while(status == OK)
        {
          found_first_section = TRUE;

          status = ProcessNumServices(section,
                                      service_type,
                                      service_count);

          if(status != OK)
          {
            break;
          }
          status = LocateNextSection(&access, &section);
        }

        if(status == DB_SECTION_UNAVAILABLE)
        {
          status = LocateNextSubTable(&access, &tid_extensions);
        }

      }while(status == OK);

      if((found_first_section == TRUE) && (status == DB_SUB_TABLE_UNAVAILABLE))
      {
        status = OK;
      }
    }
    CloseTable(&access);
  }

  /* Carry on adding services from SDT-Others */
  if (status == OK)
  {
      status = OpenTable(&access, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);

      if(status == OK)
      {
        status = LocateSubTable(&access, &tid_extensions);
        if(status == OK)
        {
          do
          {
            status = LocateFirstSection( &access, &section);
            if (status == OK)
            {
                /* We cannot count twice the services which are in SDT-Actual */
                bits_processed = 0;
                ExtractSdtHeader(section, &bits_processed, &sdthead);
                if ((sdthead.transport_stream_id == actual_transport_ref.transport_stream_id) &&
                    (sdthead.original_network_id == actual_transport_ref.original_network_id))
                {
                    /* to carry on looking for more sections */
                    status = DB_SECTION_UNAVAILABLE;
                }
                else
                {

                    while(status == OK)
                    {
                      found_first_section = TRUE;

                      status = ProcessNumServices(section,
                                                  service_type,
                                                  service_count);

                      if(status != OK)
                      {
                        break;
                      }
                      status = LocateNextSection(&access, &section);
                    }
                }
            }

            if(status == DB_SECTION_UNAVAILABLE)
            {
              status = LocateNextSubTable(&access, &tid_extensions);
            }

          }while(status == OK);

          if((found_first_section == TRUE) && (status == DB_SUB_TABLE_UNAVAILABLE))
          {
            status = OK;
          }
        }
        CloseTable(&access);
      }
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumServices", "Called by task %03lu Status = 0x%X",CORE_GET_TASK_ID, status));

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIServiceRef
 *  Description   : Get service_ref for given service_number and service_type
 *
 *  Parameters    : UBYTE service_type,
 *                  USHORT service_number,
 *                  SERVICE_REF *service_ref
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIServiceRef(UBYTE service_type,
                     USHORT service_number,
                     SERVICE_REF *service_ref)
{
  DB_ACCESS_CONTROL access;
  TID_EXTENSIONS tid_extensions;
  UBYTE *section;
  STATUS status;
  USHORT service_count = 0;

  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIServiceRef", "Called by task %03lu",CORE_GET_TASK_ID));

  /* SDT global table, xconnection not given */
  status = OpenTable(&access, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);

  if(status == OK)
  {
    status = LocateSubTable(&access, &tid_extensions);
    if(status == OK)
    {
      do
      {
        status = LocateFirstSection( &access, &section);
        while(status == OK)
        {
          status = ProcessServiceRef(section,
                                     service_type,
                                     service_number,
                                     service_ref,
                                     &service_count);
          if(status == OK)
          {
            break;
          }
          status = LocateNextSection(&access, &section);
        }

        if(status == DB_SECTION_UNAVAILABLE)
        {
          status = LocateNextSubTable(&access, &tid_extensions);
        }
        else
        {
          break;
        }
      } while(status == OK);
    }
    CloseTable(&access);
  }

  /* If requested info not in SDT-Actual, try SDT-Others */
  if (status != OK)
  {
      /* SDT global table, xconnection not given */
      status = OpenTable(&access, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);

      if(status == OK)
      {
        status = LocateSubTable(&access, &tid_extensions);
        if(status == OK)
        {
          do
          {
            status = LocateFirstSection( &access, &section);
            while(status == OK)
            {
              status = ProcessServiceRef(section,
                                         service_type,
                                         service_number,
                                         service_ref,
                                         &service_count);
              if(status == OK)
              {
                break;
              }
              status = LocateNextSection(&access, &section);
            }

            if(status == DB_SECTION_UNAVAILABLE)
            {
              status = LocateNextSubTable(&access, &tid_extensions);
            }
            else
            {
              break;
            }
          } while(status == OK);
        }
        CloseTable(&access);
      }
  }
  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIServiceRef", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIServiceType
 *  Description   : Get service type of given service reference
 *
 *  Parameters    : const SERVICE_REF *service_ref, UBYTE *service_type
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIServiceType(const SERVICE_REF *service_ref, UBYTE *service_type)
{
    STATUS status = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIServiceType", "Called by task %03lu", CORE_GET_TASK_ID));

    if((service_ref != NULL) && (service_type != NULL))
    {
        status = GetServiceType((SERVICE_REF *)service_ref, service_type);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIServiceType", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetServiceType
 *  Description   : Get service type for given service reference
 *
 *  Parameters    : SERVICE_REF *service_ref, UBYTE *service_type
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetServiceType(SERVICE_REF *service_ref,
                      UBYTE *service_type)
{
  DB_ACCESS_CONTROL access;
  TID_EXTENSIONS tid_extensions;
  UBYTE *section;
  STATUS status;

  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

  /* SDT is a global table, given xconnection is not used */
  status = OpenTable(&access, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);

  if(status == OK)
  {
    status = LocateSubTable(&access, &tid_extensions);
    if(status == OK)
    {
      do
      {
        status = LocateFirstSection( &access, &section);
        while(status == OK)
        {
          status = ProcessServiceType(section,
                                      service_type,
                                      service_ref);
          if(status == OK)
          {
            break;
          }
          status = LocateNextSection(&access, &section);
        }
        if(status == DB_SECTION_UNAVAILABLE)
        {
          status = LocateNextSubTable(&access, &tid_extensions);
        }
        else
        {
          break;
        }
      } while(status == OK);
    }
    CloseTable(&access);
  }

  /* If requested info not in SDT-Actual, try SDT-Others */
  if (status != OK)
  {
      /* SDT is a global table, given xconnection is not used */
      status = OpenTable(&access, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);

      if(status == OK)
      {
        status = LocateSubTable(&access, &tid_extensions);
        if(status == OK)
        {
          do
          {
            status = LocateFirstSection( &access, &section);
            while(status == OK)
            {
              status = ProcessServiceType(section,
                                          service_type,
                                          service_ref);
              if(status == OK)
              {
                break;
              }
              status = LocateNextSection(&access, &section);
            }
            if(status == DB_SECTION_UNAVAILABLE)
            {
              status = LocateNextSubTable(&access, &tid_extensions);
            }
            else
            {
              break;
            }
          } while(status == OK);
        }
        CloseTable(&access);
      }
  }

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessNumServices
 *  Description   : Get number of services in given SDT section
 *
 *  Parameters    : UBYTE *section,
 *                  UBYTE service_type,
 *                  USHORT *service_count
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessNumServices(UBYTE *section,
                                 UBYTE service_type,
                                 USHORT *service_count)
{
  STATUS status;
  BOOLEAN country_inhibit, service_match;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;
  DESCRIPTOR_HEAD desc;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    while(bits_processed < sdthead.end_of_section)
    {
      country_inhibit = FALSE;
      service_match = FALSE;
      ExtractServiceHeader(section, &bits_processed, &service_head);
      while(bits_processed < service_head.end_of_service)
      {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if(((desc.tag == (UBYTE)DT_SERVICE) &&
            (RetrieveByteFromSection(section, &bits_processed) == service_type)) ||
           (service_type == ST_ALL_TYPES))
        {
          service_match = TRUE;
        }
        else if(desc.tag == (UBYTE)DT_COUNTRY_AVALABILITY)
        {
         /*need more  definition country_inhibit = CountryCodeMatch(section, &bits_processed, &desc); */
        }
        bits_processed = desc.end_of_descriptor;
      }
      if((service_match == TRUE) && (country_inhibit == FALSE))
      {
        service_count[0]++;
      }
    }
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessServiceRef
 *  Description   : Get service reference of given service type and service number
 *                  in section pointed by "section".
 *
 *  Parameters    : UBYTE *section,
 *                  UBYTE service_type,
 *                  USHORT service_number,
 *                  SERVICE_REF *service_ref,
 *                  USHORT *service_count
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessServiceRef(UBYTE *section,
                                UBYTE service_type,
                                USHORT service_number,
                                SERVICE_REF *service_ref,
                                USHORT *service_count)
{
  STATUS status;
  BOOLEAN country_inhibit, service_match;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;
  DESCRIPTOR_HEAD desc;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    status = NOT_AVAILABLE;
    while(bits_processed < sdthead.end_of_section)
    {
      country_inhibit = FALSE;
      service_match = FALSE;
      ExtractServiceHeader(section, &bits_processed, &service_head);
      while(bits_processed < service_head.end_of_service)
      {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if(((desc.tag == (UBYTE)DT_SERVICE) &&
            (RetrieveByteFromSection(section, &bits_processed) == service_type)) ||
           (service_type == ST_ALL_TYPES))
        {
          service_match = TRUE;
        }
        else if(desc.tag == (UBYTE)DT_COUNTRY_AVALABILITY)
        {
          /*need more definition country_inhibit = CountryCodeMatch(section, &bits_processed, &desc); */
        }
        bits_processed = desc.end_of_descriptor;
      }
      if((service_match == TRUE) && (country_inhibit == FALSE))
      {
        if(service_count[0] == service_number)
        {
          service_ref->service_id = service_head.service_id;
          service_ref->transport_stream_id = sdthead.transport_stream_id;
          service_ref->original_network_id = sdthead.original_network_id;
          status = OK;
          break;
        }
        else
        {
          service_count[0]++;
        }
      }
    }
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessServiceType
 *  Description   : Get service type for given service reference
 *
 *  Parameters    : UBYTE *section,
 *                  UBYTE *service_type,
 *                  SERVICE_REF *service_ref
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessServiceType(UBYTE *section,
                                 UBYTE *service_type,
                                 SERVICE_REF *service_ref)
{
  STATUS status;
  USHORT bits_processed = 0;
  SDT_HEADER sdthead;
  SERVICE_HEADER service_head;
  DESCRIPTOR_HEAD desc;

  status = ExtractSdtHeader(section, &bits_processed, &sdthead);

  if(status == OK)
  {
    status = NOT_AVAILABLE;
    while(bits_processed < sdthead.end_of_section)
    {
      ExtractServiceHeader(section, &bits_processed, &service_head);
      if((service_ref->service_id == service_head.service_id) &&
         (service_ref->transport_stream_id == sdthead.transport_stream_id) &&
         (service_ref->original_network_id == sdthead.original_network_id))
      {
        while(bits_processed < service_head.end_of_service)
        {
          ExtractDescriptorHeader(section, &bits_processed, &desc);

          if(desc.tag == (UBYTE)DT_SERVICE)
          {
            *service_type = RetrieveByteFromSection(section, &bits_processed);
            status = OK;
            break;
          }
          bits_processed = desc.end_of_descriptor;
        }
        bits_processed = sdthead.end_of_section;
        break;
      }
      else
      {
        bits_processed = service_head.end_of_service;
      }
    }
  }
  return(status);
}




/* This is for support of 'barker' channels */
/****************************************************************************
 *
 *  Function Name : ProcessSDTLinkageDescriptor
 *  Description   : This function looks up the specified service in the
 *                  SDT section and then parses the linkage descriptor, if one is
 *                  present, and returns the contained service.
 *
 *  Arguments In  : section - SDT section
                    service - service to look up in SDT
 *                  linkage_type - linkage type to look for
 *                  private_data_buffer - buffer to receive any private data
 *                  private_data_len - length of buffer
 *
 *  Modifies      : linkage_service - service specified in linkage descriptor
 *                  private_data_buffer - updated with any private data found
 *                  private_data_len - updated with actual number of bytes found
 *
 *  Returns       : OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/

static STATUS ProcessSDTLinkageDescriptor(UBYTE        *section,
                                          SERVICE_REF  service,
                                          UBYTE        linkage_type,
                                          UBYTE        *private_data_buffer,
                                          USHORT       *private_data_len,
                                          SERVICE_REF  *linkage_service)

{
    STATUS status = ERROR;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;
    USHORT bytes_found = 0;

    /* skip SDT header */
    status = ExtractSdtHeader(section, &bits_processed, &sdthead);
    if (status == OK)
    {
        status = ERROR;

        /* look at each service defined in the SDT */
        while (bits_processed < sdthead.end_of_section)
        {
            ExtractServiceHeader(section, &bits_processed, &service_head);

            /* is this the service we're looking for ? */
            if((service.service_id == service_head.service_id) &&
                (service.transport_stream_id == sdthead.transport_stream_id) &&
                (service.original_network_id == sdthead.original_network_id))
            {
                /* yes, so look for linkage descriptor */
                while (bits_processed < service_head.end_of_service)
                {
                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if(desc.tag ==(UBYTE) DT_LINKAGE)
                    {
                        linkage_service->transport_stream_id = RetrieveShortFromSection(section, &bits_processed);
                        linkage_service->original_network_id = RetrieveShortFromSection(section, &bits_processed);
                        linkage_service->service_id = RetrieveShortFromSection(section, &bits_processed);

                        /* is it the correct linkage type ? */
                        if (RetrieveByteFromSection(section, &bits_processed) == linkage_type)
                        {
                            /* look for private data? */
                            if (private_data_buffer != NULL)
                            {
                                /* loop until we either reach the end of the descriptor or
                                 * we have read the specified number of bytes.
                                 */
                                while (bits_processed < desc.end_of_descriptor &&
                                       bytes_found < *private_data_len)
                                {
                                    private_data_buffer[bytes_found] = RetrieveByteFromSection(section, &bits_processed);
                                    bytes_found++;
                                }

                                /* update with actual bytes found */
                                *private_data_len = bytes_found;
                            }

                            status = OK;
                            break;
                        } /* end if correct linkage type */

                    }  /* end if linkage descriptor */

                    bits_processed = desc.end_of_descriptor;
                } /* end while not end of service */

                bits_processed = sdthead.end_of_section;
                break;
            }
            else
            {
                bits_processed = service_head.end_of_service;
            }

        } /* end while not end of SDT section */

    } /* end if status is OK */

    return (status);

}

#ifdef ENABLE_DATA_SERVICE
/****************************************************************************
 *
 *  Function Name : GetServiceRefFromSdtWithServiceType
 *  Description   : This function looks up the specified service (service type & ts id)
 *                  in the SDTA/SDT section and returns the matched service.
 *
 *  Arguments In  : xconnection 
 *                  service_type - service type
 *                  transport_stream_id - ts id
 *                  service_ref - service ref
 *
 *  Modifies      : None
 *
 *  Returns       : OK if service was found else ERROR
 *
 ******************************************************************************/
STATUS GetServiceRefFromSdtWithServiceType(XCONNECTION xconnection,
                                           UBYTE service_type,
                                           USHORT transport_stream_id,
                                           SERVICE_REF *service_ref)
{
  DB_ACCESS_CONTROL access;
  TID_EXTENSIONS tid_extensions;
  UBYTE *section;
  STATUS status = NOT_OK;
  USHORT service_count = 0;

  /* Request is made to find match for service type and ts id */
  tid_extensions.sub_table_id_mask = EXTENSIONS_1;
  tid_extensions.table_id_extension_1 = transport_stream_id;

  XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
      "GetServiceRefFromSdtWithServiceType",
      "service_type %d transport_stream_id = %d",service_type, transport_stream_id));

  /* SDT global table, xconnection not given */
  status = OpenTable(&access, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);

  if(status == OK)
  {
    status = LocateSubTable(&access, &tid_extensions);
    if(status == OK)
    {
      do
      {
        status = LocateFirstSection( &access, &section);
        while(status == OK)
        {
          status = ProcessServiceRef(section,
                                     service_type,
                                     0x0,
                                     service_ref,
                                     &service_count);
          if(status == OK)
          {
            break;
          }
          status = LocateNextSection(&access, &section);
        }

        if(status == DB_SECTION_UNAVAILABLE)
        {
          status = LocateNextSubTable(&access, &tid_extensions);
        }
        else
        {
          break;
        }
      } while(status == OK);
    }
    CloseTable(&access);
  }

  /* If requested info not in SDT-Actual, try SDT-Others */
  if (status != OK)
  {
      /* SDT global table, xconnection not given */
      status = OpenTable(&access, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);

      if(status == OK)
      {
        status = LocateSubTable(&access, &tid_extensions);
        if(status == OK)
        {
          do
          {
            status = LocateFirstSection( &access, &section);
            while(status == OK)
            {
              status = ProcessServiceRef(section,
                                         service_type,
                                         0x0,
                                         service_ref,
                                         &service_count);
              /* Request is made to find match for service type and ts id */
              if(status == OK)
              {
                break;
              }
              status = LocateNextSection(&access, &section);
            }

            if(status == DB_SECTION_UNAVAILABLE)
            {
              status = LocateNextSubTable(&access, &tid_extensions);
            }
            else
            {
              break;
            }
          } while(status == OK);
        }
        CloseTable(&access);
      }
  }

  if(OK == status)
  {
      XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
          "GetServiceRefFromSdtWithServiceType",
          "service (%d, %d, %d)",
          service_ref->service_id,
          service_ref->transport_stream_id,
          service_ref->original_network_id));
  }

  XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
      "GetServiceRefFromSdtWithServiceType",
      "status = 0x%x",status));

  return(status);
}
#endif /* ENABLE_DATA_SERVICE */
#ifdef NORTH_AMERICAN_CABLE
/****************************************************************************
 *
 *  Function Name : APIGetReplacementSDTServiceLinkage
 *  Description   : This function looks up the specified service in the
 *                  SDT and then parses the linkage descriptor, if one is
 *                  present, and returns the contained service.
 *
 *  Arguments In  : service - service to look up in SDT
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

STATUS APIGetReplacementServiceSDTLinkage(SERVICE_REF  service,
                                          UBYTE        linkage_type,
                                          UBYTE*       private_data_buffer,
                                          USHORT*      private_data_len,
                                          SERVICE_REF* linkage_service)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section;
    STATUS status = ERROR;
    USHORT service_count = 0;

        API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetReplacementServiceSDTLinkage", "Called by task %03lu", CORE_GET_TASK_ID));

    /* validate pointer arguments */
    if ((linkage_service != NULL) &&
    ((private_data_buffer == NULL) || (private_data_buffer != NULL && private_data_len != NULL)))
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

        /* try and open SDT-Actual */
        status = OpenTable(&access, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);
        if (status != OK)
        {
            /* if not try SDT-Other */
            status = OpenTable(&access, SDT, SDT_TIMEOUT, XCONNECTION_INVALID);
        }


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
                        status = ProcessSDTLinkageDescriptor(section, service, linkage_type, private_data_buffer, private_data_len, linkage_service);
                        if (status == OK)
                        {
                            break;
                        }
                        status = LocateNextSection(&access, &section);
                    }
                    if (status == DB_SECTION_UNAVAILABLE)
                    {
                        status = LocateNextSubTable(&access, &tid_extensions);
                    }
                    else
                    {
                        break;
                    }
                } while (status == OK);
            }
            CloseTable(&access);
        }

    } /* end if validate pointer arguments */

    if (status != OK)
    {
        status = ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetReplacementServiceSDTLinkage", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);

}

#endif

/****************************************************************************
 *
 *  Function Name : GetSDTLinkageDescriptorEx
 *  Description   : This function is deprecation of APIGetReplacementServiceSDTLinkage
 *                  and  APIGetReplacementServiceSDTLinkage will be removed soon.
 *                  This function looks up the specified service in the
 *                  SDT and then parses the linkage descriptor, if one is
 *                  present, and returns the contained service.
 *
 *  Arguments In  : service - service to look up in SDT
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

STATUS GetSDTLinkageDescriptorEx(SERVICE_REF  service,
                                          UBYTE        linkage_type,
                                          UBYTE*       private_data_buffer,
                                          USHORT*      private_data_len,
                                          SERVICE_REF* linkage_service)
{
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section;
    STATUS status = ERROR;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetSDTLinkageDescriptorEx", "Called by task %03lu", CORE_GET_TASK_ID));

    /* validate pointer arguments */
    if ((linkage_service != NULL) &&
    ((private_data_buffer == NULL) || (private_data_buffer != NULL && private_data_len != NULL)))
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

        /* try and open SDT-Actual */
        status = OpenTable(&access, SDTA, SDT_TIMEOUT, XCONNECTION_INVALID);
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
                        status = ProcessSDTLinkageDescriptor(section, service, linkage_type, private_data_buffer, private_data_len, linkage_service);
                        if (status == OK)
                        {
                            break;
                        }
                        status = LocateNextSection(&access, &section);
                    }
                    if (status == DB_SECTION_UNAVAILABLE)
                    {
                        status = LocateNextSubTable(&access, &tid_extensions);
                    }
                    else
                    {
                        break;
                    }
                } while (status == OK);
            }
            CloseTable(&access);
        }

        if (status != OK)
        {
            /* if not try SDT-Other */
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
                            status = ProcessSDTLinkageDescriptor(section, service, linkage_type, private_data_buffer, private_data_len, linkage_service);
                            if (status == OK)
                            {
                                break;
                            }
                            status = LocateNextSection(&access, &section);
                        }
                        if (status == DB_SECTION_UNAVAILABLE)
                        {
                            status = LocateNextSubTable(&access, &tid_extensions);
                        }
                        else
                        {
                            break;
                        }
                    } while (status == OK);
                }

                CloseTable(&access);
            }
        }

    } /* end if validate pointer arguments */

    if (status != OK)
    {
        status = ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetSDTLinkageDescriptorEx", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}



/****************************************************************************
 *
 *  Function Name : APIGetSDTEpgInformation
 *  Description   : The EPG requires that it displays a guide that lists only those channels
 *                    that fall into a single genre. Any service can be associated with more than
 *                    one Service Genre. For this the Core requires that it gives the EPG the information
 *                    whether the Service falls into the category SERVICE GENRE.
 *                    This is done by parsing through a new descriptor added to the SDT
 *                    called EPG_INFO_DISCRIPTOR which lists all the genres that the service belongs.
 *
 *  Arguments In  : service_ref : the service for which the EPG information is to be extracted
 *
 *  Modifies      : epg_information : fills in the structure
 *
 *  Returns       : OK if the EPG_INFO_DESCRIPTOR is found
 *                    ILLEGAL_PARAMETER if an invalid input is supplied
 *                    NOT_AVAILABLE if failure
 *
 ******************************************************************************/
STATUS APIGetSDTEpgInformation (SERVICE_REF service_ref, EPG_INFO_FROM_SDT *epg_information)
{
    STATUS status = NOT_OK;
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetSDTEpgInformation", "Called by task %03lu", CORE_GET_TASK_ID));

    if(NULL != epg_information)
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        if(OK == IsServiceAvailableInCAL(&service_ref))
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "APIGetSDTEpgInformation",
                     "service_ref 0x%x 0x%x 0x%x",
                     service_ref.service_id,
                     service_ref.transport_stream_id,
                     service_ref.original_network_id));

            status = Cal_GetEpgInformation(&service_ref, epg_information);
        }
        else
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            status = GetSDTEpgInformation(&service_ref, epg_information);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        API_DVBSI_DBG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "APIGetSDTEpgInformation",
                       "epg_information NULL"));
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetSDTEpgInformation", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/****************************************************************************
 *  Function Name : ProcessSDTContentDescriptor
 *  Description   : This function parses the given section, looks for the descriptor
 *                  tag specified. If found, the coresponding data shall be copied
 *                  to the allocated buffer. Currently, this function supports only
 *                  Content Descriptor(0x54).
 *  Parameters    : service_ref
 *                  tag
 *  Modifies      : desc_data
 *  Returns       : OK, NOT_OK
 ******************************************************************************/

static STATUS ProcessSDTContentDescriptor( UBYTE *section, DESC_GENRE_INFO *desc_data,
                                           USHORT service_id, UBYTE tag )
{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;

    desc_data->num_of_genres = 0;   /* initialise to 0 to start off. */

    (void)ExtractSdtHeader(section, &bits_processed, &sdthead);

    while (bits_processed < sdthead.end_of_section)
    {
        ExtractServiceHeader(section, &bits_processed, &service_head);

        if( service_id != service_head.service_id )
        {
            bits_processed = service_head.end_of_service;
            continue;
        }

        while (bits_processed < service_head.end_of_service)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);

            /* Embratel transmit the content descriptor in SDT preceded by
             * private data descriptor. So, without finding that, we should
             * not look for content descriptor. */
            if ( desc.tag != (UBYTE)DT_PRIVATE_DATA_SPECIFIER )
            {
                bits_processed = desc.end_of_descriptor;
                continue;
            }

            while (bits_processed < service_head.end_of_service)
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);

                if(desc.tag != tag )
                {
                    bits_processed = desc.end_of_descriptor;
                    continue;
                }


                /* If we are here, it means we have found the descriptor tag as
                 * given by HE. But, the format of copying the data will depend
                 * on the individual descriptor. */
                if ( desc.tag == (UBYTE)DT_CONTENT )
                {
                    UBYTE count = 0;

                    /* The below division is required since each genre is sent
                     * as 2 bytes. */
                    desc_data->num_of_genres = ( desc.length / TWO_BYTES_PER_WORD );

                    for ( count = 0; count < desc_data->num_of_genres; count++)
                    {
                        desc_data->service_genre_bytes[count] = \
                                    RetrieveByteFromSection(section,
                                                            &bits_processed);
                        bits_processed += BITS_IN_BYTE;    /* to jump user nibble */
                    }
                    status = OK;
                 }

                /* We must break all the loops, so set the variable to max value */
                bits_processed = service_head.end_of_service;
                break;
            }
        }
    }

    return (status);
}

/****************************************************************************
 *  Function Name : ExtractServiceGenre
 *  Description   : This function accesses the SDT(actual and/or other) &
 *                  calls the utility function to parse the section.
 *  Parameters    : service_ref
 *                  tag
 *  Modifies      : desc_data
 *  Returns       : OK, NOT_OK
 ******************************************************************************/

static STATUS ExtractServiceGenre( SERVICE_REF service_ref,
                                   DESC_GENRE_INFO* desc_data,
                                   UBYTE tag )
{
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    STATUS status = NOT_OK;

    if ( ( status = InitSdtAccess(&service_ref, SDTA, &access, &section )) == OK)
    {
        while (status == OK)
        {
            status = ProcessSDTContentDescriptor( section,
                                                  desc_data,
                                                  service_ref.service_id,
                                                  tag );
            if (status == OK)
            {
                break;
            }

            status = LocateNextSection(&access, &section);
        }

        CloseTable(&access);
    }

    /* Data not available from SDT-A. Maybe the service belongs to other TS,
     * search in SDT-O. */
    if (status != OK)
    {
        if ( ( status = InitSdtAccess(&service_ref, SDT, &access, &section )) == OK)
        {
            while (status == OK)
            {
                status = ProcessSDTContentDescriptor( section,
                                                      desc_data,
                                                      service_ref.service_id,
                                                      tag );
                if (status == OK)
                {
                    break;
                }

                status = LocateNextSection(&access, &section);
            }

            CloseTable(&access);
        }
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIGetGenreInfo
 *  Description   : Application requires service genre information from the SDT
 *                  The information carried in the descriptor is just raw data for Core
 *                  which is only interpreted at Application level as per the
 *                  Broadcaster's requirements.
 *                  The descriptor in which the required data is broadcasted depends
 *                  on the HE. So, to provide flexibility, this unified API is
 *                  introduced. By passing various tag values, Application can
 *                  extract service genre for a service as per the HE applicable
 *                  for the project.

 *  Parameters    : service_ref
 *                  tag
 *
 *  Modifies      : desc_data
 *
 *  Returns    OK                  Successful scenario
 *             ILLEGAL_PARAMETER   One or more parameters are invalid
 *             ERROR               Possible Reasons:
 *                                 i.  Descriptor not available
 *                                 ii. Lock table failed
 *                                 iii. SDT for given ts_ref not available
 *                                 iv. service reference not available in SDT
 *
 ******************************************************************************/
STATUS APIGetGenreInfo (SERVICE_REF service_ref, DESC_GENRE_INFO *desc_data, UBYTE tag)
{
    STATUS status = ILLEGAL_PARAMETER;
    EPG_INFO_FROM_SDT legacy_desc_data;

    API_DVBSI_DBG(( CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetGenreInfo",
                    "Called by task %03lu", CORE_GET_TASK_ID));

    if( NULL != desc_data )
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        if ( ( tag == DT_EPG_INFORMATION ) &&
             ( OK == IsServiceAvailableInCAL(&service_ref) ) )
        {
            CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetGenreInfo",
                     "service_ref 0x%x 0x%x 0x%x",
                     service_ref.service_id,
                     service_ref.transport_stream_id,
                     service_ref.original_network_id));

            status = Cal_GetEpgInformation(&service_ref, &legacy_desc_data);
            if ( status != OK )
            {
                status = ERROR;
            }
            else
            {
                UBYTE count;

                desc_data->num_of_genres = legacy_desc_data.num_of_genres;

                for ( count = 0; count < legacy_desc_data.num_of_genres; count++ )
                {
                    desc_data->service_genre_bytes[count] = legacy_desc_data.service_genre_bytes[count];
                }
            }
        }
        else
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            if (( tag == DT_EPG_INFORMATION ) || ( tag == DT_PRIVATE_SERVICE_DESCRIPTOR ))
            {   /* Legacy functionality - NDS HE */
                status = GetSDTEpgInformation(&service_ref, &legacy_desc_data);
                if ( status != OK )
                {
                    status = ERROR;
                }
                else
                {
                    UBYTE count;

                    desc_data->num_of_genres = legacy_desc_data.num_of_genres;
                    for ( count = 0; count < legacy_desc_data.num_of_genres; count++ )
                    {
                        desc_data->service_genre_bytes[count] = legacy_desc_data.service_genre_bytes[count];                        
                    }
                }
            }
            else if ( tag == (UBYTE)DT_CONTENT )
            {   /* Currently Embratel behaviour. */
                status = ExtractServiceGenre(service_ref, desc_data, tag );
                if ( status != OK )
                {
                    status = ERROR;
                }
            }
            else if( tag == (UBYTE)DT_EPG_SERVICE_INFORMATION_DESCRIPTOR )
            {
                /* For NewCo: Extension of epg_info_bits to add service genre related ordering */
                status = ExtractServiceGenreOrder(service_ref, desc_data, tag);
                if ( status != OK )
                {
                    status = ERROR;
                }
            }
        }
    }

    API_DVBSI_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetGenreInfo",
                    "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/****************************************************************************
 *  Function Name : ExtractServiceGenreOrder
 *  Description   : This function accesses the SDT(actual and/or other) &
 *                  calls the utility function to parse the section.
 *  Parameters    : service_ref
 *                  tag
 *  Modifies      : desc_data
 *  Returns       : OK, NOT_OK
 ******************************************************************************/

static STATUS ExtractServiceGenreOrder(SERVICE_REF service_ref, DESC_GENRE_INFO* desc_data, UBYTE tag)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    STATUS status = NOT_OK;

    if ( ( status = InitSdtAccess(&service_ref, SDTA, &access, &section )) == OK)
    {
        while (status == OK)
        {
            status = ProcessSDTServiceInformationDescriptor( section,
                                                  desc_data,
                                                  service_ref.service_id,
                                                  tag );
            if (status == OK)
            {
                break;
            }

            status = LocateNextSection(&access, &section);
        }

        CloseTable(&access);
    }

    /* Data not available from SDT-A. Maybe the service belongs to other TS,
     * search in SDT-O. */
    if (status != OK)
    {
        if ( ( status = InitSdtAccess(&service_ref, SDT, &access, &section )) == OK)
        {
            while (status == OK)
            {
                status = ProcessSDTServiceInformationDescriptor( section,
                                                      desc_data,
                                                      service_ref.service_id,
                                                      tag );
                if (status == OK)
                {
                    break;
                }

                status = LocateNextSection(&access, &section);
            }

            CloseTable(&access);
        }
    }

    return (status);

}

/****************************************************************************
 *  Function Name : ProcessSDTServiceInformationDescriptor
 *  Description   : This function parses the given section, looks for the descriptor
 *                  tag specified. If found, the coresponding data shall be copied
 *                  to the allocated buffer. Currently, this function supports only
 *                  DT_EPG_SERVICE_INFORMATION_DESCRIPTOR(0xF6).
 *  Parameters    : service_ref
 *                  tag
 *  Modifies      : desc_data
 *  Returns       : OK, NOT_OK
 ******************************************************************************/

static STATUS ProcessSDTServiceInformationDescriptor(UBYTE * section,DESC_GENRE_INFO *desc_data,USHORT service_id,UBYTE tag )
{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD private_desc;
    USHORT genre_index;
    UBYTE num_genres;

    desc_data->num_of_genres = 0;

    if (OK == ExtractSdtHeader(section, &bits_processed, &sdthead))
    {
        while (bits_processed < sdthead.end_of_section)
        {
            ExtractServiceHeader(section, &bits_processed, &service_head);
            if(service_id != service_head.service_id)
            {
                bits_processed = service_head.end_of_service;
                continue;
            }
            while (bits_processed < service_head.end_of_service)
            {
                if( core_config_params.ignore_nds_private_data_specifier == FALSE)
                {
                    /* When core config param is set to FALSE DT_PRIVATE_DATA_SPECIFIER descriptor
                       is  parsed and  not parsed when set to TRUE*/
                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if ((desc.tag != (UBYTE)DT_PRIVATE_DATA_SPECIFIER) ||
                        (RetrieveLongFromSection(section, &bits_processed) != NDS_PRIVATE_DATA_SPECIFIER))
                    {
                        bits_processed = desc.end_of_descriptor;
                        continue;
                    }
                }
                while (bits_processed < service_head.end_of_service)
                {
                     ExtractDescriptorHeader(section, &bits_processed, &private_desc);
                     if(private_desc.tag != tag)
                     {
                          bits_processed = private_desc.end_of_descriptor;
                          continue;
                     }
                     if (bits_processed < private_desc.end_of_descriptor)
                     {
                         num_genres = RetrieveByteFromSection(section, &bits_processed);
                         /* Extract number of genres, lower nibble */
                         desc_data->num_of_genres = (num_genres & (UBYTE) SI_LOWER_NIBBLE_MASK);
                         for(genre_index=0; genre_index < desc_data->num_of_genres; genre_index++)
                         {
                            desc_data->service_genre_bytes[genre_index] = RetrieveByteFromSection(section, &bits_processed);
                            bits_processed += (BITS_RESERVED_3 + BITS_RESERVED_1);
                            desc_data->service_genre_order_bytes[genre_index] = RetrieveThreeNibblesFromSection(section, &bits_processed);
                         }
                         bits_processed = sdthead.end_of_section;
                        status = OK;
                     }
                }
             }
        }
    }
    return (status);

}


/****************************************************************************
 *
 *  Function Name : GetSDTEpgInformation
 *  Description   : The EPG requires that it displays a guide that lists only those channels
 *                    that fall into a single genre. Any service can be associated with more than
 *                    one Service Genre. For this the Core requires that it gives the EPG the information
 *                    whether the Service falls into the category SERVICE GENRE.
 *                    This is done by parsing through a new descriptor added to the SDT
 *                    called EPG_INFO_DISCRIPTOR which lists all the genres that the service belongs.
 *
 *  Arguments In  : service_ref : the service for which the EPG information is to be extracted
 *
 *  Modifies      : epg_information : fills in the structure
 *
 *  Returns       : OK if the EPG_INFO_DESCRIPTOR is found
 *                    ILLEGAL_PARAMETER if an invalid input is supplied
 *                    NOT_AVAILABLE if failure
 *
 *
 ******************************************************************************/
STATUS GetSDTEpgInformation (SERVICE_REF *service_ref, EPG_INFO_FROM_SDT *epg_information)
{
    DB_ACCESS_CONTROL access = {NULL,NULL,NULL,0,0};
    UBYTE *section;
    STATUS status = NOT_OK;

    /* validate inputs */
    if (service_ref != NULL)
    {
        status = InitSdtAccess(service_ref, SDTA, &access, &section);
        if (status == OK)
        {
            while (status == OK)
            {
                status = ProcessSDTEpgInformation(section, epg_information, service_ref);
                if (status == OK)
                {
                    break;
                }
                status = LocateNextSection(&access, &section);
            }
            CloseTable(&access);
        }

        if (status != OK)
        {
            status = InitSdtAccess(service_ref, SDT, &access, &section);
            if (status == OK)
            {
                while (status == OK)
                {
                    status = ProcessSDTEpgInformation(section, epg_information, service_ref);
                    if (status == OK)
                    {
                        break;
                    }
                    status = LocateNextSection(&access, &section);
                }
                CloseTable(&access);
            }
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSDTEpgInformation
 *  Description   : Processes the EPG Information desriptor and fills in the structure
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessSDTEpgInformation(UBYTE *section, EPG_INFO_FROM_SDT *epg_information, SERVICE_REF * service_ref)
{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD private_desc;
    USHORT genre_index;
    UBYTE num_genres;    
    UBYTE genre_byte;

    epg_information->num_of_genres = 0;

    if (OK == ExtractSdtHeader(section, &bits_processed, &sdthead))
    {
        while (bits_processed < sdthead.end_of_section)
        {
            ExtractServiceHeader(section, &bits_processed, &service_head);
            if(service_ref->service_id != service_head.service_id)
            {
                bits_processed = service_head.end_of_service;
                continue;
            }            
            while (bits_processed < service_head.end_of_service)
            {
                if( core_config_params.ignore_nds_private_data_specifier == FALSE)
                {                    
                    /* When core config param is set to FALSE DT_PRIVATE_DATA_SPECIFIER descriptor
                       is  parsed and  not parsed when set to TRUE*/
                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if ((desc.tag != (UBYTE)DT_PRIVATE_DATA_SPECIFIER) ||
                        (RetrieveLongFromSection(section, &bits_processed) != NDS_PRIVATE_DATA_SPECIFIER))
                    {
                        bits_processed = desc.end_of_descriptor;
                        continue;
                    }
                }
                
                while (bits_processed < service_head.end_of_service)
                {
                     ExtractDescriptorHeader(section, &bits_processed, &private_desc);
                     
                     if((private_desc.tag != DT_EPG_INFORMATION) && (private_desc.tag != DT_PRIVATE_SERVICE_DESCRIPTOR))
                     {
                          bits_processed = private_desc.end_of_descriptor;
                          continue;
                     }
                     
                     if (bits_processed < private_desc.end_of_descriptor)
                     {
                        if(private_desc.tag == DT_EPG_INFORMATION)
                        {
                         num_genres = RetrieveByteFromSection(section, &bits_processed);
                         /* Extract number of genres, lower nibble */
                         epg_information->num_of_genres = (num_genres & (UBYTE) SI_LOWER_NIBBLE_MASK);
                         for(genre_index=0; genre_index < epg_information->num_of_genres; genre_index++)
                         {
                            epg_information->service_genre_bytes[genre_index] = RetrieveByteFromSection(section, &bits_processed);
                         }
                        }
                        else if(private_desc.tag == DT_PRIVATE_SERVICE_DESCRIPTOR)
                        {
                            bits_processed += BITS_IN_SHORT;                            
                            num_genres = RetrieveByteFromSection(section, &bits_processed);
                            /* Extract number of genres, lower nibble */
                            epg_information->num_of_genres = (num_genres & (UBYTE) SI_LOWER_NIBBLE_MASK);                            
                            for(genre_index=0; genre_index < epg_information->num_of_genres; genre_index++)
                            {
                                genre_byte = RetrieveByteFromSection(section, &bits_processed);
                                epg_information->service_genre_bytes[genre_index] = (genre_byte & (UBYTE) SI_UPPER_NIBBLE_MASK) >> SHIFT_4BITS;                           
                            }
                        }
                         bits_processed = sdthead.end_of_section;
                        status = OK;
                     }
                }
             }
        }
    }
    return (status);
}

