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
*  Task/Module Name    : DVBSI: API-SI enquiry.
*  File Name           : APISiEnq.c
*  Author              : Ian Parsons
*  Originated          : 31 Jan 96
*
*  Description         : Header file for some API functions related to
*                        pseudo-channel, language selection. Also some
*                        general purpouse table processing functions.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* CMCF Includes */
#ifdef ENABLE_MHSI_SUPPORT
#include "system_common.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"

#ifdef ENABLE_FEATURE_VOD_PHASE3
#include <nds/xstd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#endif	/* ENABLE_FEATURE_VOD_PHASE3 */

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicagen.h"
#ifdef ENABLE_MHSI_SUPPORT
#include "apimhsi.h"
#include "apimhsi_search.h"
#endif
#include "apixdbg.h"
#include "api_cmm.h"
#include "apirtc.h"
#ifdef ENABLE_FEATURE_IBSI_RMD
#include "ibsi.h"
#endif
/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "enqutils.h"
#include "si_nq.h"
#include "dvb.h"
#include "coredbg.h"
#include "rtc.h"
#include "core_cfg.h"
#include "ca_core.h"
#include "oob.h"
#include "cal_sienq.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "crcommon.h"
#include "mem_obj.h"
#include "cal_common.h"

#include "nwplbsi.h"
#include "xconn.h"
#include "coretask.h"

#ifdef ENABLE_FEATURE_VOD_PHASE3
#include "apimdm.h"
#endif

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#endif /* ENABLE_EMD_SUPPORT */

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
#define TABLE_ID_AND_SECTION_LENGTH_BYTES     (3)
#define MAX_TABLE_LOCK_RETRIES                (3)
/* END_IRIS_DATA_SER_DISCOVERY */

#define MAX_LANG_CODES          (10)
/*                      !< Maximum array size to store actual language codes and alternate language codes  */

ENQ_PREFERRED_STORAGE g_preferred_storage = {0x0UL,0x0UL,0xFFFFFF,0xFFFFFF};

/* stores the Preferred ISO639 language codes as ULONG*/
static ULONG f_actuallangcodes[MAX_LANG_CODES] = {0x0UL};

/* stores the alternate ISO639 language codes as ULONG*/
static ULONG f_alternatelangcodes[MAX_LANG_CODES] = {0x0UL};

/* stores the number of languages sent*/
static UBYTE f_no_of_langs_regstrd = 0;

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
static DB_ACCESS_CONTROL f_access_nit = {0};
static DB_ACCESS_CONTROL f_access_pmt = {0};
static DB_ACCESS_CONTROL f_access_sdt = {0};
static DB_ACCESS_CONTROL f_access_sdta = {0};
/* END_IRIS_DATA_SER_DISCOVERY */

static STATUS GetComponentDescriptorInfo( XCONNECTION xconnection,
                                          TABLE_TYPE table_type,
                                          COMPONENT_DESC_DATA *desc_input_data,
                                          void *info_buffer,
                                          USHORT *info_buffer_length);

static STATUS SearchComponentDescriptorInfo( UBYTE *section,
                                             USHORT *bits_processed,
                                             UBYTE component_tag,
                                             UBYTE* info_buffer,
                                             USHORT *info_buffer_length);
static STATUS ProcessComponentTagInSection( UBYTE* section,
                                            COMPONENT_DESC_DATA *desc_input_data,
                                            void *info_buffer,
                                            USHORT *info_buffer_length );

static STATUS SearchDescriptorInfo(UBYTE *section,USHORT *bits_processed, DESC_TAG desc,ULONG priv_desc,
                                    UBYTE* info_buffer,USHORT *info_buffer_length,UBYTE linkage_type,TABLE_TYPE table_id);

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
static STATUS ServiceTableEnquiry(TABLE_TYPE table_type,
                                          XCONNECTION xconnection,
                                          TABLE_ACCESS table_access_type,
                                          DB_HANDLE *access_handle);

static STATUS ExtractVersionNumber(DB_ACCESS_CONTROL *access,
                                     TID_EXTENSIONS *tid_extensions,
                                     UBYTE *version_number);

static STATUS GetTotalSectionsLength(DB_ACCESS_CONTROL *access,
                                          TID_EXTENSIONS *tid_extensions,
                                          USHORT *num_of_sections,
                                          USHORT *total_sections_length);

static STATUS CopySectionsDataIntoBuffer(DB_ACCESS_CONTROL *access,
                        TID_EXTENSIONS *tid_extensions, UBYTE *section_buffer);
/* END_IRIS_DATA_SER_DISCOVERY */

#ifdef HOME_NETWORK_SCAN
static STATUS ProcessLinkageDescriptor(UBYTE *section, USHORT *bits_processed, UBYTE desc_type, UBYTE* info_buffer,USHORT *info_buffer_length);
#endif /* HOME_NETWORK_SCAN */

static STATUS Cal_GetLinkageDescriptor(STATUS status,
                                       UBYTE linkage_type,
                                       USHORT *num_linkage_desc_info,
                                       LINKAGE_DESC_INFO *linkage_desc_info);


extern void MOControl_InformLanguageChanged(void);

void MultiOfferTestRoutine(void);

void GetEnqPreferredStorage(ENQ_PREFERRED_STORAGE* pref_storage );

#ifdef PPV_MULTIOFFER_SUPPORT
extern STATUS MOOffer_GetEventsInOffer (USHORT offer_id,
                                   USHORT idx,
                                   USHORT *num_of_events,
                                   USHORT max_length,
                                   GENRE_SCH_GRID_LIST *event_info_list);
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef AZ_MODULE
extern STATUS ADAMInformLanguageChanged (ULONG iso_lang_code);
#endif

#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
void ExtractCueDescriptorHeader(UBYTE *section,
                             USHORT *bits_processed,
                             CUE_DESCRIPTOR_HEAD *cue_desc);
#endif /*ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */



#ifdef PPV_MULTIOFFER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : APIGetNumberOfOffers
 *  Description   : This function is used to get the number of offers associated
 *                : with an event
 *
 *  Parameters    : const DVB_EVENT_REF  *event_reference, USHORT  *num_of_offers
 *  Changes       : *num_of_offers
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetNumberOfOffers(const DVB_EVENT_REF  *event_reference, USHORT  *num_of_offers )
{
   STATUS status;

   API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNumberOfOffers", "Called by task %03lu", CORE_GET_TASK_ID));

   if (( event_reference == NULL ) || ( num_of_offers == NULL ))
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetNumberOfOffers ( event_reference, num_of_offers );
   }

   API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNumberOfOffers", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

   return ( status );
}


