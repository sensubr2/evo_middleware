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
*  Task/Module Name    : DVBSI: EIT-PF access
*  File Name           : eitpf_nq.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.41  $$Author:   vimaladhithank  $$Date:   Jul 18 2007 18:33:46  $
*
******************************************************************************/

/* Standard includes */
#include <ctype.h>
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "eitscan.h"
#include "eitsc.h"
#include "rtc.h"
#include "coredbg.h"
#include "xconn.h"
#include "cmi_cmm.h"
#include "svmevent.h"
#include "core_cfg.h"
#include "crcommon.h"
#include "eitevent.h"

#ifdef IP_CMDC_SI_CLIENT
#include "oob.h"
#include "cal_sienq.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY
#include "ca_core.h"
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif /* ENABLE_MEDIA_GATEWAY */

#define ILLEGAL_SERIES_ID       (0)


void testy(void);

static STATUS ActualEventTableEnquiry(TABLE_ACCESS commence_finish, XCONNECTION xconnection);
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static STATUS WholeEventTableEnquiry(TABLE_ACCESS commence_finish, XCONNECTION xconnection);
#endif
static STATUS ProcessEventPFInformation(DVB_EVENT_REF *dvb_event_ref, EVENT_INFORMATION *event_info, XCONNECTION xconnection);
static STATUS ExtractDescriptorInfo (UBYTE *section, USHORT *bits_processed, DESC_TAG desc, UBYTE *access_info, USHORT num_bytes);

#ifdef CORE_FUTURE_USE
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static void eitpfo_test_routine(void);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#endif /* CORE_FUTURE_USE */

STATUS ProcessLangEventInformation(UBYTE *section, USHORT event_id, EVENT_INFORMATION *event_info);
#ifdef STORE_EITPF_DURING_RECORD
static void FormPartialEitPf( UBYTE* src_section, UBYTE* dest_section, USHORT *dest_length);
#endif

#ifdef DVB_EXTENDED_INFO_SUPPORT
STATUS ProcessExtendedEventPFInformation(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_extended_description, XCONNECTION xconnection, USHORT *max_size);
#endif

#ifdef PSEUDO_PF
#define MAX_EVENT_NAME_SIZE        (255)
#define SYNOPSIS_MAX_SIZE          (255)
#endif /* PSEUDO_PF */

#define EVENT_ID_LENGTH       2

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
typedef enum
{
    DVB_SERIES_NAME_DELIMITER = 0x8C,
    DVB_EPISODE_NO_DELIMITER,
    DVB_EPISODE_NAME_DELIMITER

}DVB_SERIES_LINK_DELIMITER;

#define DVB_SINGLE_BYTE_CTRL_CODE_START         (0x80)
#define DVB_SINGLE_BYTE_CTRL_CODE_END           (0x9F)

/*Extended 8859 language prefix length*/
/*8859 extended uses a 16 bit value after the DVB prefix to indicate the table,
    so tolal language prefix length becomes 3 bytes.
    Ref : http://czyborra.com/charsets/iso8859.html */
#define DVB_8859_EXT_PRE_LANGUAGE_PREFIX_LENGTH     (3)

/*Language prefix length*/
#define DEFAULT_LANGUAGE_PREFIX_LENGTH              (1)

static BOOLEAN IsLanguagePrefix(UBYTE first_char, UBYTE* lang_pref_len);
static STATUS ConvertDecimalToString(UBYTE decimal_no, UBYTE *p_dest, UBYTE* string_length);
static STATUS StrReverseByLen(UBYTE *p_string, UBYTE string_length);
static STATUS ProcessIrdetoDescInformation(const DVB_EVENT_REF *dvb_event_ref, IRDETO_SERIAL_LINK *p_irdeto_serial_link_info, XCONNECTION xconnection);
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

