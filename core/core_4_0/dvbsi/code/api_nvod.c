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
*  Task/Module Name    : DVBSI: NVOD Enquiry
*  File Name           : api_nvod.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : API and processing functions to access the information
*                        of the EIT-REF (NVOD).
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.28  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "enqutils.h"
#include "cmi_cmm.h"
#include "database.h"
#include "xt_t048.h"
#include "dvb.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"

/* Intramodule includes */
#include "eitevent.h"
#include "mangnvod.h"

#ifdef ENABLE_NVOD_SUPPORT
static STATUS ProcessNVODReference(UBYTE *section, SERVICE_REF *service_ref, USHORT *pus_service_count, USHORT ts_service_number, SERVICE_REF *p_time_shifted_service);
static STATUS ProcessNVODRefEventsEx(UBYTE *section, USHORT *p_event_count, USHORT ref_event_number, NVOD_GENRE_REF_EVENT *p_ref_event, BOOLEAN short_form_flag);
static STATUS InitEitRefTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section, SERVICE_REF *service_ref);

#ifndef CORE_DISABLE_DVBSI
static STATUS ProcessTSEventQuery(DVB_EVENT_REF *dvb_event_ref, USHORT *pus_ts_event_number, NVOD_TIME_SHIFT_EVENT *p_required_event);
#endif
static STATUS ProcessRefEventInformation(const DVB_EVENT_REF *dvb_event_ref, EVENT_INFORMATION *event_info);