/*******************************************************************************
 *
 *  Function Name : APIGetOffers
 *  Description   : This function is used to get the actual offers that are
 *                : associated with and event.
 *
 *  Parameters    : const DVB_EVENT_REF *event_reference
 *                : USHORT *num_of_offers
 *                : PPV_MULTIOFFER_INFO *offer_info_list
 *  Changes       : *num_of_offers, *offer_info_list
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetOffers ( const DVB_EVENT_REF *event_reference, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list )
{
   STATUS status;

   API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetOffers", "Called by task %03lu", CORE_GET_TASK_ID));

   if (( event_reference == NULL ) || ( num_of_offers == NULL ) ||
       ( offer_info_list == NULL ) || (*num_of_offers == 0))
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetOffers ( event_reference, num_of_offers, offer_info_list);
   }

   API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetOffers", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

   return ( status );
}


/*******************************************************************************
 *
 *  Function Name : APIGetProgramOffersInPackage
 *  Description   : This function is used to get program offers in a package offer
 *
 *  Parameters    : const USHORT offer_id - Package offer ID
 *                : USHORT *num_of_offers - Number of offers
 *                : PPV_MULTIOFFER_INFO *offer_info_list - Holds final program offer info.
 *  Changes       : *num_of_offers, *offer_info_list
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetProgramOffersInPackage ( const USHORT package_offer_id, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list )
{
   STATUS status;

   API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetProgramOffersInPackage", "Called by task %03lu", CORE_GET_TASK_ID));

   if (( num_of_offers == NULL ) || ( offer_info_list == NULL ) || (*num_of_offers == 0))
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetProgramOffersInPackage ( package_offer_id, num_of_offers, offer_info_list );
   }

   API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetProgramOffersInPackage", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

   return ( status );
}


/*******************************************************************************
 *
 *  Function Name : APIGetProgramOffers
 *  Description   : This function is used to get program offers pagewise.
 *
 *  Parameters    : const USHORT page_size
 *                : const USHORT page_num
 *                : const UBYTE genre
 *                : USHORT *num_offers_retrieved
 *                : PPV_MULTIOFFER_INFO *offer_info_list - Holds program offer info.
 *  Changes       : *num_offers_retrieved, *offer_info_list
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetProgramOffers(const USHORT page_size, const USHORT page_num, const UBYTE genre, USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list)
{
   STATUS status;

   API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetProgramOffers", "Called by task %03lu", CORE_GET_TASK_ID));

   if (( num_offers_retrieved == NULL ) || ( offer_info_list == NULL ) ||
       (*num_offers_retrieved == 0))
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetProgramOffers (page_size, page_num, genre, num_offers_retrieved, offer_info_list);
   }

   API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetProgramOffers", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

   return ( status );
}


/*******************************************************************************
 *
 *  Function Name : APIGetPackageOffers
 *  Description   : This function is used to get package offers associated with
 *                : a program offer.
 *
 *  Parameters    : const USHORT program_offer_id
 *                : USHORT *num_of_offers
 *                : PPV_MULTIOFFER_INFO *offer_info_list - Holds final package offer info.
 *  Changes       : *num_offers_retrieved, *offer_info_list
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetPackageOffers (const USHORT program_offer_id,USHORT *num_of_offers,
                            PPV_MULTIOFFER_INFO *offer_info_list)
{
   STATUS status;

   API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetPackageOffers", "Called by task %03lu", CORE_GET_TASK_ID));

   if (( num_of_offers == NULL ) || ( offer_info_list == NULL ) || (*num_of_offers == 0) )
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetPackageOffers (program_offer_id, num_of_offers, offer_info_list);
   }

   API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetPackageOffers", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

   return ( status );
}


/**********************************************************************************
*
*  Function Name : APIGetEventsInOffer
*  Description   : This API retrieves the event information of all the events that
*                : belong to the given offer starting from event index at "index" till
*                : "index + *num_of_events"
*  Parameters    : USHORT offer_id - Program/Package offer ID
*                : USHORT start_index - start index of events under this offer
*                : USHORT *num_of_events - Number of events required after start index.
*                : USHORT max_length - Maximum event name length
*                : GENRE_SCH_GRID_EVENT *event_info_list - Event information.
*  Changes       : USHORT *num_of_events - Total number fo events that are stored
*                : so far for the given program/package offer.
*                : GENRE_SCH_GRID_EVENT *event_info_list - Event information
*  Returns       : STATUS
************************************************************************************/
STATUS APIGetEventsInOffer (USHORT offer_id,
                            USHORT start_index, USHORT *num_of_events, USHORT max_length,
                                   GENRE_SCH_GRID_LIST *event_info_list)
{
   STATUS status;
   if ((num_of_events == NULL) || (event_info_list == NULL))
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetEventsInOffer(offer_id, start_index, num_of_events, max_length, event_info_list);
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : APIGetOffersByCAReferenceCode
*  Description   : This API gives offer information of all those offers which
*                : have the same CA reference as the passed parameter.
*  Parameters    : UBYTE *ca_reference - Given CA reference string
*                : UBYTE ca_ref_length - CA Reference string length
*                : USHORT *num_of_offers - Number of offers expected/returned
*                : PPV_MULTIOFFER_INFO *offer_info_list - Offer information
*  Changes       : num_of_offers
*                : offer_info_list
*  Returns       : Status
************************************************************************************/
STATUS APIGetOffersByCAReferenceCode(UBYTE *ca_reference,  UBYTE ca_ref_length,
                     USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list)
{
   STATUS status;
   if ((ca_reference == NULL)||(num_of_offers == NULL)||(offer_info_list == NULL))
   {
      status = INVALID_PARAMETER;
   }
   else
   {
      status = MOOffer_GetOffersByCAReferenceCode(ca_reference, ca_ref_length,
                     num_of_offers, offer_info_list);
   }
   return (status);
}

#else
/* Stubs for Multioffer APIs */
STATUS APIGetNumberOfOffers(const DVB_EVENT_REF  *event_reference, USHORT  *num_of_offers )
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetNumberOfOffers", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}

STATUS APIGetOffers ( const DVB_EVENT_REF *event_reference, USHORT *num_of_offers,
                      PPV_MULTIOFFER_INFO *offer_info_list )
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetOffers", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}

STATUS APIGetProgramOffersInPackage ( const USHORT package_offer_id, USHORT *num_of_offers,
                                      PPV_MULTIOFFER_INFO *offer_info_list )
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetProgramOffersInPackage", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}

STATUS APIGetProgramOffers(const USHORT page_size, const USHORT page_num, const UBYTE genre,
   USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list)
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetProgramOffers", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}

STATUS APIGetPackageOffers (const USHORT program_offer_id,USHORT *num_of_offers,
                            PPV_MULTIOFFER_INFO *offer_info_list)
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetPackageOffers", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}

STATUS APIGetEventsInOffer (USHORT offer_id,
                            USHORT start_index, USHORT *num_of_events, USHORT max_length,
                                   GENRE_SCH_GRID_LIST *event_info_list)
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetEventsInOffer", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}

STATUS APIGetOffersByCAReferenceCode(UBYTE *ca_reference,  UBYTE ca_ref_length,
                     USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list)
{
   API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetOffersByCAReferenceCode", "This is a Stub: FEATURE_NOT_SUPPORTED:  Called by task %03lu", CORE_GET_TASK_ID));

   return (FEATURE_NOT_SUPPORTED);
}
#endif /* PPV_MULTIOFFER_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : APIServiceRefToPseudoCh
 *  Description   : This function will convert a service reference into a
 *                : pseudo channel number
 *
 *  Parameters    : const SERVICE_REF *service_ref  IN
 *                : USHORT *ch_no                   OUT
 *                : TABLE_TYPE table                IN
 *  Changes       : ch_no
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIServiceRefToPseudoCh(const SERVICE_REF *service_ref,
                               USHORT *ch_no,
                               TABLE_TYPE table)
{
    STATUS status = DB_TABLE_INVALID;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIServiceRefToPseudoCh", "Called by task %03lu", CORE_GET_TASK_ID));

    if((NULL != service_ref) && (NULL != ch_no) && ((table == BAT) || (table == NIT) || (table == SDT)) )
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)

            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "APIServiceRefToPseudoCh",
                     "service_ref 0x%x 0x%x 0x%x",
                     service_ref->service_id,
                     service_ref->transport_stream_id,
                     service_ref->original_network_id));

            status = Cal_ServiceRefToPseudoCh(service_ref, ch_no);

            if(OK != status)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
            {
                    status = ServiceRefToPseudoCh((SERVICE_REF *)service_ref, ch_no, table);
            }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIServiceRefToPseudoCh", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ServiceRefToPseudoCh
 *  Description   : This function will attempt to retrieve the pseudo channel
 *                : number from the table (which must be the BAT or NIT)
 *
 *  Parameters    : SERVICE_REF *service_ref
 *                : USHORT *ch_no
 *                : TABLE_TYPE table
 *                : XCONNECTION xconnection
 *  Changes       : ch_no
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ServiceRefToPseudoCh(SERVICE_REF *service_ref,
                            USHORT *ch_no,
                            TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    TID_EXTENSIONS tid_extensions = {0,0,0,EXTENSIONS_NONE};;

    if(( table == BAT ) || ( table == NIT) )
    {
        /* Both NIT and BAT are xconnectino independant */
        if(InitTableAccess(&access,
                          &section,
                              table,
                   UNUSED_EXTENSION,
                   XCONNECTION_INVALID) == OK)
        {
            do
            {
                  if(LocateFirstSection(&access, &section) == OK)
                  {
                      do
                      {
                          if((status = BatNitServiceRefToPseudoCh(section,
                                                              service_ref,
                                                              ch_no))== OK)
                          {
                              break;
                          }
                      }while(LocateNextSection(&access, &section) == OK);
                     }
            }while((status !=OK)&& (LocateNextSubTable(&access, &tid_extensions) == OK));

            CloseTable(&access);
        }
     }
     else if( table == SDT)
     {
            status = InitSdtAccess(service_ref, SDTA, &access, &section);
            if(status !=OK)
            {
                status = InitSdtAccess(service_ref, SDT, &access, &section);
            }
            if(status == OK)
            {
                do
                {
                    if((SdtServiceRefToPseudoCh(section,
                                            service_ref,
                                            ch_no))== OK)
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
 *  Function Name : APIPseudoChToServiceRef
 *  Description   :
 *
 *  Parameters    : USHORT ch_no,
 *                  SERVICE_REF *service_ref,
 *                  TABLE_TYPE table
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIPseudoChToServiceRef(USHORT ch_no,
                               SERVICE_REF *service_ref,
                               TABLE_TYPE table)
{
    STATUS status = DB_TABLE_INVALID;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPseudoChToServiceRef", "Called by task %03lu", CORE_GET_TASK_ID));

    if((NULL != service_ref) && ((table == BAT) || (table == NIT) || (table == SDT)))
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "APIPseudoChToServiceRef",
                 "ch_no %u", ch_no));

        status = Cal_PseudoChToServiceRef(ch_no, service_ref);

        if(OK != status)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            status =PseudoChToServiceRef(ch_no, service_ref, table);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPseudoChToServiceRef", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

BOOLEAN APIGetServiceRefForMatchingDeliveryDescr(DELIVERY_DESC *delivery, SERVICE_REF *transport_ref)
{
    return MatchDeliveryDescriptor(delivery, transport_ref);
}

#ifdef HOME_NETWORK_SCAN
/*******************************************************************************
 *
  *  Function Name : ProcessLinkageDescriptor
  *  Description   :
  *
  *  Parameters    : UBYTE desc_type,
  *                  UBYTE* info_buffer,
  *                  USHORT *info_buffer_length
  *  Changes       :
  *  Returns       : STATUS
  *
  ******************************************************************************/
static STATUS ProcessLinkageDescriptor(UBYTE *section, USHORT *bits_processed, UBYTE desc_type, UBYTE* info_buffer,USHORT *info_buffer_length)
{
    SERVICE_REF service_ref = {0};
    STATUS status = OK;
    UBYTE link_type;

    service_ref = service_ref;   /*To Solve PCLint warning 715:Symbol not referenced*/

    service_ref.transport_stream_id = RetrieveShortFromSection(section, bits_processed);
    service_ref.original_network_id = RetrieveShortFromSection(section, bits_processed);
    service_ref.service_id = RetrieveShortFromSection(section, bits_processed);

    /*service_ref is copyied in to info_buffer before call is made to this function,
    if the linkage type is different from what is present desc of section,reset the buffer*/
    link_type = RetrieveByteFromSection(section, bits_processed);
    if( link_type!= desc_type)
    {
        memset((void *)info_buffer, 0, (*info_buffer_length));
        *info_buffer_length = 0;
        status = NOT_OK;
    }
    return status;
}
#endif
/*******************************************************************************
 *
  *  Function Name : SearchDescriptorInfo
  *  Description   :
  *
  *  Parameters    : USHORT ch_no,
  *                  SERVICE_REF *service_ref,
  *                  TABLE_TYPE table
  *  Changes       :
  *  Returns       : STATUS
  *
  ******************************************************************************/
 static STATUS SearchDescriptorInfo(UBYTE *section,USHORT *bits_processed, DESC_TAG desc,ULONG priv_desc,
                                     UBYTE* info_buffer,USHORT *info_buffer_length,UBYTE desc_type,TABLE_TYPE table_id)
 {
     DESCRIPTOR_HEAD desc_head;
     static BOOLEAN NDS_private_data_specifier=FALSE;
     STATUS status=NOT_OK;

     /* Extract the descriptor one by one */
     ExtractDescriptorHeader(section, bits_processed, &desc_head);

     /* if application requests dont check for private descriptor then proceed with descriptor loop */
     if(0 == priv_desc)
     {
         /* We have the required descriptor, now copy the descriptor information */
         if(desc == desc_head.tag)
         {
             /* If the buffer allocated is less than required then ristrict copy only to supplied buffer */
             if((*info_buffer_length) > desc_head.length)
             {
                 *info_buffer_length = desc_head.length;
             }
             /* Copy the data available onto the output buffer */
             memcpy(info_buffer,&(section[(*bits_processed) >> BITS_TO_BYTES]),(*info_buffer_length));
#ifdef HOME_NETWORK_SCAN
             if((table_id == BAT) || (table_id == NIT))
             {
                 /*check if desc has proper linkage type*/
                 status = ProcessLinkageDescriptor(section, bits_processed,desc_type,info_buffer,info_buffer_length);
             }
             else
#endif
             {
                 status = OK;
             }
             (*bits_processed) = desc_head.end_of_descriptor;
             /* Reset its value so that it can be used later */
             NDS_private_data_specifier=FALSE;
         }
         else
         {
             /* position the pointer to the end of this descriptor */
             (*bits_processed) = desc_head.end_of_descriptor;
         }
     }
     else
     {
         /* If we are here means application is requesting for NDS_PRIVATE_DATA_SPECIFIER_DESCRIPTOR */
         if (desc_head.tag == DT_PRIVATE_DATA_SPECIFIER)
         {
             /*Process the NDS private data specifier descriptor and enable/disable the flag */
             if(NDS_PRIVATE_DATA_SPECIFIER == RetrieveLongFromSection(section, bits_processed))
             {
                 NDS_private_data_specifier = TRUE;
             }
             else
             {
                 NDS_private_data_specifier = FALSE;
             }
         }
         else if ((desc == desc_head.tag) && (NDS_private_data_specifier == TRUE))
         {
             /* If the buffer allocated is less than required then ristrict copy only to supplied buffer */
             if((*info_buffer_length) > desc_head.length)
             {
                 *info_buffer_length = desc_head.length;
             }
             /* Copy the data available onto the output buffer */
             memcpy(info_buffer,&(section[(*bits_processed) >> BITS_TO_BYTES]),(*info_buffer_length));
             status = OK;
             /* Reset its value so that it can be used later */
             NDS_private_data_specifier=FALSE;
         }
         else
         {
             /* We havent got the descritpor so increment it to next descritpor */
             (*bits_processed) = desc_head.end_of_descriptor;
         }
     }
     return status;
 }

/*******************************************************************************
 *
 *  Function Name : DVBSI_GetDescriptorInfo
 *  Description   : This funciton gets the descriptor information of the specified descriptor in the given table
 *
 *  Parameters    : desc - descriptor tag,
 *                  table_id,
 *                  priv_desc - private data speceifier
 *                  desc_input - descriptor input data
                    info_buffer - pointer to info buffer
 *                  info_buffer_length - pointer to buffer length
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DVBSI_GetDescriptorInfo(DESC_TAG desc, TABLE_TYPE table_id, ULONG priv_desc, DESC_INPUT_DATA  desc_input,
                                UBYTE* info_buffer, USHORT *info_buffer_length)
{
    STATUS status = NOT_AVAILABLE;
    DB_ACCESS_CONTROL access = {NULL,NULL,NULL,0,0};
    UBYTE *section = NULL;
    USHORT bits_processed = 0;
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    BOOLEAN desc_found = FALSE;
    EIT_HEADER eit_head;
    EVENT_HEADER event_head;
    BAT_NIT_HEADER bat_nit_head;
    UBYTE descriptor_loop_count = 0;
    USHORT temp_buffer_length = 0;
    TID_EXTENSIONS tid_extensions = {0, 0, 0, EXTENSIONS_NONE};

    /* Copy the value in temporary buffer for future use */
    temp_buffer_length = *info_buffer_length;

    /* CQ750550:
     * The below code is added to cover up application's mistake.
     * desc_input.desc_num must be sent as 1 to get the first descriptor.
     * Application is currently sending zero, while calling for SDT & EIT.
     */
    if ( desc_input.desc_num == 0 )
    {
        desc_input.desc_num = 1;
    }

    /* Currently supports only EIT and SDT, both are XCONN independant */
    switch(table_id)
    {
        case SDT:
        case SDTA:
            status = InitSdtAccess(desc_input.type.service_ref, SDTA,&access,&section);
            if (table_id == SDT && status != OK)
            {
                 status = InitSdtAccess(desc_input.type.service_ref, SDT,&access,&section);
            }
            if (status == OK)
            {
                while(status == OK)
                {
                    bits_processed = 0;

                    /* Extract SDT header */
                    status = ExtractSdtHeader(section,&bits_processed,&sdthead);

                    if(OK == status)
                    {
                        /* Process till the end of the section */
                        while(bits_processed < sdthead.end_of_section)
                        {
                            /* Now extract the service header */
                            (void)ExtractServiceHeader(section, &bits_processed, &service_head);

                            /* Check if its the same service for which we are looking */
                            if(service_head.service_id == desc_input.type.service_ref->service_id)
                            {
                                /* Process till the end of the service */
                                while((bits_processed < service_head.end_of_service) && (TRUE != desc_found))
                                {
                                    /* Restore the value before searching for next descriptor */
                                    *info_buffer_length = temp_buffer_length;

                                    status= SearchDescriptorInfo(section,&bits_processed, desc,priv_desc,
                                                info_buffer,info_buffer_length,0,table_id);

                                    if(status == OK)
                                    { /* CQ750550 */
                                        descriptor_loop_count++;

                                        if(desc_input.desc_num == descriptor_loop_count)
                                        {
                                            desc_found = TRUE;
                                        }
                                    }
                                }

                                /* break out of the section as we found the required service */
                                break;
                            }
                            else
                            {
                                /* position the pointer till the end of the this service */
                                bits_processed = service_head.end_of_service;
                            }
                        }
                    }
                    if (FALSE != desc_found)
                    {
                        /* If we are here means we have found the requested descriptor */
                        /* So, no need to continue with the next section */
                        status = OK;
                        break;
                    }
                    status = LocateNextSection(&access, &section);
                }
                (void)CloseTable(&access);
            }
            break;

        case EIT_PF:
            status = InitEitpfTableAccess(&access, &section, desc_input.type.service_ref, XCONNECTION_INVALID);
            if (status == OK)
            {
                while(status == OK)
                {
                    bits_processed = 0;
                    /* Extract EIT header */
                    status = ExtractEitHeader(section,&bits_processed,&eit_head);

                    if(OK == status)
                    {
                        /* Process till the end of the section */
                        while(bits_processed < eit_head.end_of_section)
                        {
                            /* Now extract the event header */
                            (void)ExtractEventHeader(section, &bits_processed, &event_head);

                            /* Process till the end of the service */
                            while((bits_processed < event_head.end_of_event) && (TRUE != desc_found))
                            {
                                /* Restore the value before searching for next descriptor */
                                *info_buffer_length = temp_buffer_length;

                                status= SearchDescriptorInfo(section,&bits_processed, desc,priv_desc,
                                                 info_buffer,info_buffer_length,0,table_id);
                                if(status == OK)
                                { /* CQ750550 */
                                    descriptor_loop_count++;

                                    if(desc_input.desc_num == descriptor_loop_count)
                                    {
                                        desc_found = TRUE;
                                    }
                                }
                            }

                            /* break out of the section as we found the required service */
                            break;
                        }
                    }
                    if (FALSE != desc_found)
                    {
                        /* If we are here means we have found the requested descriptor */
                        /* So, no need to continue with the next section */
                        status = OK;
                        break;
                    }
                    status = LocateNextSection(&access, &section);
                }
                (void)CloseTable(&access);
            }
            break;

        case BAT:
        case NIT:
            /* locate BAT sub-table based on bouquet id */
            status = InitTableAccess(&access, &section, table_id, desc_input.type.linkage_ref->bat_nit_id,GetCommonXconnectionNumber());
            if (status == OK)
            {
                while(status == OK)
                {
                    bits_processed = 0;
                    status = ExtractBatNitHeader(section, &bits_processed, &bat_nit_head);
                    if(status == OK)
                    {
                        /* find the desc in a section loop */
                        while((bits_processed < bat_nit_head.end_of_section) && (TRUE != desc_found))
                        {
                            /* Restore the value before searching for next descriptor */
                            *info_buffer_length = temp_buffer_length;

                            status = SearchDescriptorInfo(section, &bits_processed, desc, priv_desc,
                                                info_buffer, info_buffer_length,desc_input.type.linkage_ref->linkage_type,table_id);
                            if(status == OK)
                            {
                                descriptor_loop_count++;

                                if(desc_input.desc_num == descriptor_loop_count)
                                {
                                    desc_found = TRUE;
                                }
                            }
                        }
                    }
                    if (FALSE != desc_found)
                    {
                        /* If we are here means we have found the requested descriptor */
                        /* So, no need to continue with the next section */
                        status = OK;
                        break;
                    }
                    status = LocateNextSection(&access, &section);

                    /* If no more sections are available we try next subtable
                       We need to check in all subtables because if application has
                       registered supplementary sections we would be searching them first
                       if not found we should check in NIT actual */

                    if (status != OK)
                    {
                       if(LocateNextSubTable(&access, &tid_extensions) == OK)
                       {
                           /* Locate the first section in the next subtable */
                           status = LocateFirstSection(&access, &section);
                       }
                    }
                }
                (void)CloseTable(&access);
            }
            break;

        case EIT_SCHED:
            break;
        default:
            break;
    }

    return status;
 }

 /*******************************************************************************
  *
  *  Function Name : APIGetDescriptor
  *  Description   : Get the descriptor information in the specified table.
  *
  *  Parameters    :
  *  Changes       : none
  *  Returns       : STATUS
  *
  *  NOTE: Currently this API supports search in only SDT table
  ******************************************************************************/

 STATUS APIGetDescriptor(DESC_TAG desc,TABLE_TYPE table_id,ULONG priv_desc,DESC_INPUT_DATA  desc_input,
                                                                                          UBYTE* info_buffer,USHORT *info_buffer_length)
 {
     STATUS status = PARAMETER_ERROR;

     API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDescriptor", "Called by task %03lu", CORE_GET_TASK_ID));

     switch(table_id)
     {
         case EIT_PF:
#ifndef CORE_DISABLE_DVBSI
         case EIT_SCHED:
#endif /* !CORE_DISABLE_DVBSI */
         case SDT:
         case SDTA:
             /* Check the private desc specifier is correct */
             if((NDS_PRIVATE_DATA_SPECIFIER == priv_desc) ||(0 == priv_desc))
             {
                 /* Check if the desc input parameters are correct */
                 if( (LOCATE_SERVICE_REF == desc_input.tag) || (LOCATE_EVENT_REF == desc_input.tag))
                 {
                     /* Check if the info buffer has been supplied correctly */
                     if( (NULL != (info_buffer)) && (NULL != info_buffer_length) )
                     {
                         status = DVBSI_GetDescriptorInfo(desc,table_id,priv_desc,desc_input,info_buffer,info_buffer_length);
                     }

                 }
             }
             break;

         case BAT:
         case NIT:
            /* Check the private desc specifier is correct */
            if((NDS_PRIVATE_DATA_SPECIFIER == priv_desc) ||(0 == priv_desc))
            {
#ifdef HOME_NETWORK_SCAN
                if(LOCATE_LINKAGE_REF == desc_input.tag)
#endif
                {
                    /* Check if the info buffer has been supplied correctly */
                    if((info_buffer != NULL) && (info_buffer_length != NULL))
                    {
                        status = DVBSI_GetDescriptorInfo(desc,table_id,priv_desc,desc_input,info_buffer,info_buffer_length);
                    }
                }
            }
            break;

         default:
             status = PARAMETER_ERROR;
             break;
     }

     API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDescriptor", "Called by task %03lu Status = 0x%X",CORE_GET_TASK_ID, status));

     return status;
 }

 /*******************************************************************************
 *
 *  Function Name : PseudoChToServiceRef
 *  Description   :
 *
 *  Parameters    : USHORT ch_no,
 *                  SERVICE_REF *service_ref,
 *                  TABLE_TYPE table
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS PseudoChToServiceRef(USHORT ch_no,
                            SERVICE_REF *service_ref,
                            TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    TID_EXTENSIONS  tid_extensions = {0,0,0,EXTENSIONS_NONE};
    /* Both NIT and BAT are common, given xconnection not used */
    if( ( table == BAT) || (table == NIT ))
    {
        status = InitTableAccess(&access, &section, table, 0, XCONNECTION_INVALID ) ;

        if ( status == OK )
        {   /* ulive00755279 */
            while(status == OK)
            {
                status = BatNitPseudoChToServiceRef(section, ch_no, service_ref);

                if ( status == OK )
                {
                    break;
                }

                status = LocateNextSection(&access, &section);

                if (  status == DB_SECTION_UNAVAILABLE )
                {
                    while ( ( status != OK ) &&
                            ( LocateNextSubTable(&access, &tid_extensions )  == OK ) )
                    {
                        status = LocateFirstSection(&access, &section );
                    }
                }
            }

            CloseTable(&access);
        }
    }
    else if(table == SDT)
    {
        status = OpenTable(&access, SDTA, SDT_TIMEOUT,XCONNECTION_INVALID);
        /* if not found in SDTA try in SDT */
        if( status != OK)
        {
            status = OpenTable(&access, SDT, SDT_TIMEOUT,XCONNECTION_INVALID);
        }
        if(status == OK)
        {
          if (LocateSubTable(&access, &tid_extensions) == OK)
          {
              do
              {
                  if (LocateFirstSection(&access, &section)==OK)
                  {
                      do
                      {
                          status = SdtPseudoChToServiceRef(section, ch_no, service_ref);
                      }while((status != OK) && (LocateNextSection(&access, &section) == OK));
                  }
              }while((status != OK) && (LocateNextSubTable(&access, &tid_extensions) == OK));
          }
          CloseTable(&access);
        }
    }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractDescriptorHeader
 *  Description   :
 *
 *  Parameters    : UBYTE *section,
 *                  USHORT *bits_processed,
 *                  DESCRIPTOR_HEAD *desc
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void ExtractDescriptorHeader(UBYTE *section,
                             USHORT *bits_processed,
                             DESCRIPTOR_HEAD *desc)
{
    desc->tag = RetrieveByteFromSection(section, bits_processed);
    desc->length = RetrieveByteFromSection(section, bits_processed);
    desc->end_of_descriptor = bits_processed[0] + (desc->length * BITS_IN_BYTE);
}

#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
/*******************************************************************************
 *
 *  Function Name : ExtractCueDescriptorHeader
 *  Description   : Function to parse the section data and get the cue desc
 *
 *  Parameters    : UBYTE *section  - Section Buffer
 *                  USHORT *bits_processed  - Bits processed in the section
 *                  CUE_DESCRIPTOR_HEAD *desc - Cue Desc Header
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void ExtractCueDescriptorHeader(UBYTE *section,
                             USHORT *bits_processed,
                             CUE_DESCRIPTOR_HEAD *cue_desc)
{
    cue_desc->tag = RetrieveByteFromSection(section, bits_processed);
    cue_desc->length = RetrieveByteFromSection(section, bits_processed);
    cue_desc->cue_stream_type = RetrieveByteFromSection(section, bits_processed);
    cue_desc->end_of_descriptor = bits_processed[0] + ((cue_desc->length - 1) * BITS_IN_BYTE);
}
#endif /* ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */

/*******************************************************************************
 *
 *  Function Name : TextLanguageMatch
 *  Description   :
 *
 *  Parameters    : ULONG isolang
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE TextLanguageMatch(ULONG isolang)
{
  UBYTE match;

  /*CQ 1120227*/
  BinaryToLower(&isolang);

  /* I Think need to check logic */
  if(g_preferred_storage.language == 0)
  {
    if(g_preferred_storage.default_language == 0)
    {
      match = ENQ_PREFERRED_LANGUAGE;
    }
    else if(g_preferred_storage.default_language == isolang)
    {
      match = ENQ_PREFERRED_LANGUAGE;
    }
    else
    {
      match = ENQ_DEFAULT_LANGUAGE;
    }
  }
  else
  {
    if(g_preferred_storage.default_language == 0)
    {
      if((g_preferred_storage.language == isolang) ||
         (isAlternateLanguageMatched(g_preferred_storage.language,isolang) == TRUE))
      {
        match = ENQ_PREFERRED_LANGUAGE;
      }
      else
      {
        match = ENQ_NO_MATCH;
      }
    }
    else
    {
      if((g_preferred_storage.language == isolang) ||
         (isAlternateLanguageMatched(g_preferred_storage.language,isolang) == TRUE))
      {
        match = ENQ_PREFERRED_LANGUAGE;
      }
      else if(g_preferred_storage.default_language == isolang)
      {
        match = ENQ_DEFAULT_LANGUAGE;
      }
      else
      {
        match = ENQ_MATCH_LANGUAGE;
      }
    }
  }
  return(match);
}

/*******************************************************************************
 *
 *  Function Name : APISetSiLang
 *  Description   :
 *
 *  Parameters    : ISO639 language
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetSiLang(ISO639 language)
{
    STATUS status = OK;
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSiLang", "Called by task %03lu", CORE_GET_TASK_ID));

    g_preferred_storage.language = ((language.lang[0] * (ULONG)SHORT_OFFSET) +
                                    (language.lang[1] * (ULONG)BYTE_OFFSET) +
                                     language.lang[2]);
/* CQ1266623 */
#ifdef ENABLE_CAL_SUPPORT
    Cal_SetPreferedLang(&language);
#endif /* ENABLE_CAL_SUPPORT */

#ifdef ENABLE_FEATURE_VOD_PHASE3
    API_MDM_SetSiLang(&language);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

#ifdef AZ_MODULE
  status = ADAMInformLanguageChanged (g_preferred_storage.language);
#endif /* AZ_MODULE */

#ifdef PPV_MULTIOFFER_SUPPORT
    MOControl_InformLanguageChanged();
#endif

#ifdef ENABLE_EMD_SUPPORT
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_SI_LANGUAGE, (void *)&language);
#endif

