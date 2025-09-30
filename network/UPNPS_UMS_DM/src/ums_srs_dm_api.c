/*****************************************************************************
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
*  File Name         : ums_srs_dm_api.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the definitions of the functions exported
*                      outside UMS_SRS_DM
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607 -e602*/

#include <stdio.h>
#include "systemlocator.h"
#include "ucos.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#include "ums_srs.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#ifndef FEATURE_EMD_SUPPORT
#include "ums_srs_dm_cbs.h"
#include "ums_srs_dm.h"
#else
#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs_dm_dp.h"
#endif
#include "api_srs.h"
#include "upnp_mgr.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607 +e602*/
/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

#define ONE_BYTE    (1)
#define TWO_BYTES   (2)
#define FOUR_BYTES  (4)

#define SRS_NOTIFY_SIGNUPS_VALID_ACTION (SRS_NOTIFY_SIGNUPS_ADDED | SRS_NOTIFY_SIGNUPS_MODIFIED | SRS_NOTIFY_SIGNUPS_REMOVED)
#define MAX_CH_SYSTEMLOCATOR_STRING_LENGTH (25)


/* Record destination type and media type */
static char *Recording_Dstn = "Hard Disk Drive";
static char *Recording_Media_Type = "HDD";


#define GET_UBYTE(desc)    desc[0];desc += ONE_BYTE;
#define GET_USHORT(desc)  ((desc[0] << 8) | desc[1]);desc += TWO_BYTES;
#define GET_ULONG(desc)   ((desc[0] << 24) | (desc[1] << 16) | (desc[2] << 8) | desc[3]);desc += FOUR_BYTES;

#define ENOUGH_DESC_LEN(desc_length,bytes_to_read) ((desc_length >= bytes_to_read)?TRUE:FALSE)

/* CQ: ULive01291613, Renamed the MACRO because of previous name was not addressing the functionality properly */
#define UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_length,bytes_read)     (desc_length -= bytes_read)

/*This is the length of info of a signups(series/push) till the length field*/
#define SIGNUP_SERIES_PUSH_INFO_LENGTH  (38)

/*This is the length of info of a signups(TBR) till the length field*/
#define SIGNUP_TBR_INFO_LENGTH          (40)

/* semaphore used by UMR_SRS_DM to pend on Engine's reply for Signup info related requests */
extern OS_EVENT *f_ums_srs_dm_engine_sync_sem;
/* semaphore used by Engine to pend on PCDB notification of Booking confirmation(All async Bookings)*/
extern OS_EVENT *f_pcdb_engine_sync_sem;


/*******************************************************************************
 *  Function Name : ConvertBookingFreqToUMSFreq
 *  Description   : Converts the intarface frequency of booking to ums frequency
 *  Parameters    : [in]  freq => intarface frequency value
 *                  [out] *ums_freq => ums booking frequency
 *
 *  Changes       : None
 *  Returns       : void
 ******************************************************************************/
static void ConvertBookingFreqToUMSFreq(BOOKING_FREQUENCY freq, enum UMS_BM_Freq *ums_freq)
{
    switch(freq)
    {
        case BOOKING_FREQ_INVALID:
            *ums_freq = UMS_BM_FREQ_UNDEF;
        break;

        case BOOKING_FREQ_DAILY:
            *ums_freq = UMS_BM_FREQ_DAILY;
        break;

        case BOOKING_FREQ_WEEKLY:
            *ums_freq = UMS_BM_FREQ_WEEKLY;
        break;

        case BOOKING_FREQ_ANNUALLY:
            *ums_freq = UMS_BM_FREQ_ANNUALLY;
        break;

        case BOOKING_FREQ_ONCE:
            *ums_freq = UMS_BM_FREQ_ONCE ;
        break;

        default:
            /* not supported by UMS */
        break;
    }
}

