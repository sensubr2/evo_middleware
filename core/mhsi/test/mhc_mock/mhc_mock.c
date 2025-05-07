/*****************************************************************************
 * File Name : mhc_mock.c
 * Purpose   : Contains MHC API's with mock implementation
 *
 *****************************************************************************/

#include <string.h>
#include "systemstring.h"
#include "apimhc.h"
#include "apimhsi.h"
#include "mhc_mock_config.h"
#include "mhc_mock_internal.h"
#include "diag_log.h"



/* Global declerations */
bool g_monitor_once = true; 	/* g_monitor_once added to have monitoring done for only once */
bool g_monitor_ex_once = true;	/* g_monitor_ex_once added to have monitoring done for only once */
extern MOCK_MHC_API_GLOBAL_DATA g_mock_mhc_global_data;


extern MOCK_MHC_STATUS MOCK_MHC_Init(void);
extern MOCK_MHC_STATUS MOCK_MHC_Term(void);



/*****************************************************************************
 * Function Name : MHC_API_Init
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Init(MHC_API_TAG data)
{
	MHC_API_STATUS		mhc_status = MHC_API_STATUS_NOT_OK;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_Init"));
	MOCK_MHC_LOG_FN_ENTRY();

	data = data; /* to avoide PC LINT warnings */

	/* Initializing MHC MOCK (for Diag logs, memory pool and mock mhc task) */
	mock_mhc_status = MOCK_MHC_Init();
	if(MOCK_MHC_STATUS_OK != mock_mhc_status)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_Init failed"));
	}

	/* callback to testcase */
	if(g_mock_mhc_global_data.init_params.tc_listener != NULL)
	{
		g_mock_mhc_global_data.init_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
	}

	mhc_status = g_mock_mhc_global_data.init_params.ret_val;

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_Term
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Term(MHC_API_TAG data)
{
	MHC_API_STATUS		mhc_status = MHC_API_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_Term"));
	MOCK_MHC_LOG_FN_ENTRY();

	data = data; /* to avoide PC LINT warnings */

	/* Terminating MHC MOCK (for Diag logs, memory pool and mock mhc task) */
	/* mock_mhc_status = MOCK_MHC_Term();
	if(MOCK_MHC_STATUS_OK != mock_mhc_status)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_Term failed"));
	}
*/
	/* callback to testcase */
	if(g_mock_mhc_global_data.term_params.tc_listener != NULL)
	{
		g_mock_mhc_global_data.term_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
	}

	mhc_status = g_mock_mhc_global_data.term_params.ret_val;

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_CLIENT_CreateClient
 * Description   :
 *
 * Events to MHSI:	1) MHC_API_EVENT_CLIENT_APPLICATION_FOUND
 *					2) MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_INVALID_PARAMETER
 *					4) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					5) MHC_API_STATUS_INVALID_APPLICATION_NAME
 *					6) MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_CreateClient(MHC_API_CLIENT_INFO *client_info,
											MHC_API_HANDLE *client_handle)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	uint16_t					ret_ct = 0;
	uint16_t					ev_ct = 0;
	uint16_t					count = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_CLIENT_CreateClient"));
	MOCK_MHC_LOG_FN_ENTRY();

	do
	{
        /* Check if parameters are not NULL */
        if ( (NULL == client_handle) ||
             (NULL == client_info) )
        {
        	MOCK_MHC_LOG_ERR(("--ERR-- parameters are NULL"));
            mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Check if application name is not NULL */
        if ('\0' == client_info->app_name[0])
        {
        	MOCK_MHC_LOG_ERR(("--ERR-- application name is NULL"));
            mhc_status = MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME;
            break;
        }

        /* Check if the application is null terminating */
        for (   count = 0;
                count < MHC_API_MAX_APPLICATION_NAME_LENGTH;
                count++)
        {
            if (client_info->app_name[count] == '\0')
            {
            	MOCK_MHC_LOG_INFO(("application is null terminating"));
                break;
            }
        }
        if (MHC_API_MAX_APPLICATION_NAME_LENGTH == count)
        {
        	MOCK_MHC_LOG_ERR(("--ERR-- invalid application name"));
            mhc_status = MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME;
            break;
        }

		*client_handle = MOCK_MHC_GetUniqueClientHandle();
		MOCK_MHC_UpdateClientListener(client_info->listener);

		/* callback to testcase */
		if(g_mock_mhc_global_data.cc_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.cc_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		for(ret_ct = 0;
			ret_ct < g_mock_mhc_global_data.cc_params.num_ret_args;
			ret_ct++)
		{
			payload_cfg.status = g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].ret_val;

			if(0 == (strcmp((char*)client_info->app_name,
							(char*)g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].app_name)))
			{
				for(ev_ct = 0;
					ev_ct < g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].num_ev_args;
					ev_ct++)
				{
					payload_cfg.event_id =
							g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].event_id;
					payload_cfg.module_handle = *client_handle;

					MOCK_MHC_LOG_INFO(("setting alarm for CREATE_CLIENT"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_CLIENT_CREATECLEINT_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].delay_in_ms,
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload CREATE_CLIENT failed, sys_status:[0x%x]",
											sys_status));
					}
				}
			}

			mhc_status = g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].ret_val;
		}

	} while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_CLIENT_DestroyClient
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_HANDLE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_DestroyClient(MHC_API_HANDLE client_handle)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	uint16_t					ev_ct = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_CLIENT_DestroyClient"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("client_handle:[0x%x]", client_handle));

	do
	{
        /* Check if parameters are not NULL */
        if (MHC_API_INVALID_HANDLE == client_handle)
        {
        	MOCK_MHC_LOG_ERR(("--ERR-- invalid client handle"));
            mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

		/* callback to testcase */
		if(g_mock_mhc_global_data.dc_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.dc_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		for(ev_ct = 0;
			ev_ct < g_mock_mhc_global_data.dc_params.num_ev_args;
			ev_ct++)
		{
			payload_cfg.event_id = g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].event_id;
			payload_cfg.status = g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].ret_val;

			MOCK_MHC_LOG_INFO(("setting alarm for DESTROY_CLIENT"));
			sys_status = MOCK_MHC_SetAlarmAndPayload(
									MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG,
									ev_ct,
									MOCK_MHC_AlarmCallbackFunc,
									g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].delay_in_ms,
									payload_cfg,
									user_data);
			if(SYSTEMALARM_STATUS_OK != sys_status)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload DESTROY_CLIENT failed, sys_status:[0x%x]",
									sys_status));
			}

			mhc_status = g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].ret_val;
		}

	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_CreateSession
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_SESSION_AC_ACQUIRED (app container is acquired)
 * 					2) MHC_API_EVENT_SESSION_AC_TIMED_OUT (app container is timed out)
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_HANDLE
 *					5) MHC_API_STATUS_INVALID_PARAMETER
 *					6) MHC_API_STATUS_MAX_SESSIONS_CREATED
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_CreateSession(
                      MHC_API_HANDLE			client_handle,
                      MHC_API_HANDLE *			session_handle,
                      MHC_API_SESSION_INFO *	session_info)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	uint16_t					ret_ct = 0;
	uint16_t					ev_ct = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_SESSION_CreateSession"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("client_handle:[0x%x]", client_handle));

	do
	{
		/* Check if parameters are not NULL */
		if(	(NULL == session_info) ||
			(NULL == session_handle))
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid parameters for session_info OR session_handle"));
			mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		/* Check for media connection */
		if(session_info->media_connection == MHC_API_INVALID_MEDIA_CONNECTION)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid parameters for media connection"));
			mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		*session_handle = MOCK_MHC_GetUniqueSessionHandle();

		/* callback to testcase */
		if(g_mock_mhc_global_data.cs_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.cs_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		for(ret_ct = 0;
			ret_ct < g_mock_mhc_global_data.cs_params.num_ret_args;
			ret_ct++)
		{
			payload_cfg.status = g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].ret_val;

			for(ev_ct = 0;
				ev_ct < g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].num_ev_args;
				ev_ct++)
			{
				payload_cfg.event_id =
						g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].event_id;
				payload_cfg.module_handle =
						g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].session_handle;
                payload_cfg.mediaconn_handle = session_info->media_connection;

				MOCK_MHC_LOG_INFO(("setting alarm for CREATE_SESSION"));
				sys_status = MOCK_MHC_SetAlarmAndPayload(
										MOCK_MHC_API_SESSION_CREATESESSION_CFG,
										ev_ct,
										MOCK_MHC_AlarmCallbackFunc,
										g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].delay_in_ms,
										payload_cfg,
										user_data);
				if(SYSTEMALARM_STATUS_OK != sys_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload CREATE_SESSION failed, sys_status:[0x%x]",
										sys_status));
				}
			}

			mhc_status = g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].ret_val;
		}

	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_SuspendSession
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS with status
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_HANDLE
 *					5) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SuspendSession(MHC_API_HANDLE session_handle)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	uint16_t					ev_ct = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;

	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_SESSION_SuspendSession"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("session_handle:[0x%x]", session_handle));

	do
	{
		if(MHC_API_INVALID_HANDLE == session_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid session handle"));
			mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		/* callback to testcase */
		if(g_mock_mhc_global_data.ss_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.ss_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		for(ev_ct = 0;
			ev_ct < g_mock_mhc_global_data.ss_params.num_ev_args;
			ev_ct++)
		{
			payload_cfg.event_id = g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].event_id;
			payload_cfg.status = g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].ret_val;

			MOCK_MHC_LOG_INFO(("setting alarm for SUSPEND_SESSION"));
			sys_status = MOCK_MHC_SetAlarmAndPayload(
									MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG,
									ev_ct,
									MOCK_MHC_AlarmCallbackFunc,
									g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].delay_in_ms,
									payload_cfg,
									user_data);
			if(SYSTEMALARM_STATUS_OK != sys_status)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload SUSPEND_SESSION failed, sys_status:[0x%x]",
									sys_status));
			}

			mhc_status = g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].ret_val;
		}

	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_AssignConnection
 * Description   :
 *
 * Event to MHSI	No events to MHSI
 *
 * Return Status	1) MHC_API_STATUS_OK - Request executed successfully.
 *				   	2) MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *				   	3) MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not initialized.
 *				   	4) MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_AssignConnection(
                      MHC_API_HANDLE            session_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection)
{
	MHC_API_STATUS		mhc_status = MHC_API_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_SESSION_AssignConnection"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("session_handle:[0x%x], media_conn:[%d]",
									session_handle, media_connection));

	do
	{
		if(MHC_API_INVALID_HANDLE == session_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid session handle"));
			mhc_status = MHC_API_STATUS_INVALID_HANDLE;
			break;
		}

		if(MHC_API_INVALID_MEDIA_CONNECTION == media_connection)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid media connection"));
			mhc_status = MHC_API_STATUS_MEDIA_CONNECTION_INVALID;
			break;
		}

		/* callback to testcase */
		if(g_mock_mhc_global_data.ass_conn_ses_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.ass_conn_ses_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		mhc_status = g_mock_mhc_global_data.ass_conn_ses_params.ret_val;

	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return(mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_ResumeSession
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS with status
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_HANDLE
 *					5) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_ResumeSession(MHC_API_HANDLE session_handle)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	uint16_t					ev_ct = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;

	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_SESSION_ResumeSession"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("session_handle:[0x%x]", session_handle));

	do
	{
		if(MHC_API_INVALID_HANDLE == session_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid session handle"));
            mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		/* callback to testcase */
		if(g_mock_mhc_global_data.rs_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.rs_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		for(ev_ct = 0;
			ev_ct < g_mock_mhc_global_data.rs_params.num_ev_args;
			ev_ct++)
		{
			payload_cfg.event_id = g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].event_id;
			payload_cfg.status = g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].ret_val;

			MOCK_MHC_LOG_INFO(("setting alarm for RESUME_SESSION"));
			sys_status = MOCK_MHC_SetAlarmAndPayload(
									MOCK_MHC_API_SESSION_RESUMESESSION_CFG,
									ev_ct,
									MOCK_MHC_AlarmCallbackFunc,
									g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].delay_in_ms,
									payload_cfg,
									user_data);
			if(SYSTEMALARM_STATUS_OK != sys_status)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload RESUME_SESSION failed, sys_status:[0x%x]",
									sys_status));
			}

			mhc_status = g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].ret_val;
		}
	}while(false);


	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_DestroySession
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS with status
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_HANDLE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_DestroySession(MHC_API_HANDLE session_handle)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	uint16_t					ev_ct = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_SESSION_DestroySession"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("session_handle:[0x%x]", session_handle));

	do
	{
		if(MHC_API_INVALID_HANDLE == session_handle)
		{
			MOCK_MHC_LOG_ERR(("invalid session handle"));
            mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		/* callback to testcase */
		if(g_mock_mhc_global_data.ds_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.ds_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		for(ev_ct = 0;
			ev_ct < g_mock_mhc_global_data.ds_params.num_ev_args;
			ev_ct++)
		{
			payload_cfg.event_id = g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].event_id;
			payload_cfg.status = g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].ret_val;

			MOCK_MHC_LOG_INFO(("setting alarm for DELETE_SESSION"));
			sys_status = MOCK_MHC_SetAlarmAndPayload(
									MOCK_MHC_API_SESSION_DESTROYSESSION_CFG,
									ev_ct,
									MOCK_MHC_AlarmCallbackFunc,
									g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].delay_in_ms,
									payload_cfg,
									user_data);
			if(SYSTEMALARM_STATUS_OK != sys_status)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload DELETE_SESSION failed, sys_status:[0x%x]",
									sys_status));
			}

			mhc_status = g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].ret_val;
		}
	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_ACNM_OpenModuleByName
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_MODULE_OPENED
 *					2) MHC_API_EVENT_MODULE_TIMEOUT
 *					3) MHC_API_EVENT_MODULE_ACQUISITION_FAILED
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_HANDLE
 *					5) MHC_API_STATUS_INVALID_PARAMETER
 *					6) MHC_API_STATUS_MODULE_MAX_MODULES_CREATED
 *					7) MHC_API_STATUS_AC_NOT_ACQUIRED
 *					8) MHC_API_STATUS_AC_NOT_FOUND
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByName(
                MHC_API_HANDLE				session_handle,
                MHC_API_HANDLE *			module_handle,
                uint8_t *					module_name,
                MHC_API_MODULE_STORAGE_TYPE	storage_type,
                MHC_API_TAG					storage_data)
{
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	MOCK_MHC_STATUS				mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	MHC_API_HANDLE				mod_handle = 0;
	uint16_t					ret_ct = 0;
	uint16_t					ev_ct = 0;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					mod_version = 0;
	uint32_t					user_data = 0;
	uint32_t					event_id = 0;
	uint32_t					delay_in_ms = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_ACNM_OpenModuleByName"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("session_handle:[0x%x], module_handle:[0x%x]",
									session_handle, module_handle));

	MOCK_MHC_LOG_INFO(("module_name:[%s], storage_data:[%s], storage_type:[0x%x]",
									module_name, storage_data, storage_type));

	do
	{
        /* Check if parameter is null */
        if(	(NULL == module_name) ||
            ((MHC_API_MODULE_STORAGE_TYPE_START >= storage_type) ||
             (MHC_API_MODULE_STORAGE_TYPE_END <= storage_type))
          )
        {
            mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			MOCK_MHC_LOG_ERR(("--ERR-- Invalid parameter"));
	        break;
        }

        /* Check for session handle */
        if(MHC_API_INVALID_HANDLE == session_handle)
        {
            mhc_status = MHC_API_STATUS_INVALID_HANDLE;
			MOCK_MHC_LOG_ERR(("--ERR-- Invalid session handle"));
            break;
        }

		/* check for storage type and parameter null check for storage data */
        if(	(MHC_API_MODULE_STORAGE_TYPE_RAM != storage_type ) &&
            (NULL == storage_data))
        {
            mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			MOCK_MHC_LOG_ERR(("--ERR-- Invalid storage type"));
			break;
        }

		mock_mhc_status = MOCK_MHC_GetModInfoByName(module_name,
													&mod_handle,
													&mod_version,
													NULL,
													&event_id,
													&delay_in_ms);
		if(MOCK_MHC_STATUS_OK == mock_mhc_status)
		{

            /* callback to testcase */
			if(g_mock_mhc_global_data.ombn_params.tc_listener != NULL)
			{
				g_mock_mhc_global_data.ombn_params.tc_listener(module_name, 1);
			}


			for(ret_ct = 0;
				ret_ct < g_mock_mhc_global_data.ombn_params.num_ret_args;
				ret_ct++)
			{
				for(ev_ct = 0;
					ev_ct < g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].num_ev_args;
					ev_ct++)
				{
					if(MHC_API_EVENT_MODULE_OPENED == event_id)
					{
						/* in module opened case return the module handle also copy fiels to BFS */
						MOCK_MHC_LOG_INFO(("TC config for event MHC_API_EVENT_MODULE_OPENED"));

						mock_mhc_status = MOCK_MHC_CopyFilesToStorage(
													&(g_mock_mhc_global_data.ombn_params.file_details_cfg),
													mod_handle,
													storage_data,
													storage_type);
						if(MOCK_MHC_STATUS_OK != mock_mhc_status)
						{
							MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_CopyFilesToStorage, FAILED"));
						}

						*module_handle = mod_handle;

						/* check if anything to be done */
					}
					else if(MHC_API_EVENT_MODULE_TIMED_OUT == event_id)
					{
						/* in module time out case return the module handle but file should not be copied to BFS */
						MOCK_MHC_LOG_INFO(("TC config for event MHC_API_EVENT_MODULE_TIMED_OUT"));
						*module_handle = mod_handle;

						/* in module time out case first send timeout event to mhsi and after sometime post
						 * delete event to mhsi wth same module handle, alarm time set to delete event
						 * should be more then timeout event */
						payload_cfg.event_id = MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS;
						payload_cfg.module_handle = *module_handle;
						payload_cfg.status = MHC_API_STATUS_OK;

						MOCK_MHC_LOG_INFO(("TC config for DELETE_MODULE event after TIME_OUT event, module_name:[%s], handle:[0x%x]",
												module_name, payload_cfg.module_handle));
						sys_status = MOCK_MHC_SetAlarmAndPayload(
												MOCK_MHC_API_MODULE_DELETEMODULE_CFG,
												ev_ct,
												MOCK_MHC_AlarmCallbackFunc,
												(delay_in_ms + 15),
												payload_cfg,
												user_data);
						if(SYSTEMALARM_STATUS_OK != sys_status)
						{
							MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, failed, sys_status:[0x%x]",
												sys_status));
						}

                        #if 0
                        /* callback to testcase */
                        if(g_mock_mhc_global_data.ombn_params.tc_listener != NULL)
                		{
                			g_mock_mhc_global_data.ombn_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
                		}
                        #endif

					}
					else if(MHC_API_EVENT_MODULE_ACQUISITION_FAILED == event_id)
					{
						/* in module acquestion failed case return the module handle but file should not be copied to BFS */
						MOCK_MHC_LOG_INFO(("TC config for event MHC_API_EVENT_MODULE_ACQUISITION_FAILED"));
						*module_handle = mod_handle;

						/* check if anything to be done */
					}
					else
					{
						MOCK_MHC_LOG_ERR(("--ERR-- NONE of the events matched configured by TC"));
					}

					payload_cfg.event_id = event_id;
					payload_cfg.module_handle = *module_handle;
					payload_cfg.version_no = mod_version;

					MOCK_MHC_LOG_INFO(("setting alarm for OPENMODULE_BYNAME, for module_name:[%s]", module_name));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											delay_in_ms + 200U,
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, failed, sys_status:[0x%x]",
											sys_status));
					}
				}

				mhc_status = g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].ret_val;
			}
		}
		else
		{
			/* module name not found */
			MOCK_MHC_LOG_ERR(("--ERR-- module_name:[%s] - not found", module_name));
			/* below code is added in case if module handle is not found - its not tested */
			mhc_status = MHC_API_STATUS_NOT_OK;
		}

	}while(false);