#ifdef ENABLE_FEATURE_IBSI_RMD
      IBSI_RMD_API_SetPrefferedSiLang(language.lang);
#endif

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSiLang", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APISetAlternateLangCode
 *  Description   :
 *
 *  Parameters    : ALTERNATE_LANG_CODES * alt_lang_codes
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APISetAlternateLangCode(ALTERNATE_LANG_CODES *alt_lang_codes)
{
     STATUS status = ILLEGAL_PARAMETER;
     UBYTE loop_index;
     f_no_of_langs_regstrd = 0;

     API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAlternateLangCode", "Called by task %03lu", CORE_GET_TASK_ID));

     if(( NULL != alt_lang_codes ) && ( NULL != alt_lang_codes->actual_lang_code ) &&
       ( NULL != alt_lang_codes->alter_lang_code ) && ( MAX_LANG_CODES >= alt_lang_codes->no_of_lang_codes ) )
     {
         status = OK;
         f_no_of_langs_regstrd = alt_lang_codes->no_of_lang_codes;
         for(loop_index = 0; loop_index < alt_lang_codes->no_of_lang_codes; loop_index++)
         {
             f_actuallangcodes[loop_index] = ( ( alt_lang_codes->actual_lang_code[loop_index].lang[0] * (ULONG)SHORT_OFFSET ) +
                                               ( alt_lang_codes->actual_lang_code[loop_index].lang[1] * (ULONG)BYTE_OFFSET ) +
                                               ( alt_lang_codes->actual_lang_code[loop_index].lang[2] ) );

             f_alternatelangcodes[loop_index] = ( ( alt_lang_codes->alter_lang_code[loop_index].lang[0] * (ULONG)SHORT_OFFSET ) +
                                                  ( alt_lang_codes->alter_lang_code[loop_index].lang[1] * (ULONG)BYTE_OFFSET ) +
                                                  ( alt_lang_codes->alter_lang_code[loop_index].lang[2] ) );
         }
     }

     API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAlternateLangCode", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

     return(status);
}