/***************** Extern Functions *****************************/
#ifdef ENABLE_LP64_SUPPORT
extern STATUS CLIENT_GetSeriesEpisodeNumberVisibleSeparator(_out_ UBYTE *visible_episode_num_separator);
#endif /* ENABLE_LP64_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : APIPfCommenceServiceEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfCommenceEventPFEnquiry(void)
{
    STATUS status = NOT_OK, eitpf_status;
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    STATUS eitpfo_status;
#endif

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfCommenceEventPFEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    eitpf_status  = ActualEventTableEnquiry(COMMENCE, XCONNECTION_INVALID);
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    eitpfo_status  = WholeEventTableEnquiry(COMMENCE, XCONNECTION_INVALID);

    if ((eitpf_status == OK)||(eitpfo_status == OK))
    {
        status = OK;
    }
#else
    status = eitpf_status;
#endif

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfCommenceEventPFEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    /* From the API point of view, EIT-PF is a common table, no xconn given */
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIPfFinishServiceEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfFinishEventPFEnquiry(void)
{
    STATUS status;
    /* From the API point of view, EIT-PF is a common table, no xconn given */
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfFinishEventPFEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = ActualEventTableEnquiry(FINISH, XCONNECTION_INVALID);
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
       status |= WholeEventTableEnquiry(FINISH, XCONNECTION_INVALID);
#endif

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfFinishEventPFEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ActualEventTableEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ActualEventTableEnquiry(TABLE_ACCESS commence_finish, XCONNECTION xconnection)
{
  static DB_ACCESS_CONTROL access;
  STATUS status;

  if(commence_finish == COMMENCE)
  {
    status = OpenTable(&access, EIT_PF, EITPF_TIMEOUT, xconnection);

    if(status == DB_TABLE_OPEN)
    {
      status = OK;
    }
  }
  else
  {
    status = CloseTable(&access);
    if(status == DB_TABLE_CLOSED)
    {
      status = OK;
    }
  }

  return(status);
}

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
/*******************************************************************************
 *
 *  Function Name : WholeEventTableEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS WholeEventTableEnquiry(TABLE_ACCESS commence_finish, XCONNECTION xconnection)
{
  static DB_ACCESS_CONTROL access;
  STATUS status;

  if(commence_finish == COMMENCE)
  {
    status = OpenTable(&access, EIT_PFO, EITPF_TIMEOUT, xconnection);

    if(status == DB_TABLE_OPEN)
    {
      status = OK;
    }
  }
  else
  {
    status = CloseTable(&access);
    if(status == DB_TABLE_CLOSED)
    {
      status = OK;
    }
  }

  return(status);
}
#endif


/*******************************************************************************
 *
 *  Function Name : APIPfPfEvent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfEvent(const SERVICE_REF *service_ref, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id)
{
  DB_ACCESS_CONTROL access;
  STATUS status;
  UBYTE *section;

  event_id[0] = 0xFFFF;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfEvent", "Called by task %03lu", CORE_GET_TASK_ID));

  /* From the API point of view, EIT-PF is a common table, no xconnection given */
  status = InitEitpfTableAccess(&access, &section, (SERVICE_REF *)service_ref, XCONNECTION_INVALID);

  if(status == OK)
  {
    do
    {
      status = ProcessPFEvent(section, present_following, nds_time, duration, event_id);

      if(status == OK)
      {
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    if (status != OK)
    {
        status = InitEitpfoTableAccess(&access, &section, (SERVICE_REF *)service_ref, XCONNECTION_INVALID);
        if(status == OK)
        {
        do
        {
          status = ProcessPFEvent(section, present_following, nds_time, duration, event_id);
          if(status == OK)
          {
            break;
          }
          status = LocateNextSection(&access, &section);
        }while(status == OK);
        CloseTable(&access);
        }
    }
#endif
    if (0xFFFF == *event_id)
    {
        status = NOT_OK;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfEvent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    if (status != OK)
    {
        status = NOT_OK;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIPfEventName
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfEventName(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_name, UBYTE max_size)
{
    EVENT_INFORMATION event_info;
    STATUS status;

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
    IRDETO_SERIAL_LINK irdeto_serial_link_info = { 0 };
    USHORT serial_link_event_cnt = 0;
    UBYTE series_link_event_name[DIS_MAX_DVB_STRING_LENGTH + DIS_MAX_DELIMITER_LENGTH] = { 0 };
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

    event_name[0] = STRING_TERMINATOR;

    event_info.tag = (UBYTE)DT_SHORT_EVENT;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfEventName", "Called by task %03lu", CORE_GET_TASK_ID));

    /* From the application point of view, EIT-PF is a common table, no xconn given */
    status = ProcessEventPFInformation((DVB_EVENT_REF *)dvb_event_ref, &event_info, XCONNECTION_INVALID);

    if(status == OK)
    {
#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
        if(ProcessIrdetoDescInformation(dvb_event_ref, &irdeto_serial_link_info, XCONNECTION_INVALID) == OK)
        {
            UpdateSeriesLinkNameByEpisodeNo(irdeto_serial_link_info,
                                            (const UBYTE *)&event_info.short_event.name[0],
                                            event_info.short_event.name_length,
                                            &series_link_event_name[0],
                                            &serial_link_event_cnt);

            /* assign data to xc_info */
            CopyDvbStringToBuffer(event_name,
                                  series_link_event_name,
                                  serial_link_event_cnt,
                                  max_size);
        }
        else
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */
        {
            CopyDvbStringToBuffer(event_name,
                      event_info.short_event.name,
                      event_info.short_event.name_length,
                      max_size);
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfEventName", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIPfEventDescription
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE max_size)
{
  EVENT_INFORMATION event_info;
  STATUS status;

  event_description[0] = STRING_TERMINATOR;

  event_info.tag = (UBYTE)DT_SHORT_EVENT;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfEventDescription", "Called by task %03lu", CORE_GET_TASK_ID));

  /* From the application point of view, EIT-PF is a common table, no xconn given */
  status = ProcessEventPFInformation((DVB_EVENT_REF *)dvb_event_ref, &event_info, XCONNECTION_INVALID);

  if(status == OK)
  {
    CopyDvbStringToBuffer(event_description,
                          event_info.short_event.description,
                          event_info.short_event.description_length,
                          max_size);
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfEventDescription", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIPfEventRating
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfEventRating(const DVB_EVENT_REF *dvb_event_ref, UBYTE *parental_rating)
{
  EVENT_INFORMATION event_info;
  STATUS status;

  parental_rating[0] = RATING_NONE;
  event_info.tag = (UBYTE)DT_PARENTAL_RATING;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfEventRating", "Called by task %03lu", CORE_GET_TASK_ID));

  /* From the application point of view, EIT-PF is a common table, no xconn given*/
  status = ProcessEventPFInformation((DVB_EVENT_REF *)dvb_event_ref, &event_info, XCONNECTION_INVALID);

  if(status == OK)
  {
    parental_rating[0] = event_info.event.parental_rating;
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfEventRating", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIPfEventContent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIPfEventContent(const DVB_EVENT_REF *dvb_event_ref, UBYTE *content, UBYTE *user)
{
  EVENT_INFORMATION event_info = {0};
  STATUS status;

  content[0] = 0;
  user[0] = 0;
  event_info.tag = (UBYTE)DT_CONTENT;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPfEventContent", "Called by task %03lu", CORE_GET_TASK_ID));

  /* From the application point of view, EIT-PF is a common table, no xconn given */
  status = ProcessEventPFInformation((DVB_EVENT_REF *)dvb_event_ref, &event_info, XCONNECTION_INVALID);

  if(status == OK)
  {
    content[0] = event_info.event.content.content;
    user[0] = event_info.event.content.user;
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPfEventContent", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessPFEvent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessPFEvent(UBYTE *section, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id)
{
  EIT_HEADER eithead;
  EVENT_HEADER event_head;
  STATUS status = NOT_AVAILABLE;
  USHORT bits_processed = 0;
#ifdef ENABLE_ISDBTb_SUPPORT
    BOOLEAN is_home_network = TRUE;
#endif /* ENABLE_ISDBTb_SUPPORT */

  (void) ExtractEitHeader(section, &bits_processed, &eithead);

  if(eithead.section_number == present_following)
  {
    if(eithead.end_of_section > (SIZE_EMPTY_EIT_SECTION * BITS_IN_BYTE))
    {
      (void) ExtractEventHeader(section, &bits_processed, &event_head);

      nds_time->mjd = event_head.start_day;
      nds_time->mutc = event_head.start_time;

#ifdef ENABLE_ISDBTb_SUPPORT
      is_home_network = IsHomeNetwork(eithead.original_network_id);
      if(is_home_network == FALSE)
      {
          status = ConvertLocalTimeToUtcTime(nds_time);
      }
#endif /* ENABLE_ISDBTb_SUPPORT */

      *duration = event_head.duration;
      *event_id = event_head.event_id;
      status = OK;
    }
    else /* empty section */
    {
      nds_time->mutc = 0;
      *duration = 0;
    }
  }
  return(status);
}

/*******************************************************************************
 *  Function Name : APIPfGetRecordReplayAccessInfo
 *  Description   : This will parse record replay desc
 ******************************************************************************/
STATUS APIPfGetRecordReplayAccessInfo(DESC_INPUT_DATA desc_input, UBYTE *access_info, UBYTE num_bytes)
{
    STATUS status = NOT_OK;
    BOOLEAN desc_found = FALSE;
    EIT_HEADER eithead = {0};
    EVENT_HEADER event_head = {0};
    DB_ACCESS_CONTROL access = {0};
    SERVICE_REF service_ref = {0};
    USHORT bits_processed = 0;
    UBYTE *section = NULL;
    UBYTE descriptor_loop_count = 0;

    if ((LOCATE_SERVICE_REF == desc_input.tag || LOCATE_EVENT_REF == desc_input.tag) &&
        (NULL != access_info))
    {
        service_ref.service_id           =  desc_input.type.event_ref->service_id;
        service_ref.transport_stream_id  = desc_input.type.event_ref->transport_stream_id;
        service_ref.original_network_id  = desc_input.type.event_ref->original_network_id;

        if ( desc_input.desc_num == 0 )
        {
            desc_input.desc_num = 1;
        }

        status = InitEitpfTableAccess(&access, &section, &service_ref, XCONNECTION_INVALID);
        if (OK == status)
        {
            while(OK == status)
            {
                bits_processed = 0; /* reset it , needed while searching for following section*/
                (void) ExtractEitHeader(section, &bits_processed, &eithead);

                while(bits_processed < eithead.end_of_section)
                {
                    (void)ExtractEventHeader(section, &bits_processed, &event_head);
                    while((bits_processed < event_head.end_of_event) && (TRUE != desc_found))
                    {
                        status = ExtractDescriptorInfo (section, &bits_processed, DT_XTV_RECORD_REPLAY, access_info, num_bytes);
                        /* compare event id */
                        if ((OK == status) && (desc_input.type.event_ref->event_id == event_head.event_id))
                        {
                            descriptor_loop_count++;
                            if(descriptor_loop_count == desc_input.desc_num)
                            {
                                desc_found = TRUE;
                            }
                        }
                    }
                    /* break out of the section */
                    break;
                }
                if (TRUE == desc_found)
                {
                    /* If we are here means we have found the requested descriptor */
                    break;
                }
                status = LocateNextSection(&access, &section);
            }
            CloseTable(&access);
        }
    }
    return(status);
}

static STATUS ExtractDescriptorInfo (UBYTE *section, USHORT *bits_processed, DESC_TAG desc, UBYTE *access_info,USHORT num_bytes)
{
    DESCRIPTOR_HEAD desc_head = {0};
    static BOOLEAN NDS_private_data_specifier = FALSE;
    STATUS status = NOT_OK;

    ExtractDescriptorHeader(section, bits_processed, &desc_head);
    switch (desc_head.tag)
    {
        case DT_XTV_RECORD_REPLAY:
            if (desc_head.tag == desc && NDS_private_data_specifier == TRUE)
            {
                /* as per current spec, desc_head.length should not be more than MAX_RECORD_REPLAY_INFO_LENGTH*/
                if(num_bytes > desc_head.length)
                {
                    num_bytes = desc_head.length;
                }

                /* Copy the data available onto the output buffer */
                memcpy(access_info,&(section[(*bits_processed) >> BITS_TO_BYTES]),num_bytes);
                status = OK;
                /* Reset NDS_private value so that it can be used later */
                NDS_private_data_specifier=FALSE;
            }
            break;
        case DT_PRIVATE_DATA_SPECIFIER:
            NDS_private_data_specifier =
                (NDS_PRIVATE_DATA_SPECIFIER == RetrieveLongFromSection(section, bits_processed))?
                TRUE: FALSE;
            break;
        default:
            break;
    }
    *bits_processed = desc_head.end_of_descriptor;
    return status;
}

#ifdef PSEUDO_PF
/*******************************************************************************
 *
 *  Function Name : ExtractPFInfo
 *  Description   : This will parse the pseudo PF section information
 *                  and returns into a structure.
 *
 *  Parameters    : service_ref, grid_event,description,
 *                  present_following, xconnection
 *  Changes       : grid_event,description
 *  Returns       : OK if successful
 *
 ******************************************************************************/
STATUS ExtractPFInfo( SERVICE_REF service_ref, GENRE_SCH_GRID_EVENT *grid_event, UBYTE *description, UBYTE present_following, XCONNECTION xconnection)
{
    STATUS status = EVENT_UNAVAILABLE;
    USHORT bits_processed = 0;
    EIT_HEADER eithead;
    EVENT_HEADER event_head;
    DB_ACCESS_CONTROL access;
    DESCRIPTOR_HEAD desc;
    UBYTE *section;
    EVENT_INFORMATION event_info;
    UBYTE current_language = ENQ_NO_MATCH;
    ULONG data_specifier = 0;
    BOOLEAN NDS_private_data_specifier = FALSE;

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
    BOOLEAN irdeto_serial_link_event = FALSE;
    IRDETO_SERIAL_LINK irdeto_serial_link_info = { 0 };
    USHORT serial_link_event_cnt = 0;
    UBYTE series_link_event_name[DIS_MAX_DVB_STRING_LENGTH + DIS_MAX_DELIMITER_LENGTH] = { 0 };
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

    status = InitEitpfTableAccess(&access, &section, &service_ref, xconnection);

    if(OK == status)
    {
        do
        {
            bits_processed = 0; /* reset it , needed while searching for following section*/
            (void) ExtractEitHeader(section, &bits_processed, &eithead);

            if(present_following == eithead.section_number)
            {
                if(eithead.end_of_section > (SIZE_EMPTY_EIT_SECTION * BITS_IN_BYTE))
                {
                    (void) ExtractEventHeader(section, &bits_processed, &event_head);

                    grid_event->event_start_day= event_head.start_day;
                    grid_event->event_start_time= event_head.start_time;
                    grid_event->event_duration= event_head.duration;
                    grid_event->event_id= event_head.event_id;
                    while(bits_processed < event_head.end_of_event)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);
                        switch (desc.tag)
                        {
                            case DT_SHORT_EVENT:
                                {
                                    /* initialise lengths to zero in case match is never found */
                                    event_info.short_event.name_length = 0;
                                    event_info.short_event.description_length = 0;
                                    status = ExtractShortEventDescriptor(section, &bits_processed, &event_info, &current_language);
                                    (void)CopyDvbStringToBuffer(
                                                   grid_event->event_name,
                                                   event_info.short_event.name,
                                                   event_info.short_event.name_length,
                                                   MAX_EVENT_NAME_SIZE);

                                    (void)CopyDvbStringToBuffer(
                                                   description,
                                                   event_info.short_event.description,
                                                   event_info.short_event.description_length,
                                                   SYNOPSIS_MAX_SIZE);

                                }
                                break;

                            case DT_PARENTAL_RATING:
                                status = ExtractParentalRatingDescriptor(section, &bits_processed, &event_info, &desc);
                                grid_event->event_rating = event_info.event.parental_rating;
                                break;
                            case DT_PRIVATE_DATA_SPECIFIER:
                                data_specifier = (ULONG)RetrieveByteFromSection(section, &bits_processed)* LONG_OFFSET;
                                data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed)* SHORT_OFFSET;
                                data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed)* BYTE_OFFSET;
                                data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed);
                                if(data_specifier == NDS_PRIVATE_DATA_SPECIFIER)
                                {
                                    NDS_private_data_specifier = TRUE;
                                }
                                else
                                {
                                    NDS_private_data_specifier = FALSE;
                                }
                                break;
                            case DT_CONTENT:
                                status = ExtractContentDescriptor(section, &bits_processed, &event_info, &desc,NDS_private_data_specifier);
                                grid_event->event_genre = event_info.event.content.content;
                                grid_event->event_content= event_info.event.content.user;
                                break;

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
                            /*CQ1718341-Modification of Series Link name conversion*/
                             case DT_IRDETO_SERIAL_LINK_DESCRIPTOR:
                                ExtractIrdetoSeriesLinkDescriptor(section, &bits_processed, &irdeto_serial_link_info, desc.end_of_descriptor);
                                irdeto_serial_link_event = TRUE;
                             break;
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

                            default:
                                break;
                        }
                        bits_processed = desc.end_of_descriptor;
                    }

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
                    /*CQ1718341-Modification of Series Link name conversion*/
                    if(TRUE == irdeto_serial_link_event)
                    {
                        memset((void*)grid_event->event_name, 0x00, MAX_EVENT_NAME_SIZE);

                        UpdateSeriesLinkNameByEpisodeNo(irdeto_serial_link_info,
                                                        (const UBYTE *)&event_info.short_event.name[0],
                                                        event_info.short_event.name_length,
                                                        &series_link_event_name[0],
                                                        &serial_link_event_cnt);

                        irdeto_serial_link_event = FALSE;

                        (void)CopyDvbStringToBuffer(grid_event->event_name,
                                                    series_link_event_name,
                                                    serial_link_event_cnt,
                                                    MAX_EVENT_NAME_SIZE);
                    }
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

                    break; /* Got present_following/requested event information. so break here */
                }
            }
            status = LocateNextSection(&access, &section);
        }while(status == OK);
        CloseTable(&access);
    }
    return(status);
}
#endif

#ifdef DVB_EXTENDED_INFO_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ProcessExtendedEventPFInformation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessExtendedEventPFInformation(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_extended_description, XCONNECTION xconnection, USHORT *max_size)
{
    DB_ACCESS_CONTROL access;
    SERVICE_REF service_ref;
    UBYTE match;
    STATUS status;
    UBYTE *section;
    EIT_HEADER eithead;
    DESCRIPTOR_HEAD desc;
    EVENT_HEADER event_head;
    USHORT bits_processed = 0;
    USHORT required_size = *max_size;

    match = ENQ_NO_MATCH;
    service_ref.service_id = dvb_event_ref->service_id;
    service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
    service_ref.original_network_id = dvb_event_ref->original_network_id;
    if ((status = InitEitpfTableAccess(&access,  &section, &service_ref, xconnection)) == OK)
    {
        do
        {
            status = EVENT_UNAVAILABLE;
            bits_processed = 0;
            /* table is open and we can extract the data */
            (void)ExtractEitHeader(section, &bits_processed, &eithead);
            while(bits_processed < eithead.end_of_section)
            {
                (void)ExtractEventHeader(section, &bits_processed, &event_head);
                if(event_head.event_id == dvb_event_ref->event_id)
                {
                    status = ERR_NO_DESCRIPTOR;
                    while((bits_processed < event_head.end_of_event))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        /* irrispective of which descriptor is found process it */
                        switch(desc.tag)
                        {
                            case DT_EXTENDED_EVENT:
                                status = ExtractExtendedEventDescriptor(section, &bits_processed, (XUCHAR *)event_extended_description, &match, required_size, max_size);
                            break;

                            default:
                            break;
                        }
                        bits_processed = desc.end_of_descriptor;
                    }
                    break;
                }
                bits_processed = event_head.end_of_event;
            }
            /* ULive01935083:Issues related to text truncation */
            /* If the any one of the language gets matched then make the status to OK */
            if(match > ENQ_NO_MATCH)
            {
                status = OK;
            }
            if(status == OK || status == ERR_NO_DESCRIPTOR)
            {
                break;
            }

            status = LocateNextSection(&access, &section);
        }while(status == OK);
        CloseTable(&access);
    }
    if (status != OK)
    {
        /*ULive01474627:CLONE of 1472540: [LAB] In guide and PF banner only first letter of the synopsis is displayed */
        /* We are not supposed to modify the max_size here. */
        status = DATA_NOT_AVAILABLE;
    }
    else
    {
    /* ULive01300093 : The max size contains the size of the extended event information excluding the NULL terminator's length.
    This happens in case retrieving extended event info from EIT PF, because the size added is descriptor wise and same as the descriptor text length.
     So proper size for the NULL terminator is added to avoid the junk character display at the end of the string*/
        if(event_extended_description[0] == DVB_UNICODE_PRE)
        {
            *max_size += UNICODE_TERMINATOR_LENGTH;
        }
        else
        {
            *max_size += STANDARD_TERMINATOR_LENGTH;
        }
    }
    return status;
}
#endif
/*******************************************************************************
 *
 *  Function Name : ProcessEventPFInfomation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessEventPFInformation(DVB_EVENT_REF *dvb_event_ref, EVENT_INFORMATION *event_info, XCONNECTION xconnection)
{
  DB_ACCESS_CONTROL access;
  SERVICE_REF service_ref;
  STATUS status;
  UBYTE *section;

  service_ref.service_id = dvb_event_ref->service_id;
  service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
  service_ref.original_network_id = dvb_event_ref->original_network_id;

  status = InitEitpfTableAccess(&access, &section, &service_ref, xconnection);

  if(status == OK)
  {
    do
    {
      if(event_info->tag == (UBYTE)DT_SHORT_EVENT)
      {
        status = ProcessLangEventInformation(section, dvb_event_ref->event_id, event_info);
      }
      else
      {
        status = ProcessEventInformation(section, dvb_event_ref->event_id, event_info);
      }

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
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
  if (status != OK)
      {
            status = InitEitpfoTableAccess(&access, &section, &service_ref, xconnection);

          if(status == OK)
          {
            do
            {
              if(event_info->tag == (UBYTE)DT_SHORT_EVENT)
              {
                status = ProcessLangEventInformation(section, dvb_event_ref->event_id, event_info);
              }
              else
              {
                status = ProcessEventInformation(section, dvb_event_ref->event_id, event_info);
              }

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
      }
#endif
  return(status);
}


#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ProcessIrdetoDescInformation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessIrdetoDescInformation(const DVB_EVENT_REF *dvb_event_ref, IRDETO_SERIAL_LINK *p_irdeto_serial_link_info, XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    SERVICE_REF service_ref;
    UBYTE *section;
    EIT_HEADER eithead;
    DESCRIPTOR_HEAD desc;
    EVENT_HEADER event_head;
    STATUS status = EVENT_UNAVAILABLE;
    USHORT bits_processed = 0;
    CRID_INFO crid_info;
    DVB_EVENT_REF dvb_ref;

    dvb_ref.event_id = dvb_event_ref->event_id;
    dvb_ref.service_id = dvb_event_ref->service_id;
    dvb_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
    dvb_ref.original_network_id = dvb_event_ref->original_network_id;



    service_ref.service_id = dvb_event_ref->service_id;
    service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
    service_ref.original_network_id = dvb_event_ref->original_network_id;

    status = InitEitpfTableAccess(&access, &section, &service_ref, xconnection);

    if(status == OK)
    {
        do
        {
            bits_processed = 0;
            status = EVENT_UNAVAILABLE;

            (void) ExtractEitHeader(section, &bits_processed, &eithead);

            while((bits_processed < eithead.end_of_section) && (status == EVENT_UNAVAILABLE))
            {
                (void) ExtractEventHeader(section, &bits_processed, &event_head);

                if(event_head.event_id == dvb_event_ref->event_id)
                {
                    status = ERR_NO_DESCRIPTOR;
                    while(bits_processed < event_head.end_of_event)
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &desc);

                        if(desc.tag == DT_IRDETO_SERIAL_LINK_DESCRIPTOR)
                        {
                            ExtractIrdetoSeriesLinkDescriptor(section, &bits_processed, p_irdeto_serial_link_info, desc.end_of_descriptor);
                            bits_processed = event_head.end_of_event;


                            if(ExtractSeriesInfo(dvb_ref, &crid_info) == OK)
                            {

                                if(crid_info.series_id != ILLEGAL_SERIES_ID)
                                {

                                        status = OK;
                                }
                            }

                        }
                        else
                        {
                            bits_processed = desc.end_of_descriptor;
                        }
                    }
                }

                bits_processed = event_head.end_of_event;
            }

            if(status == OK)
            {
                break;
            }

            status = LocateNextSection(&access, &section);

        }while(status == OK);

        CloseTable(&access);
    }

    return(status);
}
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : ProcessEventInfomation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessEventInformation(UBYTE *section, USHORT event_id, EVENT_INFORMATION *event_info)
{
  STATUS status = EVENT_UNAVAILABLE;
  UBYTE match;
  USHORT bits_processed = 0;
  EIT_HEADER eithead;
  DESCRIPTOR_HEAD desc;
  EVENT_HEADER event_head;
  ULONG data_specifier = 0;
  BOOLEAN NDS_private_data_specifier = FALSE;


  (void) ExtractEitHeader(section, &bits_processed, &eithead);
  while((bits_processed < eithead.end_of_section) && (status == EVENT_UNAVAILABLE))
  {
    (void) ExtractEventHeader(section, &bits_processed, &event_head);

    if(event_head.event_id == event_id)
    {
      status = ERR_NO_DESCRIPTOR;
      if(event_info->tag == (UBYTE)DT_SHORT_EVENT)
      {
        /* initialise lengths to zero in case match is never found */
        event_info->short_event.name_length = 0;
        event_info->short_event.description_length = 0;
        match = ENQ_NO_MATCH;
        while (bits_processed < event_head.end_of_event)
        {
          ExtractDescriptorHeader(section, &bits_processed, &desc);
          if (desc.tag == (UBYTE)DT_SHORT_EVENT)
          {
            ExtractShortEventDescriptor(section, &bits_processed, event_info, &match);
          }
          bits_processed = desc.end_of_descriptor;
        }
        if(match > ENQ_NO_MATCH)
        {
          status = OK;
        }
      }
      else
      {
        while((bits_processed < event_head.end_of_event) && (status == ERR_NO_DESCRIPTOR))
        {
          ExtractDescriptorHeader(section, &bits_processed, &desc);
          if((desc.tag == event_info->tag) || (desc.tag == DT_PRIVATE_DATA_SPECIFIER))
          {
            switch (desc.tag)
            {
              case DT_PARENTAL_RATING:
                status = ExtractParentalRatingDescriptor(section, &bits_processed, event_info, &desc);
                break;
              case DT_PRIVATE_DATA_SPECIFIER:
                 data_specifier = (ULONG)RetrieveByteFromSection(section, &bits_processed)* LONG_OFFSET;
                 data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed)* SHORT_OFFSET;
                 data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed)* BYTE_OFFSET;
                 data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed);
                 if( data_specifier == NDS_PRIVATE_DATA_SPECIFIER )
                 {
                     NDS_private_data_specifier = TRUE;
                 }
                 else
                 {
                     NDS_private_data_specifier = FALSE;
                 }
                break;
              case DT_CONTENT:
                status = ExtractContentDescriptor(section, &bits_processed, event_info, &desc , NDS_private_data_specifier);
                break;
              case DT_TIME_SHIFTED_EVENT:
                status = ExtractTimeShiftedEventDescriptor(section, &bits_processed, event_info, &desc);
                break;

              default: /* case should never exist */
                status = ERROR;
                break;
            }
          }
          bits_processed = desc.end_of_descriptor;
        }
      }
    }
    bits_processed = event_head.end_of_event;
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractContentDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractContentDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, DESCRIPTOR_HEAD *desc, BOOLEAN nds_specifier)
{
  event_info->event.content.content = RetrieveByteFromSection(section, bits_processed);
  /* the user data is called the genre flags by the app,
     it is used to reference the funky little bitmaps which
     are displayedf depending on the content of the event,
     i.e. violence, bad language, pet sacrifice etc. */
     if((nds_specifier == TRUE)
        || (core_config_params.ignore_nds_private_data_specifier == TRUE))
     {
         event_info->event.content.user = RetrieveByteFromSection(section, bits_processed);
     }
  bits_processed[0] = desc->end_of_descriptor;
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ExtractParentalRatingDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractParentalRatingDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, DESCRIPTOR_HEAD *desc)
{
  STATUS status = WARN_NOT_AVAILABLE;
  ULONG country;
  UBYTE rating;

  event_info->event.parental_rating = RATING_NONE;

  while(bits_processed[0] < desc->end_of_descriptor)
  {
    country = RetrieveCountryCodeFromSection(section, bits_processed);
    rating = RetrieveByteFromSection(section, bits_processed);

    if(country == g_preferred_storage.country)
    {
      event_info->event.parental_rating = rating;
      status = OK;
      break;
    }

    if(country == ALL_COUNTRIES)
    {
      event_info->event.parental_rating = rating;
      status = OK;
    }
  }

  bits_processed[0] = desc->end_of_descriptor;

  return(status);
}
/*******************************************************************************
 *
 *  Function Name : ExtractEitHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractEitHeader(UBYTE *section, USHORT *bits_processed, EIT_HEADER *eithead)
{

  bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
  eithead->end_of_section     = (USHORT)((((RetrieveThreeNibblesFromSection(section, bits_processed)) - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE));
  eithead->service_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT);
  eithead->section_number = RetrieveByteFromSection(section, bits_processed);
  bits_processed[0] += BITS_LAST_SECTION_NUM;
  eithead->transport_stream_id = RetrieveShortFromSection(section, bits_processed);
  eithead->original_network_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += (BITS_LAST_SECTION_NUM + BITS_TABLE_ID);
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ExtractEventHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractEventHeader(UBYTE *section, USHORT *bits_processed, EVENT_HEADER *eventhead)
{
  eventhead->event_id = RetrieveShortFromSection(section, bits_processed);
  eventhead->start_day = RetrieveShortFromSection(section, bits_processed);
  eventhead->start_time = BcdTimeToBinary(RetrieveThreeBytesFromSection(section, bits_processed));
  eventhead->duration = BcdTimeToBinary(RetrieveThreeBytesFromSection(section, bits_processed));
  eventhead->running_status =  RetrieveByteBitsFromSection(section, bits_processed, 3);
  eventhead->free_ca_mode =  RetrieveByteBitsFromSection(section, bits_processed, 1);
  eventhead->end_of_event = RetrieveThreeNibblesFromSection(section, bits_processed);
 eventhead->end_of_event = (USHORT)((eventhead->end_of_event * BITS_IN_BYTE) + bits_processed[0]);
  return(OK);
}

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
/*******************************************************************************
 *
 *  Function Name : InitEitpfoTableAccess
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS InitEitpfoTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section, SERVICE_REF *service_ref, XCONNECTION xconnection)
{
  TID_EXTENSIONS tid_extensions;
  STATUS status;

  tid_extensions.table_id_extension_1 = service_ref->service_id;
  tid_extensions.table_id_extension_2 = service_ref->transport_stream_id;
  tid_extensions.table_id_extension_3 = service_ref->original_network_id;
  tid_extensions.sub_table_id_mask = EXTENSIONS_123;

  status = OpenTable(access, EIT_PFO, EITPF_TIMEOUT, xconnection);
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
#endif

/*******************************************************************************
 *
 *  Function Name : InitEitpfTableAccess
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS InitEitpfTableAccess(DB_ACCESS_CONTROL *access, UBYTE **section, SERVICE_REF *service_ref, XCONNECTION xconnection)
{
    TID_EXTENSIONS tid_extensions;
    STATUS status  = NOT_OK;

    tid_extensions.table_id_extension_1 = service_ref->service_id;
    tid_extensions.table_id_extension_2 = service_ref->transport_stream_id;
    tid_extensions.table_id_extension_3 = service_ref->original_network_id;
    tid_extensions.sub_table_id_mask    = EXTENSIONS_123;

    if(XCONNECTION_INVALID == xconnection)
    {
        /* ULive01717118 - CLONE of 1715628: In IP mode Service name is not
         * displayed to the tuned service.
         */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        if(OK == XCGetXconnOfServiceByType(&xconnection, service_ref, XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE))
        {
            status = OpenTable(access, EIT_PF, EITPF_TIMEOUT, xconnection);
        }
#else
        if(OK == XCGetXconnOfServiceByType(&xconnection, service_ref, XCONNTYPE_LIVE_VIEWING))
        {
            status = OpenTable(access, EIT_PF, EITPF_TIMEOUT, xconnection);
        }
        if(status != OK)
        {
            if(OK == XCGetXconnOfServiceByType(&xconnection, service_ref, XCONNTYPE_SCHEDULED_RECORD))
            {
                status = OpenTable(access, EIT_PF, EITPF_TIMEOUT, xconnection);
            }
        }
#endif
    }
    else
    {
        status = OpenTable(access, EIT_PF, EITPF_TIMEOUT, xconnection);
    }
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
    if(status  == DB_SUB_TABLE_UNAVAILABLE)
    {
        status = OpenTable(access, EIT_REF, EITREF_TIMEOUT, xconnection);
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
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractShortEventDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractShortEventDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, UBYTE *match)
{
  STATUS status = ERR_NO_DESCRIPTOR;
  UBYTE local_match;

    local_match = TextLanguageMatch(RetrieveThreeBytesFromSection(section, bits_processed));

    if(local_match > *match)
    {
        *match = local_match;
        event_info->short_event.name_length = RetrieveByteFromSection(section, bits_processed);

        (void)memcpy((void*)event_info->short_event.name,
                     (const void*)&section[bits_processed[0] >> BITS_TO_BYTES],
                     event_info->short_event.name_length);

        bits_processed[0] += (event_info->short_event.name_length * (USHORT)BITS_IN_BYTE);
        event_info->short_event.description_length = RetrieveByteFromSection(section, bits_processed);

        (void)memcpy((void*)event_info->short_event.description,
                     (const void*)&section[bits_processed[0] >> BITS_TO_BYTES],
                     event_info->short_event.description_length);

        status = OK;
    }
    return(status);
}

#ifdef DVB_EXTENDED_INFO_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ExtractExtendedEventDescriptor
 *  Description   : To extract extended event information from the EIT sections
 *
 *  Parameters    : section - pointer for the section data
 *                  bits_processed - number of bits processd in the section
 *                  event_extended_description - out pointer where the extended
 *                  needs to be returned.
 *                  match - previous match value for the descriptor.
 *  Changes       : NA
 *  Returns       : ERR_NO_DESCRIPTOR - If descriptor not available
 *                  OK - If descriptor is available
 ******************************************************************************/
STATUS ExtractExtendedEventDescriptor(UBYTE *section, USHORT *bits_processed, XUCHAR *event_extended_description, UBYTE *match, USHORT max_size, USHORT *return_size)
{
    STATUS status = ERR_NO_DESCRIPTOR;
    UBYTE local_match;
    UBYTE present_desc_number, last_desc_number;
    UBYTE length_items = 0;
    UBYTE desc_text_char_length = 0;
    UBYTE stream_desc_text_char_length = 0;
    static USHORT total_extended_length = 0;
    static UBYTE required_desc_number = 0;
#ifdef DVB_ITEM_DESC_SUPPORT
    static UBYTE text_desc_num = 0;
    UBYTE item_desc[MAX_ITEM_DESC_LENGTH] = {0};
#endif

    last_desc_number     = RetrieveByteFromSection(section,bits_processed);
    present_desc_number  = (last_desc_number & SI_UPPER_NIBBLE_MASK) >> SHIFT_4BITS;
    last_desc_number     = last_desc_number & SI_LOWER_NIBBLE_MASK;

    local_match = TextLanguageMatch(RetrieveThreeBytesFromSection(section, bits_processed));

    if(local_match >= *match)
    {
        *match = local_match;

        /* Extract length of item char */
        length_items = RetrieveByteFromSection(section, bits_processed);
#ifdef DVB_ITEM_DESC_SUPPORT
        /*ULive01299628:Item descriptor support in extended event descriptor*/
        if(length_items != 0)
        {
            memcpy((UBYTE*)&item_desc[0],(UBYTE*)&section[bits_processed[0] >> 3],
                    sizeof(UBYTE) * length_items);
        }
#endif
        /* desc_text_char_length = section[bytes_proc];*/
        bits_processed[0] += ((length_items) * (USHORT)BITS_IN_BYTE);

        stream_desc_text_char_length = RetrieveByteFromSection(section, bits_processed);
        desc_text_char_length = stream_desc_text_char_length;
        if (required_desc_number == present_desc_number)
        {
#ifdef DVB_ITEM_DESC_SUPPORT
            /*ULive01299628:Item descriptor support in extended event descriptor*/
            if(length_items != 0)
            {
                text_desc_num++;
                ProcessItemDescEitPFAndCopy(&item_desc[0], length_items, event_extended_description,
                                    &total_extended_length, text_desc_num, max_size);
                if(desc_text_char_length != 0)
                {
                    if(section[bits_processed[0] >> 3] == DVB_8859_EXT_PRE)
                    {
                        bits_processed[0] += ((DVB_EXT_PREFIX_LEN) * (USHORT)BITS_IN_BYTE);
                        desc_text_char_length -= DVB_EXT_PREFIX_LEN;
                    }
                    else if((section[bits_processed[0] >> 3] >= DVB_CYRILLIC_PRE) &&
                            (section[bits_processed[0] >> 3] <= HIGHEST_DVB_PREFIX))
                    {
                        bits_processed[0] += ((DVB_PREFIX_LEN) * (USHORT)BITS_IN_BYTE);
                        desc_text_char_length -= DVB_PREFIX_LEN;
                    }
                }
                desc_text_char_length = CALCULATE_BYTES_TO_COPY((total_extended_length + 2), desc_text_char_length, max_size);
                /* Copy the data to the "dvb_extended_info_buffer" buffer */
                CopyDvbStringToBufferWithoutPrefix((UBYTE*)&event_extended_description[total_extended_length],
                                      (UBYTE*)&section[bits_processed[0] >> 3],
                                      sizeof(UBYTE) * desc_text_char_length, max_size);
            }
            else
#endif
            {
#ifdef DVB_ITEM_DESC_SUPPORT
                if (desc_text_char_length != 0 && text_desc_num != 0)
                {
                    if(section[bits_processed[0] >> 3] == DVB_8859_EXT_PRE)
                    {
                        bits_processed[0] += ((DVB_EXT_PREFIX_LEN) * (USHORT)BITS_IN_BYTE);
                        desc_text_char_length -= DVB_EXT_PREFIX_LEN;
                    }
                    else if((section[bits_processed[0] >> 3] >= DVB_CYRILLIC_PRE) &&
                            (section[bits_processed[0] >> 3] <= HIGHEST_DVB_PREFIX))
                    {
                        bits_processed[0] += ((DVB_PREFIX_LEN) * (USHORT)BITS_IN_BYTE);
                        desc_text_char_length -= DVB_PREFIX_LEN;
                    }
                }
#endif
                desc_text_char_length = (((total_extended_length + desc_text_char_length + 2) > max_size)?
                                     ((UBYTE)(max_size - (total_extended_length + 2))): desc_text_char_length);
                /* Copy the data to the "dvb_extended_info_buffer" buffer */
                CopyDvbStringToBuffer((UBYTE*)&event_extended_description[total_extended_length],
                                      (UBYTE*)&section[bits_processed[0] >> 3],
                                      sizeof(UBYTE) * desc_text_char_length, max_size);
            }
            total_extended_length += desc_text_char_length;
            required_desc_number = required_desc_number + 1;
        }
        bits_processed[0] += ((stream_desc_text_char_length) * (USHORT)BITS_IN_BYTE);

        *return_size = total_extended_length;
        if ( required_desc_number > last_desc_number)
        {
            total_extended_length = 0;
            required_desc_number  = 0;
#ifdef DVB_ITEM_DESC_SUPPORT
            text_desc_num = 0;
#endif
        }
        status = OK;
    }
    return(status);
}

#ifdef DVB_ITEM_DESC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ProcessItemDescEitPFAndCopy
 *  Description   : This function will process the item descriptor in the required format
 *                  and copy to thge global buffer
 *
 *  Parameters    :[IP] UBYTE *item_desc
 *                 [IP] UBYTE length
 *                 [IP/OP] UBYTE *event_extended_description
 *                 [IP/OP] USHORT *total_extend_length
 *                 [IP] UBYTE text_desc_num
 *                 [IP] USHORT max_size
 *
 *  Changes       : Extended info buffer
 *  Returns       : Nothing
 *
 ******************************************************************************/
void ProcessItemDescEitPFAndCopy(UBYTE *item_desc, UBYTE length, UBYTE *event_extended_description,
                                    USHORT *total_extend_length, UBYTE text_desc_num, USHORT max_size)
{
    UBYTE format_length = 0;
    UBYTE lang_prefix_length = 0;
    UBYTE format_buffer[MAX_ITEM_DESC_LENGTH] = {0};

    if((item_desc != NULL) && (total_extend_length != NULL) && (event_extended_description != NULL))
    {
        /*Format the item descriptor*/
        format_length = FormatItemDesc(item_desc, &format_buffer[0], length, &lang_prefix_length);
        if(text_desc_num == 1)
        {
            if((core_config_params.prefix_for_dvb_text != DVB_TEXT_PREFIX_DEFAULT) && (format_buffer[0] > HIGHEST_DVB_PREFIX))
            {
                    event_extended_description[*total_extend_length] = (UBYTE)core_config_params.prefix_for_dvb_text;
                    (*total_extend_length)++;
            }

            /*Check to copy only required number of bytes*/
            format_length = CALCULATE_BYTES_TO_COPY(*total_extend_length, format_length, max_size);
            if(format_length != 0)
            {
                memcpy((UBYTE*)&event_extended_description[*total_extend_length],
                        (UBYTE*)&format_buffer[0], format_length);
                *total_extend_length += format_length;
                /* Since incase of unicode data, the delimiter is of two bytes the total_extend_length should be 2
                   less than max_size */
                if((max_size - *total_extend_length) > 1)
                {
                    /*Add the prefix 0xE0 in case of unicode data*/
                    if(event_extended_description[0] == DVB_UNICODE_PRE)
                    {
                        event_extended_description[*total_extend_length] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                        (*total_extend_length)++;
                    }
                    event_extended_description[*total_extend_length] = DVB_UNICODE_END_OF_TEXT;
                    (*total_extend_length)++;
                }
                /*The item desc length is equal to the max size. Put end of text at the end of buffer*/
                else
                {
                    /*Add the prefic 0xE0 in case of unicode data*/
                    if(event_extended_description[0] == DVB_UNICODE_PRE)
                    {
                        event_extended_description[max_size - 2] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                    }
                    event_extended_description[max_size - 1] = DVB_UNICODE_END_OF_TEXT;
                }
            }
        }
        else
        {
            /*Insert the next item descriptor without language prefix*/
            InsertItemDescEit(&format_buffer[lang_prefix_length],(format_length - lang_prefix_length),
                                event_extended_description, total_extend_length, max_size);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : InsertItemDescEit
 *  Description   : This function will insert the item descriptor in the global buffer
 *
 *  Parameters    :[IP] UBYTE *format_item_desc
 *                 [IP] UBYTE item_length
 *                 [IP/OP] UBYTE *event_extended_description
 *                 [IP/OP] USHORT *total_extend_length
 *                 [IP] USHORT max_size
 *
 *  Changes       : Extended info buffer
 *  Returns       : Nothing
 *
 ******************************************************************************/
 void InsertItemDescEit(UBYTE *format_item_desc, UBYTE item_length, UBYTE *event_extended_description,
                            USHORT *total_extend_length, USHORT max_size)
{
    USHORT insert_len = 0;
    USHORT shift_length = 0;

    if((format_item_desc != NULL) && (event_extended_description != NULL) && (total_extend_length != NULL))
    {
        for(insert_len = 0; insert_len < (*total_extend_length); insert_len++)
        {
            if(event_extended_description[insert_len] == DVB_UNICODE_END_OF_TEXT)
            {
                /*If unicode prefix consider the DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER while calculating insert length*/
                if(event_extended_description[0] == DVB_UNICODE_PRE)
                {
                    insert_len--;
                }
                break;
            }
        }
        /*Check to not exceed max length allocated while inserting new item descriptor*/
        item_length = CALCULATE_BYTES_TO_COPY(insert_len, item_length, max_size);

        shift_length = (*total_extend_length - insert_len);
        /*Check to not exceed max length allocated while shifting the data*/
        shift_length = CALCULATE_BYTES_TO_COPY((insert_len + item_length), shift_length, max_size);

        /*Move the data for insertion*/
        if(shift_length != 0)
        {
            memmove((UBYTE*)&event_extended_description[insert_len + item_length],
                    (UBYTE*)&event_extended_description[insert_len], shift_length);
        }
        /*Copy the new data*/
        if(item_length != 0)
        {
            memcpy((UBYTE*)&event_extended_description[insert_len],
                    (UBYTE*)&format_item_desc[0], item_length);

        }
        /*If the item desc exceeds the max size then put end of text at the end of buffer*/
        if(shift_length == 0)
        {
            /*Add the prefix 0xE0 in case of unicode data*/
            if(event_extended_description[0] == DVB_UNICODE_PRE)
            {
                event_extended_description[max_size - 2] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
            }
            event_extended_description[max_size - 1] = DVB_UNICODE_END_OF_TEXT;
        }
        *total_extend_length = (insert_len + item_length + shift_length);
    }
}

/*******************************************************************************
 *
 *  Function Name : FormatItemDesc
 *  Description   : This function will format the item descriptor in the required format
 *                  (DVB language prefix | 0x02 |item desc |0x02 |item char|....
 *                   ....................|0x02 |item char)
 *  Parameters    :[IP] UBYTE *item_desc
 *                        [IP/OP] UBYTE *format_item_desc
 *                        [IP] UBYTE total_item_length
 *                        [IP/OP] UBYTE *lang_prefix_length
 *
 *  Changes       :
 *  Returns       : The length of the formatted item desc
 *
 ******************************************************************************/
UBYTE FormatItemDesc(UBYTE *item_desc, UBYTE *format_item_desc, UBYTE total_item_length, UBYTE *lang_prefix_length)
{
    UBYTE actual_bytes_proc = 0;
    UBYTE bytes_proc = 0;
    UBYTE prefix_len = 0;
    UBYTE item_length = 0;
    UBYTE item_desc_length = 0;

    if((item_desc != NULL) && (format_item_desc != NULL) && (lang_prefix_length != NULL))
    {
        /*Check for DVB extended language prefix*/
        if(item_desc[actual_bytes_proc + 1] == DVB_8859_EXT_PRE)
        {
            memcpy((UBYTE*)&format_item_desc[bytes_proc],(UBYTE*)&item_desc[actual_bytes_proc + 1], DVB_EXT_PREFIX_LEN);
            bytes_proc += DVB_EXT_PREFIX_LEN;
            prefix_len = DVB_EXT_PREFIX_LEN;
        }
        /*Check for DVB language prefix. Ranges from 0x01 - 0x1F*/
        else if((item_desc[actual_bytes_proc + 1] >= DVB_CYRILLIC_PRE) &&
                (item_desc[actual_bytes_proc + 1] <= HIGHEST_DVB_PREFIX))
        {
            format_item_desc[bytes_proc] = item_desc[actual_bytes_proc + 1];
            bytes_proc += DVB_PREFIX_LEN;
            prefix_len = DVB_PREFIX_LEN;
        }
        while(total_item_length > actual_bytes_proc)
        {
            /*Parsing the item desc*/
            /* CQ1730770 : Hindi Charset support in Extended Event Descriptor for CR254.
                           Hence added the prefix 0xE0 in case of unicode data */
            if(format_item_desc[0] == DVB_UNICODE_PRE)
            {
                format_item_desc[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                bytes_proc++;
            }
            format_item_desc[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
            item_desc_length = item_desc[actual_bytes_proc];
            actual_bytes_proc++;
            bytes_proc++;

            if(item_desc_length != 0)
            {
                memcpy((UBYTE*)&format_item_desc[bytes_proc],(UBYTE*)&item_desc[actual_bytes_proc + prefix_len],
                        (item_desc_length - prefix_len));
            }
            bytes_proc += (item_desc_length - prefix_len);
            actual_bytes_proc += item_desc_length;

            /*Parsing the item char*/
            /* CQ1730770 : Hindi Charset support in Extended Event Descriptor for CR254.
                           Hence added the prefix 0xE0 in case of unicode data */
            if(format_item_desc[0] == DVB_UNICODE_PRE)
            {
                format_item_desc[bytes_proc] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                bytes_proc++;
            }
            format_item_desc[bytes_proc] = DVB_UNICODE_START_OF_TEXT;
            item_length = item_desc[actual_bytes_proc];
            actual_bytes_proc++;
            bytes_proc++;

            if(item_length != 0)
            {
                memcpy((UBYTE*)&format_item_desc[bytes_proc],(UBYTE*)&item_desc[actual_bytes_proc + prefix_len],
                        (item_length - prefix_len));
            }
            bytes_proc += (item_length - prefix_len);
            actual_bytes_proc += item_length;
        }
        *lang_prefix_length = prefix_len;
    }
    return bytes_proc;
}

#endif /*DVB_ITEM_DESC_SUPPORT*/

#endif
/*******************************************************************************
 *
 *  Function Name : ExtractTimeShiftedEventDescriptor
 *  Description   : This descriptor contains id's of the reference event for which
 *                : the event containing this descriptor is a time shifted copy.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractTimeShiftedEventDescriptor(UBYTE *section, USHORT *bits_processed, EVENT_INFORMATION *event_info, DESCRIPTOR_HEAD *desc)
{
  event_info->event.reference.service_id = RetrieveShortFromSection(section, bits_processed);
  event_info->event.reference.event_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] = desc->end_of_descriptor;
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : APICaReplacementServiceLinkage
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICaReplacementServiceLinkage(const DVB_EVENT_REF *dvb_event_ref, SERVICE_REF *linkage_service, USHORT *event_id, ULONG *duration)
{

  DB_ACCESS_CONTROL access;
  SERVICE_REF service_ref;
  EIT_HEADER eithead;
  DESCRIPTOR_HEAD desc;
  EVENT_HEADER event_head;
  STATUS status;
  USHORT bits_processed = 0;
  UBYTE *section;
  UBYTE private_desc_tag,private_desc_len;

  /* Set to default values  in case not set later */
  event_id[0] = 0;
  duration[0] = 0;

  service_ref.service_id = dvb_event_ref->service_id;
  service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
  service_ref.original_network_id = dvb_event_ref->original_network_id;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICaReplacementServiceLinkage", "Called by task %03lu", CORE_GET_TASK_ID));

  status = InitEitpfTableAccess(&access,
                                &section,
                                &service_ref,
                                XCONNECTION_INVALID);

  if(status == OK)
  {
    status = EVENT_UNAVAILABLE;

    do
    {
      (void) ExtractEitHeader(section, &bits_processed, &eithead);

      while((bits_processed < eithead.end_of_section) && (status == EVENT_UNAVAILABLE))
      {
        (void) ExtractEventHeader(section, &bits_processed, &event_head);
        if(event_head.event_id == dvb_event_ref->event_id)
        {
          status = ERR_NO_DESCRIPTOR;
          while((bits_processed < event_head.end_of_event) && (status == ERR_NO_DESCRIPTOR))
          {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if(desc.tag == (UBYTE)DT_LINKAGE)
            {
              /* got lingage*/
              linkage_service->transport_stream_id=RetrieveShortFromSection(section, &bits_processed);
              linkage_service->original_network_id=RetrieveShortFromSection(section, &bits_processed);
              linkage_service->service_id=RetrieveShortFromSection(section, &bits_processed);
              /* is it ca replacement */
              if(RetrieveByteFromSection(section, &bits_processed) == LT_CA_REPLACEMENT_SERVICE)
              {
                status = ERR_NO_DESCRIPTOR;

                while(bits_processed < event_head.end_of_event)
                {
                  /* descriptors */
                  private_desc_tag = RetrieveByteFromSection(section, &bits_processed);
                  private_desc_len = RetrieveByteFromSection(section, &bits_processed);
                  switch (private_desc_tag)
                  {
                    case PRIV_TAG_SI_EVENT_ID:
                      event_id[0] = RetrieveShortFromSection(section, &bits_processed);
                      status = OK;
                      break;

                    case PRIV_TAG_RELATIVE_TIME:
                      /* Descriptor gives time in seconds, we want time in ms */
                      duration[0] =(USHORT) (RetrieveShortFromSection(section, &bits_processed) * 1000);
                      status = OK;
                      break;

                    default:
                      bits_processed += (private_desc_len * BITS_IN_BYTE);
                      break;
                  }
                }
              }
            }
            bits_processed = desc.end_of_descriptor;
          }
        }
        bits_processed = event_head.end_of_event;
      }
      if((status == OK) || (status == ERR_NO_DESCRIPTOR))
      {
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICaReplacementServiceLinkage", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}




/*******************************************************************************
 *  This function is just copy of existing function APICaReplacementServiceLinkage,
 *  and APICaReplacementServiceLinkage code should be removed soon.
 *  Function Name : GetEITPFLinkageDescriptorEx
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetEITPFLinkageDescriptorEx(const DVB_EVENT_REF *dvb_event_ref, LINKAGE_DESC_INFO *linkage_desc_info)
{

  DB_ACCESS_CONTROL access;
  SERVICE_REF service_ref;
  EIT_HEADER eithead;
  DESCRIPTOR_HEAD desc;
  EVENT_HEADER event_head;
  STATUS status;
  USHORT bits_processed = 0;
  UBYTE *section;
  UBYTE private_desc_tag,private_desc_len;
  USHORT value = 0;
  service_ref.service_id = dvb_event_ref->service_id;
  service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
  service_ref.original_network_id = dvb_event_ref->original_network_id;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetEITPFLinkageDescriptorEx", "Called by task %03lu", CORE_GET_TASK_ID));

  status = InitEitpfTableAccess(&access,
                                &section,
                                &service_ref,
                                XCONNECTION_INVALID);

  if(status == OK)
  {
    status = EVENT_UNAVAILABLE;

    do
    {
      (void) ExtractEitHeader(section, &bits_processed, &eithead);

      while((bits_processed < eithead.end_of_section) && (status == EVENT_UNAVAILABLE))
      {
        (void) ExtractEventHeader(section, &bits_processed, &event_head);
        if(event_head.event_id == dvb_event_ref->event_id)
        {
          status = ERR_NO_DESCRIPTOR;
          while((bits_processed < event_head.end_of_event) && (status == ERR_NO_DESCRIPTOR))
          {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if(desc.tag ==  (UBYTE) DT_LINKAGE)
            {
              /* got linkage*/
              linkage_desc_info->linkage_service.transport_stream_id=RetrieveShortFromSection(section, &bits_processed);
              linkage_desc_info->linkage_service.original_network_id=RetrieveShortFromSection(section, &bits_processed);
              linkage_desc_info->linkage_service.service_id =RetrieveShortFromSection(section, &bits_processed);
              /* is it ca replacement */
              if(RetrieveByteFromSection(section, &bits_processed) == LT_CA_REPLACEMENT_SERVICE)
              {
                status = ERR_NO_DESCRIPTOR;

                while(bits_processed < event_head.end_of_event)
                {
                  /* descriptors */
                  private_desc_tag = RetrieveByteFromSection(section, &bits_processed);
                  private_desc_len = RetrieveByteFromSection(section, &bits_processed);
                  switch (private_desc_tag)
                  {
                    case PRIV_TAG_SI_EVENT_ID:
                        /*As per en300468 spec, event id shall be a maximum of 16bits.
                        According to component agreement, btw Core and Epg, event id will be copied to the first 2 bytes application buffer*/

                        if ((linkage_desc_info->private_data_len >= EVENT_ID_LENGTH) && (linkage_desc_info->private_data_buffer != NULL))
                        {
                            value = RetrieveShortFromSection(section, &bits_processed);
                            linkage_desc_info->private_data_buffer[0] = value & 0x00FF;
                            value = value >> 8;
                            linkage_desc_info->private_data_buffer[1] = value;
                        }
                      status = OK;
                      break;

                    case PRIV_TAG_RELATIVE_TIME:
                      /* Descriptor gives time in seconds, this is converted to ms*/
                      (void)(RetrieveShortFromSection(section, &bits_processed)*1000);
                      status = OK;
                      break;

                    default:
                      bits_processed += (private_desc_len * BITS_IN_BYTE);
                      break;
                  }
                }
              }
            }
            bits_processed = desc.end_of_descriptor;
          }
        }
        bits_processed = event_head.end_of_event;
      }
      if((status == OK) || (status == ERR_NO_DESCRIPTOR))
      {
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetEITPFLinkageDescriptorEx", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessLangEventInformation
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessLangEventInformation(UBYTE *section, USHORT event_id, EVENT_INFORMATION *event_info)
{
  EIT_HEADER eithead;
  DESCRIPTOR_HEAD desc;
  EVENT_HEADER event_head;
  STATUS status = EVENT_UNAVAILABLE;
  USHORT bits_processed = 0;
 UBYTE current_language = ENQ_NO_MATCH;

  (void) ExtractEitHeader(section, &bits_processed, &eithead);
  while((bits_processed < eithead.end_of_section) && (status == EVENT_UNAVAILABLE))
  {
    (void) ExtractEventHeader(section, &bits_processed, &event_head);
    if(event_head.event_id == event_id)
    {
      /* initialise lengths to zero in case match is never found */
      event_info->short_event.name_length = 0;
      event_info->short_event.description_length = 0;

      status = ERR_NO_DESCRIPTOR;
      while(bits_processed < event_head.end_of_event)
      {
        ExtractDescriptorHeader(section, &bits_processed, &desc);

        if(desc.tag == event_info->tag)
        {
          switch (desc.tag)
          {
            case DT_SHORT_EVENT:

              ExtractShortEventDescriptor(section, &bits_processed, event_info, &current_language);
              status = ENQ_DEFAULT_LANGUAGE;
              bits_processed = desc.end_of_descriptor;
              break;

            default: /* case should never exist */
              status = ERROR;
              break;
          }
        }
        /* if preferred language break */
        if(current_language == ENQ_PREFERRED_LANGUAGE)
        {
          bits_processed = event_head.end_of_event;
          status = OK;
        }
        else
        {
          bits_processed = desc.end_of_descriptor;
        }
      }
      if(status == ENQ_DEFAULT_LANGUAGE)
      {
        status = OK;
      }
    }
    bits_processed = event_head.end_of_event;
  }
  return(status);
}

/****************************************************************************************************
 *
 *  Function Name : ExtractEventInfoFromTables
 *
 *  Description   :  Called from XT_TRIGGER code. Will extract information from the "present" part of
 *                : EIT PF , also NIT and SDT to fill all fields of XTRIGGER_INFO *xc_info structure
 *                  In the case of multiple instances of a
 *                : particular descriptor, the function will return info
 *                : from the last instance of each descriptor.
 *
 *  Parameters    :  IN: DVB_EVENT_REF dvb_event_ref , XCONNECTION xconnection
 *                :  OUT :XTRIGGER_INFO *xc_info
 *  Changes       :
 *
 *  Returns       : STATUS
 *****************************************************************************************************/
STATUS ExtractEventInfoFromTables (DVB_EVENT_REF *dvb_event_ref, XTRIGGER_INFO *xc_info, XCONNECTION xconnection)
{
    EIT_HEADER eit_header;
    EVENT_HEADER event_header;
    EVENT_INFORMATION event_info;
    SERVICE_REF service_ref;
    DB_ACCESS_CONTROL access;
    DESCRIPTOR_HEAD desc;
    USHORT bits_processed = 0, pseudo_ch = 0;
    ULONG event_start_time;
    UBYTE *section, match;
    UBYTE service_name[MAX_DVB_SERVICE_NAME];
    GENRE_SCH_GRID_EVENT eitsch_event_info;
    STATUS status;
    BOOLEAN NDS_private_data_specifier = FALSE;
    ULONG data_specifier;
    USHORT max_size = MAX_DVB_EXTENDED_EVENT_INFO_LENGTH;
#ifdef DVB_EXTENDED_INFO_SUPPORT
    USHORT required_size = max_size;
#endif

#ifdef ENABLE_ISDBTb_SUPPORT
    BOOLEAN is_home_network = TRUE;
    NDS_TIME nds_time = { 0 };
#endif

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
    IRDETO_SERIAL_LINK irdeto_serial_link_info = { 0 };
    BOOLEAN irdeto_serial_link_event = FALSE;
    UBYTE series_link_event_name[DIS_MAX_DVB_STRING_LENGTH + DIS_MAX_DELIMITER_LENGTH] = { 0 };
    USHORT serial_link_event_cnt = 0;
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

    (void)memset((void*)&event_info, 0, sizeof(EVENT_INFORMATION));

    match = ENQ_NO_MATCH;
    service_ref.service_id = dvb_event_ref->service_id;
    service_ref.transport_stream_id = dvb_event_ref->transport_stream_id;
    service_ref.original_network_id = dvb_event_ref->original_network_id;
    /* CQ:791200 */
    if ((status = InitEitpfTableAccess(&access,  &section, &service_ref, xconnection)) != OK)
        return status;

        /* table is open and we can extract the data */
    if (ExtractEitHeader(section, &bits_processed, &eit_header) != OK)
        return NOT_OK;

    if (ExtractEventHeader(section, &bits_processed, &event_header) != OK)
       return NOT_OK;

    /* Duration in miliseconds */
    xc_info->duration = event_header.duration * 1000;
#ifdef ENABLE_ISDBTb_SUPPORT
    nds_time.mjd    = event_header.start_day;
    nds_time.mutc   = event_header.start_time;

    is_home_network = IsHomeNetwork(eit_header.original_network_id);

    if(is_home_network == FALSE)
    {
       if(ConvertLocalTimeToUtcTime(&nds_time) == OK)
       {
            event_header.start_time = nds_time.mutc;
            event_header.start_day  = nds_time.mjd;
       }
    }
#endif /*ENABLE_ISDBTb_SUPPORT*/
        /* find the difference in days between the two dates then
           multiply by the seconds in a day to find midnight on the
           day of this event in seconds since 1970 */
    event_start_time = (event_header.start_day - MJD_01JAN1970) * SECONDS_PER_DAY;

        /* add the second since 1970 to the UTC time in the event_header */
    event_header.start_time += event_start_time;

       /* assign the 1970 based time to the XTIME structure */
    xc_info->start_time.time = event_header.start_time;
    xc_info->start_time.milli = 0;

     while((bits_processed < event_header.end_of_event))
     {
         ExtractDescriptorHeader(section, &bits_processed, &desc);

         /* irrispective of which descriptor is found process it */
         switch(desc.tag)
         {
             case DT_SHORT_EVENT:
                 if (ExtractShortEventDescriptor(section, &bits_processed, &event_info, &match) != ERR_NO_DESCRIPTOR)
                 {
                     /* assign data to xc_info */
                     CopyDvbStringToBuffer(&(xc_info->cached->title[0]),
                                          event_info.short_event.name,
                                          event_info.short_event.name_length, MAX_DVB_TITLE);
                     CopyDvbStringToBuffer(&(xc_info->extended->event_description[0]),
                                          event_info.short_event.description,
                                          event_info.short_event.description_length, MAX_DVB_SYNOPSIS);
                 }
             break;
#ifdef DVB_EXTENDED_INFO_SUPPORT
             case DT_EXTENDED_EVENT:
                 (void)ExtractExtendedEventDescriptor(section, &bits_processed, (XUCHAR *)(xc_info->extended->event_extended_description), &match, required_size, &max_size);
             break;
#endif
             case DT_PARENTAL_RATING:
                 if (ExtractParentalRatingDescriptor(section, &bits_processed, &event_info, &desc) != WARN_NOT_AVAILABLE)
                 {
                    ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->rating = event_info.event.parental_rating;
                 }
             break;

             case DT_PRIVATE_DATA_SPECIFIER:
                 data_specifier = (ULONG)RetrieveByteFromSection(section, &bits_processed)* LONG_OFFSET;
                 data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed)* SHORT_OFFSET;
                 data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed)* BYTE_OFFSET;
                 data_specifier += (ULONG)RetrieveByteFromSection(section, &bits_processed);

                 if( data_specifier == NDS_PRIVATE_DATA_SPECIFIER )
                 {
                     NDS_private_data_specifier = TRUE;
                 }
                 else
                 {
                     NDS_private_data_specifier = FALSE;
                 }
             break;

             case DT_CONTENT:
                 ExtractContentDescriptor(section, &bits_processed, &event_info, &desc ,TRUE );
                 ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->genre = event_info.event.content.content;

                /* The event_name is not used hence can be initialised to NULL.
                 * We have changed from array to NULL for the above CQ626394.
                 */
                eitsch_event_info.event_name = NULL;

                if( (core_config_params.ignore_nds_private_data_specifier == TRUE)
                                 || (NDS_private_data_specifier == TRUE) )
                {
                    ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->content_flags = event_info.event.content.user;
                }
                else
                {
                    if (ProcessSchGetEventInfoByEventId(dvb_event_ref, &eitsch_event_info, 0) == OK)
                    {
                        ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->content_flags = eitsch_event_info.event_content;
                    }
                }
             break;

             case DT_TIME_SHIFTED_EVENT:
               /* we are not interested in time shifted events */
             break;

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
             /*CQ1718341-Modification of Series Link name conversion*/
             case DT_IRDETO_SERIAL_LINK_DESCRIPTOR:
                ExtractIrdetoSeriesLinkDescriptor(section, &bits_processed, &irdeto_serial_link_info, desc.end_of_descriptor);
                irdeto_serial_link_event = TRUE;
             break;
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

             default:
                break;
         }
            bits_processed = desc.end_of_descriptor;
     }

     CloseTable(&access);

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
     /*CQ1718341-Modification of Series Link name conversion*/
     if(TRUE == irdeto_serial_link_event)
     {
        memset((void*)&xc_info->cached->title[0], 0x00, MAX_DVB_TITLE);

        UpdateSeriesLinkNameByEpisodeNo(irdeto_serial_link_info,
                                        (const UBYTE *)&event_info.short_event.name[0],
                                        event_info.short_event.name_length,
                                        &series_link_event_name[0],
                                        &serial_link_event_cnt);

        irdeto_serial_link_event = FALSE;

        /* assign data to xc_info */
        CopyDvbStringToBuffer(&(xc_info->cached->title[0]),
                                series_link_event_name,
                                serial_link_event_cnt,
                                MAX_DVB_TITLE);
     }
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

     /* ULive01300093 : The max size contains the size of the extended event information excluding the NULL terminator's length,
     proper size for the NULL terminator is added */
    if(xc_info->extended->event_extended_description[0] == DVB_UNICODE_PRE)
    {
        max_size += UNICODE_TERMINATOR_LENGTH;
    }
    else
    {
        max_size += STANDARD_TERMINATOR_LENGTH;
    }

    /* finished with EIT PF table - now access BAT,NIT and SDT to get the rest of the info */

    if (ServiceRefToPseudoCh(&service_ref, &pseudo_ch, BAT) == OK)
    {
        ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->pseudo_ch = pseudo_ch;
    }
    else if(ServiceRefToPseudoCh(&service_ref, &pseudo_ch, NIT) == OK)
    {
        ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->pseudo_ch = pseudo_ch;
    }
    else if(ServiceRefToPseudoCh(&service_ref, &pseudo_ch, SDT) == OK)
    {
        ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->pseudo_ch = pseudo_ch;
    }
    #ifdef IP_CMDC_SI_CLIENT
    /*ULive01714374*/
    else if ( OK == Cal_ServiceRefToPseudoCh(&service_ref, &pseudo_ch))
    {
        ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->pseudo_ch = pseudo_ch;
    }
    #endif
    else
    {
        /*CQ465847: [CORE]Current event name is missing / Junk event name is seen in the PF Banner
        This issue is reproduced if STB tunes to a NON Home TS service. When EITPF is acquired,
        core is copying current event details to MW_CACHED_PRIVATE_DATA and also tries to get
        pseudo channel number for the tuned service from NIT/BAT. Since pseudo channel number is
        not available to core, XTV with XCONN_EVENT_STATUS_ERROR_NO_INFO.*/

        ((MW_CACHED_PRIVATE_DATA *)xc_info->cached)->pseudo_ch = 0;
    }


    if (ExtractServiceName(&service_ref, service_name, MAX_DVB_SERVICE_NAME) == OK)
    {
        CopyDvbStringToBuffer(&(xc_info->extended->service_name[0]),
                 service_name, MAX_DVB_SERVICE_NAME, MAX_DVB_SERVICE_NAME);
    }
    return OK;
}

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ExtractIrdetoSeriesLinkDescriptor
 *  Description   : extract the series link information
 *
 *  Parameters    : IN: section, end_of_descriptor
 *                  OUT: irdeto_serial_link_info
 *                  IN/OUT: bits_processed
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ExtractIrdetoSeriesLinkDescriptor(UBYTE *section, USHORT *bits_processed, IRDETO_SERIAL_LINK *irdeto_serial_link_info, USHORT end_of_descriptor)
{
    irdeto_serial_link_info ->unique_event_id = RetrieveLongFromSection(section, bits_processed);
    irdeto_serial_link_info ->main_content_id = RetrieveLongFromSection(section, bits_processed);
    irdeto_serial_link_info ->sub_content_id  = RetrieveShortFromSection(section, bits_processed);
    irdeto_serial_link_info ->main_group_id   = RetrieveLongFromSection(section, bits_processed);
    irdeto_serial_link_info ->sub_group_id    = RetrieveShortFromSection(section, bits_processed);

    bits_processed[0] = end_of_descriptor;
}
#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : ExtractPFEventId
 *  Description   : extracts event_id out of EPT_PF for the given xconnection
 *                   and service_ref data
 *
 *  Parameters    : IN: service_ref, xconnection
 *                   OUT: event_id
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractPFEventId(SERVICE_REF *service_ref, USHORT *event_id, XCONNECTION xconnection)
{
    DB_ACCESS_CONTROL access;
    EIT_HEADER section_header;
    EVENT_HEADER present_event_header;
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    UBYTE *section;

    /* check the current status of the EIT-PF */
    /* CQ:791200 */
    if((status = InitEitpfTableAccess(&access, &section, service_ref, xconnection)) == OK)
    {
        /* Process the EIT-PF header */
        if((status = ExtractEitHeader(section, &bits_processed, &section_header)) == OK)
        {
            /* Process the EIT-PF event */
            ExtractEventHeader(section, &bits_processed, &present_event_header);
            *event_id = present_event_header.event_id;
        }

        CloseTable(&access);

        if (0xFFFF == *event_id)
        {
            status = NOT_OK;
        }
    }

    return(status);
}



#ifdef CORE_FUTURE_USE
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static void eitpfo_test_routine()
{
    SERVICE_REF service_ref[3] = {{710, 353, 2176}, {601, 3, 2176}, {730, 303, 2176}};
    USHORT i;
    NDS_TIME nds_time;
    USHORT event_id;
    DVB_EVENT_REF event_ref;
    ULONG duration;
    UBYTE event_name[50];

    for(i=0; i<3;i++)
    {
        APIPfCommenceEventPFEnquiry();
        if (APIPfEvent(&service_ref[i], 0, &nds_time, &duration, &event_id) == OK)
        {
            event_ref.event_id = event_id;
            event_ref.service_id = service_ref[i].service_id;
            event_ref.transport_stream_id = service_ref[i].transport_stream_id;
            event_ref.original_network_id = service_ref[i].original_network_id;
            APIPfEventName(&event_ref, event_name, 50);
            printf("\nEID[%d] SID[%d] Name[%s]\n", event_ref.event_id, event_ref.service_id, event_name);
        }
        APIPfFinishEventPFEnquiry();
    }
}
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#endif /* CORE_FUTURE_USE */

#ifdef STORE_EITPF_DURING_RECORD

/*******************************************************************************
 *
 *  Function Name : FormPartialEitPf
 *  Description   : This function generates a partial EIT-PF section from the
 *                  incoming EIT-PF section. To do so, it ignores the name &
 *                  synopsis descriptor; the extended info descriptor.
 *                  After this,
 *                  1. If the partial section contains only section &
 *                  event headers,
 *                      OR
 *                  2. If the CRC bytes generation fail,
 *
 *                  the function throws an error by making
 *                  dest_length equal to zero; this implies to caller that the
 *                  partial section generation is unsuccessful.
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void FormPartialEitPf( UBYTE* src_section, UBYTE* dest_section, USHORT *dest_length)
{
    USHORT src_bytes_read = 0;
    USHORT modified_desc_loop_length = 0;
    USHORT bits_processed = 0;
    EVENT_HEADER eventhead;
    DESCRIPTOR_HEAD desc;

    *dest_length = 0;

    /* Header is copied directly. Once the partial EIT-PF is generated,
     * all the relevant fields - CRC bytes, section length bytes will be modified */
    memcpy(&dest_section[*dest_length], &src_section[src_bytes_read], EIT_SECTION_HEADER_SIZE );
    src_bytes_read = *dest_length = EIT_SECTION_HEADER_SIZE;

    bits_processed = (USHORT)(src_bytes_read << BITS_TO_BYTES);

    (void)ExtractEventHeader( src_section, &bits_processed, &eventhead );

    memcpy(&dest_section[*dest_length], &src_section[src_bytes_read], EIT_EVENT_HEADER_SIZE );
    *dest_length += EIT_EVENT_HEADER_SIZE;
    src_bytes_read += EIT_EVENT_HEADER_SIZE;

    modified_desc_loop_length = 0;

    while ( bits_processed < eventhead.end_of_event )
    {
        ExtractDescriptorHeader( src_section, &bits_processed, &desc);

        if ( ( desc.tag != (UBYTE)DT_SHORT_EVENT ) &&
             ( desc.tag != (UBYTE)DT_EXTENDED_EVENT ) )
        {
            memcpy(&dest_section[*dest_length], &src_section[src_bytes_read], ( desc.length + 2 ) );
            *dest_length += ( desc.length + 2 );
            modified_desc_loop_length += ( desc.length + 2 );
        }

        bits_processed = desc.end_of_descriptor;
        src_bytes_read = ( bits_processed >> BITS_TO_BYTES );
    }

    *dest_length += LEN_CRC; /* The total length must be inclusive of CRC bytes. */

    CorrectNewSectionLength(dest_section, *dest_length);

    /* 1. The below calculation is to correct the descriptor loop length of
     *    the event. Since we have discarded the DT_SHORT_EVENT &
     *    DT_EXTENDED_EVENT descriptors, there may be changes in the length.
     * 2. The index is subtracted by 2 in the below loop to bring the pointer
     *    back to the descriptor_length index.
     */

    dest_section[ EIT_SECTION_HEADER_SIZE + EIT_EVENT_HEADER_SIZE - 2 ] &= 0xF0;
    dest_section[ ( EIT_SECTION_HEADER_SIZE + EIT_EVENT_HEADER_SIZE - 2 ) + 1 ] &= 0x00;

    dest_section[ EIT_SECTION_HEADER_SIZE + EIT_EVENT_HEADER_SIZE - 2 ] |= MSB_ONLY(modified_desc_loop_length);
    dest_section[ ( EIT_SECTION_HEADER_SIZE + EIT_EVENT_HEADER_SIZE - 2 ) + 1 ] |= LSB_ONLY(modified_desc_loop_length);

    if ( ( AddCrcToBuffer(dest_section) == FALSE ) ||
         ( modified_desc_loop_length == 0 ) )
    { /* This means we failed to generate CRC properly. Something
       * can gone wrong somewhere.
       *        OR
       * We do not have any descriptor data to store. So no point
       * in storing only the section header & event header. */
       *dest_length = 0;
       dest_section[0] = 0x00;
    }

    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "FormPartialEitPf",
                      "Lengths in Partial EIT-PF: total_section_len:%d; desc_loop_len:%d",
                      *dest_length, modified_desc_loop_length ));
}

/*******************************************************************************
 *
 *  Function Name : ActionNewEitPf
 *  Description   : This function will parse the EIT-PF for a given xconnection
 *                  and store a partial PF section only for recording xconnection.
 *
 *  Parameters    : extension
 *                  xconnection
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS StoreEITPFForRecordXconnection( void* pld )
{
    SVM_PL_NEW_EITPF *payload = (SVM_PL_NEW_EITPF* ) pld;
    STATUS status = OK;
    UBYTE *section_data = NULL;
    EIT_HEADER eithead;
    MEMORY_TAG memory_tag = NULL;
    USHORT bits_processed = 0;
    USHORT actual_section_length = 0;
    USHORT store_eitpf_length = 0;
    UBYTE *store_eitpf_ptr = NULL;
    SERVICE_REF service_ref;
    DB_ACCESS_CONTROL access;
    UBYTE incoming_version_number = INVALID_PMT_VERSION;
    UBYTE current_stored_version = INVALID_PMT_VERSION;
    /* using INVALID_PMT_VERSION macro for lack of other availability. */
    XCONNECTION xconnection = payload->xconnection;

    service_ref.service_id          = payload->service_ref.service_id;
    service_ref.transport_stream_id = payload->service_ref.transport_stream_id;
    service_ref.original_network_id = payload->service_ref.original_network_id;

    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                      "Entry<%d %d %d> xconn:%d", service_ref.service_id,
                      service_ref.transport_stream_id, service_ref.original_network_id, xconnection ));

    status = InitEitpfTableAccess(&access, &section_data, &service_ref, xconnection);

    if ( status == OK )
    {
        actual_section_length = GET_SECTION_LENGTH(section_data);
        actual_section_length += 3; /* to account for table-id & the section length bytes */
        incoming_version_number = GET_VERSION_NUMBER( section_data );

        (void)ExtractEitHeader(section_data, &bits_processed, &eithead);
        status = NOT_OK;

        do
        {
            if ( eithead.section_number != SI_PRESENT_EVENT )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                                  "Current Section not available to store" ));
                break;
            }

            (void)GetRecEitPfVersionByXconnection( xconnection, &current_stored_version );

            if ( current_stored_version == incoming_version_number )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                                  "Same version. Ignore" ));
                break;
            }

            if ( CMIMemoryRequest(&memory_tag, NO_DISCARD, actual_section_length ) != OK )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                                  "CMIMemoryRequest failed" ));
                break;
            }

            if ( CMIMemoryLock(memory_tag, (void**)(&store_eitpf_ptr ) ) != OK )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                                  "CMIMemoryLock failed" ));
                (void)CMIMemoryRelease(&memory_tag); /* Release before going out */
                break;
            }

            /*
             * The below if condition before calling FormPartialEitPf()
             * is added to prevent reading the EIT-PF data if there is no event
             * data at all. If event data is present, the section length will be
             * greater than the EIT-section header(14bytes) & CRC(4bytes)
             */

            if ( actual_section_length > ( EIT_SECTION_HEADER_SIZE + LEN_CRC ) )
            {
                FormPartialEitPf(section_data, store_eitpf_ptr, &store_eitpf_length);
            }

            if ( store_eitpf_length == 0 )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                                  "Partial EIT-PF Generation Failed" ));
                /* Unlock & Release before going out */
                (void)CMIMemoryRelease(&memory_tag);
                break;
            }

            (void)CMIMemoryShrink( &memory_tag, ( actual_section_length - store_eitpf_length ) );
            (void)CMIMemoryUnlock(memory_tag);


            /* 1. EIT-PF is stored to HDD thro' the same interface used to store PMT during
             *    recording since we do not have any new interface.
             *    Retreieval during playback also takes the same path: COREPmtTransferXt().
             *    here, we check the table id of the incoming section & decide whether it is PMT
             *    or Eit-Pf & further action is taken.
             * 2. The length in this interface is limited to 1024bytes currently.
             *    Its upto XTV & integrators to come to consensus.
             * 3. FormPartialEitPf() must be modified to increase/decrease the amount of data
             *    stored.
             * */

            STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                              "sec_length:%d; bytes_in_stored_eitpf:%d",
                              actual_section_length, store_eitpf_length  ));

            if ( SetRecEitPfVersionByXconnection( xconnection, incoming_version_number ) != OK )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                                  "SetRecEitPfVersionByXconnection fails." ));
                CMIMemoryRelease(&memory_tag);
                break;
            }

            if ( SetRecEitPfTagByXconnection(xconnection, (void*)memory_tag ) != OK )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                              "SetRecEitPfTagByXconnection failed" ));
                CMIMemoryRelease(&memory_tag);
                break;
            }

            if ( IsXconnValidForEitPfStore(xconnection) == TRUE )
            {
                status = SaveRecMetaDataToDisk(xconnection);
            }
            else
            {
                /* CQ1491334 */
                /* Xconnection is not in running state, reset the metadata copy flag.
                   Metadata will be copied to Disk once CA authorisation is successful. */
                status = UpdateRecMetadataCopyFlag(xconnection, FALSE);
            }
        } while ( FALSE );

        (void)CloseTable(&access);
    }
    else
    {
        STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf",
                          "InitEitpfTableAccess failed[%d]", status ));
    }


    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionNewEitPf","Exit[%d]", status ));

    return ( status );
}