/*******************************************************************************
 *  Function Name : ProcessSignUpsListDesc
 *  Description   : Function processes reply from Engine for the SRS request
 *  Parameters    : [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessSignUpsListDesc(UBYTE *desc)
{
    STATUS status = NOT_OK;
    USHORT desc_length = 0u;
    USHORT num_of_signups = 0u;
    USHORT signup_idx = 0u;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *list_handle = NULL;

    UMS_SRS_DM_FUNC_ENTRY();
    /*Read the descriptor length*/
    desc_length = GET_USHORT(desc);

    UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Descriptor length: %u",desc_length));

    if(ENOUGH_DESC_LEN(desc_length,(FOUR_BYTES + ONE_BYTE)))
    {
        /*Read the private data. This is the list handle where the signup ids will be stored*/
        list_handle = (UMS_SRS_DM_SEARCH_LIST_HANDLE *)GET_ULONG(desc);

        /* private data validation */
        if(OK == ValidatePrivateData((void *)list_handle))
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"List handle received from Engine: %#X",list_handle));
            list_handle->signup_search_status = GET_UBYTE(desc);

            UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_length, (FOUR_BYTES + ONE_BYTE));

            if(list_handle->signup_search_status == SRS_STATUS_OK)
            {
                if(ENOUGH_DESC_LEN(desc_length,TWO_BYTES))
                {
                    /*Read the number of signups found*/
                    num_of_signups = GET_USHORT(desc);

                    UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Number of signups received: %d",num_of_signups));
                    UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_length,TWO_BYTES);

                    list_handle->total_num_of_results = num_of_signups;

                    /*Check the number of signups found. List will be generated only if a signup is found*/
                    if((num_of_signups * (FOUR_BYTES)) == desc_length)
                    {
                        list_handle->object_ids = (ULONG *)UPNP_MGR_MemoryAllocate(num_of_signups * sizeof(ULONG));
                        if(list_handle->object_ids != NULL)
                        {
                            UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Memory allocated to store signup ids"));
                            for(signup_idx = 0;signup_idx < num_of_signups;signup_idx++)
                            {
                                /*Get the signup ID*/
                                list_handle->object_ids[signup_idx] = GET_ULONG(desc);
                            }

                            status = OK;
                        }
                    }
                }
            }
            else
            {
                status = OK;
            }

            /* clear private data of this request */
            ClearPrivateData();
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"PARAMETER VALIDATION FAILED !!"));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CreateSystemLocator
 *  Description   : Create a system locator
 *  Parameters    : [in] ori_net_id => original netowrk id of the channel
                    [in] ts_id => transport stream id
                    [in] serv_id =>service id
 *                  [out] *handle, system locator handle
 *
 *  Changes       :
 *  Returns       : OK, on SUCCESS
 *                  NOT_OK on FAILURE
 *******************************************************************************/
static STATUS CreateSystemLocator(USHORT ori_net_id, USHORT ts_id, USHORT serv_id, SYSTEMLOCATOR_Handle *handle)
{
    STATUS status = OK;
    UBYTE syslocator_string[MAX_CH_SYSTEMLOCATOR_STRING_LENGTH + 1];

    /* creating sys locator string*/
    snprintf((char *)syslocator_string,MAX_CH_SYSTEMLOCATOR_STRING_LENGTH,"%hu.%hu.%hu",
                                    (ori_net_id),(ts_id),(serv_id));

    /* system locator creation for channel locator */
    if(!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_Create(syslocator_string, handle)))
    {
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"LOCATOR creation Failed !!"));
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ExtractSignupSpecificValues
 *  Description   : extract signup specific values
 *  Parameters    : [in_out] **desc => descriptor pointer
 *                  [out] *signup_info, structure holds singup info
 *
 *  Changes       :
 *  Returns       : OK, on SUCCESS
 *                  NOT_OK on FAILURE
 *******************************************************************************/
static STATUS ExtractSignupSpecificValues(UBYTE **p_desc, struct UMS_CAT_Signup_Info *p_signup_info)
{
    STATUS status = OK;
    USHORT original_network_id = 0u;
    USHORT transport_stream_id = 0u;
    USHORT service_id = 0u;
    SIGNUP_TYPE signup_type = SIGNUP_TYPE_ALL;
    BOOKING_FREQUENCY freq = BOOKING_FREQ_INVALID;
    BOOLEAN is_series = FALSE;
    UBYTE *l_desc = (UBYTE *)*p_desc; /* engine descriptor */

    UMS_SRS_DM_FUNC_ENTRY();

    /* retrieve signup type */
    signup_type = (SIGNUP_TYPE)GET_UBYTE(l_desc);

    switch(signup_type)
    {
        case SIGNUP_TYPE_SERIES:
            is_series = TRUE;
            /*lint -e616*/
        case SIGNUP_TYPE_PUSH:
            /*id => SERIES or PUSH ID */
            p_signup_info->u.content_id.id = GET_ULONG(l_desc);
            /* SRS class for SERIES or PUSH content */
            p_signup_info->srs_class = UMS_CAT_SRS_CLASS_CONTENTID;
            if(TRUE == is_series)
            {
                p_signup_info->u.content_id.type = UMS_CAT_CT_SERIES;
            }
            else
            {
                p_signup_info->u.content_id.type = UMS_CAT_CT_PUSH;
            }

            /* skipping reserved BYTES */
            l_desc += 8;
            /* skipping signup frequency Byte */
            l_desc += 1;
            break;

        case SIGNUP_TYPE_TBR:
            /* update SRS class type */
            p_signup_info->srs_class = UMS_CAT_SRS_CLASS_CDSNONEPG;

            /* retrieve TBR specific data: Service Triplet */
            original_network_id = GET_USHORT(l_desc);
            transport_stream_id = GET_USHORT(l_desc);
            service_id = GET_USHORT(l_desc);

            /* Create system locator */
            CreateSystemLocator(original_network_id, transport_stream_id,
                                service_id, &p_signup_info->u.cds_non_epg.channel);

            /* skipping reserved BYTES */
            l_desc += 8;
            /* read Signup frequency */
            freq = (BOOKING_FREQUENCY)GET_UBYTE(l_desc);
            /* mapping freq to ums freq */
            ConvertBookingFreqToUMSFreq(freq, &p_signup_info->u.cds_non_epg.mdate.freq);
            break;

        default:
            status = NOT_OK;
            UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"invalid signup type !!"));
            break;
    }

    /* restore the pointer modified in to original */
    *p_desc = l_desc;

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ExtractRecordingLimits
 *  Description   : extract recording limits of the signup
 *  Parameters    : [in_out] **desc => descriptor pointer
 *                  [out] *rec_limits, pointer to recording limits holder
 *
 *  Changes       :
 *  Returns       : none
 *******************************************************************************/
static void ExtractRecordingLimits(UBYTE **p_desc, struct UMS_BM_RecLimits *rec_limits)
{
    UBYTE *l_desc = (UBYTE *)*p_desc; /* engine descriptor */

    /* read max_num_recordings */
    rec_limits->max_num_recordings = GET_ULONG(l_desc);
    /* read active_period_start */
    rec_limits->active_period_start = GET_ULONG(l_desc);
    /* read active_period_end */
    rec_limits->active_period_end = GET_ULONG(l_desc);

    /* restore the pointer modified in to original */
    *p_desc = l_desc;
}

/*******************************************************************************
 *  Function Name : MapSignupScheduleState
 *  Description   : Maps signup state to schedule state of the UPNP
 *  Parameters    : [in] sched_state => schedule state of the signup
 *                  [out] p_sched_state => pointer to signup schedule state holder
 *
 *  Changes       :
 *  Returns       : none
 *******************************************************************************/
static void MapSignupScheduleState(SIGNUP_STATE sched_state, enum UMS_CAT_SRS_ScheduleState *p_sched_state)
{
    if(SIGNUP_ACTIVE == sched_state)
    {
        *p_sched_state = UMS_CAT_SRS_SCH_STATE_OPER;
    }
    else if(SIGNUP_COMPLETED == sched_state)
    {
        *p_sched_state = UMS_CAT_SRS_SCH_STATE_COMP;
    }
    else
    {
        *p_sched_state = UMS_CAT_SRS_SCH_STATE_ERROR;
    }
}

/*******************************************************************************
 *  Function Name : ReadTitle
 *  Description   : Read signup title from the descriptor
 *  Parameters    : [in] desc => descriptor passed by engine
 *                  [in] title_length => title length
 *                  [out] **p_title => pointer to signup title holder
 *
 *  Changes       :
 *  Returns       : OK on SUCCESS
*                   NOT_OK on FAILURE
 *******************************************************************************/
static STATUS ReadTitle(UBYTE *p_desc, UBYTE title_length, UBYTE **p_title)
{
    STATUS status = NOT_OK;
    UBYTE mem_size = 0u;

    mem_size = title_length + 1u;/*'+1' For NULL character*/
    *p_title = (UMS_String)UPNP_MGR_MemoryAllocate((ULONG)mem_size);
    if(*p_title != NULL)
    {
        status = OK;
        memset((void *)*p_title,0x0,mem_size);
        /* copy title from desc to signup data pointer */
        memcpy((void *)*p_title, (void *)p_desc,title_length);
    }

    return status;
}

/*******************************************************************************
 *  Function Name : UpdateDescBytesProcessed
 *  Description   : updates descriptor length with number of bytes processed for
                    SERIES and/or PUSH contents
 *  Parameters    : [in] srs_class =>  srs class type

 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void UpdateDescBytesProcessed(enum UMS_CAT_SRS_Class srs_class, USHORT *desc_length)
{
    USHORT length = 0u;

    if(UMS_CAT_SRS_CLASS_CONTENTID == srs_class)
    {
        /* series & push */
        length = SIGNUP_SERIES_PUSH_INFO_LENGTH;
    }
    else if(UMS_CAT_SRS_CLASS_CDSNONEPG == srs_class)
    {
        /* time based recording */
        length = SIGNUP_TBR_INFO_LENGTH;
    }
    else
    {
        /* MISRA */
    }

    /* Update */
    UPDATE_DESC_BYTES_PROCESSED_IN_DESC(*desc_length, length);
}