/*******************************************************************************
 *
 *  Function Name : APISetSiDefaultLang
 *  Description   :
 *
 *  Parameters    : ISO639 language
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetSiDefaultLang(ISO639 language)
{
  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSiDefaultLang", "Called by task %03lu", CORE_GET_TASK_ID));

  g_preferred_storage.default_language = ((language.lang[0] * 65536) +
                                          (language.lang[1] * 256) +
                                           language.lang[2]);
  /* CQ1266623 */
#ifdef ENABLE_CAL_SUPPORT
  Cal_SetPreferedLang(&language);
#endif /* ENABLE_CAL_SUPPORT */

#ifdef ENABLE_FEATURE_IBSI_RMD
    IBSI_RMD_API_SetDefaultSiLang(language.lang);
#endif

#ifdef ENABLE_MHSI_SUPPORT
    MHSI_API_SetDefaultSiLang(language.lang);
#endif /* ENABLE_MHSI_SUPPORT */

#ifdef AZ_MODULE
    /* Currently we support AZ only for english. This is done in APISetSiLang.
     * So the below call is not required (because the def lang may be non english
     * and is not supported anyway )
     */
  /* status = ADAMInformLanguageChanged (g_preferred_storage.default_language); */
#endif /* AZ_MODULE */
  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSiDefaultLang", "Called by task %03lu - Exiting", CORE_GET_TASK_ID));

  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : APISetSiCountryCode
 *  Description   :
 *
 *  Parameters    : COUNTRY_CODE country
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetSiCountryCode(COUNTRY_CODE country)
{
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSiCountryCode", "Called by task %03lu",  CORE_GET_TASK_ID));

    g_preferred_storage.country = ((country.country[0] * 65536) +
                                   (country.country[1] * 256) +
                                    country.country[2]);


    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSiCountryCode", "Called by task %03lu", CORE_GET_TASK_ID));

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : InitTableAccess
 *  Description   : Lock table of given xconnection and give pointer to the
 *                  first section.
 *
 *  Parameters    : DB_ACCESS_CONTROL *access,
 *                  UBYTE **section,
 *                  TABLE_TYPE table,
 *                  USHORT extension,
 *                  XCONNECTION xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS InitTableAccess(DB_ACCESS_CONTROL *access,
                       UBYTE **section,
                       TABLE_TYPE table,
                       USHORT extension,
                       XCONNECTION xconnection)
{
  STATUS status;
  TID_EXTENSIONS tid_extensions;
  USHORT timeout;

  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

  switch(table)
  {
    case PMT:
      /* temp fix until agrrement over bouquet id */
      if(extension != UNUSED_EXTENSION)
      {
        tid_extensions.table_id_extension_1 = extension;
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
      }
      timeout = PMT_TIMEOUT;
      break;
    case PAT:
      timeout = PAT_TIMEOUT;
      break;
    case CAT:
      timeout = CAT_TIMEOUT;
      break;
    case NIT:
      if(extension != UNUSED_EXTENSION)
      {
        tid_extensions.table_id_extension_1 = extension;
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
      }
      timeout = NIT_TIMEOUT;
      break;
    case SDT:
      timeout = SDT_TIMEOUT;
      break;
    case BAT:
      /* temp fix until agrrement over bouquet id */
      if(extension != UNUSED_EXTENSION)
      {
        tid_extensions.table_id_extension_1 = extension;
        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
      }
      timeout = BAT_TIMEOUT;
      break;
    case TDT:
      timeout = TDT_TIMEOUT;
      break;
    case TOT:
      timeout = TOT_TIMEOUT;
      break;
    case PDT:
      timeout = PDT_TIMEOUT;
      break;
#ifdef ENABLE_ATSC_SUPPORT
    case TVCT:
      timeout = TVCT_TIMEOUT;
      break;
#endif
    default:
      /* this should be an exception case that is never reached */
      timeout = 1;
      break;
  }

  status = OpenTable(access, table, timeout, xconnection);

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
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetTableVersion
 *  Description   : This API returns the version of the given table that is cached
 *                  in Core.
 *
 *  Parameters    : TABLE_TYPE table_type : table type whose version is required.
 *                  TABLE_PARAMS          : pointer to the union which gives the details of the table
 *                                          The value of the union is dependent on the table type.
 *                  UBYTE* version_number: this variable is assigned the actual version
 *                                         number for a successful call
 *  Changes       : UBYTE* version_number : call by reference parameter. will have the version number for a successful call.
 *  Returns       : OK                    : Successful Call.
 *                  ERROR                 : Unsuccessful Call.
 *                  PARAMETER_ERROR       : for invalid parameters
 *                  FEATURE_NOT_SUPPORTED : if feature is not supported for given table type.
 *                  DATA_NOT_AVAILABLE    :if the data is not available and all parameters are correct.
 *
 ******************************************************************************/
STATUS APIGetTableVersion(const TABLE_TYPE table_type,TABLE_PARAMS *table_params,
                                 UBYTE *version_number, XCONNECTION xconn)
{
   STATUS status;

   API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTableVersion", "Called by task %03lu",  CORE_GET_TASK_ID));

   status = GetTableVersion(table_type, table_params, version_number, xconn);

   if ( (status != OK) && (status != PARAMETER_ERROR) && (status != FEATURE_NOT_SUPPORTED))
   {
       ((status == DB_TABLE_INVALID) ? (status = PARAMETER_ERROR) : (status = DATA_NOT_AVAILABLE));
       *version_number = 0xFF;
   }
   if (status != OK)
   {
       *version_number = 0xFF;
   }

   API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTableVersion", "Called by task %03lu  Status = 0x%X", CORE_GET_TASK_ID, status));

   return (status);
}


#ifdef PPV_MULTIOFFER_TEST_DUMP

void Displayppvinfo(USHORT display_count, PPV_MULTIOFFER_INFO *test_ppv_multioffer_info)
{
   USHORT loop_count;
   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Displayppvinfo","Display Count[%d]",display_count));
   for (loop_count = 0; loop_count < display_count; ++loop_count)
   {
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Displayppvinfo","OfferID[%d] Program Flag[%d]", test_ppv_multioffer_info[loop_count].offer_id,
                  test_ppv_multioffer_info[loop_count].program_package_flag));
   }

}