#endif

#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)

STATUS ActionNewEitPf( void* pld )
{
    STATUS status = OK;
    SVM_PL_NEW_EITPF *payload = (SVM_PL_NEW_EITPF* ) pld;
    XCONNTYPE xconn_type;

    if(XCGetXconnType(payload->xconnection, &xconn_type) == OK)
    {
        switch (xconn_type)
        {
#ifdef STORE_EITPF_DURING_RECORD
            case XCONNTYPE_SCHEDULED_RECORD:
            {
                status = StoreEITPFForRecordXconnection(pld);
            }
            break;
#endif

#ifdef ENABLE_MEDIA_GATEWAY
            case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
            {
                DB_ACCESS_CONTROL access;
                EIT_HEADER eithead;
                SERVICE_REF service_ref;
                UBYTE *section;
                UBYTE *pf_section0 = NULL;
                UBYTE *pf_section1 = NULL;
                USHORT actual_section_length = 0;
                USHORT bits_processed = 0;
                USHORT pf_section0_length = 0;
                USHORT pf_section1_length = 0;

                /* From the API point of view, EIT-PF is a common table, no xconnection given */
                service_ref.service_id          = payload->service_ref.service_id;
                service_ref.transport_stream_id = payload->service_ref.transport_stream_id;
                service_ref.original_network_id = payload->service_ref.original_network_id;

                status = InitEitpfTableAccess(&access, &section, &service_ref, payload->xconnection);

                if(status == OK)
                {
                    do
                    {
                        bits_processed = 0;

                        actual_section_length = GET_SECTION_LENGTH(section);
                        actual_section_length += 3; /* to account for table-id & the section length bytes */

                        (void)ExtractEitHeader(section, &bits_processed, &eithead);

                        if ( eithead.section_number == SI_PRESENT_EVENT )
                        {
                            pf_section0 = section;
                            pf_section0_length = actual_section_length;
                        }
                        else
                        {
                            pf_section1 = section;
                            pf_section1_length = actual_section_length;
                        }

                        status = LocateNextSection(&access, &section);
                    }while(status == OK);

                    status = SendEITPFToClientVerticalDevice(payload->xconnection,
                                                            pf_section0,
                                                            pf_section0_length,
                                                            pf_section1,
                                                            pf_section1_length);

                    CloseTable(&access);
                }
            }
            break;
#endif /* ENABLE_MEDIA_GATEWAY */
        }
    }

    return ( status );
}
#endif