/*******************************************************************************
 *  Function Name : ProcessSignupInfoDesc
 *  Description   : Function processes reply from Engine for the SRS request
 *  Parameters    : [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessSignupInfoDesc(UBYTE *desc)
{
    STATUS status = NOT_OK;
    USHORT desc_length = 0u;
    USHORT title_length = 0u;
    ULONG signup_id = 0u;
    UBYTE abnormal_tasks_exist = 0u;
    UMS_SRS_DM_GET_SIGNUP_INFO_PRIV_DATA *priv_data = NULL;
    SIGNUP_STATE sched_state = SIGNUP_ERROR;

    UMS_SRS_DM_FUNC_ENTRY();

    desc_length = GET_USHORT(desc);

    if(ENOUGH_DESC_LEN(desc_length,(FOUR_BYTES + ONE_BYTE)))
    {
        /*Read the private data. This is where the booking info of the signup will be stored*/
        priv_data = (UMS_SRS_DM_GET_SIGNUP_INFO_PRIV_DATA *)GET_ULONG(desc);

        /* private data validation */
        if(OK == ValidatePrivateData(priv_data))
        {
            priv_data->signup_search_status = GET_UBYTE(desc);

            UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_length,(FOUR_BYTES + ONE_BYTE));
            if(priv_data->signup_search_status == SRS_STATUS_OK)
            {
                if(ENOUGH_DESC_LEN(desc_length,SIGNUP_SERIES_PUSH_INFO_LENGTH))
                {
                    /*Get the signup id field*/
                    signup_id = GET_ULONG(desc);

                    /*Check if the signup info is for the signup id which was enquired*/
                    if(priv_data->signup_id == signup_id)
                    {
                        /* initialising locator used for TBR info */
                        priv_data->signup_info->u.cds_non_epg.channel = SYSTEMLOCATOR_NULL_HANDLE;

                        /* CQ: ULive01291613, Refactored this function to achieve modularity  */

                        /* extract all signup specific values */
                        status = ExtractSignupSpecificValues(&desc, priv_data->signup_info);

                        /* extract common members of signups */
                        if(OK == status)
                        {
                            /* extract Recording limits */
                            ExtractRecordingLimits(&desc, &priv_data->signup_info->u.content_id.rec_limits);

                            /* read scheduleState */
                            sched_state = (SIGNUP_STATE)GET_UBYTE(desc);
                            /* map schedule state to SRS schedule state */
                            MapSignupScheduleState(sched_state, &priv_data->signup_info->scheduleState);

                                /* read abnormal_tasks_exist */
                            abnormal_tasks_exist = GET_UBYTE(desc);
                            priv_data->signup_info->abnormal_tasks_exist = abnormal_tasks_exist?true:false;

                                /* read number of bookings */
                            priv_data->signup_info->n_bookings = GET_ULONG(desc);

                                /* read signup title length */
                            title_length = GET_USHORT(desc);

                            /* Update descriptor length */
                            UpdateDescBytesProcessed(priv_data->signup_info->srs_class, &desc_length);

                            priv_data->signup_info->title = NULL;
                            if((title_length > 0)&&(ENOUGH_DESC_LEN(desc_length,title_length)))
                            {
                                /* read signup title */
                                status = ReadTitle(desc, title_length, (UBYTE **)&priv_data->signup_info->title);
                            }

                            /*Copy the constant strings to the signup info*/
                            priv_data->signup_info->recording_storage_unit = (const UMS_String)Recording_Dstn;
                            priv_data->signup_info->recording_media_type = (const UMS_String)Recording_Media_Type;
                        }
                    }
                }
            }
            else
            {
                status = OK;
            }

            /* clear private data of this request */
            ClearPrivateData();
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"PARAMETER VALIDATION FAILED !!"));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ProcessBookingsInSignupDesc
 *  Description   : Function processes reply from Engine for the SRS request
 *  Parameters    : [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessBookingsInSignupDesc(UBYTE* desc)
{
    STATUS status = NOT_OK;
    USHORT desc_length = 0u;
    ULONG signup_id = 0u;
    USHORT num_of_bookings = 0u;
    USHORT booking_idx = 0u;
    UMS_SRS_DM_GET_SIGNUP_BOOKINGS_PRIV_DATA *priv_data = NULL;

    UMS_SRS_DM_FUNC_ENTRY();

    /*Read the descriptor length*/
    desc_length = GET_USHORT(desc);
    if(ENOUGH_DESC_LEN(desc_length,(FOUR_BYTES + ONE_BYTE)))
    {
        /*Read the private data. This is where the booking ids of the signup will be stored*/
        priv_data = (UMS_SRS_DM_GET_SIGNUP_BOOKINGS_PRIV_DATA *)GET_ULONG(desc);

        /* private data validation */
        if(OK == ValidatePrivateData(priv_data))
        {
            /* read action status */
            priv_data->signup_search_status = GET_UBYTE(desc);
            UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_length,(FOUR_BYTES + ONE_BYTE));

            if(priv_data->signup_search_status == SRS_STATUS_OK)
            {
                if(ENOUGH_DESC_LEN(desc_length,(FOUR_BYTES + FOUR_BYTES)))
                {
                    /* read signup_id */
                    signup_id = GET_ULONG(desc);
                    if(priv_data->signup_id == signup_id)
                    {
                        num_of_bookings = GET_ULONG(desc);
                        UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_length,(FOUR_BYTES + FOUR_BYTES));

                        priv_data->signup->booking_ids = (uint32_t *)UPNP_MGR_MemoryAllocate(num_of_bookings * sizeof(uint32_t));
                        if(priv_data->signup->booking_ids != NULL)
                        {
                            for(booking_idx = 0;booking_idx < num_of_bookings;booking_idx++)
                            {
                                priv_data->signup->booking_ids[booking_idx] = GET_ULONG(desc);
                            }
                            priv_data->signup->n_bookings = num_of_bookings;
                            status = OK;
                        }
                    }
                }
            }
            else
            {
                status = OK;
            }

            /* clear private data of this request */
            ClearPrivateData();
        }
        else
        {
            UMS_SRS_DM_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"PARAMETER VALIDATION FAILED !!"));
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/* converting Application error code to UPNP error code */
void ConvertAppSrsToUpnpErrCode(UBYTE err_code, ULONG *upnp_err_code)
{
    UMS_SRS_DM_FUNC_ENTRY();
    switch(err_code)
    {
        case SRS_STATUS_OK:
        case SRS_ERR_CODE_TEMP_BOOKING_FOR_PURCHASE:
            *upnp_err_code = 0;
            break;
        case SRS_ERR_CODE_BOOKING_FAILED:
        case SRS_ERR_CODE_ACTION_FAILED:
        case SRS_ERR_CODE_FECM_VALIDATION_ERROR:
        case SRS_ERR_CODE_FTA_SCAN_IN_PROGRESS:
            *upnp_err_code = UPNP_ERROR_CODE_CANNOT_PROCESS_THE_REQUEST;
            break;
        case SRS_ERR_CODE_CA_ERROR:
            *upnp_err_code = UPNP_ERROR_CODE_CARD_NOT_CONFIGURED;
            break;
        case SRS_ERR_CODE_PURCHASE_IN_PROGRESS:
            *upnp_err_code = UPNP_ERROR_CODE_PURCHASE_IN_PROGRESS;
            break;
        case SRS_ERR_CODE_ACTION_NOT_ALLOWED:
            *upnp_err_code = UPNP_ERROR_CODE_ACTION_NOT_ALLOWED;
            break;
        case SRS_ERR_CODE_SYSTEM_BUSY:
            *upnp_err_code = UPNP_ERROR_CODE_SYSTEM_BUSY;
            break;
        case SRS_ERR_CODE_INVALID_REQUEST:
            *upnp_err_code = UPNP_ERROR_CODE_INVALID_SYNTAX;
            break;
        case SRS_ERR_CODE_CONFLICT_EXISTS:
            *upnp_err_code = UPNP_ERROR_CODE_CONFLICT;
            break;
        case SRS_ERR_CODE_NO_DISK_CONNECTED:
            *upnp_err_code = UPNP_ERROR_CODE_NO_MEDIA;
            break;
        case SRS_ERR_CODE_DISK_FULL:
            *upnp_err_code = UPNP_ERROR_CODE_MEDIA_NO_SPACE;
            break;
        case SRS_ERR_CODE_DISK_ERROR:
        case SRS_ERR_CODE_DOWNLOAD_FAILED:
            *upnp_err_code = UPNP_ERROR_CODE_MEDIA_ERROR;
            break;
        case SRS_ERR_CODE_MAX_BOOKINGS_REACHED:
        case SRS_ERR_CODE_MAX_SIGNUPS_REACHED:
            *upnp_err_code = UPNP_ERROR_CODE_TOO_MANY_RECORDS;
            break;
        case SRS_ERR_CODE_NO_SUCH_BOOKING:
        case SRS_ERR_CODE_NO_SUCH_SIGNUP:
        case SRS_ERR_CODE_NO_SUCH_RECORDING:
            *upnp_err_code = UPNP_ERROR_CODE_NO_SUCH_RECORDING;
            break;
        case SRS_ERR_CODE_CARD_NOT_INSERTED:
            *upnp_err_code =UPNP_ERROR_CODE_CARD_NOT_PRESENT;
            break;
        case SRS_ERR_CODE_NETWORK_ERROR:
            *upnp_err_code =UPNP_ERROR_CODE_RESOURCE_ERROR;
            break;
        case SRS_ERR_CODE_SESSION_EXPIRED:
            *upnp_err_code = UMS_DM_SOAP_E_ACTION_FAILED;
            break;
        case SRS_ERR_CODE_PURCHASE_REQUIRED:
            *upnp_err_code =UPNP_ERROR_CODE_PURCHASE_REQUIRED;
            break;
        case SRS_ERR_CODE_INVALID_SUBSCRIPTION:
            *upnp_err_code =UPNP_ERROR_CODE_SERVICE_NOT_AUTHORIZED;
            break;
        case SRS_ERR_CODE_PURCHASE_FAILED:
            *upnp_err_code =UPNP_ERROR_CODE_PURCHASE_FAILED;
            break;
        case SRS_ERR_CODE_INVALID_LOCATOR:
            *upnp_err_code =UPNP_ERROR_CODE_ASSET_INFO_INCORRECT;
            break;
        case SRS_ERR_CODE_NO_PDL_SUBSCRIPTION:
            *upnp_err_code =UPNP_ERROR_CODE_NO_PDL_SUBSCRIPTION;
            break;
        case SRS_ERR_CODE_INVALID_INPUT_VALUE:
            *upnp_err_code =UPNP_ERROR_CODE_INVALID_INPUT_VALUE;
            break;
        case SRS_ERR_CODE_ITEM_CURRENTLY_PLAYING:
            *upnp_err_code =UPNP_ERROR_CODE_ITEM_CURRENTLY_PLAYING;
            break;
        case SRS_ERR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT:
            *upnp_err_code =UPNP_ERROR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT;
            break;
        case SRS_ERR_CODE_PURCHASE_FAILED_CARD_ERROR:
            *upnp_err_code =UPNP_ERROR_CODE_PURCHASE_FAILED_CARD_ERROR;
            break;
        case SRS_ERR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR:
            *upnp_err_code =UPNP_ERROR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR;
            break;
        case SRS_ERR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL:
            *upnp_err_code =UPNP_ERROR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL;
            break;
        case SRS_ERR_CODE_ACTIVE_RECORD_TASK:
            *upnp_err_code =UPNP_ERROR_CODE_ACTIVE_RECORD_TASK;
            break;
        case SRS_ERR_READ_ONLY_PROPERTY:
            *upnp_err_code = UPNP_ERROR_CODE_READ_ONLY_PROPERTY;
            break;
        case SRS_ERR_BAD_METADATA:
            *upnp_err_code = UPNP_ERROR_CODE_BAD_METADATA;
            break;
        case SRS_ERR_INVALID_CUR_VALUE:
            *upnp_err_code = UPNP_ERROR_CODE_INVALID_CUR_VALUE;
            break;
        case SRS_ERR_INVALID_NEW_VALUE:
            *upnp_err_code = UPNP_ERROR_CODE_INVALID_NEW_VALUE;
            break;
        case SRS_ERR_TIME_NOT_AVAILABLE:
            *upnp_err_code = UPNP_ERROR_CODE_TIME_NOT_AVAILABLE;
            break;
        case SRS_ERR_IPPV_PURCHASE_NOT_ALLOWED:
            *upnp_err_code = UPNP_ERROR_CODE_IPPV_PURCHASE_NOT_AVAILABLE;
            break;
        case SRS_ERR_CODE_ITEM_OBJECT_RESTRICTED:
            *upnp_err_code = UPNP_ERROR_CODE_OBJECT_RESTRICTED;
            break;
        case SRS_ERR_CODE_REQUIRED_PROPERTY:
            *upnp_err_code = UPNP_ERROR_CODE_REQUIRED_PROPERTY;
            break;
        default:
            break;
    }

    UMS_SRS_DM_FUNC_EXIT(*upnp_err_code);
}