void MultiOfferTestRoutine(void)
{
      DVB_EVENT_REF test_dvb_event_ref;
      USHORT test_num_of_offers;
      PPV_MULTIOFFER_INFO test_ppv_multioffer_info[10];
      PPV_MULTIOFFER_INFO pkg_test_ppv_multioffer_info[10];
      USHORT ppv_test_toutine_count;
      USHORT event_id_array[5] =   {
                                   33,
                                   563,
                                   };
      USHORT service_id_array[5] = {
                                   0x051a,
                                   0x051b,
                                   };
      USHORT event_count;
      USHORT test_offer_id = 0;
      STATUS status;
      USHORT test_i, test_j, package_offer_index = 0, number_of_program_offers = 0;
      USHORT num_offers_retrieved;
      for (ppv_test_toutine_count = 0; ppv_test_toutine_count < 1; ++ppv_test_toutine_count )
      {
         for(event_count =0; event_count < 2; ++event_count)
         {
            test_dvb_event_ref.event_id = event_id_array[event_count];
            test_dvb_event_ref.service_id = service_id_array[event_count];
            test_dvb_event_ref.transport_stream_id = 0x0003;
            test_dvb_event_ref.original_network_id = 0x0056;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","For EVENT ID[%d] ****************", test_dvb_event_ref.event_id));
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","APIGetNumberOfOffers ****************"));
            status = APIGetNumberOfOffers(&test_dvb_event_ref, &test_num_of_offers);
            if ( status == OK )
            {
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","APIGetNumberOfOffers Number of offers: %d", test_num_of_offers));
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine"," "));
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","APIGetOffers ****************"));
               status = APIGetOffers ( &test_dvb_event_ref, &test_num_of_offers, test_ppv_multioffer_info );
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","APIGetOffers Number of offers: %d", test_num_of_offers));
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine"," "));
               if ( status == OK )
               {
                  for(test_i = 0; test_i < test_num_of_offers; ++test_i )
                  {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","Program Offer ID [%d] Flag[%d] Price[%s] PriceLength[%d] NumItems[%d] Offer Name[%d %s], Ref [%d %s] CA Ref[%d %s]",
                                                                                test_ppv_multioffer_info[test_i].offer_id,
                                                                                test_ppv_multioffer_info[test_i].program_package_flag,
                                                                                test_ppv_multioffer_info[test_i].offer_price,
                                                                                test_ppv_multioffer_info[test_i].offer_price_length,
                                                                                test_ppv_multioffer_info[test_i].NumOfItemsInThisOffer,
                                                                                test_ppv_multioffer_info[test_i].offer_name[0],
                                                                                &test_ppv_multioffer_info[test_i].offer_name[1],
                                                                                test_ppv_multioffer_info[test_i].offer_reference[0],
                                                                                &test_ppv_multioffer_info[test_i].offer_reference[1],
                                                                                test_ppv_multioffer_info[test_i].ca_offer_reference[0],
                                                                                &test_ppv_multioffer_info[test_i].ca_offer_reference[1]));

                     if ( test_ppv_multioffer_info[test_i].program_package_flag == PACKAGE_OFFER )
                     {
                        package_offer_index = test_ppv_multioffer_info[test_i].offer_id;
                        number_of_program_offers =  test_ppv_multioffer_info[test_i].NumOfItemsInThisOffer;
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine"," "));
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","APIGetProgramOffersInPackage Index [%d] NumOfItemsInThisOffer[%d]", package_offer_index, number_of_program_offers ));
                        status = APIGetProgramOffersInPackage (package_offer_index, &number_of_program_offers, pkg_test_ppv_multioffer_info );
                        for(test_j = 0; test_j < number_of_program_offers; test_j++)
                        {
                          CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","Package Offer ID [%d] Flag[%d] Price[%s] PriceLength[%d] NumItems[%d] Offer Name[ %d %s], Ref [%d %s] CA Ref[%d %s]",
                                                                                      pkg_test_ppv_multioffer_info[test_j].offer_id,
                                                                                      pkg_test_ppv_multioffer_info[test_j].program_package_flag,
                                                                                      pkg_test_ppv_multioffer_info[test_j].offer_price,
                                                                                      test_ppv_multioffer_info[test_j].offer_price_length,
                                                                                      pkg_test_ppv_multioffer_info[test_j].NumOfItemsInThisOffer,
                                                                                      pkg_test_ppv_multioffer_info[test_j].offer_name[0],
                                                                                      &pkg_test_ppv_multioffer_info[test_j].offer_name[1],
                                                                                      pkg_test_ppv_multioffer_info[test_j].offer_reference[0],
                                                                                      &pkg_test_ppv_multioffer_info[test_j].offer_reference[1],
                                                                                      pkg_test_ppv_multioffer_info[test_j].ca_offer_reference[0],
                                                                                      &pkg_test_ppv_multioffer_info[test_j].ca_offer_reference[1] ));
                        }
                     }
                  }
               }
            }
         }
      }
      num_offers_retrieved = 10;
      APIGetProgramOffers(3, 0, 0, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      num_offers_retrieved = 10;
      APIGetProgramOffers(3, 1, 0, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      num_offers_retrieved = 10;
      APIGetProgramOffers(2, 1, 0, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      num_offers_retrieved = 10;
      APIGetProgramOffers(3, 5, 0, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      num_offers_retrieved = 10;
      APIGetProgramOffers(100, 0, 0, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      num_offers_retrieved = 2;
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","Calling APIGetPackageOffers<<<<<<<<<"));
      APIGetPackageOffers(17, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","Calling APIGetPackageOffers<<<<<<<<<"));
      num_offers_retrieved = 2;
      APIGetPackageOffers(297, &num_offers_retrieved, test_ppv_multioffer_info);
      Displayppvinfo(num_offers_retrieved, test_ppv_multioffer_info);
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","Calling MOEvent_RetreiveOfferIndex in test routine <<<<"));
      {
         DVB_EVENT_REF   new_dvb_event_ref = {33, 0x51a, 0x0003, 0x0056};
         MOEvent_RetreiveOfferIndex(&new_dvb_event_ref, &test_offer_id);
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MultiOfferTestRoutine","Base Offer ID:[%d]", test_offer_id));
      }
}
#endif /* PPV_MULTIOFFER_TEST_DUMP */

/*******************************************************************************
*
*  Function Name : isAlternateLanguageMatched(ULONG preflang, ULONG isolang)
*  Description   :  The function loops through searching for the f_actuallangcodes[]
*                   array for matching the value of 'preflang' parameter.
*                   in the event the match is found checks the the corresponding
*                   alternate language code stored in f_alternatelangcodes[]
*                   array with 'isolang' parameter(the language code available in the stream)
*                   If the 'preflang' does not match with the actual lang codes, checks if
*                   'preflang' matches with the alternatelang codes, if match found checks the
*                   isolang with actuallang codes.
*                 . In the event of match in either condition, returns
*                   TRUE else returns FALSE. Returning a TRUE indicates setting alternate
*                   language code or actual lang code for Audio, Subtitle, Teletext and SI.

*  Parameters    : ULONG preflang
*                  ULONG isolang
*
*  Returns       : BOOLEAN TRUE / FALSE
*
******************************************************************************/
BOOLEAN isAlternateLanguageMatched(ULONG preflang, ULONG isolang)
{
    UBYTE    loop_index;
    BOOLEAN  language_matched = FALSE;
    for(loop_index = 0; loop_index < f_no_of_langs_regstrd; loop_index++)
    {
        if(f_actuallangcodes[loop_index] == preflang)
        {
            if(f_alternatelangcodes[loop_index] == isolang)
            {
                language_matched = TRUE;
                break;
            }
        }
        else if (f_alternatelangcodes[loop_index] == preflang)
        {
            if(f_actuallangcodes[loop_index] == isolang)
            {
                language_matched = TRUE;
                break;
            }
        }
    }
    return(language_matched);
}
#ifdef EITSC_FLASH_STORAGE
ULONG GetPreferredStorageLanguage( void )
{
   return(g_preferred_storage.language);
}
#endif

 /*******************************************************************************
  *
  *  Function Name : APIGetLinkageDescriptorEx
  *
  *  Description   : Gets multiple linkage descriptor information if available
  *                   from the specified index in the specified table.
  *
  *  Parameters    : Input : LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info
  *                  Input : USHORT start_index
  *                  I/O   : USHORT *num_linkage_desc_info
  *                  Output:LINKAGE_DESC_INFO *linkage_desc_info
  *
  *  Changes       : none
  *  Returns       : STATUS
  *
  *  NOTE: Currently this API supports search in only NIT & BAT table
  ******************************************************************************/

/* The below api is an extension of the existing api APIGetNITLinkageDescriptor,
    and the projects using APIGetNITLinkageDescriptor can start using this new api
     and thereafter APIGetNITLinkageDescriptor api can be deprecated */
STATUS APIGetLinkageDescriptorEx(
                                  LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info,
                                  USHORT start_index,
                                  USHORT *num_linkage_desc_info,
                                  LINKAGE_DESC_INFO *linkage_desc_info)
{
    STATUS status = ILLEGAL_PARAMETER;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetLinkageDescriptorEx", "Entry"));

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLinkageDescriptorEx", "Called by task %03lu", CORE_GET_TASK_ID));

    if((linkage_desc_req_info != NULL) && (linkage_desc_info != NULL) && (num_linkage_desc_info != NULL))
    {
        switch(linkage_desc_req_info->table_type)
        {
             case NIT:
                   status = GetLinkageDescriptorEx(linkage_desc_req_info->table_type,
                                linkage_desc_req_info->si_request_info.network_id,
                                        linkage_desc_req_info->linkage_type,
                                        start_index,
                                        num_linkage_desc_info,
                                        linkage_desc_info);
                   break;
             case BAT:
                   status = GetLinkageDescriptorEx(linkage_desc_req_info->table_type,
                                linkage_desc_req_info->si_request_info.bouquet_id,
                                        linkage_desc_req_info->linkage_type,
                                        start_index,
                                        num_linkage_desc_info,
                                        linkage_desc_info);
                   break;
             case SDT:
             case SDTA:
                  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLinkageDescriptorEx",
				    " GetSDTLinkageDescriptorEx: the Serive ID for which Linkage Ref Required is %d",
				    linkage_desc_req_info->si_request_info.service.service_id));


                 status =  GetSDTLinkageDescriptorEx(linkage_desc_req_info->si_request_info.service,
				   		   linkage_desc_req_info->linkage_type,
				   		   linkage_desc_info->private_data_buffer,
				   		   &(linkage_desc_info->private_data_len),
				   		   &(linkage_desc_info->linkage_service));
                 API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLinkageDescriptorEx",
				    "GetSDTLinkageDescriptorEx: the Linkage Reference Serive ID is %d",
				    linkage_desc_info->linkage_service.service_id));

                 break;
             case EIT_PF:
                 API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLinkageDescriptorEx", "Case is EIT"));

		   status = GetEITPFLinkageDescriptorEx(&(linkage_desc_req_info->si_request_info.event_ref), linkage_desc_info);
                 API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetLinkageDescriptorEx",
			        "After GetEITPFLinkageDescriptorEx:   the Serive ID is %d",linkage_desc_info->linkage_service.service_id));
                 break;

             default:
                   break;
        }

        status = Cal_GetLinkageDescriptor(status,
                                          linkage_desc_req_info->linkage_type,
                                          num_linkage_desc_info,
                                          linkage_desc_info);
    }
    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetLinkageDescriptorEx", "Status = 0x%X", status));

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetLinkageDescriptorEx", "Exit status 0x%x", status));

    return status;
}

/****************************************************************************
*
*  Function Name : Cal_GetLinkageDescriptor
*  Description   : Gets linkage descriptor from CAL
*  Parameters    : [In]     status
*                  [In]     UBYTE linkage_type
*                  [In/Out] USHORT *num_linkage_desc_info
*                  [Out]    LINKAGE_DESC_INFO *linkage_desc_info
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS Cal_GetLinkageDescriptor(STATUS status,
                                       UBYTE linkage_type,
                                       USHORT *num_linkage_desc_info,
                                       LINKAGE_DESC_INFO *linkage_desc_info)
{
    STATUS ret_status = status;

    REGION_INFO_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_GetLinkageDescriptor","linkage_type 0x%x", linkage_type));

#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    if((OK != status)&&
       (STATUS_MORE_DATA_AVAILABLE != status))
    {
        ret_status = Cal_GetRelatedServiceInfo(linkage_type,
                                               num_linkage_desc_info,
                                               linkage_desc_info);
    }
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    REGION_INFO_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_GetLinkageDescriptor","ret_status 0x%x", ret_status));

    return ret_status;
}

 /*******************************************************************************
  *
  *  Function Name : GetLinkageDescriptorEx
  *  Description   : Gets multiple linkage descriptor information if available
  *                   from the specified index from NIT/BAT table based on
  *                   network_id/bouquet_id.
  *
  *  Parameters    : Input : LINKAGE_DESC_REQUEST_INFO *linkage_desc_req_info
  *                  Input : USHORT start_index
  *                  I/O   : USHORT *num_linkage_desc_info
  *                  Output:LINKAGE_DESC_INFO *linkage_desc_info
  *
  *  Changes       : none
  *  Returns       : STATUS
  *
  *  NOTE: this API supports search in only NIT & BAT table
  ******************************************************************************/