#if 0
	/* below code is added in case if module handle is not found - its not tested */
	if(mock_mhc_status != MOCK_MHC_STATUS_OK)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- module not found case"));
		mhc_status = MHC_API_STATUS_NOT_OK;
	}
#endif

	MOCK_MHC_LOG_INFO(("*module_handle:[0x%x], mhc_status:[0x%x]", *module_handle, mhc_status));
	MOCK_MHC_LOG_FN_EXIT(mhc_status);
	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_CloseModule
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_CloseModule(MHC_API_HANDLE module_handle)
{
	uint8_t						ret_ct = 0;
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_MODULE_CloseModule"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("module_handle:[0x%x]", module_handle));

	do
	{
		if(MHC_API_INVALID_HANDLE == module_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid module handle"));
			mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		/* callback to testcase */
		if(g_mock_mhc_global_data.cm_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.cm_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		payload_cfg.event_id = g_mock_mhc_global_data.cm_params.event_id;
		payload_cfg.module_handle = module_handle;

		for(ret_ct = 0;
			ret_ct < g_mock_mhc_global_data.cm_params.num_ret_args;
			ret_ct++)
		{
			payload_cfg.status =
						g_mock_mhc_global_data.cm_params.cm_ret_cfg[ret_ct].ret_val;

			MOCK_MHC_LOG_INFO(("setting alarm for CLOSE_MODULE"));
			sys_status = MOCK_MHC_SetAlarmAndPayload(
									MOCK_MHC_API_MODULE_CLOSEMODULE_CFG,
									ret_ct,
									MOCK_MHC_AlarmCallbackFunc,
									g_mock_mhc_global_data.cm_params.delay_in_ms,
									payload_cfg,
									user_data);
			if(SYSTEMALARM_STATUS_OK != sys_status)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload CLOSE_MODULE failed, sys_status:[0x%x]",
									sys_status));
			}

			mhc_status = g_mock_mhc_global_data.cm_params.cm_ret_cfg[ret_ct].ret_val;
		}
	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_DeleteModule
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_DeleteModule(MHC_API_HANDLE module_handle)
{
	uint8_t						ret_ct = 0;
	MHC_API_STATUS				mhc_status = MHC_API_STATUS_NOT_OK;
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
	MOCK_MHC_PAYLOAD_CFG		payload_cfg = {0};
	uint32_t					user_data = 0;

	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_MODULE_DeleteModule"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("module_handle:[0x%x]", module_handle));

	do
	{
		if(MHC_API_INVALID_HANDLE == module_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- invalid module handle"));
			mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
			break;
		}

		/* callback to testcase */
		if(g_mock_mhc_global_data.dm_params.tc_listener != NULL)
		{
			g_mock_mhc_global_data.dm_params.tc_listener(NULL, 0); /* currently parameters passed are dummy */
		}

		payload_cfg.event_id = g_mock_mhc_global_data.dm_params.event_id;
		payload_cfg.module_handle = module_handle;

		for(ret_ct = 0;
			ret_ct < g_mock_mhc_global_data.dm_params.num_ret_args;
			ret_ct++)
		{
			payload_cfg.status = g_mock_mhc_global_data.dm_params.dm_ret_cfg[ret_ct].ret_val;

			MOCK_MHC_LOG_INFO(("setting alarm for DELETE_MODULE"));
			sys_status = MOCK_MHC_SetAlarmAndPayload(
									MOCK_MHC_API_MODULE_DELETEMODULE_CFG,
									ret_ct,
									MOCK_MHC_AlarmCallbackFunc,
									g_mock_mhc_global_data.dm_params.delay_in_ms,
									payload_cfg,
									user_data);
			if(SYSTEMALARM_STATUS_OK != sys_status)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload DELETE_MODULE failed, sys_status:[0x%x]",
									sys_status));
			}

			mhc_status = g_mock_mhc_global_data.dm_params.dm_ret_cfg[ret_ct].ret_val;
		}
	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_MonitorModule
 *
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_MODULE_VERSION_CHANGED + new version
 *					2) MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS + status
 *					3) MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS + status
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_PARAMETER
 *					5) MHC_API_STATUS_INVALID_HANDLE
 *					6) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModule(
					  MHC_API_HANDLE	module_handle,
					  bool				monitor_module,
					  uint8_t * 		update_file_path)
{
	MHC_API_STATUS			mhc_status = MHC_API_STATUS_NOT_OK;
	MOCK_MHC_STATUS			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	SYSTEM_STATUS			sys_status = SYSTEMALARM_STATUS_FAILED;
	uint16_t				ev_ct = 0;
	MOCK_MHC_PAYLOAD_CFG	payload_cfg = {0};
	uint32_t				user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_MODULE_MonitorModule"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("module_handle:[0x%x], update_file_path:[%s], monitor_module:[%d]",
							module_handle, update_file_path, monitor_module));

	if(g_monitor_once == true)
	{
		do
		{
			if(MHC_API_INVALID_HANDLE == module_handle)
			{
				MOCK_MHC_LOG_ERR(("MHC module hanlde is INVALID"));
				mhc_status = MHC_API_STATUS_INVALID_HANDLE;
				break;
			}

			if(monitor_module == true)
			{
				mock_mhc_status = MOCK_MHC_CopyFilesToStorage(
											&(g_mock_mhc_global_data.mm_params.file_details_cfg),
											module_handle,
											update_file_path,
											0);
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_CopyFilesToStorage, FAILED"));
				}

				/* callback to testcase */
				if(g_mock_mhc_global_data.mm_params.tc_listener != NULL)
				{
					/* Configure for new db files */
					MOCK_MHC_LOG_INFO(("--------Calling Monitor Module Callback function--------"));
					g_mock_mhc_global_data.mm_params.tc_listener(NULL, 0); /* BB: currently parameters passed are dummy */
				}
			}

			for(ev_ct = 0;
				ev_ct < g_mock_mhc_global_data.mm_params.num_ev_args;
				ev_ct++)
			{
				if(monitor_module == true)
				{
					/* post monitor enable event and status */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].enable_event_id;
					payload_cfg.status = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - Enable status event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms,
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, enable event_id failed, sys_status:[0x%x]",
											sys_status));
					}


					/* post version change event to MHSI + version no */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_event_id;
					payload_cfg.version_no = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_no;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - Version Change event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											(g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms + 2),
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, ver_event_id failed, sys_status:[0x%x]",
											sys_status));
					}

					/* post ombn event + module handle */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ombn_event_id;
					payload_cfg.version_no = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_no;
					payload_cfg.module_handle = module_handle;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - OMBN event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											(g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms + 4),
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, ombn_event_id failed, sys_status:[0x%x]",
											sys_status));
					}
				}
				else
				{
					/* post monitor disable event and status */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].disable_event_id;
					payload_cfg.status = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - Disable status event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms,
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, disable event_id failed, sys_status:[0x%x]",
											sys_status));
					}
				}

				mhc_status = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val;
			}

			g_monitor_once = false;

		}while(false);
	}
	else
	{
		mhc_status = MHC_API_STATUS_OK;
	}

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return(mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_MonitorModuleEx
 *
 * Description   :
 *
 * Events to MHSI	1) MHC_API_EVENT_MODULE_VERSION_CHANGED + new version
 *					2) MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS + status
 *					3) MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS + status
 *
 * Return status	1) MHC_API_STATUS_OK
 *					2) MHC_API_STATUS_NOT_OK
 *					3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *					4) MHC_API_STATUS_INVALID_PARAMETER
 *					5) MHC_API_STATUS_INVALID_HANDLE
 *					6) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModuleEx(
                      MHC_API_HANDLE			module_handle,
                      MHC_API_MODULE_MONITOR	monitor_type,
                      uint8_t *					update_file_path)
{
	MHC_API_STATUS			mhc_status = MHC_API_STATUS_NOT_OK;
	MOCK_MHC_STATUS			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	SYSTEM_STATUS			sys_status = SYSTEMALARM_STATUS_FAILED;
	uint16_t				ev_ct = 0;
	MOCK_MHC_PAYLOAD_CFG	payload_cfg = {0};
	uint32_t				user_data = 0;


	MOCK_MHC_LOG_DECLARE_FN(("MHC_API_MODULE_MonitorModuleEx"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("module_handle:[0x%x], update_file_path:[%s], monitor_type:[%d]",
							module_handle, update_file_path, monitor_type));

    /* Check if the expected number of updates have already been given.*/
    if(g_mock_mhc_global_data.mm_params.num_updates != 0U)
	{
		do
		{
		    printf("MONITORING HAS BEGUN\n");
			if(MHC_API_INVALID_HANDLE == module_handle)
			{
				MOCK_MHC_LOG_ERR(("MHC module hanlde is INVALID"));
				mhc_status = MHC_API_STATUS_INVALID_HANDLE;
				break;
			}

			if(monitor_type == MHC_API_MODULE_MONITOR_ONCE)
			{

				mock_mhc_status = MOCK_MHC_CopyFilesToStorage(
											&(g_mock_mhc_global_data.mm_params.file_details_cfg),
											module_handle,
											update_file_path,
											0);
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_CopyFilesToStorage, FAILED"));
				}

#if 0
				/* callback to testcase */
				if(g_mock_mhc_global_data.mm_params.tc_listener != NULL)
				{
					/* Configure for new db files */
					MOCK_MHC_LOG_INFO(("--------Calling Monitor Module Callback function--------"));
					g_mock_mhc_global_data.mm_params.tc_listener(NULL, 0); /* BB: currently parameters passed are dummy */
				}
#endif
			}
			else
			{
				MOCK_MHC_LOG_ERR(("Unexpected monitor type %d\n",monitor_type));
			}

			for(ev_ct = 0;
				ev_ct < g_mock_mhc_global_data.mm_params.num_ev_args;
				ev_ct++)
			{
				if(monitor_type == MHC_API_MODULE_MONITOR_ONCE)
				{
#if 0
					/* post monitor enable event and status */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].enable_event_id;
					payload_cfg.status = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - Enable status event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms,
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, enable event_id failed, sys_status:[0x%x]",
											sys_status));
					}
#endif

					/* post version change event to MHSI + version no */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_event_id;
					payload_cfg.version_no = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_no;
					payload_cfg.module_handle = module_handle;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - Version Change event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											(g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms + 2),
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, ver_event_id failed, sys_status:[0x%x]",
											sys_status));
					}
					else
					{
    					MOCK_MHC_LOG_INFO(("Update no. %d sent. %d more to go",
    					                   g_mock_mhc_global_data.mm_params.num_updates,
    					                   g_mock_mhc_global_data.mm_params.num_updates - 1U));

					    g_mock_mhc_global_data.mm_params.num_updates--;
					}
