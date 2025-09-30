/****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : ums_srs_dm_bm_cbs.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the definitions of the callbacks registered
*                      with UMS used for BM interface
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/
#include <stdio.h>
#include "systemlocator.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "type.h"
#include "apitype.h"
#include "descutils.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#ifndef FEATURE_EMD_SUPPORT
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs_dm.h"
#else
#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs_dm_dp.h"
#endif
#include "apievent.h"
#include "api_srs.h"
#include "upnp_mgr.h"
#include "ums_srs.h"
#include "content_util.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607 +e602*/

#define MAX_BOOKING_TITLE_LENGTH    (64)
#define MAX_PROG_LOCATOR_LENGTH     (30)
#define MAX_SERV_LOCATOR_LENGTH     (25)
#define EVENT_REF_PARAMS            (4)
#define SERVICE_REF_PARAMS          (3)

/* Maximum offer id length */
#define MAX_OFFER_ID_LEN        (64)

/* used to parse asset id and catalogue id from PDL URI */
#define SRS_PDL_URI_SCHEMA_STR          (const char *)"cid://"
#define SRS_PDL_URI_SCHEMA_PREFIX_LEN   (6)
#define SRS_DVB_URI_SCHEMA_STR          (const char *)"dvb://"

static STATUS ParseProgCodeFromPDLEventDetails(const UBYTE * pdl_dvb_uri_schema,
                                                        UBYTE *content_identifier,
                                                        ULONG *content_identifier_length);

static SYSTEM_STATUS ProcessProgramCodeForPDL (const struct UMS_BM_BookProgCodeParams * booking_params,
                                            void *priv);

static SYSTEM_STATUS ProcessProgramCodeForReminderOrRecording (const struct UMS_BM_BookProgCodeParams * booking_params,
                                                        void *priv);
static bool isDBReady(void);

/*******************************************************************************
 *  Function Name : isDBReady
 *  Description   : Function check planner DB or PCDB is enabled

 *  Returns       : true - If DB ready
 *                  fasle - If tDB not ready
 ******************************************************************************/
static bool isDBReady(void)
{
#ifndef ENABLE_EMD_SUPPORT
        XBOOL is_db_ready = XFALSE;
        if ((XSTATUS_OK == (PCDB_IsDBReady(&is_db_ready))) && (XTRUE == is_db_ready))
        {
            return true;
        }
#else
        return UMS_SRS_DM_isPlannerDBReady();
#endif
}


/*******************************************************************************
 *  Function Name : ConvertProgramLocatorToEventRef
 *  Description   : Converts the program locator passed by UMS to event ref
 *  Parameters    : [in]*prog_loc => Program Locator
 *                  [out] *event_ref => Pointer to structure to hold the event ref
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - If the program locator doesn't contain a valid event
 *                  ref
 ******************************************************************************/
static STATUS ConvertProgramLocatorToEventRef(UBYTE *prog_loc,DVB_EVENT_REF *event_ref)
{
    STATUS status = NOT_OK;
    UBYTE event_ref_params_read;

    UMS_SRS_DM_FUNC_ENTRY();

    /*Read the event reference from the program locator*/
    event_ref_params_read = sscanf((char *)prog_loc,"%hu.%hu.%hu.%hu",&event_ref->original_network_id,
                                                                      &event_ref->transport_stream_id,
                                                                      &event_ref->service_id,
                                                                      &event_ref->event_id);
    if(event_ref_params_read == EVENT_REF_PARAMS)
    {
        status = OK;
    }
    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ConvertChannelLocatorToServRef
 *  Description   : Converts the channel locator passed by UMS to service ref
 *  Parameters    : [in]  *ch_loc => Program Locator
 *                  [out] *serv_ref => Pointer to structure to hold the service ref
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - If the channel locator doesn't contain a valid service
 *                  ref
 ******************************************************************************/
static STATUS ConvertChannelLocatorToServRef(UBYTE *ch_loc,SERVICE_REF *serv_ref)
{
    STATUS status = NOT_OK;
    UBYTE serv_ref_params_read;

    UMS_SRS_DM_FUNC_ENTRY();

    /*Read the event reference from the program locator*/
    serv_ref_params_read = sscanf((char *)ch_loc,"%hu.%hu.%hu",&serv_ref->original_network_id,&serv_ref->transport_stream_id,
                                                               &serv_ref->service_id);
    if(serv_ref_params_read == SERVICE_REF_PARAMS)
    {
        status = OK;
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ParseProgCodeFromPDLEventDetails
 *  Description   : Parses the content ID and content Instance ID as strings from PDL URI Schema
 *                  program code string and generated a single content identifier string using
 *                  content utility.
 *                  "cid://contentID~contentInstanceID"
 *  Parameters    : [in] pdl_dvb_uri_schema => DVB URI Schema string
 *                  [out] content_identifier => content identifier string
 *                  [in,out] content_identifier_length => content identifier string length
 *
 *  Changes       : None
 *  Returns       : OK on success
 *                  NOT_OK on failure to parse
 ******************************************************************************/
static STATUS ParseProgCodeFromPDLEventDetails(const UBYTE * pdl_dvb_uri_schema,
                                                        UBYTE *content_identifier,
                                                        ULONG *content_identifier_length)
{
    STATUS status = NOT_OK;
    UBYTE *schema_buffer = NULL;
    UBYTE *ptr = NULL;
    CU_CONTENT_REFERENCE content_ref = {0};

    UMS_SRS_DM_FUNC_ENTRY();

    schema_buffer = UPNP_MGR_MemoryAllocate(*content_identifier_length);
    if (NULL != schema_buffer)
    {
        memcpy(schema_buffer,pdl_dvb_uri_schema,*content_identifier_length);

        ptr = (UBYTE *)strchr((const char *)&schema_buffer[SRS_PDL_URI_SCHEMA_PREFIX_LEN], '~');
        if (NULL != ptr)
        {
            *ptr = '\0';

            content_ref.content_id = (unsigned char *)&schema_buffer[SRS_PDL_URI_SCHEMA_PREFIX_LEN];;
            content_ref.content_instance_id= (ptr + 1);
            content_ref.other_identifier = NULL;

            status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,CU_CONTENT_TYPE_VOD, &content_ref,content_identifier,*content_identifier_length);

            if (status == OK)
            {
                *content_identifier_length = strlen((const char *)content_identifier);

                UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__, \
                "ParseProgCodeFromPDLEventDetails",
                "content identifier = %s , content_identifier_length=%u ", \
                content_identifier,*content_identifier_length));
            }
            else
            {
                UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__, \
                "Failed creation of content identifier" ," status = %u", \
                status));
            }
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Error Invalid PDL URI Schema Format"));
        }

        UPNP_MGR_MemoryFree((void *)schema_buffer);
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
  *  Function Name : ConvertBookingType
  *  Description   : Converts the UMS booking type to intrface booking type
  *  Parameters    : [in]  ums_type => UMS booking type
  *                  [out] *type => intrface booking type

  *  Changes       : None
  *  Returns       : void
  ******************************************************************************/
 static void ConvertBookingType(enum UMS_BM_BookingType ums_type, BOOKING_TYPE *type)
 {
     switch(ums_type)
     {
         case UMS_BM_BOOKING_TYPE_RECORD:
             *type = BOOK_FOR_RECORD;
             break;
         case UMS_BM_BOOKING_TYPE_REMIND:
             *type = BOOK_FOR_REMINDER;
             break;
         default:
             break;
     }
 }

 /*******************************************************************************
  *  Function Name : ConvertBookingFrequency
  *  Description   : Converts the UMS frequency of booking to intrface frequency
  *  Parameters    : [in]  ums_freq => ums frequency value
  *                  [out] *freq => interface booking frequency
  *
  *
  *
  *  Changes       : None
  *  Returns       : None
  ******************************************************************************/
 static void ConvertBookingFrequency(enum UMS_BM_Freq ums_freq, BOOKING_FREQUENCY *freq)
 {
     switch(ums_freq)
     {
         case UMS_BM_FREQ_DAILY:
             *freq = BOOKING_FREQ_DAILY;
             break;
         case UMS_BM_FREQ_WEEKLY:
             *freq = BOOKING_FREQ_WEEKLY;
             break;
         case UMS_BM_FREQ_ANNUALLY:
             *freq = BOOKING_FREQ_ANNUALLY;
             break;
         case UMS_BM_FREQ_ONCE:
             *freq = BOOKING_FREQ_ONCE;
             break;
         default:
             break;
     }
 }


 /*******************************************************************************
  *  Function Name : ConvertBookingDays
  *  Description   : Converts the UMS days of booking to intrface frequency
  *  Parameters    : [in]  ums_days => ums days value
  *                  [out] *days => interface booking days
  *
  *
  *
  *  Changes       : None
  *  Returns       : None
  ******************************************************************************/
 static void ConvertBookingDays(uint8_t ums_days,UBYTE *days)
 {
     if(ums_days & UMS_BM_DAY_MON)
         *days |= DAY_MON;
     if(ums_days & UMS_BM_DAY_TUE)
         *days |= DAY_TUE;
     if(ums_days & UMS_BM_DAY_WED)
         *days |= DAY_WED;
     if(ums_days & UMS_BM_DAY_THU)
         *days |= DAY_THU;
     if(ums_days & UMS_BM_DAY_FRI)
         *days |= DAY_FRI;
     if(ums_days & UMS_BM_DAY_SAT)
         *days |= DAY_SAT;
     if(ums_days & UMS_BM_DAY_SUN)
         *days |= DAY_SUN;
 }
#ifdef ENABLE_SYNC_AND_GO
 /*******************************************************************************
  *  Function Name : ConvertProfileStringToID
  *  Description   : Converts the Profile String to profile ID
  *  Parameters    : [in]  profile => ums string for profile
  *
  *  Changes       : None
  *  Returns       : None
  ******************************************************************************/
 ULONG ConvertProfileStringToID(UMS_String profile)
 {
     ULONG  trans_profile_id = INVALID_PROFILE_ID;
     UMS_DM_TRANSCODER_CONFIG *trans_config = NULL;
     UBYTE  i= 0;
     UBYTE  num_profiles=0;

     trans_config = UMS_DM_GetTranscoderConfig();
     if(trans_config != NULL && profile != NULL)
     {
         num_profiles = trans_config->num_profiles;
         for(i = 0;i < num_profiles;i++)
         {
             if(!strcmp((char *)profile,trans_config->profiles[i].profile_name))
             {
                trans_profile_id = trans_config->profiles[i].profile_id;
                break;
             }
         }
     }
     return trans_profile_id;
 }
#endif /* ENABLE_SYNC_AND_GO */
 /*******************************************************************************
  *  Function Name : IsSRSBookingAllowed
  *  Description   : This function will check if booking is allowed
  *  Parameters    : [in]  booking_type=>  Booking type is either book for record / book for reminder
                     [in]  transcoding_allowed=> When desired record quality is set
                                                 then transcoding_allowed is not NULL
  *  Changes       : None
  *  Returns       : OK - If Booking is allowed
                   : NOT_OK if Booking is allowed
  ******************************************************************************/
static BOOLEAN IsSRSBookingAllowed(enum UMS_BM_BookingType booking_type,
                                   UMS_String *transcoding_allowed)
 {
     BOOLEAN ret_status = FALSE;
     if((booking_type > UMS_BM_BOOKING_TYPE_UNDEF)&&(booking_type < UMS_BM_BOOKING_TYPE_LASTVALUE))
     {
         ret_status = TRUE;
         if(NULL != transcoding_allowed && booking_type == UMS_BM_BOOKING_TYPE_REMIND)
         {
            ret_status = FALSE;
         }
     }
     return ret_status;
 }

 /*******************************************************************************
  *  Function Name : PrepareSchedBookingDescriptor
  *  Description   : This function will prepare descriptor for scheduled booking
  *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                        both record and tanscode schedule.
                     [out] descriptor: event details and booking details are stored in this buffer
  *                  [in] *priv => Private data to pass back to UMS
                     [in] booking_type=> Book for record / reminder
                     [in] event_ref=> service triplets used to book event
                     [in] desc_len=> Length of Descritor to perform booking operation
  *
  *  Changes       : None
  *  Returns       : desc_bytes_added => Number of bytes added
  ******************************************************************************/
static USHORT PrepareSchedBookingDescriptor(USHORT action_event,
                                                        void* priv,
                                                        PL_UMS_SRS_ACTION_REQUEST *descriptor,
                                                        enum UMS_BM_BookingType booking_type,
                                                        DVB_EVENT_REF *event_ref,
                                                        USHORT desc_len)
{
    USHORT desc_bytes_added = 0;
    UBYTE byte_data_to_add = 0;
    BOOKING_TYPE type;

    /*Add tag to descriptor,length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,action_event,&desc_bytes_added);

    /*Add descriptor length,length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

    /*Add Private data, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,(ULONG)priv,&desc_bytes_added);

    /*Add event Id, length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,event_ref->event_id,&desc_bytes_added);

    /*Add service Id, length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,event_ref->service_id,&desc_bytes_added);

    /*Add transport stream Id, length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,event_ref->transport_stream_id,&desc_bytes_added);

    /*Add network Id, length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,event_ref->original_network_id,&desc_bytes_added);

    /*Add transcode Profile ID, length => 4 bytes*/
    if(SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED == action_event)
    {
        desc_bytes_added+=TRANSCODER_PROFILE_ID_LENGTH;
    }
    /* converting booking type */
    ConvertBookingType(booking_type, &type);
    byte_data_to_add = ((UBYTE)type << SIX_BITS);

    /*Add booking type, length => 2 bits*/
    AddByteToDescriptor(descriptor->desc_buffer,byte_data_to_add,&desc_bytes_added);
    return desc_bytes_added;
}

 /*******************************************************************************
  *  Function Name : PostSchedBookingDecriptor
  *  Description   : This function will post decriptor to engine to perform scheduled booking
  *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                          both record and tanscode schedule.
  *                  [in] *priv => Private data to pass back to UMS
                     [in] booking_type=> Book for record / reminder
                     [in] event_ref=> service triplets used to book event
  *                  [in] transcoder_profile_id: ID of a transcoder profile
  *
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If Post event to engine is unsuccessful
                     UMS_BM_STATUS_OK => If Post event to engine is successful
  ******************************************************************************/