#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
/*CQ1718341-Modification of Series Link name conversion*/
/*******************************************************************************
 *
 *  Function Name : UpdateSeriesLinkNameByEpisodeNo
 *  Description   : Update the series link name with the episode no received in irdeto series descriptor
 *
 *  Parameters    : IN: irdeto_serial_link_info, event_name, event_name_length
 *                  OUT: event_name_with_episode_num, serial_link_event_cnt
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void UpdateSeriesLinkNameByEpisodeNo(IRDETO_SERIAL_LINK irdeto_serial_link_info,
                                     const UBYTE *event_name,
                                     UBYTE event_name_length,
                                     UBYTE *event_name_with_episode_num,
                                     USHORT* serial_link_event_cnt)
{
    BOOLEAN b_episode_num_delimiter_avail = FALSE;
    BOOLEAN b_double_byte_delimiter_avail = FALSE;
    UBYTE evt_index = 0;
    UBYTE episode_num = 0;
    UBYTE episode_num_len_in_str = 0;
    UBYTE lang_pref_len = 0;
    UBYTE episode_num_append = (UBYTE)TRUE;
    UBYTE visible_episode_num_separator = 0;

    *serial_link_event_cnt = 0;

    /* ULive01726648: [Astro]Box crashes in ON test when series link event name comes as NULL */
    if(NULL != event_name_with_episode_num)
    {
        event_name_with_episode_num[0] = '\0';
    }

    if((event_name_length > 0) && (NULL != event_name) &&
       (NULL != event_name_with_episode_num))
    {
        if(IsLanguagePrefix(event_name[0], &lang_pref_len))
        {
            while (evt_index < lang_pref_len)
            {
                event_name_with_episode_num[(*serial_link_event_cnt)++] = event_name[evt_index++];
            }
        }

        while(evt_index < event_name_length)
        {
            if((event_name[evt_index] >= DVB_SINGLE_BYTE_CTRL_CODE_START) &&
               (event_name[evt_index] <= DVB_SINGLE_BYTE_CTRL_CODE_END))
            {
                switch(event_name[evt_index])
                {
                    case DVB_SERIES_NAME_DELIMITER:
                    {
                        /*event_name_with_episode_num[(*serial_link_event_cnt)++] = event_name[evt_index++];*/
                        episode_num_append = (UBYTE)FALSE;
                    }
                        break;

                    case DVB_EPISODE_NO_DELIMITER:
                    {
                        memmove((void*)&event_name_with_episode_num[(*serial_link_event_cnt)], (void*)&event_name[evt_index], (event_name_length - evt_index));
                        (*serial_link_event_cnt) += (event_name_length - evt_index);
                        evt_index = event_name_length;
                        b_episode_num_delimiter_avail = TRUE;
                        episode_num_append = (UBYTE)TRUE;
                    }
                        break;

                    case DVB_EPISODE_NAME_DELIMITER:
                    {
                        if(b_episode_num_delimiter_avail == FALSE)
                        {
                            if(TRUE == b_double_byte_delimiter_avail)
                            {
                                event_name_with_episode_num[(*serial_link_event_cnt)++] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
                            }

                            event_name_with_episode_num[(*serial_link_event_cnt)++] = (UBYTE)DVB_EPISODE_NO_DELIMITER;

                            if(OK == CLIENT_GetSeriesEpisodeNumberVisibleSeparator(&visible_episode_num_separator))
                            {
                                event_name_with_episode_num[(*serial_link_event_cnt)++] = visible_episode_num_separator;
                            }

                            episode_num = (UBYTE)(irdeto_serial_link_info.sub_group_id >> 8);
                            (void)ConvertDecimalToString(episode_num, &event_name_with_episode_num[(*serial_link_event_cnt)], &episode_num_len_in_str);

                            (*serial_link_event_cnt) += episode_num_len_in_str;

                            episode_num_append = (UBYTE)TRUE;
                        }

                        memmove((void*)&event_name_with_episode_num[(*serial_link_event_cnt)], (void*)&event_name[evt_index], (event_name_length - evt_index));
                        (*serial_link_event_cnt) += (event_name_length - evt_index);
                        evt_index = event_name_length;

                    }
                        break;

                    default:
                    {
                        event_name_with_episode_num[(*serial_link_event_cnt)++] = event_name[evt_index++];
                    }
                        break;
                }
            }
            else if(event_name[evt_index] == DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER)
            {
                event_name_with_episode_num[(*serial_link_event_cnt)++] = event_name[evt_index++];
                b_double_byte_delimiter_avail = TRUE;
            }
            else
            {
                if(evt_index == lang_pref_len)
                {
                    /*event_name_with_episode_num[(*serial_link_event_cnt)++] = (UBYTE)DVB_SERIES_NAME_DELIMITER;*/
                    memmove((void*)&event_name_with_episode_num[(*serial_link_event_cnt)], (void*)&event_name[evt_index], (event_name_length - evt_index));
                    (*serial_link_event_cnt) += (event_name_length - evt_index);

                    episode_num_append = (UBYTE)FALSE;

                    break;
                }

                event_name_with_episode_num[(*serial_link_event_cnt)++] = event_name[evt_index++];
            }
        }

        if(episode_num_append == (UBYTE)FALSE)
        {
            if(TRUE == b_double_byte_delimiter_avail)
            {
                event_name_with_episode_num[(*serial_link_event_cnt)++] = DVB_FIRST_BYTE_IN_DOUBLE_BYTE_DELIMITER;
            }

            event_name_with_episode_num[(*serial_link_event_cnt)++] = (UBYTE)DVB_EPISODE_NO_DELIMITER;
            if(OK == CLIENT_GetSeriesEpisodeNumberVisibleSeparator(&visible_episode_num_separator))
           {
                event_name_with_episode_num[(*serial_link_event_cnt)++] = visible_episode_num_separator;
            }

            episode_num = (UBYTE)(irdeto_serial_link_info.sub_group_id >> 8);
            (void)ConvertDecimalToString(episode_num, &event_name_with_episode_num[(*serial_link_event_cnt)], &episode_num_len_in_str);

            (*serial_link_event_cnt) += episode_num_len_in_str;
        }

        if((*serial_link_event_cnt) > DIS_MAX_DVB_STRING_LENGTH)
        {
            (*serial_link_event_cnt) = DIS_MAX_DVB_STRING_LENGTH;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ConvertDecimalToString
 *  Description   : Reverse the given string
 *
 *  Parameters    : IN: decimal
 *                  OUT: p_dest, string_length
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ConvertDecimalToString(UBYTE decimal_no, UBYTE *p_dest, UBYTE* string_length)
{
    STATUS status = NOT_OK;
    UBYTE idx = 0;

    *string_length = 0;

    if(NULL != p_dest)
    {
        if(decimal_no == 0)
        {
            p_dest[idx] = '0';
            (*string_length)++;
        }
        else
        {
            while(decimal_no != 0)
            {
                p_dest[idx++] = ((decimal_no % 10) + '0');
                decimal_no = decimal_no / 10;
                (*string_length)++;
            }

            (void)StrReverseByLen(p_dest, *string_length);
        }

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : StrReverseByLen
 *  Description   : Reverse the given string
 *
 *  Parameters    : IN: p_string
 *                  OUT: string_length
 *
 *  Changes       : p_string
 *  Returns       :
 *
 ******************************************************************************/
static STATUS StrReverseByLen(UBYTE *p_string, UBYTE string_length)
{
    UBYTE start_index = 0;
    UBYTE end_index = string_length - 1;
    STATUS status = OK;
    UBYTE temp;

    if(NULL != p_string)
    {
        while(start_index < end_index)
        {
            temp                = p_string[end_index];
            p_string[end_index]   = p_string[start_index];
            p_string[start_index] = temp;
            start_index++;
            end_index--;
        }
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsLanguagePrefix
 *  Description   : To check the language prefix is appened in event name
 *
 *  Parameters    : IN: first_char, event_name
 *                  OUT: lang_pref_len
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static BOOLEAN IsLanguagePrefix(UBYTE first_char,
                                UBYTE* lang_pref_len)
{
    BOOLEAN is_language_prefix = FALSE;

    switch (first_char)
    {
        case DVB_8859_EXT_PRE:
            *lang_pref_len = DVB_8859_EXT_PRE_LANGUAGE_PREFIX_LENGTH;
            is_language_prefix = TRUE;
            break;

        case DVB_CYRILLIC_PRE:
        case DVB_ARABIC_PRE:
        case DVB_GREEK_PRE:
        case DVB_HEBREW_PRE:
        case DVB_LATIN5_PRE:
        case DVB_LATIN6_PRE:
        case DVB_THAI_PRE:
        case NDS_REVERSED_HEBREW:
            is_language_prefix = TRUE;
            *lang_pref_len = DEFAULT_LANGUAGE_PREFIX_LENGTH;
            break;

        /*Chinese and Unicode character.*/
        case DVB_UNICODE_PRE:
        case DVB_GB2312_PRE:
            *lang_pref_len = DEFAULT_LANGUAGE_PREFIX_LENGTH;
            is_language_prefix = TRUE;
            break;

        default:
            *lang_pref_len = 0;
            is_language_prefix = FALSE;
            break;
    }

    return is_language_prefix;
}

#endif /* CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT */

