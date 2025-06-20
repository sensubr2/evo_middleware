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
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of PDL Session Module                   *
*  File Name           :  natsession.c                                        *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Sessions		              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   latishg  $$Date:   Oct 16 2006 20:19:52  $	  *
*                                                                             *
******************************************************************************/

#include "type.h"

/* Entire file should be under feature diversity for feature - PDL */
#ifdef FEATURE_IP_PDL

/* System common headers */
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"

#include "apisienq.h"
#include "apisvm.h"

/* MSP Headers */
#include "msptypes.h"
#include "list.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "session.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natutil.h"
#include "natsession.h"
#include "natlocator.h"
#include "nds_comm.h"

/* Sesion Status callback members */
static jobject   SessionStatusCallbackObj    = 0;
static NAT_METHOD SessionStatusCallbackMeth   = NULLVAL;
static NatEnv *SessionStatusEnv = NULL;

/* Java Callback function for Session status change */
static void
	NotifyJava_SessionStatusChange(ULONG session_id, ULONG reason, ULONG xtv_program_id,
								ULONG data_param1, ULONG data_param2, 
								ULONG data_param3, ULONG data_param4);

static STATUS
	DeSerializePDLSettings(NatEnv *env, jobject jPDLSettings, SESSION_SETTINGS* settings);

static STATUS
	SerializePDLSettings(NatEnv *env, jobject jPDLSettings, SESSION_SETTINGS* settings);

static STATUS
	DeSerializeSessionConfig(NatEnv *env, jobject jSessionConfig, SESSION_CONFIG* session_config);

static STATUS
	DeSerializeSessionInfo(NatEnv *env, jobject jSessionInfo, SESSION_INFO* session_info);

static STATUS
	SerializeSessionInfo(NatEnv *env, jobject jSessionInfo, SESSION_INFO*	session_info);

static STATUS
	DeSerializeSessionListFilter(NatEnv *env, jobject jSessionListFilter, SESSION_LIST_FILTER* session_filter);

static STATUS
	SerializeSessionID(NatEnv *env, jobject jSessionID, MEDIA_SESSION_HANDLE*	session_handle);

void
    com_nds_core_epg_session_shutdown(void);


/* Shutdown function for session module */
void
    com_nds_core_epg_session_shutdown(void)
    {
        SessionStatusCallbackObj    = 0;
        SessionStatusCallbackMeth   = NULLVAL;
        ENGAPISessionRegisterSessionStatusHandler(NULL);
        SessionStatusEnv = NULL;
    }


/* Function to register the Session Status Callback Handler object with Native */
NATEXPORT void NATCALL NATSESSION_natSetSessionStatusCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (callbackObject == 0))
        {
            ENGAPISessionRegisterSessionStatusHandler(NULL);
            if (SessionStatusCallbackObj != 0)
            {
	            NAT_CLEAR_PERSIST_OBJECT(env, SessionStatusCallbackObj);
            }
            SessionStatusCallbackMeth    = NULLVAL;
            SessionStatusCallbackObj     = 0;
            SessionStatusEnv = NULL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
			if(clsp != NULLVAL)
			{
	            SessionStatusCallbackObj    = callbackObject;
	     #ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            SessionStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "event", "(IIIIIII)V");
	            SessionStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, SessionStatusCallbackObj);
	            SessionStatusEnv = env;
	            ENGAPISessionRegisterSessionStatusHandler((SessionStatusHandler)
	                                                        NotifyJava_SessionStatusChange);
			}
        }
	}


/* JNI Function to set the Sessions Settings with MSP */
NATEXPORT jint NATCALL NATSESSION_SetPDLSettings(NatEnv *env, jclass thisClass, jobject jPDLSettings)
	{
		jint			    jStatus			= JNI_ERROR;
		STATUS			    status			= ERROR;
		SESSION_SETTINGS	settings	= {0};

		status = DeSerializePDLSettings(env, jPDLSettings, &settings);

		if (status == OK)
		{
			status = ENGAPISessionSetSettings(&settings);

			if (status == OK)
			{
				jStatus = JNI_OK;
			}
		}
		return jStatus;
	}


/* JNI Function to get the Sessions Settings with MSP */
NATEXPORT jint NATCALL NATSESSION_GetPDLSettings(NatEnv *env, jclass thisClass, jobject jPDLSettings)
	{
		jint			    jStatus			= JNI_ERROR;
		STATUS			    status			= ERROR;
		SESSION_SETTINGS	settings	= {0};

		status = ENGAPISessionGetSettings(&settings);
		if (status == OK)
		{
			status = SerializePDLSettings(env, jPDLSettings, &settings);
			if (status == OK)
			{
				jStatus = JNI_OK;
			}
		}

		return jStatus;
	}

/* JNI Function to set the PDLPlayback Settings */
NATEXPORT jint NATCALL NATSESSION_SetPDLPlaybackSettings(NatEnv *env, jclass thisClass, jint jPDLPlaybackSettings)
	{
		jint jStatus = JNI_ERROR;
		STATUS status = ERROR;

		status = ENGAPISessionSetPDLPlaybackSettings((PDL_PLAYBACK_SETTINGS)jPDLPlaybackSettings);

		if (OK == status)
		{
			jStatus = JNI_OK;
		}

		return jStatus;
	}

/* JNI Function to get the PDLPlayback Settings */
NATEXPORT jint NATCALL NATSESSION_GetPDLPlaybackSettings(NatEnv *env, jclass thisClass)
	{
		jint jStatus = JNI_ERROR;
		STATUS status = ERROR;
             PDL_PLAYBACK_SETTINGS pdl_playback_settings = MODE_MANUAL;

		status = ENGAPISessionGetPDLPlaybackSettings(&pdl_playback_settings);

		if (OK == status)
		{
			jStatus = (jint)pdl_playback_settings;
		}

		return jStatus;
	}

/* JNI Funciton to create a download session */
NATEXPORT jint NATCALL NATSESSION_natCreateIPSession(NatEnv *env, jclass thisClass, jobject jSessionConfig)
	{
		jint					jSessionID		= JNI_ERROR;
		STATUS					status			= ERROR;
		SESSION_CONFIG			session_config	= {0};
		MEDIA_SESSION_HANDLE	session_handle	= INVALID_SESSION_HANDLE;

		status = DeSerializeSessionConfig(env, jSessionConfig, &session_config);

		if (status == OK)
		{
		    session_config.session_type = E_CDL_MEDIA_SESSION;
			status = ENGAPISessionCreateSession(&session_config, &session_handle);

			if (status == OK)
			{
				jSessionID = (jint)session_handle;
			}
		}
		return jSessionID;
	}


/* JNI Function to perform download session operations like Start, Pause and stop */
NATEXPORT jint NATCALL NATSESSION_natIPSessionOperation(NatEnv *env, jclass thisClass, jint jSessionID, jint jSessionOperation, jint jOption)
	{
		jint	jStatus = JNI_ERROR;
		STATUS	status	= ERROR;

		status = ENGAPISessionPerformSessionOperation((MEDIA_SESSION_HANDLE)jSessionID,
													  (SESSION_OPERATION)jSessionOperation,
													  (ULONG)jOption);

		if (status == OK)
		{
			jStatus = JNI_OK;
		}

		return jStatus;
	}


/* JNI function to get the value for the specified property of a session */
NATEXPORT jint NATCALL NATSESSION_GetSessionProperty(NatEnv *env, jclass thisClass, jint jSessionID, jint jProperty)
	{
		jint		jPropertyVal	= JNI_ERROR;
		STATUS	status		= ERROR;
		/* All the properties are ULONG currently, so can use ULONG. If this changes then
		     engine has to modify the below API or add new API */
		ULONG	property	= 0;

		status = ENGAPISessionGetSessionProperty((MEDIA_SESSION_HANDLE)jSessionID,
												 (SESSION_PROPERTY) jProperty,
												  &property);
		if (status == OK)
		{
			jPropertyVal = (jint)property;
		}

		return jPropertyVal;
	}


/* JNI Function to get the download session information for a session */
NATEXPORT jint NATCALL NATSESSION_GetSessionInfo(NatEnv *env, jclass thisClass, jobject jSessionInfo)
	{
		jint			jStatus			= JNI_ERROR;
		STATUS			status			= ERROR;
		SESSION_INFO	session_info	= {0};

		status = DeSerializeSessionInfo(env, jSessionInfo, &session_info);

		status = ENGAPISessionGetSessionInfo(&session_info);

		if (status == OK)
		{
			status = SerializeSessionInfo(env, jSessionInfo, &session_info);

			if(status == OK)
			{
				jStatus = JNI_OK;
			}
		}

		return jStatus;
	}


/* JNI Function to create the list of download sessions, according to the specified list filter */
NATEXPORT jint NATCALL NATSESSION_natCreateSessionList(NatEnv *env, jclass thisClass, jobject jSessionFilter)
	{
		jint					jReturnVal			= JNI_ERROR;
		STATUS				status				= ERROR;
		SESSION_LIST_FILTER	session_list_filter	= {0};
		List					session_list			= 0;


		status = DeSerializeSessionListFilter(env,
											  jSessionFilter,
											  &session_list_filter);

		status = ENGAPISessionGetSessionList(&session_list_filter,
											 &session_list);

		if (status == OK)
		{
			jReturnVal = List_GetNumberOfItems(session_list);
		}

		return jReturnVal;
	}


/* JNI Function to fetch the created list of download sessions */
NATEXPORT jint NATCALL NATSESSION_natGetSessionList(NatEnv* env,
                                 jclass         thisClass,
                                 jobject        jSessionFilter,
                                 jobjectArray   jSessionList,
                                 jint           jStartIndex,
                                 jint           jNumSessions)
    {
        jint                    jStatus         = JNI_ERROR;
        STATUS					status          = ERROR;
        ULONG					index           = 0;
		ULONG					size			= 0;
		MEDIA_SESSION_HANDLE	session_handle	= INVALID_SESSION_HANDLE;
		SESSION_LIST_FILTER		session_filter  = {0};
		List					   	session_list	   = 0;

		/* Fetch the session id (handle) list from AppEngine */
        if (jSessionList != 0)
        {
			status			= DeSerializeSessionListFilter(env,
														   jSessionFilter,
														   &session_filter);

            if (status == OK)
            {
				status = ENGAPISessionGetSessionList(&session_filter, &session_list);
            }
		}

		/* Get the first session id (handle) in the list */
        if(status == OK)
        {
			size = List_GetNumberOfItems(session_list);

			session_handle = (MEDIA_SESSION_HANDLE)List_GetDataAtIndex(session_list,
												(ULONG)jStartIndex);
		}

		/* Get and Serialize other session ids (handles) in the list */
		if (session_handle != INVALID_SESSION_HANDLE)
		{
			for (index = (ULONG)jStartIndex;
			     ((index < (ULONG)jNumSessions) && (index < size));
				 index++)
            {
				status = SerializeSessionID(env,
                                            NAT_GET_OBJECTARRAY_ELEMENT(env, jSessionList, index),
											&session_handle);

				if(status != OK)
                {
                    break;
                }


			session_handle = (MEDIA_SESSION_HANDLE)List_GetNext(session_list);
			if(session_handle == INVALID_SESSION_HANDLE)
			{
				break;
			}
            }
		}

        if (OK == status)
        {
            jStatus = JNI_OK;
        }


        return jStatus;
	}


/* JNI Function to invalidate the list of download sessions in engine */
NATEXPORT jint NATCALL NATSESSION_natDestroySessionList(NatEnv *env, jclass thisClass, jobject jSessionFilter)
	{
		STATUS				status			= ERROR;
		jint				jStatus			= JNI_ERROR;
		SESSION_LIST_FILTER session_filter	= {0};

		status	= DeSerializeSessionListFilter(env, jSessionFilter, &session_filter);

		if (status == OK)
		{
			status = ENGAPISessionDestroySessionList(&session_filter);

			if (status == OK)
			{
				jStatus = JNI_OK;
			}
		}

		return jStatus;
	}


/* JNI Function to get the session ID for a given PDL(XTV) event */
NATEXPORT jint NATCALL NATSESSION_natGetSessionID(NatEnv *env, jclass thisClass, jobject jXTVEventLocator)
	{
		jint 						jSessionID 			= JNI_ERROR;
		LOCATOR 				xtv_event_locator 	= {0};
		STATUS 					status 				= ERROR;
		MEDIA_SESSION_HANDLE	session_handle   	= INVALID_SESSION_HANDLE;


		status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
															    jXTVEventLocator,
															    &xtv_event_locator);

		if(status == OK)
		{
			status = ENGAPISessionGetSessionID(&xtv_event_locator, &session_handle, E_QUERY_BY_XPROGRAM_ID);
			if(status == OK)
			{
				jSessionID = (jint)session_handle;
			}
		}

		return jSessionID;
	}


NATEXPORT jint NATCALL NATSESSION_natGetDownloadDisableReason(NatEnv *env, jclass thisClass)
    {
        jint                        jDisableReason      = JNI_ERROR;
        STATUS                      status              = ERROR;
        DOWNLOAD_DISABLE_PROPERTY   disable_property    = {0};

        status = ENGAPISessionGetDownloadDisableProperty(&disable_property);

        if (status == OK)
        {
            jDisableReason = disable_property.disable_reason;
        }

        return jDisableReason;
    }

NATEXPORT jint NATCALL NATSESSION_natIsDownloadDisabled(NatEnv *env, jclass thisClass)
    {
        jint                        jIsDisabled         = JNI_ERROR;
        STATUS                      status              = ERROR;
        DOWNLOAD_DISABLE_PROPERTY   disable_property    = {0};

        status = ENGAPISessionGetDownloadDisableProperty(&disable_property);

        if (status == OK)
        {
            if(disable_property.enabled == TRUE)
            {
                jIsDisabled = JNI_TRUE;
            }
            else
            {
                jIsDisabled = JNI_FALSE;
            }
        }

        return jIsDisabled;
    }

NATEXPORT jint NATSESSION_natGetSessionManagerState(NatEnv *env, jclass thisClass, jobject jObjPDLSessionManagerState)
{
    BOOLEAN is_busy = FALSE;

    NAT_INT_OBJREF jsession_manager_state = NULLVAL;

    jint jStatus = JNI_ERROR;

    if ((env != NULL) && (ENGAPISessionGetMspBusyState(&is_busy) == OK))
    {
        jsession_manager_state = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jObjPDLSessionManagerState);
        if (jsession_manager_state != NULLVAL)
        {
            NAT_SET_INT(env, jsession_manager_state, value, is_busy);
            jStatus = JNI_OK;
        }
    }
    return jStatus;
}

NATEXPORT jint NATCALL NATSESSION_natEnableDownloadSessions(NatEnv *env, jclass thisClass, jboolean enable)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;

    status = ENGAPISessionEnableDownloadSessions((BOOLEAN)enable);

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

NATEXPORT jboolean NATCALL NATSESSION_natGetMSPSessionInitStatus(NatEnv *env, jclass thisClass)
{
    jboolean jRet = JNI_ERROR;
    BOOLEAN status = FALSE;

    status = ENGAPISessionIsRegisteredToMsp();

    jRet = (status == TRUE)? JNI_TRUE : JNI_FALSE;

    return jRet;
}

/****************************************************************************************
									STATIC FUNCTIONS
 ****************************************************************************************/

static void
    NotifyJava_SessionStatusChange(ULONG session_id, ULONG reason, ULONG xtv_program_id,
                                ULONG data_param1, ULONG data_param2, ULONG data_param3, ULONG data_param4)
    {
        /*i32 ret;    */

        if ( SessionStatusCallbackMeth != NULLVAL)
        {
            CALL_VOID_METHOD_NPARAMS(SessionStatusEnv, SessionStatusCallbackMeth,
                                                             SessionStatusCallbackObj,
                                                             0,  /* refs mask */
			                                     7,
                                                             (jint)session_id,
                                                             (jint)reason,
                                                             (jint)xtv_program_id,
                                                             (jint)data_param1,
                                                             (jint)data_param2,
                                                             (jint)data_param3,
                                                             (jint)data_param4);
        }
	}


static STATUS
    DeSerializePDLSettings(NatEnv *env, jobject jPDLSettings, SESSION_SETTINGS* settings)
    {
        STATUS              status           = ERROR;
        JNI_PDL_SETTINGS_REF jni_pdl_settings = NULLVAL;

        if ((jPDLSettings != 0) && (settings != NULL))
        {
            jni_pdl_settings = (JNI_PDL_SETTINGS_REF)NAT_GET_OBJREF(env, jPDLSettings);
            if (jni_pdl_settings != NULLVAL)
            {
                /*pdl_settings->max_retries                       =   (ULONG)jni_pdl_settings->jMaxRetries;
                pdl_settings->max_sesions_allowed               =   (ULONG)jni_pdl_settings->jMaxSessionsAllowed;
                pdl_settings->mode                              =   (MSP_MODE)jni_pdl_settings->jMode;
                pdl_settings->notification_frequency_size       =   (ULONG)jni_pdl_settings->jNotificationFrequencySize;
                pdl_settings->min_notification_frequency_time   =   (ULONG)jni_pdl_settings->jMinNotificationFrequencyTime;
                pdl_settings->max_notification_frequency_time   =   (ULONG)jni_pdl_settings->jMaxNotificationFrequencyTime;*/

                settings->max_retries                       		=   (ULONG)NAT_GET_INT(env, jni_pdl_settings, maxRetries);
                settings->max_sesions_allowed               	=   (ULONG)NAT_GET_INT(env, jni_pdl_settings, maxSessionsAllowed);
                settings->mode                              		=   (MSP_MODE)NAT_GET_INT(env, jni_pdl_settings, mode);
                settings->notification_frequency_size       	=   (ULONG)NAT_GET_INT(env, jni_pdl_settings, notificationFrequencySize);
                settings->min_notification_frequency_time   	 =   (ULONG)NAT_GET_INT(env, jni_pdl_settings, minNotificationFrequencyTime);
                settings->max_notification_frequency_time    =   (ULONG)NAT_GET_INT(env, jni_pdl_settings, maxNotificationFrequencyTime);
    		    settings->commit_mask                       	 	 = (ULONG)NAT_GET_INT(env, jni_pdl_settings, commitMask);
                settings->retry_delay_after_max_retries        = 	(ULONG)NAT_GET_INT(env, jni_pdl_settings, retryDelayAfterMaxRetries);
            	settings->retry_failed_flag                 		 = (UBYTE)NAT_GET_BOOLEAN(env, jni_pdl_settings, retryFailedFlag);


                status = OK;
            }
        }
        return status;
    }


static STATUS
    SerializePDLSettings(NatEnv *env, jobject jPDLSettings, SESSION_SETTINGS* settings)
    {
        STATUS              status           = ERROR;
        JNI_PDL_SETTINGS_REF jni_pdl_settings = NULLVAL;

        if ((jPDLSettings != 0) && (settings != NULL))
        {
            jni_pdl_settings = (JNI_PDL_SETTINGS_REF)NAT_GET_OBJREF(env, jPDLSettings);
            if (jni_pdl_settings != NULLVAL)
            {
                NAT_SET_INT(env, jni_pdl_settings, maxRetries, (jint)settings->max_retries);
                NAT_SET_INT(env, jni_pdl_settings, maxSessionsAllowed, (jint)settings->max_sesions_allowed);
                NAT_SET_INT(env, jni_pdl_settings, mode, (jint)settings->mode);
                NAT_SET_INT(env, jni_pdl_settings, notificationFrequencySize, (jint)settings->notification_frequency_size);
                NAT_SET_INT(env, jni_pdl_settings, minNotificationFrequencyTime, (jint)settings->min_notification_frequency_time);
                NAT_SET_INT(env, jni_pdl_settings, maxNotificationFrequencyTime, (jint)settings->max_notification_frequency_time);
                NAT_SET_INT(env, jni_pdl_settings, commitMask, (jint)settings->commit_mask);
		  NAT_SET_INT(env, jni_pdl_settings, retryDelayAfterMaxRetries,  (jint)settings->retry_delay_after_max_retries);
		  NAT_SET_BOOLEAN(env, jni_pdl_settings, retryFailedFlag,  (jboolean)settings->retry_failed_flag);

                status = OK;
            }
        }
        return status;
    }


static STATUS
    DeSerializeSessionConfig(NatEnv *env, jobject jSessionConfig, SESSION_CONFIG* session_config)
    {
        STATUS              status              = ERROR;
        JNI_SESSION_CONFIG_REF jni_session_config  = NULLVAL;

        if ((jSessionConfig != 0) && (session_config != NULL))
        {
            jni_session_config = (JNI_SESSION_CONFIG_REF)NAT_GET_OBJREF(env, jSessionConfig);

            if (jni_session_config != NULLVAL)
            {
                session_config->type.pdl.config_info     = (ULONG)NAT_GET_INT(env, jni_session_config, configInfo);
                session_config->type.pdl.queue_option    = (ULONG)NAT_GET_INT(env, jni_session_config, queueOption);
                session_config->type.pdl.start_type      = (ULONG)NAT_GET_INT(env, jni_session_config, startType);
                session_config->type.pdl.xprogram_id     = (XPROGRAM_ID)NAT_GET_INT(env, jni_session_config, programID);

                status = OK;
            }
        }
        return status;
    }


static STATUS
    DeSerializeSessionInfo(NatEnv *env, jobject jSessionInfo, SESSION_INFO* session_info)
    {
        STATUS              status              = ERROR;
        JNI_SESSION_INFO_REF jni_session_info    = NULLVAL;

        if ((jSessionInfo != 0) && (session_info != NULL))
        {
            jni_session_info = (JNI_SESSION_INFO_REF)NAT_GET_OBJREF(env, jSessionInfo);

            if (jni_session_info != NULLVAL)
            {
                /*session_info->session_id        =
                                    (MEDIA_SESSION_HANDLE)jni_session_info->jSessionID;

                session_info->session_type      =
                                    (ULONG)jni_session_info->jSessionType;

                session_info->xprogram_id       =
                                    (XPROGRAM_ID)jni_session_info->jProgramID;*/


                session_info->session_id        =
                                    (MEDIA_SESSION_HANDLE)NAT_GET_INT(env, jni_session_info, sessionID);

                session_info->session_type      =
                                    (ULONG)NAT_GET_INT(env, jni_session_info, sessionType);

                session_info->xprogram_id       =
                                    (XPROGRAM_ID)NAT_GET_INT(env, jni_session_info, programID);

                status = OK;
            }

        }
        return status;
    }


static STATUS
    SerializeSessionInfo(NatEnv *env, jobject jSessionInfo, SESSION_INFO* session_info)
    {
        STATUS              status              = ERROR;
        JNI_SESSION_INFO_REF jni_session_info    = NULLVAL;

        if ((jSessionInfo != 0) && (session_info != NULL))
        {
            jni_session_info = (JNI_SESSION_INFO_REF)NAT_GET_OBJREF(env, jSessionInfo);

            if (jni_session_info != NULLVAL)
            {
                /*jni_session_info->jSessionID        = (jint)session_info->session_id;
                jni_session_info->jSessionType      = (jint)session_info->session_type;
                jni_session_info->jProgramID        = (jint)session_info->xprogram_id;*/

                NAT_SET_INT(env, jni_session_info, sessionID, (jint)session_info->session_id);
                NAT_SET_INT(env, jni_session_info, sessionType, (jint)session_info->session_type);
                NAT_SET_INT(env, jni_session_info, programID, (jint)session_info->xprogram_id);

                status = OK;
            }

        }
        return status;
    }


static STATUS
    DeSerializeSessionListFilter(NatEnv*                  env,
                                 jobject                jSessionListFilter,
                                 SESSION_LIST_FILTER*   session_filter)
    {
        STATUS                      status      = ERROR;
        JNI_SESSION_LIST_FILTER_REF jni_filter  = NULLVAL;

        if ((jSessionListFilter != 0) && (session_filter != NULL))
        {
            jni_filter = (JNI_SESSION_LIST_FILTER_REF)NAT_GET_OBJREF(env, jSessionListFilter);

            if (jni_filter != NULLVAL)
            {
                /*session_filter->filter_type = (SESSION_FILTER)      jni_filter->jFilterType;
                session_filter->sort_order  = (SESSION_SORT_ORDER)  jni_filter->jSortOrder;*/

                session_filter->filter_type = (SESSION_FILTER)NAT_GET_INT(env, jni_filter, sessionFilterType);
                session_filter->sort_order  = (SESSION_SORT_ORDER)NAT_GET_INT(env, jni_filter, sessionSortOrder);

                status = OK;
            }
        }
        return status;

    }


static STATUS
    SerializeSessionID(NatEnv *env, jobject jSessionID, MEDIA_SESSION_HANDLE* session_handle)
    {

        STATUS          status      = ERROR;
        NAT_INT_OBJREF    jni_integer = NULLVAL;

        if (jSessionID != 0)
        {
            jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jSessionID);
        }

        if((jni_integer != NULLVAL) && (session_handle != NULL))
        {
            NAT_SET_INT(env, jni_integer, value, (jint)*session_handle);
            status = OK;
        }

        return status;
    }

#endif /* FEATURE_IP_PDL */