#if 0

					/* post ombn event + module handle */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ombn_event_id;
					payload_cfg.version_no = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_no;
					payload_cfg.module_handle = module_handle;
					user_data = 0;
					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - OMBN event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											(g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms + 4),
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, ombn_event_id failed, sys_status:[0x%x]",
											sys_status));
					}
#endif
				}
				else
				{
					/* post monitor disable event and status */
					payload_cfg.event_id = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].disable_event_id;
					payload_cfg.status = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val;
					user_data = 0;

					MOCK_MHC_LOG_INFO(("setting alarm for MONITOR_MODULE - Disable status event"));
					sys_status = MOCK_MHC_SetAlarmAndPayload(
											MOCK_MHC_API_MODULE_MONITORMODULE_CFG,
											ev_ct,
											MOCK_MHC_AlarmCallbackFunc,
											g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms,
											payload_cfg,
											user_data);
					if(SYSTEMALARM_STATUS_OK != sys_status)
					{
						MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_SetAlarmAndPayload, disable event_id failed, sys_status:[0x%x]",
											sys_status));
					}
				}

				mhc_status = g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val;
			}

		}while(false);
	}
	else
	{
		/* return with MHC_API_STATUS_NOT_OK after monitoring is done once */
		MOCK_MHC_LOG_INFO(("Expected number of updates already sent"));
		mhc_status = MHC_API_STATUS_NOT_OK;
	}

	MOCK_MHC_LOG_FN_EXIT(mhc_status);

	return(mhc_status);
}