static SYSTEM_STATUS PostSchedBookingDecriptor(USHORT action_event,
                                                       void* priv,
                                                       enum UMS_BM_BookingType booking_type,
                                                       DVB_EVENT_REF *event_ref,
                                                       ULONG transcoder_profile_id)
{
    PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
    USHORT desc_bytes_added = 0;
    USHORT desc_len;
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;

    UMS_SRS_DM_FUNC_ENTRY();
    switch(action_event)
    {
        /* Book By Sched */
        case SRS_ACTION_BOOK_BY_SCHED:
        {
            desc_len = BOOK_BY_SCHED_DESC_LENGTH;
            descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
            if(descriptor.desc_buffer != NULL)
            {
                /*Initialize the descriptor*/
                memset(descriptor.desc_buffer,0x0,desc_len);
                /* Prepare descriptor for book by sched*/
                desc_bytes_added = PrepareSchedBookingDescriptor(action_event,priv,&descriptor,booking_type,
                                                                 event_ref,desc_len);
            }
       }
       break;

      /* Book for record and transcode */
       case SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED:
       {
           desc_len = BOOK_BY_SCHED_DESC_LENGTH + TRANSCODER_PROFILE_ID_LENGTH;
           descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
           if(descriptor.desc_buffer != NULL)
           {
               /*Initialize the descriptor*/
               memset(descriptor.desc_buffer,0x0,desc_len);
               /* Prepare descriptor for transcode book by sched*/
               desc_bytes_added = PrepareSchedBookingDescriptor(action_event,priv,&descriptor,booking_type,
                                                                event_ref,desc_len);
               desc_bytes_added-=(TRANSCODER_PROFILE_ID_LENGTH+1);
               AddLongToDescriptor(descriptor.desc_buffer,transcoder_profile_id,&desc_bytes_added);
           }
       }
       break;
       default:
          break;
    }
    /*Post the descriptor to Engine*/
    if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
    {
        ret_status = UMS_BM_STATUS_OK;
    }
    else
    {  /* Freeing descriptor memory */
        UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
    }
    UMS_SRS_DM_FUNC_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *  Function Name : PrepareTimeBasedBookingDescriptor
 *  Description   : This function will prepare descriptor for time based booking
 *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                       both record and tanscode schedule.
                    [out] descriptor: event details and booking details are stored in this buffer
 *                  [in] *priv => Private data to pass back to UMS
                    [in] booking_params=> Structure used to hold time based booking parameters
                    [in] serv_ref=> service triplets used to book event
                    [in] desc_len=> Length of Descritor to perform booking operation
                    [in] booking_title_len=> program title length
 *
 *  Changes       : None
 *  Returns       : desc_bytes_added => Number of bytes added
 ******************************************************************************/

static USHORT PrepareTimeBasedBookingDescriptor(USHORT action_event,
                                                         void *priv,
                                                         PL_UMS_SRS_ACTION_REQUEST *descriptor,
                                                         const struct UMS_BM_BookTimeParams *booking_params,
                                                         SERVICE_REF *serv_ref,
                                                         USHORT desc_len,
                                                         UBYTE booking_title_len)
{
     BOOKING_TYPE type;
     BOOKING_FREQUENCY freq = BOOKING_FREQ_INVALID;
     UBYTE byte_data_to_add = 0;
     UBYTE days = DAY_UNDEF;
     USHORT desc_bytes_added = 0;

     /*Add tag to descriptor,length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,action_event,&desc_bytes_added);

     /*Add descriptor length,length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

     /*Add Private data, length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,(ULONG)priv,&desc_bytes_added);

     /*Add service id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,serv_ref->service_id,&desc_bytes_added);

     /*Add transport stream id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,serv_ref->transport_stream_id,&desc_bytes_added);

     /*Add network id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,serv_ref->original_network_id,&desc_bytes_added);

     /* converting booking type */
     ConvertBookingType(booking_params->booking_type, &type);
     byte_data_to_add = ((UBYTE)type << SIX_BITS);

     /* conversion of frequency of booking */
     ConvertBookingFrequency(booking_params->mdate->freq, &freq);
     byte_data_to_add |= ((UBYTE)freq & 0xF);

     /*Add booking frequency, length => 4 bits*/
     AddByteToDescriptor(descriptor->desc_buffer,byte_data_to_add,&desc_bytes_added);

     /* conversion of days of booking */
     ConvertBookingDays(booking_params->mdate->days, &days);

     /*Add days field, length => 1 byte*/
     AddByteToDescriptor(descriptor->desc_buffer,days,&desc_bytes_added);

     /*Add start data and time in POSIX format, length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,booking_params->mdate->time,&desc_bytes_added);

     /*Add duration(in seconds), length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,booking_params->duration,&desc_bytes_added);

     /*Add max number of recordings allowed, length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,booking_params->recording_limits->max_num_recordings,&desc_bytes_added);

     /*Add active start time period, length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,booking_params->recording_limits->active_period_start,&desc_bytes_added);

     /*Add active start end period, length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,booking_params->recording_limits->active_period_end,&desc_bytes_added);

     /*Add title length, length => 1 byte*/
     AddByteToDescriptor(descriptor->desc_buffer,booking_title_len,&desc_bytes_added);

     /*Add title, length => Length of the title*/
     AddByteStreamToDescriptor(descriptor->desc_buffer,(UBYTE *)booking_params->title,booking_title_len,&desc_bytes_added);
     return desc_bytes_added;
 }



/*******************************************************************************
 *  Function Name : PostTimeBasedBookingDescriptor
 *  Description   : This function will post decriptor to engine to perform Time based booking
 *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                       both record and tanscode schedule.
 *                  [in] *priv => Private data to pass back to UMS
                    [in] booking_params => Sturcture holding booking information
                    [in] service_ref=> service triplets used to book event
                    [in] transcoder_profile_id: ID of a transcoder profile
 *
 *
 *  Changes       : None
 *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If Post event to engine is unsuccessful
                    UMS_BM_STATUS_OK => If Post event to engine is successful
 ******************************************************************************/
 static SYSTEM_STATUS PostTimeBasedBookingDescriptor(USHORT action_event,
                                                                  void *priv,
                                                                  const struct UMS_BM_BookTimeParams *booking_params,
                                                                  SERVICE_REF *serv_ref,
                                                                  ULONG transcoder_profile_id)
 {
     UBYTE booking_title_len = 0;
     USHORT desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
     USHORT desc_bytes_added = 0;
     UMS_SRS_DM_FUNC_ENTRY();

     booking_title_len = strlen((char *)booking_params->title);

     switch(action_event)
     {
         case SRS_ACTION_BOOK_BY_TIME:
         {
             desc_len = BOOK_BY_TIME_DESC_LENGTH + booking_title_len ;
             descriptor.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(desc_len);
             if(descriptor.desc_buffer != NULL)
             {
                 /*Initialize the descriptor*/
                 memset(descriptor.desc_buffer,0x0,desc_len);
                 desc_bytes_added = PrepareTimeBasedBookingDescriptor(action_event,priv,&descriptor,booking_params,
                                                                      serv_ref,desc_len,booking_title_len);
             }
         }
         break;
         case SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_TIME:
         {
             desc_len = BOOK_BY_TIME_DESC_LENGTH + booking_title_len + TRANSCODER_PROFILE_ID_LENGTH;
             descriptor.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(desc_len);
             if(descriptor.desc_buffer != NULL)
             {
                 /*Initialize the descriptor*/
                 memset(descriptor.desc_buffer,0x0,desc_len);
                 desc_bytes_added = PrepareTimeBasedBookingDescriptor(action_event,priv,&descriptor,booking_params,
                                                                      serv_ref,desc_len,booking_title_len);
                 AddLongToDescriptor(descriptor.desc_buffer,transcoder_profile_id,&desc_bytes_added);
             }
         }
         break;
         default: break;
     }
     /*Post the descriptor to Engine*/
     if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
     {
         ret_status = UMS_BM_STATUS_OK;
     }
     else
     {  /* Freeing descriptor memory */
         UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);

     return ret_status;
 }

/*******************************************************************************
 *  Function Name : PrepareReviewBufferBookingDescriptor
 *  Description   : This function will prepare descriptor for time based booking
 *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                       both record and tanscode schedule.
                    [out] descriptor: event details and booking details are stored in this buffer
 *                  [in] *priv => Private data to pass back to UMS
                    [in] event_ref=> structure of service triplets and event ID used to book event
                    [in] desc_len=> Length of Descritor to perform booking operation
 *
 *  Changes       : None
 *  Returns       : desc_bytes_added => Number of bytes added
 ******************************************************************************/

static USHORT PrepareReviewBufferBookingDescriptor(USHORT action_event,
                                                            void *priv,
                                                            PL_UMS_SRS_ACTION_REQUEST *descriptor,
                                                            DVB_EVENT_REF *event_ref,
                                                            UBYTE desc_len)
 {
     USHORT desc_bytes_added = 0;
     /*Add tag to descriptor,length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,SRS_ACTION_BOOK_REVIEW_BUFFER,&desc_bytes_added);

     /*Add descriptor length,length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

     /*Add Private data, length => 4 bytes*/
     AddLongToDescriptor(descriptor->desc_buffer,(ULONG)priv,&desc_bytes_added);

     /*Add event Id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,event_ref->event_id,&desc_bytes_added);

     /*Add service Id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,event_ref->service_id,&desc_bytes_added);

     /*Add transport stream Id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,event_ref->transport_stream_id,&desc_bytes_added);

     /*Add network Id, length => 2 bytes*/
     AddShortToDescriptor(descriptor->desc_buffer,event_ref->original_network_id,&desc_bytes_added);
     return desc_bytes_added;
 }

 /*******************************************************************************
 *  Function Name : PostReviewBufferBookingDescriptor
 *  Description   : This function will post decriptor to engine to perform scheduled booking
 *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                       both record and tanscode schedule.
 *                  [in] *priv => Private data to pass back to UMS
 *                  [in] event_ref=> structure for service triplets and event ID to book event
 *                  [in] transcoder_profile_id: ID of a transcoder profile
 *
 *  Changes       : None
 *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If Post event to engine is unsuccessful
                    UMS_BM_STATUS_OK => If Post event to engine is successful
 ******************************************************************************/
 static SYSTEM_STATUS PostReviewBufferBookingDescriptor(USHORT action_event,
                                                                void *priv,
                                                                DVB_EVENT_REF *event_ref,
                                                                ULONG transcoder_profile_id)
 {
     UBYTE desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
     USHORT desc_bytes_added = 0;

     UMS_SRS_DM_FUNC_ENTRY();
     switch(action_event)
     {
         case SRS_ACTION_BOOK_REVIEW_BUFFER:
         {
             desc_len = BOOK_REVIEW_BUFFER_DESC_LENGTH;
             descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
             if(descriptor.desc_buffer != NULL)
             {
                 /*Initialize the descriptor*/
                 memset(descriptor.desc_buffer,0x0,desc_len);
                 desc_bytes_added = PrepareReviewBufferBookingDescriptor(action_event,priv,&descriptor,event_ref,desc_len);
             }
             break;
         }
         case SRS_ACTION_BOOK_RECORD_TRANSCODE_REVIEW_BUFFER:
         {
             desc_len = BOOK_REVIEW_BUFFER_DESC_LENGTH + TRANSCODER_PROFILE_ID_LENGTH;
             descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
             if(descriptor.desc_buffer != NULL)
             {
                 /*Initialize the descriptor*/
                 memset(descriptor.desc_buffer,0x0,desc_len);
                 desc_bytes_added = PrepareReviewBufferBookingDescriptor(action_event,priv,&descriptor,event_ref,desc_len);
                 AddLongToDescriptor(descriptor.desc_buffer,transcoder_profile_id,&desc_bytes_added);
             }
             break;
         }
         default:
             break;
     }
     /*Post the descriptor to Engine*/
     if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
     {
         ret_status = UMS_BM_STATUS_OK;
     }
     else
     {  /* Freeing descriptor memory */
        UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
}

/*******************************************************************************
 *  Function Name : PrepareSeriesBookingDescriptor
 *  Description   : This function will prepare descriptor for series booking
 *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                       both record and tanscode schedule.
                    [out] descriptor: event details and booking details are stored in this buffer
 *                  [in] *priv => Private data to pass back to UMS
                    [in] booking_params => Sturcture holding Series booking information
                    [in] desc_len=> Length of Descritor to perform booking operation
 *
 *  Changes       : None
 *  Returns       : desc_bytes_added => Number of bytes added
 ******************************************************************************/
static USHORT PrepareSeriesBookingDescriptor(USHORT action_event,
                                                    void *priv,
                                                    PL_UMS_SRS_ACTION_REQUEST *descriptor,
                                                    const struct UMS_BM_BookSeriesParams *booking_params,
                                                    UBYTE desc_len)
{
    USHORT desc_bytes_added = 0;

    /*Add tag to descriptor,length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,action_event,&desc_bytes_added);

    /*Add descriptor length,length => 2 bytes*/
    AddShortToDescriptor(descriptor->desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

    /*Add Private data, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,(ULONG)priv,&desc_bytes_added);

    /*Add series Id, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,booking_params->series_id,&desc_bytes_added);

    /*Add booking Id, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,booking_params->booking_id,&desc_bytes_added);

    /*Add max number of recordings allowed, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,booking_params->recording_limits->max_num_recordings,&desc_bytes_added);

    /*Add active start time period, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,booking_params->recording_limits->active_period_start,&desc_bytes_added);

    /*Add active start end period, length => 4 bytes*/
    AddLongToDescriptor(descriptor->desc_buffer,booking_params->recording_limits->active_period_end,&desc_bytes_added);
    return desc_bytes_added;
}

/*******************************************************************************
*  Function Name : PostSeriesBookingDescriptor
*  Description   : This function will post decriptor to engine to perform series booking
*  Parameters    : [in] action_event =>this event decides whether action is for regular series
                                                              booking and series transcode booking
*                  [in] *priv => Private data to pass back to UMS
*                  [in] booking_params => Sturcture holding Series booking information
*                  [in] transcoder_profile_id: ID of a transcoder profile
*
*  Changes       : None
*  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If Post event to engine is unsuccessful
                         UMS_BM_STATUS_OK => If Post event to engine is successful
********************************************************************************/
static SYSTEM_STATUS PostSeriesBookingDescriptor(USHORT action_event,
                                                           void *priv,
                                                           const struct UMS_BM_BookSeriesParams *booking_params,
                                                           ULONG transcoder_profile_id)
{
    UBYTE desc_len;
    PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
    USHORT desc_bytes_added = 0;
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    UMS_SRS_DM_FUNC_ENTRY();

    switch(action_event)
    {
        case SRS_ACTION_BOOK_SERIES:
        {
            desc_len = BOOK_SERIES_DESC_LENGTH;
            descriptor.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(desc_len);
            if(descriptor.desc_buffer != NULL)
            {
                memset(descriptor.desc_buffer,0x0,desc_len);
                desc_bytes_added = PrepareSeriesBookingDescriptor(action_event,priv,&descriptor,booking_params,desc_len);
            }
        }
        break;
        case SRS_ACTION_BOOK_RECORD_TRANSCODE_SERIES:
        {
            desc_len = BOOK_SERIES_DESC_LENGTH + TRANSCODER_PROFILE_ID_LENGTH;
            descriptor.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(desc_len);
            if(descriptor.desc_buffer != NULL)
            {
                memset(descriptor.desc_buffer,0x0,desc_len);
                desc_bytes_added = PrepareSeriesBookingDescriptor(action_event,priv,&descriptor,booking_params,desc_len);
                AddLongToDescriptor(descriptor.desc_buffer,transcoder_profile_id,&desc_bytes_added);
            }
        }
        break;
        default:
            break;
    }
    if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
    {
        ret_status = UMS_BM_STATUS_OK;
    }
    else
    {  /* Freeing descriptor memory */
       UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
    }

    UMS_SRS_DM_FUNC_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *  Function Name : PreparePDLBookingDescriptor
 *  Description   : This function will prepare descriptor for PDL booking
 *  Parameters    : [in] action_event => this event decides whether action is for normal record schedule or
                                                       both record and tanscode schedule.
                    [out] descriptor: event details and booking details are stored in this buffer
 *                  [in] *priv => Private data to pass back to UMS
*                   [in] booking_params => Sturcture holding Series booking information
*                   [in] desc_len=> Length of Descritor to perform booking operation
*                   [in] content_id_lenght =>
*                   [in] content_identifier =>
*                   [in] offer_id_length => offer id length
*                   [in] offer_id => offer id
 *
 *  Changes       : None
 *  Returns       : desc_bytes_added => Number of bytes added
 ******************************************************************************/
static USHORT PreparePDLBookingDescriptor(USHORT action_event,
                                                  void *priv,
                                                  PL_UMS_SRS_ACTION_REQUEST *descriptor,
                                                  BOOLEAN conflict_res_supported,
                                                  ULONG content_id_length,
                                                  UBYTE *content_identifier,
                                                  UBYTE desc_len,
                                                  USHORT offer_id_length,
                                                  UBYTE *offer_id)
{
    USHORT desc_bytes_added = 0;


    /* allocate memory for descriptor buffer */
    descriptor->desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(desc_len);

    if(descriptor->desc_buffer != NULL)
    {
        /*Initialize the descriptor*/
        memset(descriptor->desc_buffer,0x0,desc_len);

        /*Add tag to descriptor,length => 2 bytes*/
        AddShortToDescriptor(descriptor->desc_buffer, action_event, &desc_bytes_added);

        /*Add descriptor length,length => 2 bytes*/
        AddShortToDescriptor(descriptor->desc_buffer, (desc_len - DESC_HEADER_LENGTH),&desc_bytes_added);

        /*Add Private data, length => 4 bytes*/
        AddLongToDescriptor(descriptor->desc_buffer,(ULONG)priv, &desc_bytes_added);

        /*Add puchase required flag, length => 4 bytes*/
        AddLongToDescriptor(descriptor->desc_buffer, conflict_res_supported, &desc_bytes_added);

        /*Add content_id length, length => 2 bytes*/
        AddShortToDescriptor(descriptor->desc_buffer, content_id_length, &desc_bytes_added);

        /*Add content_id, length => content_id_length bytes*/
        AddByteStreamToDescriptor(descriptor->desc_buffer,content_identifier,content_id_length,&desc_bytes_added);

        /*Add offer_id length bytes*/
        AddShortToDescriptor(descriptor->desc_buffer, offer_id_length, &desc_bytes_added);

        if(offer_id_length > 0)
        {
            /*Add offer_id => offer_id_length bytes*/
            AddByteStreamToDescriptor(descriptor->desc_buffer, offer_id, offer_id_length, &desc_bytes_added);
        }
    }
    return desc_bytes_added;
}

/*******************************************************************************
*  Function Name : PostPDLBookingDescriptor
*  Description   : This function will post decriptor to engine to perform PDL booking
*  Parameters    : [in] action_event =>this event decides whether action is for regular series
                                                              booking and series transcode booking
*                  [in] *priv => Private data to pass back to UMS
*                  [in] booking_params => Sturcture holding Series booking information
*                  [in] content_id_lenght =>
*                  [in] content_identifier =>
*  Changes       : None
*  Returns       : UMS_BM_STATUS_FAILED => If Post event to engine is unsuccessful
                         UMS_BM_STATUS_OK => If Post event to engine is successful
********************************************************************************/
static SYSTEM_STATUS PostPDLBookingDescriptor(USHORT action_event,
                                                     void *priv,
                                                     const struct UMS_BM_BookProgCodeParams *booking_params,
                                                     ULONG content_id_length,
                                                     UBYTE *content_identifier,
                                                     ULONG transcoder_profile_id)
{
    UBYTE desc_len;
    PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
    USHORT desc_bytes_added = 0;
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
    USHORT offer_id_length = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    if(booking_params->offer_id != NULL)
    {
        offer_id_length = strnlen_s((const char *)booking_params->offer_id, MAX_OFFER_ID_LEN);
    }

    switch(action_event)
    {
        case SRS_ACTION_BOOK_PDL_EVENT:
        {
            desc_len = BOOK_PDL_EVENT_DESC_LENGTH + content_id_length + offer_id_length;
            desc_bytes_added = PreparePDLBookingDescriptor(action_event,priv,
                                    &descriptor,booking_params->conflict_res_supported,
                                    content_id_length,content_identifier,desc_len,
                                    offer_id_length,booking_params->offer_id);
        }
        break;
        case SRS_ACTION_BOOK_RECORD_TRANSCODE_PDL_EVENT:
        {
            desc_len = BOOK_PDL_EVENT_DESC_LENGTH + content_id_length + offer_id_length + TRANSCODER_PROFILE_ID_LENGTH;
            desc_bytes_added = PreparePDLBookingDescriptor(action_event,priv,
                                    &descriptor,booking_params->conflict_res_supported,
                                    content_id_length,content_identifier,desc_len,
                                    offer_id_length,booking_params->offer_id);
            AddLongToDescriptor(descriptor.desc_buffer,transcoder_profile_id,&desc_bytes_added);
        }
        break;
        default: break;
    }

    if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
    {
        ret_status = UMS_BM_STATUS_OK;
    }
    else
    {  /* Freeing descriptor memory */
        UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
    }

    UMS_SRS_DM_FUNC_EXIT(ret_status);
    return ret_status;
}

/*********************************************************************************************
 *  Function Name : ProcessProgramCodeForReminderOrRecording
 *  Description   : Parse the input URI for Reminder/Recording details and post
 *                  event to Engine.The URI format is dvb://onid.tsid.serviceid.eventid?type=1
 *                  for recording type=0 for reminder. If the type is not specified in the URI
 *                  then recording will be considered as the default action.
 *  Parameters    : UMS_BM_BookProgCodeParams * booking_params : booking params
 *                  void *priv : Private data to pass back to UMS
 *  Changes       : None
 *  Returns       : UMS_BM_STATUS_FAILED => If Post event to engine is unsuccessful
                         UMS_BM_STATUS_OK => If Post event to engine is successful
 *********************************************************************************************/
static SYSTEM_STATUS ProcessProgramCodeForReminderOrRecording (const struct UMS_BM_BookProgCodeParams * booking_params,
                                                        void *priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
    DVB_EVENT_REF event_ref;
    USHORT type = 1;
    UBYTE event_ref_params_read;
    /*Initiating with booking type as Record as if type is not provided
      the default booking type should be considered as Record*/
    enum UMS_BM_BookingType booking_type = UMS_BM_BOOKING_TYPE_RECORD;
    USHORT book_req_type = SRS_ACTION_BOOK_BY_SCHED;
    ULONG transcoder_profile_id = INVALID_PROFILE_ID;
#ifdef ENABLE_SYNC_AND_GO
    STATUS status = OK;
#endif

    UMS_SRS_DM_FUNC_ENTRY();

    event_ref_params_read = sscanf((char *)booking_params->prog_code,SRS_DVB_URI_SCHEMA_STR"%hx.%hx.%hx.%hx?type=%hu",
                                                            &event_ref.original_network_id,
                                                            &event_ref.transport_stream_id,
                                                            &event_ref.service_id,
                                                            &event_ref.event_id,
                                                            &type);

    if(event_ref_params_read >= EVENT_REF_PARAMS)
    {
#ifdef ENABLE_SYNC_AND_GO
        if(booking_params->desired_rec_quality != NULL)
        {
            book_req_type = SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED;
            if(INVALID_PROFILE_ID == (transcoder_profile_id = ConvertProfileStringToID(booking_params->desired_rec_quality)))
            {
                status = NOT_OK;
            }
        }
        if(OK == status)
#endif /* ENABLE_SYNC_AND_GO */
        {
            /*Type = 0 indicates booking for reminder*/
            if(type == 0)
            {
                booking_type = UMS_BM_BOOKING_TYPE_REMIND;
            }
            ret_status = PostSchedBookingDecriptor(book_req_type,priv,booking_type,&event_ref,
                                                       transcoder_profile_id);
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"ProcessProgramCodeForReminderOrRecording FAILED: Invalid input URI, num DVB params read=%d",event_ref_params_read));

        UMS_BM_BookingComplete(UMS_DM_SOAP_E_INVALID_ARGS,priv,0);
        ret_status = UMS_BM_STATUS_OK;
    }

    UMS_SRS_DM_FUNC_EXIT(ret_status);

    return (ret_status);
}
/*******************************************************************************
 *  Function Name : ProcessProgramCodeForPDL
 *  Description   : Parse the input URI for PDL details and post event to Engine
 *                  for booking of the PDL asset.
 *  Parameters    : UMS_BM_BookProgCodeParams * booking_params : booking params
 *                  void *priv : Private data to pass back to UMS
 *  Changes       : None
*  Returns       : UMS_BM_STATUS_FAILED => If Post event to engine is unsuccessful
                         UMS_BM_STATUS_OK => If Post event to engine is successful
 ******************************************************************************/
static SYSTEM_STATUS ProcessProgramCodeForPDL (const struct UMS_BM_BookProgCodeParams * booking_params,
                                            void *priv)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
    UBYTE *content_identifier = NULL;
    ULONG content_id_length= MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
    ULONG booking_id = 0;
    USHORT book_req_type = SRS_ACTION_BOOK_PDL_EVENT;
    ULONG transcoder_profile_id = INVALID_PROFILE_ID;


    UMS_SRS_DM_FUNC_ENTRY();

    content_identifier = UPNP_MGR_MemoryAllocate(content_id_length);

    if (content_identifier != NULL)
    {
        memset(content_identifier,0,content_id_length);

        status = ParseProgCodeFromPDLEventDetails(booking_params->prog_code, content_identifier,
                        &content_id_length);

        if(OK == status)
        {

#ifdef ENABLE_SYNC_AND_GO
            if(booking_params->desired_rec_quality !=NULL)
            {
                book_req_type = SRS_ACTION_BOOK_RECORD_TRANSCODE_PDL_EVENT;
                if(INVALID_PROFILE_ID == (transcoder_profile_id = ConvertProfileStringToID(booking_params->desired_rec_quality)))
                {
                    status = NOT_OK;
                }
            }
            if(OK == status)
#endif /* ENABLE_SYNC_AND_GO */
            {
                ret_status = PostPDLBookingDescriptor(book_req_type,priv,booking_params,content_id_length,
                                                    content_identifier,transcoder_profile_id);
            }

        }
        else
        {
            /*The PDL URI parsing failed. Sending the appropriate error message to UMS to propogate
             to the CD. */
            UMS_BM_BookingComplete(UMS_DM_SOAP_E_INVALID_ARGS,priv,booking_id);
            ret_status = UMS_BM_STATUS_OK;
        }

        UPNP_MGR_MemoryFree((void *)content_identifier);
    }
    else
    {
         UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UPNP_MGR_MemoryAllocate FAILED"));
    }

    UMS_SRS_DM_FUNC_EXIT(ret_status);

    return (ret_status);

}

 /*******************************************************************************
  *  Function Name : UMS_DM_BM_BookBySched
  *  Description   : Callback called by UMS to Book recordings by schedule
  *  Parameters    : [in] booking_params => Structure pointers which holds book by schedule params
  *                  [in] priv => Private data to be passed to UMS
  *
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If input params are invalid
  *                : UMS_BM_STATUS_FAILED => If the booking failed
  *                : UMS_BM_STATUS_OK => Booking success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_BookBySched(const struct UMS_BM_BookSchedParams *booking_params,
                                                void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
     SYSTEM_STATUS sys_status;
     STATUS status;
     DVB_EVENT_REF event_ref;
     UBYTE program_locator[MAX_PROG_LOCATOR_LENGTH];
     USHORT book_req_type = SRS_ACTION_BOOK_BY_SCHED;
     ULONG transcoder_profile_id = INVALID_PROFILE_ID;

     UMS_SRS_DM_FUNC_ENTRY();

    if (isDBReady()) /* ULive01730682 */
    {
        sys_status = SYSTEMLOCATOR_GetURI(booking_params->prog_loc,MAX_PROG_LOCATOR_LENGTH,program_locator);

        if(SYSTEM_STATUS_IS_OK(sys_status)&&
            (TRUE == IsSRSBookingAllowed(booking_params->booking_type,(UMS_String *)booking_params->desired_rec_quality)))
        {
            ret_status = UMS_BM_STATUS_FAILED;

            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Program_locator: %s",program_locator));

            status = ConvertProgramLocatorToEventRef(program_locator,&event_ref);
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"event_ref: {%hu,%hu,%hu,%hu}",
                                                                         event_ref.original_network_id,event_ref.transport_stream_id,
                                                                         event_ref.service_id,event_ref.event_id));

            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking Type: %d",booking_params->booking_type));
            if(status == OK)
            {
#ifdef ENABLE_SYNC_AND_GO
                if(booking_params->desired_rec_quality != NULL)
                {
                    book_req_type = SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED;
                    if(INVALID_PROFILE_ID == (transcoder_profile_id = ConvertProfileStringToID(booking_params->desired_rec_quality)))
                    {
                        status = NOT_OK;
                    }
                }
                if(OK == status)
#endif /* ENABLE_SYNC_AND_GO */
                {
                    ret_status = PostSchedBookingDecriptor(book_req_type,priv,booking_params->booking_type,&event_ref,
                                                               transcoder_profile_id);
                }
            }
        }
    }
    else
    {
        ret_status = UMS_BM_STATUS_FAILED;
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"is_db_ready: %d",isDBReady()));
    }

     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }


 /*******************************************************************************
  *  Function Name : UMS_DM_BM_BookByTime
  *  Description   : Callback called by UMS to Book recordings by time
  *  Parameters    : [in] booking_params => Structure pointers which holds book by time params
  *                  [in] *priv => Private data to pass back to UMS
  *
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If input params are invalid
  *                : UMS_BM_STATUS_FAILED => If the booking failed
  *                : UMS_BM_STATUS_OK => Booking success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_BookByTime(const struct UMS_BM_BookTimeParams *booking_params,
                                           void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
     SYSTEM_STATUS sys_status;
     STATUS status;
     SERVICE_REF serv_ref;
     UBYTE serv_locator[MAX_SERV_LOCATOR_LENGTH];
     UBYTE booking_title_len = 0;
     BOOLEAN booking_title_valid = FALSE;
     USHORT book_req_type = SRS_ACTION_BOOK_BY_TIME;
     ULONG transcoder_profile_id = INVALID_PROFILE_ID;

     UMS_SRS_DM_FUNC_ENTRY();

     if(booking_params->title != NULL)
     {
         booking_title_len = strlen((char *)booking_params->title);
         if((booking_title_len > 0)&&(booking_title_len <= MAX_BOOKING_TITLE_LENGTH))
         {
             booking_title_valid = TRUE;
         }
     }

     if((booking_params->mdate != NULL)&&(booking_params->recording_limits != NULL)&&(booking_title_valid == TRUE)&&
        ((booking_params->booking_type > UMS_BM_BOOKING_TYPE_UNDEF)&&(booking_params->booking_type < UMS_BM_BOOKING_TYPE_LASTVALUE)))
     {
        if (isDBReady()) /* ULive01730682 */
        {
            sys_status = SYSTEMLOCATOR_GetURI(booking_params->ch_loc,MAX_SERV_LOCATOR_LENGTH,serv_locator);

             if(SYSTEM_STATUS_IS_OK(sys_status))
             {
                 ret_status = UMS_BM_STATUS_FAILED;

                 status = ConvertChannelLocatorToServRef(serv_locator,&serv_ref);

                 if(status == OK)
                 {
#ifdef ENABLE_SYNC_AND_GO
                     if(booking_params->desired_rec_quality != NULL)
                     {
                         book_req_type = SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_TIME;
                         if(INVALID_PROFILE_ID == (transcoder_profile_id = ConvertProfileStringToID(booking_params->desired_rec_quality)))
                         {
                             status = NOT_OK;
                         }
                     }
                     if(OK == status)
#endif /* ENABLE_SYNC_AND_GO */
                     {
                         ret_status = PostTimeBasedBookingDescriptor(book_req_type,priv,booking_params,&serv_ref,transcoder_profile_id);
                     }
                 }
             }
        }
        else
        {
            ret_status = UMS_BM_STATUS_FAILED;
            UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"is_db_ready: %d",isDBReady()));
        }
     }

     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }


 /*******************************************************************************
  *  Function Name : UMS_DM_BM_BookReviewBuffer
  *  Description   : Callback called by UMS to Book recordings by review buffer
  *  Parameters    : [in] [in] booking_params => Structure pointers which holds review buffer booking params
  *                  [in] *priv => Private data to pass back to UMS
  *
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If input params are invalid
  *                : UMS_BM_STATUS_FAILED => If the booking failed
  *                : UMS_BM_STATUS_OK => Booking success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_BookReviewBuffer(const struct UMS_BM_BookReviewBuffParams *booking_params,
                                                            void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
     SYSTEM_STATUS sys_status;
     STATUS status;
     DVB_EVENT_REF event_ref;
     UBYTE program_locator[MAX_PROG_LOCATOR_LENGTH];
     USHORT book_req_type = SRS_ACTION_BOOK_REVIEW_BUFFER;
     ULONG transcoder_profile_id = INVALID_PROFILE_ID;

     UMS_SRS_DM_FUNC_ENTRY();
     sys_status = SYSTEMLOCATOR_GetURI(booking_params->rb_loc,MAX_PROG_LOCATOR_LENGTH,program_locator);
     if(SYSTEM_STATUS_IS_OK(sys_status))
     {
         status = ConvertProgramLocatorToEventRef(program_locator,&event_ref);
         if(status == OK)
         {
             ret_status = UMS_BM_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
             if(booking_params->desired_rec_quality !=NULL)
             {
                 book_req_type = SRS_ACTION_BOOK_RECORD_TRANSCODE_REVIEW_BUFFER;
                 if(INVALID_PROFILE_ID == (transcoder_profile_id = ConvertProfileStringToID(booking_params->desired_rec_quality)))
                 {
                     status = NOT_OK;
                 }
             }
             if(OK == status)
#endif /* ENABLE_SYNC_AND_GO */
             {
                 ret_status = PostReviewBufferBookingDescriptor(book_req_type,priv,&event_ref,transcoder_profile_id);
             }
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

 /*******************************************************************************
  *  Function Name : UMS_DM_BM_BookByProgramCode
  *  Description   : Callback called by UMS to Book recordings,reminders, or PDL
  *                  asset booking by program code
  *
  *  Parameters    : [in] [in] booking_params => Structure pointers which holds PDL event booking params
  *                  [in] *priv => Private data to pass back to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If input params are invalid
  *                : UMS_BM_STATUS_FAILED => If the booking failed
  *                : UMS_BM_STATUS_OK => Booking success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_BookByProgramCode(const struct UMS_BM_BookProgCodeParams *booking_params,
                                                             void *priv)
 {
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
    UBYTE *schema_ptr = NULL;
    ULONG booking_id = 0;

    UMS_SRS_DM_FUNC_ENTRY();

    if (isDBReady())
    {
        if(NULL != booking_params->prog_code)
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"PDL URI Schema: %s", (char *)booking_params->prog_code));

            /* Check if this is PDL or DVB URI. The PDL URI is of the format cid://contentID~contentInstanceID and
            the DVB URI for booking reminder or recording is dvb://onid.tsid.serviceid.eventid?type=0 for reminder
            type=1 for recording.
            Determine the required action by parsing the input string.*/
            schema_ptr = (UBYTE *)strstr((const char *)booking_params->prog_code,SRS_PDL_URI_SCHEMA_STR);

            if((NULL != schema_ptr) && (schema_ptr == booking_params->prog_code))
            {
                /*PDL booking request*/
                ret_status = ProcessProgramCodeForPDL(booking_params,priv);
            }
            else
            {
                schema_ptr = (UBYTE *)strstr((const char *)booking_params->prog_code,SRS_DVB_URI_SCHEMA_STR);

                if((NULL != schema_ptr) && (schema_ptr == booking_params->prog_code))
                {
                    /*Reminder or Recording request*/
                    ret_status = ProcessProgramCodeForReminderOrRecording(booking_params,priv);
                }
                else
                {
                    /*Invalid input. Sending the appropriate error message to UMS to propogate
                     to the CD.*/
                    UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Invalid URI format!"));

                    UMS_BM_BookingComplete(UMS_DM_SOAP_E_INVALID_ARGS,priv,booking_id);
                    ret_status = UMS_BM_STATUS_OK;
                }
            }
        }
        else
        {
            /*The PDL URI is parameter is null. Sending the appropriate error message to UMS to propogate
             to the CD. */
            UMS_BM_BookingComplete(UMS_DM_SOAP_E_INVALID_ARGS,priv,booking_id);
            ret_status = UMS_BM_STATUS_OK;
        }
    }
    else
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"is_db_ready: %d",isDBReady()));
    }

     UMS_SRS_DM_FUNC_EXIT(ret_status);

     return ret_status;
 }



 /*******************************************************************************
  *  Function Name : UMS_DM_BM_BookSeries
  *  Description   : Callback called by UMS to Book recordings by series
  *  Parameters    : [in] booking_params => Structure pointers which holds Series booking params
  *                  [in] *priv => Private data to pass back to UMS
  *
  *  Changes       :
  *  Returns       : UMS_BM_STATUS_INVALID_PARAMETER => If input params are invalid
  *                  UMS_BM_STATUS_FAILED => If Booking failed
  *                  UMS_BM_STATUS_OK => Booking success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_BookSeries(const struct UMS_BM_BookSeriesParams *booking_params,
                                   void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
     USHORT book_req_type = SRS_ACTION_BOOK_SERIES;
     ULONG transcoder_profile_id = INVALID_PROFILE_ID;
     STATUS status=OK;

     UMS_SRS_DM_FUNC_ENTRY();

     if(booking_params->recording_limits != NULL)
     {
         ret_status = UMS_BM_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
         if(NULL != booking_params->desired_rec_quality)
         {
              book_req_type = SRS_ACTION_BOOK_RECORD_TRANSCODE_SERIES;
              if(INVALID_PROFILE_ID == (transcoder_profile_id = ConvertProfileStringToID(booking_params->desired_rec_quality)))
              {
                  status = NOT_OK;
              }
         }
#endif /* ENABLE_SYNC_AND_GO */
         if(OK == status)
         {
            ret_status = PostSeriesBookingDescriptor(book_req_type,priv, booking_params,
                                                        transcoder_profile_id);
         }
    }

     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

 /*******************************************************************************
  *  Function Name : UMS_DM_BM_RemoveBooking
  *  Description   : Callback called by UMS to delete a booking
  *  Parameters    : [in] remove_params structure => num_bookings & list of Booking IDs to remove
  *                  [in] *priv => Private data to be passed to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_FAILED => Failed
  *                  UMS_BM_STATUS_OK => removal success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_RemoveBooking(const struct UMS_BM_RemoveSchedParams *remove_params,void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
     USHORT desc_len = 0;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     USHORT desc_bytes_added = 0;
     USHORT booking_id_index = 0;

     UMS_SRS_DM_FUNC_ENTRY();

     desc_len = REMOVE_BOOKING_DESC_LENGTH + ((remove_params->num_bookings) * sizeof(uint32_t));
     descriptor.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(desc_len);
     if (descriptor.desc_buffer != NULL)
     {
         /*Initialize the descriptor*/
         memset(descriptor.desc_buffer,0x0,desc_len);

         /*Add tag to descriptor,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_REMOVE_BOOKING_EX,&desc_bytes_added);

         /*Add descriptor length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

         /*Add Private data, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,(ULONG)priv,&desc_bytes_added);

         /*Add num bookings, length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,(USHORT)remove_params->num_bookings,&desc_bytes_added);

         /*Each booking Id, length => 4 bytes*/
         for (booking_id_index = 0; booking_id_index < remove_params->num_bookings; booking_id_index++)
         {
             AddLongToDescriptor(descriptor.desc_buffer,remove_params->booking_id_list[booking_id_index],&desc_bytes_added);
         }

         /*Post the descriptor to Engine*/
         if (UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
         {
             ret_status = UMS_BM_STATUS_OK;
         }
         else
         {  /* Freeing descriptor memory */
            UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

 /*******************************************************************************
  *  Function Name : UMS_DM_BM_UnsubscribeSeries
  *  Description   : Callback called by UMS to remove a series booking.
  *                  By default the recordings done as a part of series is removed
  *  Parameters    : [in] signup_id => Signup ID to remove
  *                  [in] cancel_option => Cancellation options
  *                  [in] *priv => Private data to be passed to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_FAILED => Failed
  *                  UMS_BM_STATUS_OK => Series Unsubscribed
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_UnsubscribeSeries(uint32_t signup_id, uint8_t cancel_option, void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
     UBYTE desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     USHORT desc_bytes_added = 0;
     UBYTE byte_data_to_add = 0;

     UMS_SRS_DM_FUNC_ENTRY();

     desc_len = UNSUBSCRIBE_SERIES_DESC_LENGTH;
     descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
     if(descriptor.desc_buffer != NULL)
     {
         /*Initialize the descriptor*/
         memset(descriptor.desc_buffer,0x0,desc_len);

         /*Add tag to descriptor,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_UNSUBSCRIBE_SERIES,&desc_bytes_added);

         /*Add descriptor length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

         /*Add Private data, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,(ULONG)priv,&desc_bytes_added);

         /*Add signup Id, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,signup_id,&desc_bytes_added);

         byte_data_to_add = cancel_option;

         /*Add Cancel option field */
         AddByteToDescriptor(descriptor.desc_buffer,byte_data_to_add,&desc_bytes_added);

         /*Post the descriptor to Engine*/
         if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
         {
             ret_status = UMS_BM_STATUS_OK;
         }
         else
         {  /* Freeing descriptor memory */
            UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

 /*******************************************************************************
  *  Function Name : UMS_DM_BM_StopAndSave
  *  Description   : Callback called by UMS to stop/pause a ongoing recording
  *  Parameters    : [in] booking_id => Booking ID to stop/pause
  *                  [in] *priv => Private data to be passed to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_FAILED => Failed
  *                  UMS_BM_STATUS_OK => Action successful
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_StopAndSave(uint32_t booking_id,void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
     UBYTE desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     USHORT desc_bytes_added = 0;

     UMS_SRS_DM_FUNC_ENTRY();

     desc_len = STOP_SAVE_DESC_LENGTH;
     descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
     if(descriptor.desc_buffer != NULL)
     {
         /*Initialize the descriptor*/
         memset(descriptor.desc_buffer,0x0,desc_len);

         /*Add tag to descriptor,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_STOP_AND_SAVE,&desc_bytes_added);

         /*Add descriptor length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

         /*Add Private data, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,(ULONG)priv,&desc_bytes_added);

         /*Add booking Id, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,booking_id,&desc_bytes_added);

         /*Post the descriptor to Engine*/
         if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
         {
             ret_status = UMS_BM_STATUS_OK;
         }
         else
         {  /* Freeing descriptor memory */
            UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }


 /*******************************************************************************
  *  Function Name : UMS_DM_BM_ResumeRecording
  *  Description   : Callback called by UMS to resume a stopped/paused recording
  *  Parameters    : [in] booking_id => Booking ID to resume
  *                  [in] *priv => Private data to be passed to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_FAILED => Failed
  *                  UMS_BM_STATUS_OK => Resume success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_ResumeRecording(uint32_t booking_id,void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
     UBYTE desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     USHORT desc_bytes_added = 0;

     UMS_SRS_DM_FUNC_ENTRY();

     desc_len = RESUME_RECORDING_DESC_LENGTH;
     descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
     if(descriptor.desc_buffer != NULL)
     {
         /*Initialize the descriptor*/
         memset(descriptor.desc_buffer,0x0,desc_len);

         /*Add tag to descriptor,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_RESUME_RECORDING,&desc_bytes_added);

         /*Add descriptor length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

         /*Add Private data, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,(ULONG)priv,&desc_bytes_added);

         /*Add booking Id, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,booking_id,&desc_bytes_added);

         /*Post the descriptor to Engine*/
         if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
         {
             ret_status = UMS_BM_STATUS_OK;
         }
         else
         {  /* Freeing descriptor memory */
            UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

 /****************************************************************************
  *  Function Name : UMS_DM_BM_UnlinkBooking
  *  Description   : Callback called by UMS to unlink a booking from a signup
  *  Parameters    : [in] booking_id => Booking ID to unlink
  *                  [in] *priv => Private data to be passed to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_FAILED => Failed
  *                  UMS_BM_STATUS_OK => Unlink success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_UnlinkBooking(uint32_t booking_id,void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
     UBYTE desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     USHORT desc_bytes_added = 0;

     UMS_SRS_DM_FUNC_ENTRY();

     desc_len = UNLINK_BOOKING_DESC_LENGTH;
     descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
     if(descriptor.desc_buffer != NULL)
     {
         /*Initialize the descriptor*/
         memset(descriptor.desc_buffer,0x0,desc_len);

         /*Add tag to descriptor,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_UNLINK_BOOKING,&desc_bytes_added);

         /*Add descriptor length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

         /*Add Private data, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,(ULONG)priv,&desc_bytes_added);

         /*Add booking Id, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,booking_id,&desc_bytes_added);

         /*Post the descriptor to Engine*/
         if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
         {
             ret_status = UMS_BM_STATUS_OK;
         }
         else
         {  /* Freeing descriptor memory */
            UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

 /****************************************************************************
  *  Function Name : UMS_DM_BM_ConfirmPurchase
  *  Description   : Callback called by UMS to unlink a booking from a signup
  *  Parameters    : [in] booking_id => Booking ID to unlink
  *                  [in] FECM string to be passed to EPG for validation.
  *                  [in] pin => protected pin to be passed to EPG for validation.
  *                  [in] pin_length => protected pin length.
  *                  [in] *priv => Private data to be passed to UMS
  *
  *  Changes       : None
  *  Returns       : UMS_BM_STATUS_FAILED => Failed
  *                  UMS_BM_STATUS_OK => Unlink success
  ******************************************************************************/
 SYSTEM_STATUS UMS_DM_BM_ConfirmPurchase(uint32_t booking_id,
                                             uint8_t * fecm,
                                             uint16_t fecm_length,
                                             UBYTE *pin,
                                             UBYTE pin_length,
                                             void *priv)
 {
     SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;
     UBYTE desc_len;
     PL_UMS_SRS_ACTION_REQUEST descriptor = {NULL};
     USHORT desc_bytes_added = 0;

     UMS_SRS_DM_FUNC_ENTRY();

     desc_len = CONFIRM_PURCHASE_DESC_LENGTH + fecm_length + pin_length;

     descriptor.desc_buffer = UPNP_MGR_MemoryAllocate(desc_len);
     if(descriptor.desc_buffer != NULL)
     {
         /*Initialize the descriptor*/
         memset(descriptor.desc_buffer,0x0,desc_len);

         /*Add tag to descriptor,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,SRS_ACTION_CONFIRM_PDL_PURCHASE,&desc_bytes_added);

         /*Add descriptor length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,desc_len - DESC_HEADER_LENGTH,&desc_bytes_added);

         /*Add Private data, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,(ULONG)priv,&desc_bytes_added);

         /*Add booking Id, length => 4 bytes*/
         AddLongToDescriptor(descriptor.desc_buffer,booking_id,&desc_bytes_added);

         /*Add fecm_length length,length => 2 bytes*/
         AddShortToDescriptor(descriptor.desc_buffer,fecm_length,&desc_bytes_added);

         /*Add FECM , length => fecm_length bytes*/
         if ((fecm_length > 0) && (NULL !=fecm))
         {
             AddByteStreamToDescriptor(descriptor.desc_buffer,fecm,fecm_length, &desc_bytes_added);
         }

         /* Add pin_length length,length => 1 byte */
         AddByteToDescriptor(descriptor.desc_buffer, pin_length, &desc_bytes_added);

         /* Add pin , length => pin_length bytes */
         if ((pin_length > 0) && (NULL != pin))
         {
             AddByteStreamToDescriptor(descriptor.desc_buffer, pin, pin_length, &desc_bytes_added);
         }

         /*Post the descriptor to Engine*/
         if(UMS_SRS_DM_PostEvent(&descriptor,sizeof(descriptor),EV_UMS_SRS_ACTION_REQUEST) == OK)
         {
             ret_status = UMS_BM_STATUS_OK;
         }
         else
         {  /* Freeing descriptor memory */
            UPNP_MGR_MemoryFree((void *)descriptor.desc_buffer);
         }
     }
     UMS_SRS_DM_FUNC_EXIT(ret_status);
     return ret_status;
 }

SYSTEM_STATUS UMS_DM_BM_GetConflicts(uint32_t booking_id,
                                             enum UMS_BM_CNF_QUERY_TYPE query_type,
                                             void *ums_priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    /*To be implemented*/

    return ret_status;
}

SYSTEM_STATUS UMS_DM_BM_GetConflictSessionHandle(uint32_t sign_up_id,
                                                         uint32_t booking_id,
                                                         void *ums_priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    /*To be implemented*/

    return ret_status;
}

SYSTEM_STATUS UMS_DM_BM_TestConflictRes(uint32_t cnf_session_hdl,
                                                const uint32_t *booking_ids,
                                                uint32_t num_booking_ids,
                                                void *ums_priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    /*To be implemented*/

    return ret_status;
}

SYSTEM_STATUS UMS_DM_BM_CommitConflictRes(uint32_t cnf_session_hdl,
                                                  const uint32_t *booking_ids,
                                                  uint32_t num_booking_ids,
                                                  bool auto_resolve,
                                                  bool must_resolve,
                                                  void *ums_priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    /*To be implemented*/

    return ret_status;
}


SYSTEM_STATUS UMS_DM_BM_IgnoreConflict(uint32_t cnf_session_hdl,
                                               void *ums_priv)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_FAILED;

    /*To be implemented*/

    return ret_status;
}

