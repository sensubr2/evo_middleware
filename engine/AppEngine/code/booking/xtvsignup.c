/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Signup module                                       *
*  File Name           :  xtvsignup.c                                         *
*  Author              :  RuchiD                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Signup                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.2  $$Author:   RuchiD  $$Date:   July 27 2007 11:43:20  $   *
*                                                                             *
*******************************************************************************/

#include "stdio.h"
#include "string.h"

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"


/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apidbm.h"
#include "api_srs.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"

/* GSA specific includes*/
#include "gsa_api.h"

/* *LPS headers*/
#include "lpsapi_init.h"
#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_signup.h"
#include "lpsapi_util.h"

/* AppEngine specific headers */
#include "appevent.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtvsignup.h"
#include "xtvpush.h"
#include "streamstate.h"
#include "remoteaction.h"
#include "remotesrsaction.h"
#include "applog.h"
#include "appeng_mutex.h"

/* generalizing the debug macro for this file specific debug macro*/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVSIGNUP_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/*******************************************************************************************
                                STATIC DATATYPES
 *****************************************************************************************/

/* Global cache having sign up id's and collection Info */
static XTV_SIGNUP_LIST_CACHE f_signup_list_cache = {XTV_COLLECTION_TYPE_NONE, NULL, NULL};
/*******************************************************************************************
                                GLOBAL DATATYPES
 *****************************************************************************************/

/*******************************************************************************************
                                STATIC FUNCTIONS DECLARATION
 *****************************************************************************************/

static STATUS HandleSignupDBReadyEvent(_in_ void *payload);

/*******************************************************************************************
                             FUNCTIONS EXPOSED TO EPGENGINE
 *****************************************************************************************/
XSTATUS ENGAPISignupCreateSignupProperties( _in_ LOCATOR *locator,
    _out_ XTV_SIGNUP_PROP *signup_prop )
{
    XSTATUS xstatus = XSTATUS_ERROR;

#ifdef FEATURE_XPUSH
#ifndef FEATURE_TARGETTED_PUSH
    USHORT              event_name_size         = MAX_SERIES_EVENT_NAME - 1;
#endif
#endif

    EPGE_ENTRY_DBG((" ENGAPISignupCreateSignupProperties"));
    EPGE_DBG(("signup_prop->collection_type=%d",signup_prop->collection_type));

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_XSignupCreateSignupProperties(locator, signup_prop);
    BOOKING_MODULE_UNLOCK;

    EPGE_EXIT_DBG((" ENGAPISignupCreateSignupProperties"));
    return xstatus;
}

XSTATUS ENGAPIXtvSignupGetCollectionInfoFromCache(_in_ ULONG sign_up_id,
    _in_ USHORT end_index, _out_ XTV_COLLECTION_INFO *collection_info)
{
    USHORT sign_up_id_counter = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG((" ENGAPIXtvSignupGetCollectionInfoFromCache "));
    EPGE_DBG((" ENGAPIXtvSignupGetCollectionInfoFromCache : sign_up_id = [%d], max_sign_up_id = [%d]",
                sign_up_id, end_index));

    if ((collection_info != NULL) && (f_signup_list_cache.collection_type != XTV_COLLECTION_TYPE_NONE))
    {
        for (sign_up_id_counter=0; sign_up_id_counter < end_index ; sign_up_id_counter++)
        {
            if (f_signup_list_cache.collection_info[sign_up_id_counter].signup_id == sign_up_id )
            {
                collection_info->signup_id =
                    f_signup_list_cache.collection_info[sign_up_id_counter].signup_id;
                collection_info->max_recorded_series_events =
                    f_signup_list_cache.collection_info[sign_up_id_counter].max_recorded_series_events;
                collection_info->expiration_date =
                    f_signup_list_cache.collection_info[sign_up_id_counter].expiration_date;
                collection_info->start_extension =
                    f_signup_list_cache.collection_info[sign_up_id_counter].start_extension;
                collection_info->end_extension =
                    f_signup_list_cache.collection_info[sign_up_id_counter].end_extension;
                collection_info->disk_storing_type =
                    f_signup_list_cache.collection_info[sign_up_id_counter].disk_storing_type;
                collection_info->collection_type =
                    f_signup_list_cache.collection_info[sign_up_id_counter].collection_type;
                collection_info->number_of_push_recordings =
                    f_signup_list_cache.collection_info[sign_up_id_counter].number_of_push_recordings;
                collection_info->max_parental_rating =
                    f_signup_list_cache.collection_info[sign_up_id_counter].max_parental_rating;
                xstatus = XSTATUS_OK;
                break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Sign up list cache not available"));
    }
    EPGE_EXIT_DBG((" ENGAPIXtvSignupGetCollectionInfoFromCache "));
    return xstatus;
}

XSTATUS ENGAPIXtvSignupCreateSignupIdListCache(_in_ XTV_COLLECTION_FILTER *collection_filter,
                                    _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                    _out_ ULONG *num_of_signup)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupCreateSignupIdListCache "));

    if ((collection_filter != NULL) && (num_of_signup != NULL))
    {
        EPGE_DBG(("collection_type =%d sort type = %ld num_of_recorded_episodes [%d]",
                    collection_filter->collection_type,
                    collection_filter->sort_type,
                    collection_filter->minimum_num_of_recorded_episodes));

        *num_of_signup = 0;

        xstatus = LPS_API_XSignupGetNumOfSignups(collection_filter->collection_type,
                    num_of_signup);
        EPGE_DBG(("ENGAPIXtvSignupCreateSignupIdListCache: LPS_API_XSignupGetNumOfSignups() "
            "returned collection_type=%d, num_of_signup - %d",collection_filter->collection_type, *num_of_signup));

        if (XSTATUS_OK == xstatus)
        {
            if (NULL == f_signup_list_cache.collection_info)
            {
                f_signup_list_cache.collection_info =
                    (XTV_COLLECTION_INFO *)APIMalloc ((*num_of_signup)*sizeof(XTV_COLLECTION_INFO));

                if (NULL == f_signup_list_cache.collection_info)
                {
                    xstatus = XSTATUS_ERROR;
                    EPGE_DBG(("Memmory allocation failed"));
                }
                else if (NULL == f_signup_list_cache.signup_ids)
                {
                    f_signup_list_cache.signup_ids =
                        (XSIGNUP_ID *)APIMalloc ((*num_of_signup)*sizeof(XSIGNUP_ID));

                    if (NULL == f_signup_list_cache.signup_ids)
                    {
                        MEM_FREE(&(f_signup_list_cache.collection_info));
                        xstatus = XSTATUS_ERROR;
                        EPGE_DBG(("Memmory allocation failed"));
                    }
                }
            }
        }

        if (XSTATUS_OK == xstatus)
        {
            xstatus = LPS_API_XSignupCreateSignupIdListCache(collection_filter,
                xtv_collection_event_filter, &f_signup_list_cache, num_of_signup);

            if ((NULL != f_signup_list_cache.collection_info) && (0 == *num_of_signup) && (f_signup_list_cache.collection_type == XTV_COLLECTION_TYPE_NONE))
            {
                EPGE_DBG(("ENGAPIXtvSignupCreateSignupIdListCache: LPS_API_XSignupCreateSignupIdListCache()"
                    "Freeing signup memory, as there is no valid signup available"));
                MEM_FREE(&(f_signup_list_cache.collection_info));
                MEM_FREE(&(f_signup_list_cache.signup_ids));
            }
            EPGE_DBG(("ENGAPIXtvSignupCreateSignupIdListCache: LPS_API_XSignupCreateSignupIdListCache()"
                        " returned xstatus [%d] ", xstatus));
        }
    }
    EPGE_DBG((" ENGAPIXtvSignupCreateSignupIdListCache xstatus=%d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvSignupCreateSignupIdListCache "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvSignupGetSignupIdListCache(_out_ XSIGNUP_ID **xsignup_id,
        _in_ XTV_COLLECTION_TYPE collection_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG((" ENGAPIXtvSignupGetSignupIdListCache "));

    if ((f_signup_list_cache.collection_type != XTV_COLLECTION_TYPE_NONE) &&
        (collection_type == f_signup_list_cache.collection_type))
    {
        *xsignup_id = f_signup_list_cache.signup_ids;
        xstatus = XSTATUS_OK;
    }

    EPGE_DBG(("ENGAPIXtvSignupGetSignupIdListCache: xstatus=%d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvSignupGetSignupIdListCache "));
    return xstatus;
}

XSTATUS ENGAPIXtvSignupDestorySignupIdListCache(_in_ XTV_COLLECTION_TYPE collection_type)
{
    if ((f_signup_list_cache.collection_type != XTV_COLLECTION_TYPE_NONE) &&
                (collection_type == f_signup_list_cache.collection_type))
    {
        f_signup_list_cache.collection_type = XTV_COLLECTION_TYPE_NONE;
        MEM_FREE(&(f_signup_list_cache.collection_info));
        MEM_FREE(&(f_signup_list_cache.signup_ids));
    }
    return XSTATUS_OK;
}

XSTATUS
    ENGAPIXtvSignupSetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
            _in_ XTV_COLLECTION_PROP_MASK prop_mask, _in_ ULONG val)
    {
        XSTATUS             xstatus         = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvSignupSetPropNumber "));
        EPGE_DBG(("prop_mask =%d",prop_mask));
        xstatus = LPS_API_XSignupSetPropNumber(signup_id, collection_type, prop_mask, val);

        EPGE_DBG(("xstatus=%d",xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvSignupSetPropNumber "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvSignupGetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
            _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ ULONG *val)
    {
        XSTATUS             xstatus         = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvSignupGetPropNumber "));
        EPGE_DBG(("signup_id=%d val =%d ",signup_id,val));

        xstatus = LPS_API_XSignupGetPropNumber(signup_id, collection_type, prop_mask, val);

        EPGE_DBG(("xstatus=%d",xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvSignupGetPropNumber "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvSignupGetBooleanProperty(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type,
            _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ XBOOL* val)
    {
        XSTATUS             xstatus         = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvSignupGetBooleanProperty "));
        EPGE_DBG(("signup_id=%d val =%d ",signup_id, *val));

        xstatus = LPS_API_XSignupGetBooleanProperty(signup_id, collection_type, prop_mask, val);

        EPGE_DBG(("ENGAPIXtvSignupGetBooleanProperty : signup_id[%d],"
                  "collection_type[%ld],prop_mask[%ld],val[%d],xstatus[%d]", signup_id,
                  collection_type, prop_mask, *val, xstatus));
        EPGE_EXIT_DBG((" ENGAPIXtvSignupGetBooleanProperty "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIXtvSignupGetSignupIdFromXtvLocator(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id)
    {
        XSTATUS                 xstatus         = XSTATUS_ERROR ;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPIXtvSignupGetSignupIdFromXtvLocator "));
        xstatus = LPS_API_XSignupGetSignupIdFromXtvLocator(xtv_event_locator, signup_id);

        EPGE_EXIT_DBG((" ENGAPIXtvSignupGetSignupIdFromXtvLocator "));
        BOOKING_MODULE_UNLOCK;

        return xstatus;
    }

/* This function will do the sign up */
XSTATUS
    ENGAPISignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR;

        BOOKING_MODULE_LOCK;
        EPGE_ENTRY_DBG((" ENGAPISignupProcessSignupAction "));

        xstatus = LPS_API_XSignupProcessSignupAction(signup_prop, signup_handle);
        EPGE_DBG(("ENGAPISignupProcessSignupAction: return xstatus= %d",xstatus));
        EPGE_EXIT_DBG((" ENGAPISignupProcessSignupAction "));
        BOOKING_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS ENGAPISignupValidateSignup(_in_ XTV_SIGNUP_PROP *signup_prop, _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    EPGE_ENTRY_DBG((" ENGAPISignupValidateSignup "));
    EPGE_DBG(("ENGAPISignupValidateSignup: Enter signup_prop->collection_type=%d",signup_prop->collection_type));

    if (signup_prop == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPISignupValidateSignup [ Pre conditions fail ]"));
        return xstatus;
    }

    BOOKING_MODULE_LOCK;
    xstatus = LPS_API_XSignupValidate(signup_prop, signup_handle);
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_UPNP_MEDIASERVER
    if (XSTATUS_OK == xstatus)
    {
        REMOTESRSACTION_NotifySignupActions(signup_handle->id, SRS_NOTIFY_SIGNUPS_ADDED,
            signup_prop->collection_type);
    }
#endif /* FEATURE_UPNP_MEDIASERVER */

    EPGE_DBG(("ENGAPISignupValidateSignup return xstatus =%d",xstatus));
    EPGE_EXIT_DBG((" ENGAPISignupValidateSignup "));

    return xstatus;
}

XSTATUS ENGAPIXtvSignupCheckGroupNameSignalingUsed(_in_ XSIGNUP_ID signup_id,
                                             _in_ XTV_COLLECTION_TYPE collection_tpe,
                                             _out_ XBOOL *is_used)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupCheckGroupNameSignalingUsed "));
    EPGE_DBG(("signup_id = %d collection_tpe= %d ", signup_id,collection_tpe));

    xstatus = LPS_API_XSignupCheckGroupNameSignalingUsed(signup_id, collection_tpe, is_used);

    EPGE_EXIT_DBG(("ENGAPIXtvSignupCheckGroupNameSignalingUsed "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvSignupGetGroupName(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XSTRING series_name)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupGetGroupName "));
    EPGE_DBG(("signup_id = %d collection_tpe= %d",signup_id,collection_tpe));

    xstatus = LPS_API_XSignupGetGroupName(signup_id, collection_tpe, series_name);

    EPGE_EXIT_DBG((" ENGAPIXtvSignupGetGroupName "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvSignupSetGroupName(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_tpe, _in_ XSTRING series_name)
{
    XSTATUS             xstatus         = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupSetGroupName "));
    xstatus = LPS_API_XSignupSetGroupName(signup_id, collection_tpe, series_name);
    EPGE_EXIT_DBG((" ENGAPIXtvSignupSetGroupName "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvSignupGetManualRecordFrequency(_in_ XSIGNUP_ID signup_id, _out_ XULONG* manual_record_frequency)
{
    XSTATUS                 xstatus                     = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvSignupGetManualRecordFrequency"));
    xstatus = LPS_API_XSignupGetManualRecordFrequency(signup_id, manual_record_frequency);
    EPGE_DBG(("\n ENGAPIXtvSignupGetManualRecordFrequency xstatus = %d",xstatus));

    EPGE_EXIT_DBG(("ENGAPIXtvSignupGetManualRecordFrequency"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvSignupGetManualRecordServiceLocator(_in_ XSIGNUP_ID signup_id, _out_ LOCATOR* srv_loc)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvSignupGetManualRecordServiceLocator"));
    xstatus = LPS_API_XSignupGetManualRecordServiceLocator(signup_id, srv_loc);

    EPGE_DBG(("ENGAPIXtvSignupGetManualRecordServiceLocator xstatus = %d",xstatus));
    EPGE_EXIT_DBG(("ENGAPIXtvSignupGetManualRecordServiceLocator"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

BOOLEAN ENGAPIXtvSignupIsEventPartOfCollection(_in_ LOCATOR *event_loc,
    _in_out_ XTV_COLLECTION_INFO *xtv_collection_info)
{
    BOOLEAN         is_booked = FALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvSignupIsEventPartOfCollection"));

    EPGE_DBG(("ENGAPIXtvSignupIsEventPartOfCollection event_loc = %p  xtv_collection_info = %p",event_loc,xtv_collection_info));
    is_booked = LPS_API_XSignupIsEventPartOfCollection(event_loc, xtv_collection_info);

    EPGE_DBG(("ENGAPIXtvSignupIsEventPartOfCollection Is Event booked = %d",is_booked));
    EPGE_EXIT_DBG(("ENGAPIXtvSignupIsEventPartOfCollection"));
    BOOKING_MODULE_UNLOCK;

    return (is_booked);
}

XSTATUS ENGAPIXtvSignupGetCollectionInfo(_in_  XTV_COLLECTION_INFO *collection_info)
{
    XSTATUS xstatus             = XSTATUS_ERROR ;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvSignupGetCollectionInfo"));
    xstatus = LPS_API_XSignupGetCollectionInfo(collection_info);

    EPGE_EXIT_DBG(("ENGAPIXtvSignupGetCollectionInfo Status = %d",xstatus));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/*
 To extract the series name(group name) from the given string. The event name
 is coming in the following format
 [groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
*/
XSTATUS ENGAPIXtvSignupExtractGroupNameFromUTF8EncodedString(_in_ XUCHAR* event_name_string,
                                   _out_ XUCHAR* group_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupExtractGroupNameFromUTF8EncodedString "));

    xstatus = LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(event_name_string, group_name, NULL);

    EPGE_EXIT_DBG((" ENGAPIXtvSignupExtractGroupNameFromUTF8EncodedString "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/*
 To extract the chapter number from the given string. The event name
 is coming in the following format
 [groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
*/
XSTATUS ENGAPIXtvSignupExtractChapterNumberFromUTF8EncodedString(_in_ XUCHAR* event_name_string,
                                   _out_ XUCHAR* chapter_number)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupExtractChapterNumberFromUTF8EncodedString "));

    xstatus = LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString(event_name_string,chapter_number);

    EPGE_EXIT_DBG((" ENGAPIXtvSignupExtractChapterNumberFromUTF8EncodedString "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

#if defined(FEATURE_SYNC_AND_GO) && !defined(XTVSER_FEATURE_EMD_SUPPORT)
/*Mark the given signup as transcode*/
XSTATUS ENGAPIXtvSignupAddTranscode ( _in_ XSIGNUP_ID signup_id,
                                      _in_ XULONG* transcode_profileIDs,
                                      _in_ XUSHORT no_of_profiles,
                                      _in_ XTV_COLLECTION_TYPE collection_type,
                                      _in_ E_XSIGNUP_ADD_ACTION action)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupAddTranscode "));

    if ((signup_id != ILLEGAL_XSIGNUP_ID) && (transcode_profileIDs != NULL))
    {
        xstatus = LPS_API_XSignupAddTranscode(signup_id, transcode_profileIDs,
            no_of_profiles, collection_type, action);

        EPGE_DBG(("LPS_API_XSignupAddTranscode: return xstatus= %d,"           \
                  "[signup_id:collection_type:no_of_profiles:action]"          \
                  "[%ld,%ld,%d,%ld]",xstatus, signup_id, collection_type,      \
                  no_of_profiles, action));
    }

    EPGE_DBG(("ENGAPIXtvSignupAddTranscode: return xstatus= %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvSignupAddTranscode "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/*Dlete the given profies from the transcode signup and transcode signup */
XSTATUS ENGAPIXtvSignupDeleteTranscode ( _in_ XSIGNUP_ID signup_id,
                                         _in_ XULONG* transcode_profileIDs,
                                         _in_ XUSHORT no_of_profiles,
                                         _in_ XTV_COLLECTION_TYPE collection_type,
                                         _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupDeleteTranscode "));

    if ((signup_id != ILLEGAL_XSIGNUP_ID) && (transcode_profileIDs != NULL))
    {
        xstatus = LPS_API_XSignupDeleteTranscode(signup_id,
            transcode_profileIDs, no_of_profiles, collection_type, cancel_option);
    }

    EPGE_DBG(("ENGAPIXtvSignupDeleteTranscode: return xstatus= %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvSignupDeleteTranscode "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}
#endif /* FEATURE_SYNC_AND_GO */

/*
 To extract the episode name from the given string. The event name
 is coming in the following format
 [groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
*/
XSTATUS ENGAPIXtvSignupExtractEpisodeNameFromUTF8EncodedString(_in_ XUCHAR* event_name_string,
                                   _out_ XUCHAR* episode_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvSignupExtractEpisodeNameFromUTF8EncodedString "));

    xstatus = LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString(event_name_string,episode_name);

    EPGE_EXIT_DBG((" ENGAPIXtvSignupExtractEpisodeNameFromUTF8EncodedString "));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvSignupGetCollectionInfoSecondaryProperties(_in_out_ XTV_COLLECTION_INFO *collection_info)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("ENGAPIXtvSignupGetCollectionInfoSecondaryProperties"));

    if ((collection_info->collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE) ||
        (collection_info->collection_type == XTV_COLLECTION_TYPE_CSER))
    {
        xstatus = LPS_API_XSignupGetCollectionInfoSecondaryProperties(collection_info);
        EPGE_DBG(("ENGAPIXtvSignupGetCollectionInfoSecondaryProperties: "
                   "LPS_API_XSignupGetCollectionInfoSecondaryProperties() reutned xstatus = %d", xstatus));

        collection_info->start_time = collection_info->start_time;
        collection_info->duration = collection_info->duration * 1000; /* Convert into milliseconds */
    }

    EPGE_DBG(("ENGAPIXtvSignupGetCollectionInfoSecondaryProperties() with "
                "collection_type[%d] & signup_id [%d] returned xstatus = %d",
                collection_info->collection_type, collection_info->signup_id, xstatus));

    EPGE_EXIT_DBG(("ENGAPIXtvSignupGetCollectionInfoSecondaryProperties"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}


/*******************************************************************************************
                                INERNAL ENGINE FUNCTIONS
 *****************************************************************************************/

STATUS XTVSIGNUP_Handler(_in_ XULONG event, _in_ void *payload)
{
    EPGE_ENTRY_DBG((" XTVSIGNUP_Handler "));
    EPGE_DBG(("XTVSIGNUP_Handler: event= %d",event));
    switch(event)
    {
    case AP_EV_XSIGNUP_NOTIFY_DB_READY:
        HandleSignupDBReadyEvent(payload);
        break;

#if (!defined (ENABLE_UNIFIED_PLANNER_SUPPORT) && defined(FEATURE_XPUSH) && !defined (FEATURE_TARGETTED_PUSH))
    case EV_NEW_PUSH_CRID:
        EPGE_DBG((" XTVSIGNUP_Handler got EV_NEW_PUSH_CRID"));
        XTVPUSH_handler(event, payload);
        break;
#endif
    default:
        break;
    }

    EPGE_EXIT_DBG((" XTVSIGNUP_Handler "));

    return OK;
}

STATUS XTVSIGNUP_GetGroupIdFromSignupId(_in_ XSIGNUP_ID signup_id,
                                        _in_ XTV_COLLECTION_TYPE collection_type,
                                        _out_ ULONG* group_id)
{
    STATUS                  status                  = ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVSIGNUP_GetGroupIdFromSignupId "));
    status = LPS_API_XSignupGetGroupIdFromSignupId(signup_id, collection_type, group_id);
    EPGE_DBG(("XTVSIGNUP_GetGroupIdFromSignupId: group_id[%ld] status[%d]",
               *group_id, status));
    EPGE_EXIT_DBG(("XTVSIGNUP_GetGroupIdFromSignupId"));
    BOOKING_MODULE_UNLOCK;

    return status;
}

XBOOL XTVSIGNUP_IsSignupFound(_in_ XSIGNUP_ID signup_id,
    _out_ XTV_COLLECTION_TYPE *collection_type)
{
    XBOOL is_found = XFALSE;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVSIGNUP_IsSignupFound "));
    is_found = LPS_API_XSignupIsSignupFound(signup_id, collection_type);

    EPGE_DBG((" XTVSIGNUP_IsSignupFound: is_found=%d",is_found));
    EPGE_EXIT_DBG((" XTVSIGNUP_IsSignupFound "));
    BOOKING_MODULE_UNLOCK;

    return is_found;
}

XSTATUS XTVSIGNUP_GetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
                                                _in_out_ XTV_COLLECTION_TYPE *collection_type,
                                                _out_ XSIGNUP_HANDLE *signup_handle)
{
    XSTATUS         xstatus         = XSTATUS_ERROR         ;
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG(("XTVSIGNUP_GetSignupHandleFromXtvLocator "));

    xstatus = LPS_API_XSignupGetSignupHandleFromXtvLocator(xtv_event_locator, collection_type, signup_handle);

    EPGE_DBG((" XTVSIGNUP_GetSignupHandleFromXtvLocator: collection_type=%d, " \
        "xstatus=%d, signup_handle.id[%ld]", *collection_type, xstatus,
        signup_handle->id));
    EPGE_EXIT_DBG((" XTVSIGNUP_GetSignupHandleFromXtvLocator "));
    BOOKING_MODULE_UNLOCK;
    return xstatus;
}

XSTATUS ENGAPIXtvSignupIsGroupLocked(_in_ LOCATOR *locator, _in_ USHORT groupType,
    _out_ BOOLEAN *is_locked)
{
    XSTATUS    xstatus   = XSTATUS_ERROR;
    XULONG pref_type;

    EPGE_DBG(("ENGAPIXtvSignupIsGroupLocked: groupType = %d", groupType));
    if(groupType == GSA_GROUP_TYPE_PRESENTATION)
    {
        pref_type = XTV_EVENT_PREF_PDL_GROUP;
    }
    else if(groupType == GSA_GROUP_TYPE_SERIES)
    {
        pref_type = XTV_EVENT_PREF_SERIES;
    }
    else
    {
        pref_type = XTV_EVENT_PREF_SIGNUP;
    }
    xstatus = LPS_API_GetGroupLockStatus(locator, pref_type, is_locked);

    EPGE_DBG(("ENGAPIXtvSignupIsGroupLocked: is_locked = %d, xstatus = %d", *is_locked, xstatus));
    return xstatus;
}

/*******************************************************************************
                                STATIC FUNCTIONS
 ******************************************************************************/
static STATUS HandleSignupDBReadyEvent(_in_ void *payload)
{
    LPS_XTV_NOTIFY_PARAMS *lps_xtv_payload = NULL;
    STATUS status = OK;

    lps_xtv_payload = (LPS_XTV_NOTIFY_PARAMS *) payload;
    status = lps_xtv_payload->handlerFunc(NULL, FALSE);
    return status;
}