/*******************************************************************************
 *
 *  Function Name : ProcessNVODReference
 *  Description   : From the "NVOD_reference_descriptor" count the number of
 *                  time shifted services.
 *
 *  Parameters    : UBYTE *section,
 *                  SERVICE_REF *service_ref,
 *                  USHORT *pus_service_count,
 *                  USHORT ts_service_number,
 *                  SERVICE_REF *p_time_shifted_service
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessNVODReference(UBYTE *section,
                                   SERVICE_REF *service_ref,
                                   USHORT *pus_service_count,
                                   USHORT ts_service_number,
                                   SERVICE_REF *p_time_shifted_service)
{
    SDT_HEADER sdthead;
    SERVICE_HEADER service_head;
    DESCRIPTOR_HEAD desc;
    STATUS status;
    USHORT bits_processed = 0;
    USHORT number_of_services_in_descriptor;

    status = ExtractSdtHeader(section, &bits_processed, &sdthead);

    if(status == OK)
    {
        status = ERR_NO_DESCRIPTOR;
        while(bits_processed < sdthead.end_of_section)
        {
            (void) ExtractServiceHeader(section, &bits_processed, &service_head);
            if(service_head.service_id == service_ref->service_id)
            {
                while(bits_processed < service_head.end_of_service)
                {
                    ExtractDescriptorHeader(section, &bits_processed, &desc);
                    if(desc.tag == (UBYTE)DT_NVOD_REF)
                    {
                        /* Check the return address. If one is provided, the user has requested*/
                        /* a specific time shifted service's attributes rather than a count.*/
                        /* Locate the service and update the attributes.*/
                        if(p_time_shifted_service != NULL)
                        {
                            /* client has requested a specific time shifted service's attributes.*/
                            /* We assume that there is only one NVOD reference descriptor*/
                            /* (which is as per ETR211 specification).*/
                            /* Each loop entry conatins a 6 byte service ref. */
                            number_of_services_in_descriptor = (USHORT)(desc.length)/(6);
                            if(number_of_services_in_descriptor > ts_service_number)
                            {
                                bits_processed += ((BITS_SERVICE_ID + BITS_TS_ID + BITS_ON_ID) *
                                                   ts_service_number);
                                /* This is the required service. Copy over the attributes.*/
                                p_time_shifted_service->transport_stream_id =
                                  RetrieveShortFromSection(section, &bits_processed);
                                p_time_shifted_service->original_network_id =
                                  RetrieveShortFromSection(section, &bits_processed);
                                p_time_shifted_service->service_id =
                                  RetrieveShortFromSection(section, &bits_processed);
                                status = OK;
                                /* Now that the required service has been found, we're done.*/
                            }
                            else /* The required service does not exist.*/
                            {
                                status = ERR_TS_SERVICE_NOT_FOUND;
                            }
                        }
                        else  /* client has requested a time shifted service count*/
                        {
                            /* Seek through the descriptor counting ts service entries*/
                            /* Assumes client initialises *service_count appropriately.*/

                            while(bits_processed < desc.end_of_descriptor)
                            {
                                pus_service_count[0]++;
                                bits_processed += (BITS_SERVICE_ID + BITS_TS_ID + BITS_ON_ID);
                            }
                            status = OK;
                        }
                        break;
                    }
                    bits_processed = desc.end_of_descriptor;
                }
            }
            bits_processed = service_head.end_of_service;
        }
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessNVODRefEventsEx
 *  Description   : Count the number of reference events in the supplied NVOD reference service.
 *                : and return the value in *service_count. Also, retrieve the attributes of the
 *                :  specified enumerated ref event ref_event_number and return the data in
 *                :  *p_ref_event. Retrieval is suppressed if p_ref_event is null. The returned
 *                : count is ONLY valid if p_ref_event IS null.
 *
 *  Parameters    : UBYTE *section
 *                : Pointer to the section to be processed (should be p const)
 *                : USHORT *p_event_count
 *                : Return address for the number of reference events located (accumulates). Should
 *                : be set to NULL if not required. NOT VALID IF p_ref_event is NOT NULL.
 *                : USHORT ref_event_number
 *                : Selects reference event required for attribute retrieval. Set to 0 if not required.
 *                : NVOD_REF_EVENT *p_ref_event
 *                : Return address for the reference event's attributes. Set to NULL if not req.
 *                : BOOLEAN short_form_flag
 *                : Selects whether full or brief reference attributes should be returned.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessNVODRefEventsEx(UBYTE *section,
                                     USHORT *p_event_count,
                                     USHORT ref_event_number,
                                     NVOD_GENRE_REF_EVENT *p_ref_event,
                                     BOOLEAN short_form_flag)
{
    EIT_HEADER eithead;
    DESCRIPTOR_HEAD desc;
    EVENT_HEADER event_head;
    EVENT_INFORMATION event_info;
    STATUS status = EVENT_UNAVAILABLE;
    UBYTE match;
    USHORT bits_processed = 0;

    int nDescriptorMap = 0x00;
    const int nGotShortEvent = 0x01;
    const int nGotRating = 0x02;
    const int nGotContent = 0x04;
    const int nBadDescriptor = 0x08;

    memset(&event_info,0,sizeof(event_info));

    (void) ExtractEitHeader(section, &bits_processed, &eithead);

    while(bits_processed < eithead.end_of_section)
    {
        (void) ExtractEventHeader(section, &bits_processed, &event_head);
        if(p_ref_event != NULL)
        {
            /* Client has requested a specific reference event's attributes */
            if(p_event_count[0] == ref_event_number)
            {
                /* This is the specified ref event. Copy over the necessary details from event header. */
                p_ref_event->ref_event_id = event_head.event_id;
                p_ref_event->ref_event_start_day = event_head.start_day;
                p_ref_event->ref_event_start_time = event_head.start_time;
                p_ref_event->ref_event_duration = event_head.duration;
                        status = OK;
                /* Only extract the remaining fields if the short_form_flag is negated. This saves */
                /* significant effort in iterating through the descriptor loop. */
                if(short_form_flag == FALSE)
                {
                    match = ENQ_NO_MATCH;
                    /* Iterate all the descriptors in the loop */
                    while(bits_processed < event_head.end_of_event)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        switch(desc.tag)
                        {
                            case  DT_SHORT_EVENT:
                            status = ExtractShortEventDescriptor(section,
                                                                &bits_processed,
                                                                &event_info,
                                                                &match);

                            if(status == OK)
                            {
                                /* Signal that correct descriptor received (even if no storage given) */
                                nDescriptorMap |= nGotShortEvent;
                            }
                            break;

                            case  DT_PARENTAL_RATING:
                                status = ExtractParentalRatingDescriptor(section,
                                                                        &bits_processed,
                                                                        &event_info,
                                                                        &desc);

                                p_ref_event->event_rating = event_info.event.parental_rating;
                                nDescriptorMap |= nGotRating;
                                break;

                            case  DT_CONTENT:
                                status = ExtractContentDescriptor(section,
                                                                &bits_processed,
                                                                &event_info,
                                                                &desc, TRUE);

                                p_ref_event->event_genre = event_info.event.content.content;
                                p_ref_event->event_content = event_info.event.content.user;
                                nDescriptorMap |= nGotContent;
                                break;

                            case  DT_TIME_SHIFTED_EVENT:
                                nDescriptorMap |= nBadDescriptor;
                                break;

                            default:
                            break;
                        }
                        bits_processed = desc.end_of_descriptor;  /* Ensure pointing to next section */
                    }  /* End of descriptor loop */

                    if(match > ENQ_NO_MATCH)
                    {
                        p_ref_event->event_name_length = CopyDvbStringToBuffer(  p_ref_event -> event_name,
                                                                                 event_info.short_event.name,
                                                                                 event_info.short_event.name_length,
                                                                                 p_ref_event -> event_name_length );

                    }
                    /* Set status to indicate that we received all the required descriptors MDC181196 */
                    if(nDescriptorMap & nBadDescriptor)
                    {
                        status = ERROR;
                    }
                    else if(nDescriptorMap == (nGotContent | nGotRating | nGotShortEvent))
                    {
                        status = OK;
                    }
                    else
                    {
                        /* Error return on lack of all three descriptors removed on a temporary basis. Awaiting clarification  */
                        /* of which descriptors MUST be sent. Return OK for now unless ts event descriptor was found. MC261196.*/
                        /*            status = ERR_NO_DESCRIPTOR; */
                        status = OK;  /* remove this, enable above line when clarification received */
                    }
                }  /* End of non-short form processing             */
                /* As we've found the required event, break out completely.*/
                break;
            }  /* End of specific event processing */
            else  /* not the event we're looking for */
            {
                p_event_count[0]++;  /* next event */
            }
        }  /* End of event attribute acquisition processing */
        else /* Client just wants a count of events */
        {
        p_event_count[0]++;
        status = OK;
        }
        /* Ensure that the next event is pointed to */
        bits_processed = event_head.end_of_event;
    } /* End of event loop */

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : InitEitRefTableAccess
 *  Description   : This function will initiat access to the EIT-REF table.
 *
 *  Parameters    : DB_ACCESS_CONTROL *access
 *                : UBYTE **section
 *                : SERVICE_REF *service_ref
 *  Changes       : table_eit_ref
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS InitEitRefTableAccess(DB_ACCESS_CONTROL *access,
                                    UBYTE **section,
                                    SERVICE_REF *service_ref)
{
  TID_EXTENSIONS tid_extensions;
  STATUS status;

  tid_extensions.table_id_extension_1 = service_ref->service_id;
  /* tid_extensions.table_id_extension_2 = service_ref->transport_stream_id; */
  tid_extensions.table_id_extension_3 = service_ref->original_network_id;
  tid_extensions.sub_table_id_mask = EXTENSIONS_123;

  /* EIT-REF is a common table, no xconnection given */
  status = OpenTable(access, EIT_REF, EITREF_TIMEOUT, XCONNECTION_INVALID);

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


#ifndef CORE_DISABLE_DVBSI
 /*******************************************************************************
 *
 *  Function Name : ProcessTSEventQuery
 *  Description   : This function serves to enumerate and retrieve the attributes of
 *                : the time shifted events
 *
 *  Parameters    : SERVICE_REF *nvod_ref
 *                : Identity of the NVOD reference service to be processed
 *                : USHORT reference_event_id
 *                : Identity of the reference event to be processed
 *                : USHORT *pus_ts_event_number
 *                : Supplied address containing the specified event. It is used to return
 *                : the number of events found if p_event is null. Must NOT be null.
 *                : NVOD_TIME_SHIFT_EVENT *p_event
 *                : Supplied address for the requested event attributes. If the supplied
 *                : address is null, only a count is returned - no attributes.
 *  Changes       : *p_event if p_event is not null, *pus_event_number if p_event is null.
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessTSEventQuery(DVB_EVENT_REF *dvb_event_ref,
                                  USHORT *pus_ts_event_number,
                                  NVOD_TIME_SHIFT_EVENT *p_required_event)
{
    STATUS status = NOT_OK;
    USHORT event_count = 0;
    EIT_EVT_NVOD *current_nvod_event;
    NVOD_REF_EVENT_INFO p_ref_service;
    EIT_NVOD_REF_EVENT current_ref_event, next_ref_event;
    BOOLEAN b_got_event = FALSE;
    EIT_NVOD_DATA_HEADER *current_nvod_data_header;

    if (pus_ts_event_number != NULL)
    {
        p_ref_service.original_network_id = dvb_event_ref->original_network_id;
        p_ref_service.service_id = dvb_event_ref->service_id;
        p_ref_service.event_id = dvb_event_ref->event_id;

        status = ManageNVODEventList (NVODEV_MGR_FIND_REF_SVC, &p_ref_service, &current_ref_event);

        if (status == OK)
        {
            while (current_ref_event.data_tag != NULL)
            {
                /* Lock the actual nvod event data */
                if ((status = GetNvodEvent(current_ref_event, &current_nvod_event, &current_nvod_data_header)) == OK)
                {
                    ++event_count;
                    /* If the client has requested attributes rather than a count, there's no need to  */
                    /* complete the loop once the required event has been located. Only test if client */
                    /* has provided an address for returning attributes.*/
                    if (p_required_event)
                    {
                        if (event_count == (pus_ts_event_number[0] + 1U))
                        {
                            b_got_event = TRUE;
                            break;
                        }
                    }
                    next_ref_event.data_tag= current_nvod_event->next_tss_evt_data_tag;
                    next_ref_event.event_offset = current_nvod_event->next_tss_evt_num;
                    CMIMemoryUnlock(current_ref_event.data_tag);
                    current_ref_event.data_tag = next_ref_event.data_tag;
                    current_ref_event.event_offset = next_ref_event.event_offset;
                }
                else
                {
                    /* if we can't lock the event data then break loop as we have no way of getting to the next ref_event! */
                    break;
                }
            }
            /* If the client has requested a count (by not providing a pointer), just return it. */
            if (p_required_event == NULL)
            {
                *pus_ts_event_number = event_count;
            }
            else  /* we need to retrieve the attributes of the located event */
            {
                if (b_got_event)  /* ensure an event was located */
                {
                    GetNvodEventStartDay(current_nvod_data_header, current_ref_event, &p_required_event->ts_event_start_day);
                    p_required_event->ts_event_start_day += current_nvod_data_header->start_date;

                    p_required_event->ts_event_start_time = ((ULONG) current_nvod_event->start_time) * DIS_START_TIME_OFFSET;
                    p_required_event->ts_event_duration = (((ULONG)current_nvod_event->duration_rating) >> DIS_DURATION_SHIFT) * DIS_DURATION_OFFSET;
                    p_required_event->ts_event_id = current_nvod_event->event_id;
                     /* Retrieve the service reference from the eit data header */
                    p_required_event->ts_service_ref.service_id = current_nvod_data_header->service_id;
                    p_required_event->ts_service_ref.transport_stream_id = current_nvod_data_header->ts_id;
                    p_required_event->ts_service_ref.original_network_id = current_nvod_data_header->orig_net_id;
                    /* Must copy out ca_priv / update NVOD_TIME_SHIFT_EVENT etc. */
                    p_required_event->ts_event_content = current_nvod_event->ca_priv0;
                    /* unlock data that we locked earlier */
                    CMIMemoryUnlock(current_ref_event.data_tag);
                }
                else  /* false if we got to end of ref events or if we failed to
                         lock some data and broke out of the loop */
                {
                    status = WARN_EVENT_NOT_AVAILABLE;
                }
            }
        }
    }
    return (status);
}
#endif /* !CORE_DISABLE_DVBSI */


/*******************************************************************************
 *
 *  Function Name : ProcessRefEventInformation
 *  Description   : Get event information for the given event reference.
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref,
 *                  EVENT_INFORMATION *event_info
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessRefEventInformation(const DVB_EVENT_REF *dvb_event_ref,
                                         EVENT_INFORMATION *event_info)
{

  SERVICE_REF service_ref;
  DB_ACCESS_CONTROL access;
  STATUS status;
  UBYTE *section;


  service_ref.service_id = dvb_event_ref->service_id;
  service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
  service_ref.original_network_id = dvb_event_ref->original_network_id;

   /* EIT-REF is a common table, no xconnection given */
  status = InitEitRefTableAccess(&access,
                                 &section,
                                 &service_ref);

  if(status == OK)
  {
    do
    {
      status = ProcessEventInformation(section, dvb_event_ref->event_id, event_info);

      if((status == OK) ||
         (status == NO_REF_SERVICE) ||
         (status == WARN_NOT_AVAILABLE))
      {
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }
  return(status);
}
#endif /* ENABLE_NVOD_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : APINumTimeShiftedServices
 *  Description   : Count the number of time shifted services associated with the
 *                  given reference service by looking at "NVOD_reference_descriptor"
 *
 *  Parameters    : const SERVICE_REF *reference_service,
 *                  USHORT *pus_service_count
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINumTimeShiftedServices(const SERVICE_REF *reference_service,
                                 USHORT *pus_service_count)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
    DB_ACCESS_CONTROL access;
    UBYTE *section;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumTimeShiftedServices", "Called by task %03lu", CORE_GET_TASK_ID));

    if(pus_service_count != NULL)
    {
        *pus_service_count = 0;

        status = InitSdtAccess((SERVICE_REF *)reference_service, SDTA, &access, &section);

        /* A section with matching TS_ID and ON_ID
        and version number is found */
        if(status == OK)
        {
        do
        {
            status = ProcessNVODReference(section,
                                        (SERVICE_REF *)reference_service,
                                        pus_service_count,
                                        0,
                                        NULL);

            if(status == OK)
            {
            break;
            }
            status = LocateNextSection(&access, &section);
        }while(status == OK);

        CloseTable(&access);
        }

        if (status != OK)    /* re-try with SDT-Others */
        {
            status = InitSdtAccess((SERVICE_REF *)reference_service, SDT, &access, &section);

            /* A section with matching TS_ID and ON_ID
            and version number is found */
            if(status == OK)
            {
            do
            {
                status = ProcessNVODReference(section,
                                            (SERVICE_REF *)reference_service,
                                            pus_service_count,
                                            0,
                                            NULL);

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
        status = ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumTimeShiftedServices", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APITimeShiftedServiceRef
 *  Description   : Retrieve the attributes of the specified enum service ts_service_number.
 *
 *  Parameters    : SERVICE_REF *reference_service
 *                : Identifies the NVOD reference service
 *                : USHORT ts_service_number
 *                : Selects the required time shifted service from the range from
 *                : APINumTimeShiftedServices().
 *                : SERVICE_REF *p_time_shifted_service
 *                : address for returning the time shifted service identity.
 *  Changes       : Overwrites *p_time_shifted_service
 *  Returns       : STATUS (OK or a non-zero error)
 *
 ******************************************************************************/
STATUS APITimeShiftedServiceRef(const SERVICE_REF *reference_service,
                                USHORT ts_service_number,
                                SERVICE_REF *p_time_shifted_service)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
    DB_ACCESS_CONTROL  access;
    UBYTE   *section;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APITimeShiftedServiceRef", "Called by task %03lu", CORE_GET_TASK_ID));

    if(p_time_shifted_service != NULL)
    {
        status = InitSdtAccess((SERVICE_REF *)reference_service, SDTA, &access, &section);

        if(status == OK) /* A section with matching TS_ID and ON_ID and version number is found */
        {
        /* Iterate all sections*/
        do
        {
            /* Locate the NVOD reference service descriptors in the section. Iterate through the*/
            /* descriptor looking for the specified service number. Copy the attributes into*/
            /* p_time_shifted_service. Pass NULL for service count return address as we want*/
            /* a specific service's attributes, not a count.*/
            status = ProcessNVODReference(section,
                                        (SERVICE_REF *)reference_service,
                                        NULL,
                                        ts_service_number,
                                        p_time_shifted_service);

            /* Check if an NVOD reference descriptor was found      */
            if(status == OK)
            {
            break;
            }
            status = LocateNextSection(&access, &section);
        }while(status == OK);  /* Continue with next section*/

        CloseTable(&access);
        }

        if (status != OK)    /* Re-try in SDT-Other */
        {
            status = InitSdtAccess((SERVICE_REF *)reference_service, SDT, &access, &section);

            if(status == OK)
            {
            do
            {
                status = ProcessNVODReference(section,
                                            (SERVICE_REF *)reference_service,
                                            NULL,
                                            ts_service_number,
                                            p_time_shifted_service);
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
        status = ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APITimeShiftedServiceRef", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISchNumRefEvent
 *  Description   : This function returns the number of reference events related to the
 *                : specified reference service. The count is returned in *p_count.
 *
 *  Parameters    : SERVICE_REF nvod_ref
 *                : Identity of the NVOD service whose reference events are to be queried
 *                : USHORT *p_count
 *                : Return address for the number of reference events. The value is accumulated
 *                : with the value of *p_count on invocation.
 *  Changes       : *p_count
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchNumRefEvent(const SERVICE_REF *nvod_ref,
                         USHORT *p_count)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
    DB_ACCESS_CONTROL access;
    UBYTE *section;

    p_count[0] = 0;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchNumRefEvent", "Called by task %03lu", CORE_GET_TASK_ID));

    status = InitEitRefTableAccess(&access, &section, (SERVICE_REF *)nvod_ref);

    if(status == OK)
    {
        do
        {
        /* Locate the service specified in the EIT p/f. Iterate through the section and */
        /* enumerate the located reference events. NULL indicates that a count should be returned */
        /* rather than retrieving the attributes of a specific event. */
        (void) ProcessNVODRefEventsEx(section, p_count, 0, NULL, FALSE);

        status = LocateNextSection(&access, &section);
        }while(status == OK);  /* Continue with next section */

        if(status == DB_SECTION_UNAVAILABLE)
        {
        status = OK; /* All sections of appropriate sub-table were searched */
        }
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchNumRefEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISchGetEventInfoByRefEventNum
 *  Description   : This function returns the attributes of a specified reference event.
 *
 *  Parameters    : SERVICE_REF *nvod_ref
 *                : Identity of the NVOD service whose reference events are to be queried
 *                : USHORT ref_event_number
 *                : Identifies the reference event in the range of values returned by
 *                : APISchNumRefEvent().
 *                : BOOLEAN short_form_flag
 *                : Suppresses retrieval of the event's descriptor-based attributes if set.
 *                : NVOD_REF_EVENT *p_event
 *                : Return address for the event's attributes.
 *  Changes       : *p_event
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchGetEventInfoByRefEventNum(const SERVICE_REF *nvod_ref,
                                       USHORT ref_event_number,
                                       BOOLEAN short_form_flag,
                                       NVOD_GENRE_REF_EVENT *p_event)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
    DB_ACCESS_CONTROL access;
    USHORT count = 0;
    UBYTE  *section;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchGetEventInfoByRefEventNum", "Called by task %03lu", CORE_GET_TASK_ID));

    if(p_event != NULL)
    {
        if((p_event->event_name_length > 0) && (short_form_flag == FALSE))
        {
        p_event->event_name[0] = STRING_TERMINATOR;
        }
        status = InitEitRefTableAccess(&access, &section, (SERVICE_REF *)nvod_ref);
        if(status == OK)
        {
        do
        {
            /* Locate the service specified in the EIT p/f and retrieve its attributes. */
            status = ProcessNVODRefEventsEx(section, &count, ref_event_number, p_event, short_form_flag);

            /* Check if an NVOD reference descriptor was found      */
            if(status == OK)
            break;  /* found an event, break out of loop */

            status = LocateNextSection(&access, &section);
        }while(status == OK);  /* Continue with next section */

        CloseTable(&access);
        }
    }
    else
    {
        status = ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchGetEventInfoByRefEventNum", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : APISchNumTimeShiftEvent
 *  Description   : This function returns the number of time shifted events for a specific
 *                : reference event and reference service.
 *
 *  Parameters    : DVB_EVENT_REF *dvb_event_ref
 *                : USHORT *p_count
 *                : Supplied address for the returned count (accumulates with supplied value)
 *  Changes       : *p_count
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchNumTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref,
                               USHORT *p_count)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
#ifndef CORE_DISABLE_DVBSI
    DB_ACCESS_CONTROL access;
#endif

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchNumTimeShiftEvent", "Called by task %03lu", CORE_GET_TASK_ID));

#ifndef CORE_DISABLE_DVBSI
    if (p_count != NULL)
    {
        p_count[0] = 0;
        status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);
        if(status == OK)
        {
            status = ProcessTSEventQuery((DVB_EVENT_REF *)dvb_event_ref, p_count, NULL);
            CloseTable(&access);
        }
    }
    else
    {
        status = ERROR;
    }

#endif /* !CORE_DISABLE_DVBSI */
    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchNumTimeShiftEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APISchTimeShiftEvent
 *  Description   : This function returns the attributes of the specified time shifted event
 *                : from a specified reference event and service.
 *
 *  Parameters    : SERVICE_REF *nvod_ref
 *                : Identity of the NVOD reference service to be processed
 *                : USHORT reference_event_id
 *                : Identity of the reference event to be processed
 *                : USHORT ts_event_number
 *                : Identifies the event in the range of values returned
 *                : by APISchNumTimeShiftEvent()
 *                : NVOD_TIME_SHIFT_EVENT *p_event
 *                : Supplied address for the requested event attributes
 *  Changes       : *p_event
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISchTimeShiftEvent(const DVB_EVENT_REF *dvb_event_ref,
                            USHORT ts_event_number,
                            NVOD_TIME_SHIFT_EVENT *p_event)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
#ifndef CORE_DISABLE_DVBSI
    DB_ACCESS_CONTROL access;
#endif

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISchTimeShiftEvent", "Called by task %03lu", CORE_GET_TASK_ID));

#ifndef CORE_DISABLE_DVBSI
    status = OpenTable(&access, EIT_SCHED, EITSC_TIMEOUT, XCONNECTION_INVALID);

    if(status == OK)
    {
        status = ProcessTSEventQuery((DVB_EVENT_REF *)dvb_event_ref, &ts_event_number, p_event);
        CloseTable(&access);
    }
#endif /* !CORE_DISABLE_DVBSI */

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISchTimeShiftEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIPFTimeShiftedEvent
 *  Description   : This routine locates the duration and reference event identity
 *                : for either the present or following event of a time shifted
 *                : NVOD service.
 *
 *  Parameters    : const SERVICE_REF *time_shifted_service,
 *                  UBYTE present_following,
 *                  NDS_TIME *nds_time,
 *                  ULONG *duration,
 *                  USHORT *ts_event_id,
 *                  SERVICE_REF *reference_service_ref,
 *                  USHORT *reference_event_id
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIPfTimeShiftedEvent(const SERVICE_REF *time_shifted_service,
                             UBYTE present_following,
                             NDS_TIME *nds_time,
                             ULONG *duration,
                             USHORT *ts_event_id,
                             SERVICE_REF *reference_service_ref,
                             USHORT *reference_event_id)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
    DB_ACCESS_CONTROL  access;
    EVENT_INFORMATION  event_info;
    UBYTE              *section;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfTimeShiftedEvent", "Called by task %03lu", CORE_GET_TASK_ID));

    /* EIT-PF is common from the application point of view, no xconn number is given */
    status = InitEitpfTableAccess(&access, &section, (SERVICE_REF *)time_shifted_service, XCONNECTION_INVALID);

    if(status == OK)
    {
        do
        {
            status = ProcessPFEvent(section, present_following, nds_time, duration, ts_event_id);
            if(status == OK) /* The correct section (ie matching present/following) has been found */
            {
                /* Now extract the reference id's from the time_shifted_event_descriptor */
                event_info.tag = (UBYTE)DT_TIME_SHIFTED_EVENT;

                status = ProcessEventInformation(section, ts_event_id[0], &event_info);

                if(status == OK)
                {
                reference_service_ref->service_id = event_info.event.reference.service_id;
                reference_service_ref->transport_stream_id = time_shifted_service->transport_stream_id;
                reference_service_ref->original_network_id = time_shifted_service->original_network_id;
                *reference_event_id = event_info.event.reference.event_id;
                }
                break; /* Note status may NOT be OK at this point */
            }
            status = LocateNextSection(&access, &section);
        }while(status == OK);

        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfTimeShiftedEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIRefEventDescription
 *  Description   : Extract the description from the given event-descriptor.
 *
 *  Parameters    : const DVB_EVENT_REF *dvb_event_ref,
 *                  UBYTE *event_description,
 *                  UBYTE max_size
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIRefEventDescription(const DVB_EVENT_REF *dvb_event_ref,
                              UBYTE *event_description,
                              UBYTE max_size)
{
    STATUS status = ILLEGAL_FEATURE;
#ifdef ENABLE_NVOD_SUPPORT
    EVENT_INFORMATION event_info;

    event_description[0] = STRING_TERMINATOR;

    event_info.tag = (UBYTE)DT_SHORT_EVENT;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRefEventDescription", "Called by task %03lu", CORE_GET_TASK_ID));

    status = ProcessRefEventInformation(dvb_event_ref,
                                        &event_info);

    if(status == OK)
    {
        CopyDvbStringToBuffer(event_description,
                            event_info.short_event.description,
                            event_info.short_event.description_length,
                            max_size);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRefEventDescription", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));
#endif /* ENABLE_NVOD_SUPPORT */

  return(status);
}