/*******************************************************************************
 *  Function Name : ProcessBookingStatusDesc
 *  Description   : Function processes reply from Engine for the SRS request
 *  Parameters    : [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessBookingStatusDesc(UBYTE *desc)
{
    USHORT desc_len;
    STATUS status = NOT_OK;
    void *priv_data = NULL;
    USHORT actual_action_tag;
    UBYTE action_status;
    ULONG upnp_error_status = OK;
    ULONG booking_signup_id = 0u;

    UMS_SRS_DM_FUNC_ENTRY();
    /*Read the descriptor length*/
    desc_len = GET_USHORT(desc);

    if(ENOUGH_DESC_LEN(desc_len,(FOUR_BYTES + TWO_BYTES + ONE_BYTE)))
    {
        /*Read private data*/
        priv_data = (void *)GET_ULONG(desc);

        /*Read the actual action tag*/
        actual_action_tag = GET_USHORT(desc);

        /*Read action status*/
        action_status = GET_UBYTE(desc);

        UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_len,(FOUR_BYTES + TWO_BYTES + ONE_BYTE));

        /* converting Application error code to UPNP error code */
        ConvertAppSrsToUpnpErrCode(action_status,&upnp_error_status);

        if ((action_status == SRS_STATUS_OK) || (action_status == SRS_ERR_CODE_TEMP_BOOKING_FOR_PURCHASE))
        {
            if(ENOUGH_DESC_LEN(desc_len,FOUR_BYTES))
            {
                /*If action status is OK, read the booking/signup id*/
                booking_signup_id = GET_ULONG(desc);
                UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Booking or signup id assigned: %d",booking_signup_id));
            }
        }

        /*Check the action tag to decide which UMS callback to call*/
        switch(actual_action_tag)
        {
            case SRS_ACTION_BOOK_BY_SCHED:
            case SRS_ACTION_BOOK_BY_TIME:
            case SRS_ACTION_BOOK_PDL_EVENT:
            case SRS_ACTION_BOOK_REVIEW_BUFFER:
            case SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED:
            case SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_TIME:
            case SRS_ACTION_BOOK_RECORD_TRANSCODE_REVIEW_BUFFER:
            case SRS_ACTION_BOOK_RECORD_TRANSCODE_PDL_EVENT:
            {

                UMS_BM_BookingComplete(upnp_error_status,priv_data,booking_signup_id);
                status = OK;
                break;
            }
            case SRS_ACTION_BOOK_SERIES:
            case SRS_ACTION_BOOK_RECORD_TRANSCODE_SERIES:
            {
                /* sync request to engine to book a series */
                UMS_BM_SeriesLinkComplete(upnp_error_status,priv_data,booking_signup_id);
                status = OK;
                break;
            }
            case SRS_ACTION_REMOVE_BOOKING_EX:
            case SRS_ACTION_REMOVE_BOOKING:
            case SRS_ACTION_UNSUBSCRIBE_SERIES:
            case SRS_ACTION_STOP_AND_SAVE:
            case SRS_ACTION_RESUME_RECORDING:
            case SRS_ACTION_UNLINK_BOOKING:
            {
                UMS_BM_ActionComplete(upnp_error_status,priv_data);
                status = OK;
                break;
            }
            case SRS_ACTION_CONFIRM_PDL_PURCHASE: /*CQ1744146*/
            {
                UMS_SRS_DM_WritePurchaseInfoComplete(upnp_error_status,priv_data);
                status = OK;
                break;
            }
            case SRS_ACTION_UPDATE_SCHEDULE:
            {
                UMS_CAT_UpdateScheduleResponse(upnp_error_status,priv_data);
                status = OK;
                break;
            }
            default:
                break;
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : ProcessSignupsAddedDesc
 *  Description   : processses the Notification from  Engine that Signups Added
 *  Parameters    : [in] num_of_signups => number of signups removed
                    [in] rem_desc_len=> removed desc length
                    [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessSignupsAddedDesc(USHORT num_of_signups,USHORT rem_desc_len,UBYTE *desc)
{
    STATUS status = NOT_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *signup_id_list = NULL;
    USHORT signup_idx;
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;

    UMS_SRS_DM_FUNC_ENTRY();

    if((num_of_signups * (FOUR_BYTES + ONE_BYTE)) == rem_desc_len)
    {
        status = UMS_SRS_DM_GetFreeListHandle(&signup_id_list);
        if(signup_id_list != NULL)
        {
            signup_id_list->object_ids = (ULONG *)UPNP_MGR_MemoryAllocate(num_of_signups * sizeof(ULONG));
            if(signup_id_list->object_ids != NULL)
            {
                for(signup_idx = 0;signup_idx < num_of_signups;signup_idx++)
                {
                    signup_id_list->object_ids[signup_idx] = GET_ULONG(desc);

                    /*Ignore the signup type*/
                    desc += ONE_BYTE;
                }
                signup_id_list->total_num_of_results = num_of_signups;

                sys_status = UMS_CAT_SignupsInserted((UMS_CAT_LIST_HANDLE)signup_id_list,num_of_signups);

                if(SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = OK;
                }
            }
        }
    }
    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ProcessSignupsModifiedDesc
 *  Description   : processes Notification from  Engine that Signups modified
 *  Parameters    : [in] num_of_signups => number of signups removed
                    [in] rem_desc_len=> removed desc length
                    [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessSignupsModifiedDesc(USHORT num_of_signups,USHORT rem_desc_len,UBYTE *desc)
{
    STATUS status = NOT_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *signup_id_list = NULL;
    USHORT signup_idx;
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;

    UMS_SRS_DM_FUNC_ENTRY();
    if((num_of_signups * (FOUR_BYTES)) == rem_desc_len)
    {
        status = UMS_SRS_DM_GetFreeListHandle(&signup_id_list);
        if(signup_id_list != NULL)
        {
            signup_id_list->object_ids = (ULONG *)UPNP_MGR_MemoryAllocate(num_of_signups * sizeof(ULONG));
            if(signup_id_list->object_ids != NULL)
            {
                for(signup_idx = 0;signup_idx < num_of_signups;signup_idx++)
                {
                    signup_id_list->object_ids[signup_idx] = GET_ULONG(desc);
                }
                signup_id_list->total_num_of_results = num_of_signups;

                sys_status = UMS_CAT_SignupsModified((UMS_CAT_LIST_HANDLE)signup_id_list,num_of_signups);

                if(SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = OK;
                }
            }
        }
    }
    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : API_UMS_SRS_SendActionReply
 *  Description   : processes Notification from  Engine that Signups removed
 *  Parameters    : [in] num_of_signups => number of signups removed
                    [in] rem_desc_len=> removed desc length
                    [in] desc => reply descriptor

 *  Changes       : None
 *  Returns       : NOT_OK => If desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
static STATUS ProcessSignupsRemovedDesc(USHORT num_of_signups,USHORT rem_desc_len,UBYTE *desc)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_CAT_STATUS_OK;
    UMS_SRS_DM_SEARCH_LIST_HANDLE *signup_id_list = NULL;
    USHORT signup_idx = 0u;

    UMS_SRS_DM_FUNC_ENTRY();

    if((num_of_signups * (FOUR_BYTES)) == rem_desc_len)
    {
        status = UMS_SRS_DM_GetFreeListHandle(&signup_id_list);
        if(signup_id_list != NULL)
        {
            signup_id_list->object_ids = (ULONG *)UPNP_MGR_MemoryAllocate(num_of_signups * sizeof(ULONG));
            if(signup_id_list->object_ids != NULL)
            {
                for(signup_idx = 0;signup_idx < num_of_signups;signup_idx++)
                {
                    signup_id_list->object_ids[signup_idx] = GET_ULONG(desc);
                }
                signup_id_list->total_num_of_results = num_of_signups;

                sys_status = UMS_CAT_SignupsDeleted((UMS_CAT_LIST_HANDLE)signup_id_list,num_of_signups);

                if(SYSTEM_STATUS_IS_OK(sys_status))
                {
                    status = OK;
                }
            }
        }
    }
    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : APIUmsSrsSendActionReply
 *  Description   : Function called by Engine to Notify/Reply for action requested by SRS
 *  Parameters    : [in] desc => reply descriptor carries booking info

 *  Changes       : None
 *  Returns       : NOT_OK => If the booking desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
STATUS APIUmsSrsSendActionReply(UBYTE* desc)
{
    STATUS status = ILLEGAL_PARAMETER;
    USHORT action_id = 0u;

    UMS_SRS_DM_FUNC_ENTRY();
    if(desc != NULL)
    {
        /*Get the action id*/
        action_id = GET_USHORT(desc);

        /*Proceed desc pointer by 2 bytes*/
        UMS_SRS_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Reply received from Engine. Action ID: %d",action_id));
        switch(action_id)
        {
            case SRS_ACTION_REPLY:
            {
                /* ALL BOOKING ACTION REQUESTS */
                status = ProcessBookingStatusDesc(desc);
                break;
            }
            case SRS_ACTION_REPLY_SIGNUPS:
            {
                /* SRS_ACTION_GET_SIGNUP_IDS */
                status = ProcessSignUpsListDesc(desc);
                if(status == OK)
                {
                    OSSemPost(f_ums_srs_dm_engine_sync_sem);
                }
                break;
            }
            case SRS_ACTION_REPLY_SIGNUP_DETAILS:
            {
                 /* SRS_ACTION_GET_SIGNUP_DETAILS */
                status = ProcessSignupInfoDesc(desc);
                if(status == OK)
                {
                    OSSemPost(f_ums_srs_dm_engine_sync_sem);
                }
                break;
            }
            case SRS_ACTION_REPLY_BOOKINGS_IN_SIGNUP:
            {
                /* SRS_ACTION_GET_BOOKINGS_IN_SIGNUP */
                status = ProcessBookingsInSignupDesc(desc);
                if(status == OK)
                {
                    OSSemPost(f_ums_srs_dm_engine_sync_sem);
                }
                break;
            }

            default:
            {
                status = NOT_OK;
                break;
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : APIUmsSrsNotify
 *  Description   : Notifies a change in Signup database
 *  Parameters    : [in] desc => reply descriptor carries signup info

 *  Changes       : None
 *  Returns       : NOT_OK => If the desc processing failed
 *                : OK => Booking success
 ******************************************************************************/
STATUS APIUmsSrsNotify(UBYTE *desc)
{
    STATUS status = ILLEGAL_PARAMETER;
    USHORT notify_desc_tag = 0u;
    USHORT desc_len = 0u;
    USHORT num_of_signups = 0u;

    UMS_SRS_DM_FUNC_ENTRY();

    if( desc != NULL)
    {
        status = NOT_OK;
        /*Read the descriptor tag*/
        notify_desc_tag = GET_USHORT(desc);

        if(notify_desc_tag & SRS_NOTIFY_SIGNUPS_VALID_ACTION)
        {
            /*Read the descriptor length*/
            desc_len = GET_USHORT(desc);

            /*Read the number of signups modified/added/removed*/
            num_of_signups = GET_USHORT(desc);
            UPDATE_DESC_BYTES_PROCESSED_IN_DESC(desc_len,TWO_BYTES);

            if(num_of_signups > 0)
            {
                UMS_SRS_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Notification received from PCDB. Desc Tag: %d",
                                notify_desc_tag));
                switch(notify_desc_tag)
                {
                    case SRS_NOTIFY_SIGNUPS_ADDED:
                    {
                        /* Notification from Engine that Signups are added */
                        status = ProcessSignupsAddedDesc(num_of_signups,desc_len,desc);
                        break;
                    }
                    case SRS_NOTIFY_SIGNUPS_MODIFIED:
                    {
                        /* Notification from Engine that Signups are modified */
                        status = ProcessSignupsModifiedDesc(num_of_signups,desc_len,desc);
                        break;
                    }
                    case SRS_NOTIFY_SIGNUPS_REMOVED:
                    {
                        /* Notification from Engine that Signups are removed */
                        status = ProcessSignupsRemovedDesc(num_of_signups,desc_len,desc);
                        break;
                    }

                    default:
                        break;
                }
            }
        }
    }

    UMS_SRS_DM_FUNC_EXIT(status);
    return status;
}