STATUS GetLinkageDescriptorEx( TABLE_TYPE table_type,
                               USHORT       nit_bat_id,
                               UBYTE        linkage_type,
                               USHORT start_index,
                               USHORT *num_linkage_desc_info,
                               LINKAGE_DESC_INFO *linkage_desc_info)
{
    TID_EXTENSIONS tid_extensions = {0, 0, 0, EXTENSIONS_NONE};
    DB_ACCESS_CONTROL access = {0};
    STATUS status = ERROR;
    STATUS return_status = ERROR;
    USHORT linkage_index = 0;
    USHORT max_num_of_linkage_desc = *num_linkage_desc_info;
    UBYTE *section = NULL;

    /*********         NEED TO SET THE tid_extensions      *************/

    if(nit_bat_id != UNUSED_EXTENSION)
    {
      tid_extensions.table_id_extension_1 = nit_bat_id;
      tid_extensions.sub_table_id_mask = EXTENSIONS_1;
    }

    *num_linkage_desc_info = 0;

    /* locate NIT sub-table based on network id */
    if(InitTableAccess(&access, &section, table_type, nit_bat_id, GetCommonXconnectionNumber()) == OK)
    {
        do
        {
            if (LocateFirstSection(&access, &section) == OK)
            {
                do
                {
                    status = ProcessBATNITLinkageDescriptorEx(section, linkage_type, start_index,
                                                              &linkage_index, max_num_of_linkage_desc,
                                                              num_linkage_desc_info,
                                                              &linkage_desc_info);
                    if((status == OK)||(status == STATUS_MORE_DATA_AVAILABLE))
                    {
                         return_status = status;
                    }

                }while((status != STATUS_MORE_DATA_AVAILABLE)
                   && (LocateNextSection(&access, &section) == OK));
            }
        }while((status != STATUS_MORE_DATA_AVAILABLE)
           && (LocateNextSubTable(&access, &tid_extensions) == OK));

        CloseTable(&access);
    }

    return (return_status);
}

#ifdef ENABLE_MHSI_SUPPORT
void GetLanguagesSetByApplication(char *language_data)
{
    ISO639 language;
    UBYTE lang_index = 0;

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetLanguagesSetByApplication",
              "language_data 0x%X", language_data));

    if(language_data != NULL)
    {
        if(g_preferred_storage.language != 0)
        {
            BinaryToIso639(g_preferred_storage.language, &language);
            strncpy(language_data, (char *)&(language.lang), 3);
            lang_index += 3;
        }
        if(g_preferred_storage.default_language != 0)
        {
            BinaryToIso639(g_preferred_storage.default_language, &language);
            strncpy(&language_data[lang_index], (char *)&(language.lang), 3);
            lang_index += 3;
        }
        language_data[lang_index] = '\0';
    }

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetLanguagesSetByApplication",
              "language_data %s pref_lang %u def_lang %u lang_index %d",
              language_data,
              g_preferred_storage.language,
              g_preferred_storage.default_language,
              lang_index));
}
#endif /* CORE_DISABLE_DVBSI */
 /*******************************************************************************
  *
  *  Function Name : SearchComponentDescriptorInfo
  *  Description   : This function extracts the descriptor & if it matches,
  *                  DT_COMPONENT, it will copy the data to the buffer. Else,
  *                  it will just update the params for next use.
  *
  *  Parameters    :
  *  Changes       : info_buffer, info_buffer_length, bits_processed
  *  Returns       : OK, NOT_OK.
  *
  ******************************************************************************/
static STATUS SearchComponentDescriptorInfo( UBYTE *section,
                                             USHORT *bits_processed,
                                             UBYTE component_tag,
                                             UBYTE* info_buffer,
                                             USHORT *info_buffer_length)
{
    DESCRIPTOR_HEAD desc_head;
    STATUS status = NOT_OK;
    USHORT bytes_proc;

    /* Extract the descriptor one by one */
    ExtractDescriptorHeader(section, bits_processed, &desc_head);

    /* We have the required descriptor, now copy the descriptor information */
    if(DT_COMPONENT == desc_head.tag)
    {
        bytes_proc = ( (*bits_processed) >> BITS_TO_BYTES );
        bytes_proc += 2; /* Skipping stream content & component type to read component tag.
                          * Refer to DVB 300468 document for the DT_COMPONENT desc. */

        if(section[bytes_proc] == component_tag)
        {
            /* If the buffer allocated is less than required then restrict copy only to supplied buffer */
            if((*info_buffer_length) > desc_head.length)
            {
                *info_buffer_length = desc_head.length;
            }
            /* Copy the data available onto the output buffer */
            memcpy(info_buffer,&(section[ ( bytes_proc - 2 )] ),(*info_buffer_length));
            status = OK;
        }
    }

    (*bits_processed) = desc_head.end_of_descriptor;

    return status;
}

/*******************************************************************************
  *
  *  Function Name : ProcessComponentTagInSection
  *  Description   : This function parses the given section & searches for the
  *                  component descriptor identifier with for the given
  *                  component tag. If found, corresponding data will be copied
  *                  to the buffer allocated.
  *  Parameters    :
  *  Changes       : info_buffer, info_buffer_length
  *  Returns       : OK, NOT_OK.
  *
  ******************************************************************************/
static STATUS ProcessComponentTagInSection( UBYTE* section,
                                            COMPONENT_DESC_DATA *desc_input_data,
                                            void *info_buffer,
                                            USHORT *info_buffer_length )
{
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    EIT_HEADER eit_head;
    EVENT_HEADER event_head;

    if ( OK == ExtractEitHeader( section,&bits_processed,&eit_head ) )
    {
        /* Process till the end of the section */
        while ( ( bits_processed < eit_head.end_of_section ) &&
                ( status == NOT_OK ) )
        {
            /* Now extract the event header */
            if ( ( ExtractEventHeader(section, &bits_processed, &event_head ) == OK ) &&
                 ( ( desc_input_data->event_ref.event_id == event_head.event_id ) ||
                   ( desc_input_data->event_ref.event_id == 0 ) )
               ) /* Event id passed by Application will be zero for playback xconnection. */
            {
                /* Process till the end of the service */
                while ( ( bits_processed < event_head.end_of_event ) &&
                        ( status == NOT_OK ) )
                {
                    status = SearchComponentDescriptorInfo( section,
                                                            &bits_processed,
                                                            (UBYTE)desc_input_data->component_tag,
                                                            (UBYTE*)info_buffer,
                                                            info_buffer_length);
                }
            }
            bits_processed = event_head.end_of_event;
        }
    }

    return ( status );
}

 /*******************************************************************************
  *
  *  Function Name : GetComponentDescriptorInfo
  *  Description   : This function tries to find DT_COMPONENT descriptor tag
  *                  in EIT-PF table for the given service.
  *
  *  Parameters    :
  *  Changes       : info_buffer, info_buffer_length
  *  Returns       : OK, NOT_OK.
  *
  ******************************************************************************/
static STATUS GetComponentDescriptorInfo( XCONNECTION xconnection,
                                          TABLE_TYPE table_type,
                                          COMPONENT_DESC_DATA *desc_input_data,
                                          void *info_buffer,
                                          USHORT *info_buffer_length)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    XCONNTYPE xconntype;
    SERVICE_REF service_ref;

    service_ref.service_id          = desc_input_data->event_ref.service_id;
    service_ref.transport_stream_id = desc_input_data->event_ref.transport_stream_id;
    service_ref.original_network_id = desc_input_data->event_ref.original_network_id;

    if ( ( table_type == EIT_PF ) &&
         ( XCGetXconnType( xconnection, &xconntype ) == OK ) )
    {
        EIT_PF_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetComponentDescriptorInfo",
                     "xconntype:%d", xconntype ));

        switch( xconntype )
        {
            case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            case XCONNTYPE_PLAYBACK:
                if ( ( status = LockPlaybackEitPf( xconnection, &section ) ) == OK )
                {
                    status = ProcessComponentTagInSection( section, desc_input_data,
                                                           info_buffer, info_buffer_length );
                    (void)UnlockPlaybackEitPf( xconnection );
                }
                break;

            case XCONNTYPE_LIVE_VIEWING:
            case XCONNTYPE_SCHEDULED_RECORD:
            {
                if ( ( status = InitEitpfTableAccess( &access,
                                                      &section,
                                                      &service_ref,
                                                      XCONNECTION_INVALID ) ) == OK )
                {
                    while(status == OK)
                    {
                        status = NOT_OK;

                        if ( ( status = ProcessComponentTagInSection( section, desc_input_data,
                                                                      info_buffer,
                                                                      info_buffer_length ) ) == OK )
                        {
                            /* If we are here means we have found the requested descriptor */
                            /* So, no need to continue with the next section */
                            break;
                        }

                        status = LocateNextSection(&access, &section);
                    }

                    (void)CloseTable(&access);
                }
            }
                break;

            default:
                break;
        }
    }

    EIT_PF_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetComponentDescriptorInfo",
                     "Exit Status:%d", status ));

    return ( status );
}

/****************************************************************************
 *
 *  Function Name : APIGetComponentDescriptor
 *
 ******************************************************************************/
/*!
 *  \brief              This function extracts the component descriptor based
                        on the component tag provided by Application
 *  \param[in]          xconnection           The xconnection associated with the
 *                                            specified service.
 *  \param[in]          table_type            Table to extract the information
 *  \param[in]          desc_input_data       The information needed to locate a
 *                                            particular descriptor in a section
 *  \param[out]         info_buffer           The buffer where the output
 *                                            information is stored
 *  \param[in,out]     info_buffer_length     The length of the input buffer
 *                                            passed to this API. Returns the number
 *                                            of bytes copied on to the output
 *  \return                STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetComponentDescriptor( XCONNECTION xconnection,
                                  TABLE_TYPE table_type, COMPONENT_DESC_DATA *desc_input_data,
                                  void *info_buffer, USHORT *info_buffer_length)
{
    STATUS status = ILLEGAL_PARAMETER;

    if ( ( NULL != desc_input_data ) &&
         ( NULL != info_buffer ) &&
         ( NULL != info_buffer_length ) &&
         ( *info_buffer_length > 0 ) &&
         ( table_type == EIT_PF ) )
    {
        API_DVBSI_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetComponentDescriptor",
                        "xconn:%d; [%d %d %d %d]; tag:%d", xconnection,
                        desc_input_data->event_ref.event_id,
                        desc_input_data->event_ref.service_id,
                        desc_input_data->event_ref.transport_stream_id,
                        desc_input_data->event_ref.original_network_id,
                        desc_input_data->component_tag ));

        status = GetComponentDescriptorInfo( xconnection, table_type,
                                             desc_input_data,
                                             info_buffer, info_buffer_length);
        if(status != OK)
        {
            status = ERROR;
            *info_buffer_length = 0;
        }
    }
    else
    {
        API_DVBSI_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetComponentDescriptor", "Invalid Params" ));
    }

    API_DVBSI_DBG(( CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetComponentDescriptor", "Exit Status:%d", status ));

    return ( status );
}

/****************************************************************************
 *
 *  Function Name : APIGetCurrentStreamInfo
 *
 ******************************************************************************/
/*!
 *  \brief              This function extracts the user private data based
                        on the component type provided by Application
 *  \param[in]          xconnection           The xconnection associated with the
 *                                            specified service.
 *  \param[in]          table_type            Table to extract the information
 *  \param[in]          desc_input_data       Data containing component type
  * and other fileds reaquired for retrieving the Private data

 *  \param[out]         info_buffer           The buffer where the output
 *                                            information is stored
 *  \param[in,out]     info_buffer_length     The length of the input buffer
 *                                            passed to this API. Returns the number
 *                                            of bytes copied on to the output
 *  \return                STATUS             OK,  Non-zero error code
 *
 ******************************************************************************/
 #ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
STATUS APIGetCurrentStreamInfo(
            XCONNECTION xconnection,
            PDT_DATA_TYPE table_type,
            REQUEST_AUX_INFO  *desc_input_data,
            void *info_buffer,
            USHORT *info_buffer_length)
{
    STATUS status = ERROR;
    XCONNTYPE xconn_type = XCONNTYPE_INVALID;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"apisienq", "APIGetCurrentStreamInfo\n"));

/* Validate all the parameters passed */
    if ( ( NULL != desc_input_data ) &&
         ( NULL != info_buffer ) &&
         ( NULL != info_buffer_length ) &&
         ( *info_buffer_length > 0 ) )
    {
        /* The functionality can be extened for other Private data tables like FECM, Multipricing table ...*/
        switch(table_type)
        {
            case PDT_AUX_DATA:
            if(XCGetXconnType(xconnection, &xconn_type) == OK)
            {
                /* Check for live Xconnection and proceed */
                if(xconn_type == XCONNTYPE_LIVE_VIEWING)
                {
                    status =
                    GetAuxillaryData(desc_input_data->Aux_Comp_type,
                                     (UBYTE *)info_buffer, info_buffer_length,
                                     xconnection);
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "apisienq",
                        "Invalid operation\n"));
                    status = ERROR_INVALID_OPERATION;
                }
            }
            break;

            default:
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"apisienq",
                    "APIGetCurrentStreamInfo : Should not enter default case \n"));
                /*Can be extended for other Private tables to be collected */
                status = ERROR_INVALID_OPERATION;
            break;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "apisienq",
                        "APIGetCurrentStreamInfo : ILLEGAL_PARAMETER\n"));
        *info_buffer_length = 0;
        status = ILLEGAL_PARAMETER;
    }

    return ( status );
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : APIGetOPPVEventPriceInfo
 *
*******************************************************************************/
/*!
 *  \brief         This API returns the SI indicative price which is sent
 *                  through event information, this is not the real CA price.
 *                  This first gets the currency id from Casm and gives it to
 *                  MHSI to get the token value required for the event requested.
 *                  Then Using that token value it gets the actual price
 *                  information from casm which extracted from Currency Table.
 *
 *                  Note: This is applicable only for MHSI not for DVB
 *
 *  \param[in]     event_reference      Event details
 *
 *  \param[in/out] price_info           Pointer to EVENT_PRICE_INFO having
 *                                      information
 *                                  of event price buffer and price buffer length
 *                  price             - price buffer pointer
 *                  price_info_length -
 *                  Application will specify the length of the buffer provided
 *                  for the price information and CORE will return the actual
 *                  length for the number of bytes copied. if the buffer size is
 *                  not enough then middleware returns as parameter error.
 *
 *  \return        STATUS               OK - success,
 *                                      NOT_OK - error,
 *                                      ILLEGAL_FEATURE - feature not supported,
 *                                      ILLEGAL_PARAMETER - parameter error
 *
*******************************************************************************/

STATUS APIGetOPPVEventPriceInfo (
                                 DVB_EVENT_REF* event_reference,
                                 EVENT_PRICE_INFO* price_info)
{
    STATUS                              ret_status = NOT_OK;
#if ((defined(ENABLE_MHSI_SUPPORT) && !(defined(ENABLE_IBSI_SUPPORT))))
    MHSI_API_EVENT_INPUT_CRITERIA       input_criteria;
    MHSI_API_EVENT_INPUT_PURCHASE_INFO  input_purchase_info_ptr;
    MHSI_API_EVENT_OUTPUT               output_event;
    MHSI_API_PURCHASE_INFO              output_purchase_info_ptr;
    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    CA_DATA                             price_string;
    GCA_STATUS                          gca_status;
    USHORT                              currency_id;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                    "event_reference 0x%X price_info 0x%X",
                    event_reference,
                    price_info));

    if((NULL == event_reference ) || (NULL == price_info) || (NULL == price_info->price) ||
       (NULL == price_info->price_info_length))
    {
        MHSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                "Invalid Parameter 0x%X 0x%X 0x%X 0x%X",
                event_reference,
                price_info,
                price_info->price,
                price_info->price_info_length));

        ret_status = ILLEGAL_PARAMETER;
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                    "Event Info <%d %d %d %d> len %u",
                    event_reference->event_id,
                    event_reference->service_id,
                    event_reference->transport_stream_id,
                    event_reference->original_network_id,
                    *(price_info->price_info_length)));

        CA_GetCurrencyCode(&currency_id);

        /* Type of Info Required */
        input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_PURCHASE_INFO;

        /* Event Details */
        input_purchase_info_ptr.service_ref.service_id =
                                    event_reference->service_id;
        input_purchase_info_ptr.service_ref.ts_id =
                                    event_reference->transport_stream_id;
        input_purchase_info_ptr.service_ref.network_id =
                                    event_reference->original_network_id;
        input_purchase_info_ptr.event_id = event_reference->event_id;

        input_purchase_info_ptr.currency_id = currency_id;

        input_criteria.criteria.purchase_info = &input_purchase_info_ptr;

        output_event.elem.purchase_info = &output_purchase_info_ptr;

        memset((void *)price_info->price, 0, *(price_info->price_info_length));

        mhsi_status = MHSI_API_GetEventInformation(
                                                 &input_criteria,
                                                 &output_event);


        if(MHSI_API_STATUS_OK != mhsi_status)
        {
            ret_status = NOT_OK;
            MHSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                        "currency_id %u mhsi_status 0x%X",
                        currency_id, mhsi_status));
        }
        else
        {
            price_string.buffer = price_info->price;
            price_string.buffer_length = *(price_info->price_info_length);

            gca_status = APICaGetPriceString(output_event.elem.purchase_info->price, &price_string);

            if((gca_status == GCA_OK) && (price_string.data_length > 0))
            {
                *(price_info->price_info_length) = price_string.data_length;
                ret_status = OK;
            }
            else if(gca_status == GCA_INVALID_PARAMETERS)
            {
                ret_status = ILLEGAL_PARAMETER;
                *(price_info->price_info_length) = 0U;
            }
            else
            {
                *(price_info->price_info_length) = 0U;
                ret_status = NOT_OK;
            }
            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                        "gca_status 0x%X i/p price_len %u data_len %u price %s sta 0x%X",
                        gca_status,
                        *(price_info->price_info_length),
                        price_string.data_length,
                        price_string.buffer,
                        ret_status));
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                    "Exit Status: 0x%X", ret_status));
#else
    ret_status = ILLEGAL_FEATURE;
    API_DVBSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APIGetOPPVEventPriceInfo",
                    "Exit Status: 0x%X", ret_status));
#endif /* ENABLE_MHSI_SUPPORT */

    return(ret_status);
}

/*ULive01149891*/
/*******************************************************************************
 *
 *  Function Name : GetSDTRecordReplayAccessInfo
 *  Description   : This function gets the record replay info from SDT
 *
 *  Parameters    :
 *  Changes       : service_ref, info_buffer_length
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetSDTRecordReplayAccessInfo(SERVICE_REF *service_ref, UBYTE *access_info)
{
    USHORT info_buffer_length = MAX_RECORD_REPLAY_INFO_LENGTH;
    STATUS status = NOT_OK;
    DESC_INPUT_DATA  desc_input = {0, 0, {NULL}};

    if((service_ref != NULL) && (access_info != NULL))
    {
        desc_input.type.service_ref = service_ref;
        desc_input.tag = LOCATE_SERVICE_REF;
        status = DVBSI_GetDescriptorInfo(DT_XTV_RECORD_REPLAY, SDTA, NDS_PRIVATE_DATA_SPECIFIER, desc_input, access_info, &info_buffer_length);
    }
    return status;
}


/*******************************************************************************
 *  Function Name : GetEnqPreferredStorage
 *  Description   : Wrapper function to get the global variable's value
 *
 *  Parameters    : [in/out]pref_storage => Pointer to get the global variable
 *  Returns       : None
 ******************************************************************************/
void GetEnqPreferredStorage(ENQ_PREFERRED_STORAGE* pref_storage )
{
    memcpy(pref_storage, &g_preferred_storage, sizeof(ENQ_PREFERRED_STORAGE));
}

#ifdef ENABLE_SECTION_FILTER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : APIGetTableSize
 *
*******************************************************************************/
/*!
 *  \brief         This API will be called by the Application to get the table size
 *                   by providing the table type as input.
 *
 *  \param[in]     table                Table type for the requested table
 *                      xconn               Xconnection number
 *                      tid_extensions   Object of TID_EXTENSIONS structure to locate sub_table
 *
 *  \param[out]   size                  Size of requested table
 *
 *  \return        STATUS       OK - success,
 *                                      NOT_OK - error,
 *                                      ILLEGAL_PARAMETER - parameter error
 *
*******************************************************************************/
STATUS APIGetTableSize(TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* size, XCONNECTION xconn)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTableSize", "Called by task %03lu",  CORE_GET_TASK_ID));

    status = GetTableSize(table, tid_extensions, size, xconn);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTableSize", "Called by task %03lu  Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetTableData
 *
*******************************************************************************/
/*!
 *  \brief         This API will be called by the Application to get the table data
 *                   by providing the table type as input.
 *
 *  \param[in]     table                Table type for the requested table
 *                      xconn               Xconnection number
 *                      tid_extensions   Object of TID_EXTENSIONS structure to locate sub_table
 *
 *  \param[in/out]   length          Length of the data buffer
 *
 *  \param[out]   data                 Data buffer to store table data
 *
 *  \return        STATUS       OK - success,
 *                                      NOT_OK - error,
 *                                      ILLEGAL_PARAMETER - parameter error
 *
*******************************************************************************/
STATUS APIGetTableData(TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* length, UBYTE* data, XCONNECTION xconn)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTableData", "Called by task %03lu",  CORE_GET_TASK_ID));

    status = GetTableData(table, tid_extensions, length, data, xconn);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTableData", "Called by task %03lu  Status = 0x%X", CORE_GET_TASK_ID, status));

    return status;
}
#endif /*ENABLE_SECTION_FILTER_SUPPORT*/

#ifdef ENABLE_IBSI_SUPPORT
/******************************************************************************
 *
 *  Function Name : CopyServiceRefFromSourceToDest
 *  Description   : Copy service reference from source to destination
 *
 *  Params        : [IN]  const SERVICE_REF *source_serv_ref   source
 *                  [IN]  ULONG num_of_services                number of services
 *                  [OUT] SERVICE_REF *dest_serv_ref           destination
 *  Returns       : none
 *
 ******************************************************************************/
void CopyServiceRefFromSourceToDest(SERVICE_REF *dest_serv_ref,
                                    const SERVICE_REF *source_serv_ref,
                                    ULONG num_of_services)
{
    (void)memcpy((void*)dest_serv_ref,
                 (void*)source_serv_ref,
                 (num_of_services * sizeof(SERVICE_REF)));
}
#endif /* ENABLE_IBSI_SUPPORT */

/****************************************************************************
 *
 *  Function Name : APIGetCurrencyCodeFromCurrencyId
 *
 ******************************************************************************/
/*!
 *  \brief              This function gets the ISO 4217 currency code from currency id
 *  \param[in]          currency_id         currency id
 *  \param[out]         currency_code       currency code
 *  \return             STATUS              OK, Non-zero error code
 *
 ******************************************************************************/
STATUS APIGetCurrencyCodeFromCurrencyId(USHORT currency_id, UBYTE *currency_code)
{
    STATUS status = ILLEGAL_PARAMETER;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetCurrencyCodeFromCurrencyId", "Called by task=%03lu ", CORE_GET_TASK_ID));

    if (NULL != currency_code)
    {
        GetCurrencyCodeAlphaFromNumeric(currency_id, currency_code);
        status = OK;
    }
    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetCurrencyCodeFromCurrencyId", "Exit Status:%d", status));
    return status;
}

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
/****************************************************************************
 *
 *  Function Name  : APICommenceSITableEnquiry
 *  Description    : This function lock given table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : XCONNECTION - xconnection
 *  Arguments Out  : access_handle - It refers the db access control.
 *
 *  Returns        : OK if Given table type locked else ERROR
 *
 ******************************************************************************/
STATUS APICommenceSITableEnquiry(TABLE_TYPE table_type,
                             XCONNECTION xconnection, DB_HANDLE *access_handle)
{
    STATUS status = NOT_OK;

    UBYTE num_of_retries = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                   "APICommenceServiceEnquiry",
                   "Called by task :%03lu",
                    CORE_GET_TASK_ID));

    while((status != OK) && (num_of_retries < MAX_TABLE_LOCK_RETRIES))
    {
        status = ServiceTableEnquiry(table_type, xconnection,

                                               COMMENCE, access_handle);
        num_of_retries ++;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "APICommenceServiceEnquiry",
                   "Called by task :%03lu Status = 0x%X",
                   CORE_GET_TASK_ID, status));

    return(status);
}

/****************************************************************************
 *
 *  Function Name  : APIFinishSITableEnquiry
 *  Description    : This function unlock given table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments Out  : access_handle - It refers the db access control.
 *
 *  Returns        : OK if Given table type unlocked else ERROR
 *
 ******************************************************************************/
STATUS APIFinishSITableEnquiry(TABLE_TYPE table_type, DB_HANDLE *access_handle)
{
    STATUS status  = NOT_OK;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                   "APIFinishServiceEnquiry",
                   "Called by task :%03lu",
                   CORE_GET_TASK_ID));

    status = ServiceTableEnquiry(table_type, INVALID_XCONNECTION, FINISH, access_handle);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "APIFinishServiceEnquiry",
                   "Called by task :%03lu Status = 0x%X",
                   CORE_GET_TASK_ID, status));

    return(status);
}

/****************************************************************************
 *
 *  Function Name  : ServiceTableEnquiry
 *  Description    : This function open table of given table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : XCONNECTION - xconnection
 *  Arguments In   : TABLE_ACCESS - table_access_type
 *  Arguments Out  : access_handle - It refers the db access control.
 *  Arguments Out  : version_number - Stores version number
 *
 *  Returns        : OK if given table is lock or unlock else ERROR
 *
 ******************************************************************************/
static STATUS ServiceTableEnquiry(TABLE_TYPE table_type,

                                          XCONNECTION xconnection,
                                          TABLE_ACCESS table_access_type,
                                          DB_HANDLE *access_handle)
{
    STATUS status = NOT_OK;

    switch(table_type)
    {
        case NIT:
            if (table_access_type == COMMENCE)
            {
                status = OpenTable(&f_access_nit, NIT, NIT_TIMEOUT,
                                   GetCommonXconnectionNumber());
               *access_handle = &f_access_nit;
            }
            else if (table_access_type == FINISH)
            {
                status = CloseTable(&f_access_nit);
                memset(&f_access_nit, 0, sizeof(DB_ACCESS_CONTROL));
                *access_handle = NULL;
            }
            break;
        case PMT:
            if (table_access_type == COMMENCE)
            {
                status = OpenTable(&f_access_pmt, PMT, PMT_TIMEOUT,
                                                    xconnection);
                *access_handle = &f_access_pmt;
            }
            else if (table_access_type == FINISH)
            {
                status = CloseTable(&f_access_pmt);
                memset(&f_access_pmt, 0, sizeof(DB_ACCESS_CONTROL));
                *access_handle = NULL;
            }
            break;
        case SDTA:
            if (table_access_type == COMMENCE)
            {
                status = OpenTable(&f_access_sdta, SDTA, SDT_TIMEOUT,
                                    GetCommonXconnectionNumber());
                *access_handle = &f_access_sdta;
            }
            else if (table_access_type == FINISH)
            {
                status = CloseTable(&f_access_sdta);
                memset(&f_access_sdta, 0, sizeof(DB_ACCESS_CONTROL));
                *access_handle = NULL;
            }
            break;
        case SDT:
            if (table_access_type == COMMENCE)
            {
                status = OpenTable(&f_access_sdt, SDT, SDT_TIMEOUT,
                                     GetCommonXconnectionNumber());
                *access_handle = &f_access_sdt;
            }
            else if (table_access_type == FINISH)
            {
                status = CloseTable(&f_access_sdt);
                memset(&f_access_sdt, 0, sizeof(DB_ACCESS_CONTROL));
                *access_handle = NULL;
            }
            break;
        default:
            status = OK;
            break;
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name  : APIGetTotalSectionsLength
 *  Description    : This function copies the SI sections to the buffer passed
 *                   based on table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : extension - Either service id or network id or NA
 *  Arguments Out  : num_of_sections - Number of sections
 *  Arguments Out  : section_buffer - Allocate memory for buffer to copy all
 *                   the NIT sections.
 *  Arguments Out  : access_handle - It refers the db access control.
 *
 *  Returns        : OK if SI sections are copied else ERROR
 *
 ******************************************************************************/
STATUS APIGetTotalSectionsLength(TABLE_TYPE table_type,
                          TID_EXTENSIONS tid_extensions, USHORT *num_of_sections,
                          USHORT *total_sections_length, DB_HANDLE *access_handle)
{
    STATUS status = ERROR;

    DB_ACCESS_CONTROL *access_control  = (DB_ACCESS_CONTROL *)*access_handle;

    /*DB access_control subatble is pointing differnet
    subtable address after iteration of subtables,

    so storing DB access_control subtable address.

    After iteration reseting DB access_control subtable address*/

    uintptr_t *sub_table = access_control->sub_table;

    switch(table_type)
    {
        case NIT:
            tid_extensions.table_id_extension_1 = ExtractNetworkIdFromNitTable();
            tid_extensions.sub_table_id_mask = EXTENSIONS_1;

            status = GetTotalSectionsLength(access_control, &tid_extensions,
                                           num_of_sections, total_sections_length);
            break;
        case PMT:
            status = GetTotalSectionsLength(access_control, &tid_extensions,
                                      num_of_sections, total_sections_length);
            break;
        case SDTA:
            status = GetTotalSectionsLength(access_control, &tid_extensions,
                                          num_of_sections,total_sections_length);
            break;
        case SDT:

            status = GetTotalSectionsLength(access_control, &tid_extensions,
                                      num_of_sections, total_sections_length);

            break;
        default:
            status = OK;
            break;
    }

    access_control->sub_table = sub_table;

    return (status);
}

/****************************************************************************
 *
 *  Function Name  : GetTotalSectionsLength
 *  Description    : This function copies the SI sections to the buffer passed
 *                   based on table type.
 *
 *  Arguments In   : access is pointer to DB_ACCESS_CONTROL
 *  Arguments In   : tid_extensions is pointer to TID_EXTENSIONS
 *  Arguments Out  : num_of_sections is total number of sections in table
 *  Arguments Out  : total_sections_length, sum the each section length
 *
 *  Returns        : OK if SI sections are copied else ERROR
 *
 ******************************************************************************/
static STATUS GetTotalSectionsLength(DB_ACCESS_CONTROL *access,
                                          TID_EXTENSIONS *tid_extensions,
                                          USHORT *num_of_sections,
                                          USHORT *total_sections_length)
{
    USHORT section_length = 0;
    UBYTE *section = NULL;

    /*  Iterating each section in each subtable, extracting section length
,
        sum it to total section length and counting number of sections.*/

    do
    {
        if (LocateFirstSection(access, &section) == OK)
        {
            do
            {
               section_length = GET_SECTION_LENGTH(section)

                                      + TABLE_ID_AND_SECTION_LENGTH_BYTES;

                num_of_sections[0]++;
                total_sections_length[0] += section_length;
            } while (LocateNextSection(access, &section) == OK);
         }
    } while (LocateNextSubTable(access, tid_extensions) == OK);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetTotalSectionsLength",
                            "num_of_sections[%hu] total_sections_length[%hu]",
                                num_of_sections[0], total_sections_length[0]));
   return OK;
}

/****************************************************************************
 *
 *  Function Name  : APIAcquireSections
 *  Description    : This function copies the SI sections to the buffer passed
 *                   based on table type.
 *
 *  Arguments In   : TABLE_TYPE - type of Table
 *  Arguments In   : tid_extensions - Either service id or network id or NA
 *  Arguments Out  : section_buffer - Allocate memory for buffer to copy all
 *                   the NIT sections.
 *  Arguments Out  : access_handle - It refers the db access control.
 *
 *  Returns        : OK if SI sections are copied else ERROR
 *
 ******************************************************************************/
STATUS APIAcquireSections(TABLE_TYPE table_type, TID_EXTENSIONS tid_extensions,
                                  UBYTE *section_buffer, DB_HANDLE *access_handle)
{
    STATUS status = ERROR;
    DB_ACCESS_CONTROL *access_control  = (DB_ACCESS_CONTROL *)*access_handle;
    /*DB access_control subatble is pointing differnet
    subtable address after iteration of subtables,

    so storing DB access_control subtable address.

    After iteration reseting DB access_control subtable address*/

    uintptr_t *sub_table = access_control->sub_table;

    switch(table_type)
    {
        case NIT:
            tid_extensions.table_id_extension_1
                                  = ExtractNetworkIdFromNitTable();
            tid_extensions.sub_table_id_mask = EXTENSIONS_1;

            status = CopySectionsDataIntoBuffer(access_control,
                                  &tid_extensions, section_buffer);
            break;
        case PMT:

            status = CopySectionsDataIntoBuffer(access_control,
                                   &tid_extensions, section_buffer);

            break;
        case SDTA:
            status = CopySectionsDataIntoBuffer(access_control,
                                   &tid_extensions, section_buffer);
            break;
        case SDT:

            status = CopySectionsDataIntoBuffer(access_control,
                                    &tid_extensions, section_buffer);
            break;
        default:
            status = OK;
            break;
    }

    access_control->sub_table = sub_table;

    return (status);
}

/****************************************************************************
 *
 *  Function Name  : CopySectionsDataIntoBuffer
 *  Description    : This function copies the SI sections to the buffer passed
 *                   based on table type.
 *
 *  Arguments In   : access is pointer to DB_ACCESS_CONTROL,
 *  Arguments In   : tid_extensions is pointer to TID_EXTENSIONS
 *  Arguments Out  : section_buffer - Copy all the SI sections into allocated buffer.
 *
 *  Returns        : OK if SI sections are copied else ERROR
 *
 ******************************************************************************/
static STATUS CopySectionsDataIntoBuffer(DB_ACCESS_CONTROL *access,
                        TID_EXTENSIONS *tid_extensions, UBYTE *section_buffer)
{
    ULONG index = 0;
    USHORT section_length = 0;
    UBYTE *section = NULL;

    if (section_buffer != NULL)
    {
        do
        {
            if (LocateFirstSection(access, &section) == OK)
            {
                do
                {
                    section_length = GET_SECTION_LENGTH(section)
                                        + TABLE_ID_AND_SECTION_LENGTH_BYTES;

                    memcpy(section_buffer + index, section, section_length);

                    index +=  section_length;
                } while (LocateNextSection(access, &section) == OK);
            }
        } while (LocateNextSubTable(access, tid_extensions) == OK);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "copySectionDataIntoBuffer",
                                       "Called by task %03lu ", CORE_GET_TASK_ID));
    return OK;
}
/* END_IRIS_DATA_SER_DISCOVERY */

