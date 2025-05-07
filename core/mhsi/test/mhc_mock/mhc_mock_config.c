/*****************************************************************************
 * File Name : mhc_mock_config.c
 * Purpose   : Contains configuration(for MHC api's) implementation for MHC MOCK
 *
 *****************************************************************************/

#include <string.h>
#include "apimhc.h"
#include "systemstring.h"
#include "apimhsi.h"
#include "mhc_mock_config.h"
#include "mhc_mock_internal.h"
#include "diag_log.h"


/* Global declerations */
MOCK_MHC_API_GLOBAL_DATA g_mock_mhc_global_data;



static MOCK_MHC_STATUS MOCK_MHC_ApiInitCfg(
				MOCK_MHC_API_INIT_CFG_PARAMS *	init_params,
				uint16_t						num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiTermCfg(
			MOCK_MHC_API_TERM_CFG_PARAMS *	term_params,
			uint16_t						num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiCreateClientCfg(
			MOCK_MHC_API_CLIENT_CREATECLIENT_CFG_PARAMS * 	create_client_params,
			uint16_t										num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiDestroyClientCfg(
			MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG_PARAMS *	destroy_client_params,
			uint16_t										num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiCreateSessionCfg(
			MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS *	create_session_params,
			uint16_t										num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiSuspendSessionCfg(
			MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS *suspend_session_params,
			uint16_t										num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiSessionAssignConnCfg(
			MOCK_MHC_API_SESSION_ASSIGNCONN_CFG_PARAMS *sess_assi_conn_params,
			uint16_t									num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiResumeSessionCfg(
			MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS * resume_session_params,
			uint16_t										num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiDestroySessionCfg(
			MOCK_MHC_API_SESSION_DESTROYSESSION_CFG_PARAMS *destroy_session_params,
			uint16_t										num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiOpenModuleByNameCfg(
			MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS *	open_mod_byname_param,
			uint16_t								num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiCloseModuleCfg(
			MOCK_MHC_API_MODULE_CM_PARAMS *	close_mod_param,
			uint16_t						num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiDeleteModuleCfg(
			MOCK_MHC_API_MODULE_DM_PARAMS *	delete_mod_param,
			uint16_t						num_args);

static MOCK_MHC_STATUS MOCK_MHC_ApiMonitorModuleCfg(
			MOCK_MHC_API_MODULE_MM_PARAMS * monitor_mod_param,
			uint16_t						num_args);

static MOCK_MHC_STATUS MOCK_MHC_CopyFileDetailsCfg(
							MOCK_MHC_FILE_DETAILS_CFG *src_file_details_cfg,
							MOCK_MHC_FILE_DETAILS_CFG *dst_file_details_cfg);


/*****************************************************************************
 * Function Name : MOCK_MHC_ConfigureApis
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_ConfigureApis(MOCK_MHC_CFG_ITEM cfg_item, void *args, uint16_t num_args)
{
	MOCK_MHC_STATUS mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ConfigureApis"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("cfg_item:[%d], args:[0x%x], num_args:[%d]", cfg_item, args, num_args));

	if(NULL != args)
	{
		switch(cfg_item)
		{
			case MOCK_MHC_API_INIT_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiInitCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_TERM_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiTermCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_CLIENT_CREATECLEINT_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiCreateClientCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiDestroyClientCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_SESSION_CREATESESSION_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiCreateSessionCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiSuspendSessionCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_SESSION_ASSIGNCONN_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiSessionAssignConnCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_SESSION_RESUMESESSION_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiResumeSessionCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_SESSION_DESTROYSESSION_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiDestroySessionCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiOpenModuleByNameCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_MODULE_CLOSEMODULE_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiCloseModuleCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_MODULE_DELETEMODULE_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiDeleteModuleCfg(args, num_args);
			}
			break;

			case MOCK_MHC_API_MODULE_MONITORMODULE_CFG:
			{
				mock_mhc_status = MOCK_MHC_ApiMonitorModuleCfg(args, num_args);
			}
			break;

			default:
			{
				/* default case */
				MOCK_MHC_LOG_ERR(("--ERR-- default case"));
			}
			break;
		}
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- Invalid param, args == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiInitCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiInitCfg(
				MOCK_MHC_API_INIT_CFG_PARAMS *	init_params,
				uint16_t						num_args)
{
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiInitCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("init_params:[0x%x], num_args:[%d]",
						init_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != init_params)
	{
		g_mock_mhc_global_data.init_params.ret_val =
								init_params->ret_val;

		g_mock_mhc_global_data.init_params.tc_listener =
								init_params->tc_listener;

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, init_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiTermCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiTermCfg(
			MOCK_MHC_API_TERM_CFG_PARAMS *	term_params,
			uint16_t						num_args)
{
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiTermCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("term_params:[0x%x], num_args:[%d]",
						term_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != term_params)
	{
		g_mock_mhc_global_data.term_params.ret_val =
								term_params->ret_val;

		g_mock_mhc_global_data.term_params.tc_listener =
								term_params->tc_listener;

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- invalid param, term_params == NULL"));
	}

#if 0 /* BB: added here just for testing term wrking - currently calling MOCK_MHC_Term() from here,
	   * actually it should be called on MHC_API_Term() and MHSI is not calling MHC_API_Term() */
	mock_mhc_status = MOCK_MHC_Term();
	if(MOCK_MHC_STATUS_OK != mock_mhc_status)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_Term failed"));
	}
#endif

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiCreateClientCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiCreateClientCfg(
			MOCK_MHC_API_CLIENT_CREATECLIENT_CFG_PARAMS * 	create_client_params,
			uint16_t										num_args)
{
	uint16_t 			ret_ct = 0;
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiCreateClientCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("create_client_params:[0x%x], num_args:[%d]",
						create_client_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != create_client_params)
	{
		g_mock_mhc_global_data.cc_params.num_ret_args =
					create_client_params->num_ret_args;

		g_mock_mhc_global_data.cc_params.tc_listener =
					create_client_params->tc_listener;

		for(ret_ct = 0;
			ret_ct < create_client_params->num_ret_args;
			ret_ct++)
		{
			g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].ret_val =
						create_client_params->cc_ret_cfg[ret_ct].ret_val;

			strcpy(	(char *)g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].app_name,
					(char *)create_client_params->cc_ret_cfg[ret_ct].app_name);

			g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].num_ev_args =
					create_client_params->cc_ret_cfg[ret_ct].num_ev_args;

			for(ev_ct = 0;
				ev_ct < create_client_params->cc_ret_cfg[ret_ct].num_ev_args;
				ev_ct++)
			{
				g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].event_id =
							create_client_params->cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].event_id;

				g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].delay_in_ms =
							create_client_params->cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].delay_in_ms;

				g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].client_handle =
							create_client_params->cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].client_handle;

				g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].payload =
							create_client_params->cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].payload;

				g_mock_mhc_global_data.cc_params.cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].payload_length =
							create_client_params->cc_ret_cfg[ret_ct].cc_ev_cfg[ev_ct].payload_length;
			}
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, create_client_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiDestroyClientCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiDestroyClientCfg(
			MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG_PARAMS *	destroy_client_params,
			uint16_t										num_args)
{
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiDestroyClientCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("destroy_client_params:[0x%x], num_args:[%d]",
						destroy_client_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != destroy_client_params)
	{
		g_mock_mhc_global_data.dc_params.num_ev_args =
						destroy_client_params->num_ev_args;

		g_mock_mhc_global_data.dc_params.tc_listener =
						destroy_client_params->tc_listener;

		for(ev_ct = 0;
			ev_ct < destroy_client_params->num_ev_args;
			ev_ct++)
		{
			g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].ret_val =
						destroy_client_params->dc_ev_cfg[ev_ct].ret_val;

			g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].event_id =
						destroy_client_params->dc_ev_cfg[ev_ct].event_id;

			g_mock_mhc_global_data.dc_params.dc_ev_cfg[ev_ct].delay_in_ms =
						destroy_client_params->dc_ev_cfg[ev_ct].delay_in_ms;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, destroy_client_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiCreateSessionCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiCreateSessionCfg(
			MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS *	create_session_params,
			uint16_t										num_args)
{
	uint16_t			ret_ct = 0;
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiCreateSessionCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("create_session_params:[0x%x], num_args:[%d]",
						create_session_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != create_session_params)
	{
		g_mock_mhc_global_data.cs_params.num_ret_args =
					create_session_params->num_ret_args;

		g_mock_mhc_global_data.cs_params.tc_listener =
					create_session_params->tc_listener;

		for(ret_ct = 0;
			ret_ct < create_session_params->num_ret_args;
			ret_ct++)
		{
			g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].ret_val =
						create_session_params->cs_ret_cfg[ret_ct].ret_val;

			g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].num_ev_args =
						create_session_params->cs_ret_cfg[ret_ct].num_ev_args;

			for(ev_ct = 0;
				ev_ct < create_session_params->cs_ret_cfg[ret_ct].num_ev_args;
				ev_ct++)
			{
				g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].event_id =
						create_session_params->cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].event_id;

				g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].delay_in_ms =
						create_session_params->cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].delay_in_ms;

				g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].session_handle =
						create_session_params->cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].session_handle;

				g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].payload =
						create_session_params->cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].payload;

				g_mock_mhc_global_data.cs_params.cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].payload_length =
						create_session_params->cs_ret_cfg[ret_ct].cs_ev_cfg[ev_ct].payload_length;
			}
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, create_session_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiSuspendSessionCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiSuspendSessionCfg(
			MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS *suspend_session_params,
			uint16_t										num_args)
{
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiSuspendSessionCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("suspend_session_params:[0x%x], num_args:[%d]",
						suspend_session_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != suspend_session_params)
	{
		g_mock_mhc_global_data.ss_params.num_ev_args =
						suspend_session_params->num_ev_args;

		g_mock_mhc_global_data.ss_params.tc_listener =
						suspend_session_params->tc_listener;

		for(ev_ct = 0;
			ev_ct < suspend_session_params->num_ev_args;
			ev_ct++)
		{
			g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].ret_val =
						suspend_session_params->ss_ev_cfg[ev_ct].ret_val;

			g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].event_id =
						suspend_session_params->ss_ev_cfg[ev_ct].event_id;

			g_mock_mhc_global_data.ss_params.ss_ev_cfg[ev_ct].delay_in_ms =
						suspend_session_params->ss_ev_cfg[ev_ct].delay_in_ms;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, suspend_session_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiSessionAssignConnCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiSessionAssignConnCfg(
			MOCK_MHC_API_SESSION_ASSIGNCONN_CFG_PARAMS *sess_assi_conn_params,
			uint16_t									num_args)
{
	MOCK_MHC_STATUS mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiSessionAssignConnCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("sess_assi_conn_params:[0x%x], num_args:[%d]",
						sess_assi_conn_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != sess_assi_conn_params)
	{
		g_mock_mhc_global_data.ass_conn_ses_params.ret_val =
								sess_assi_conn_params->ret_val;

		g_mock_mhc_global_data.ass_conn_ses_params.tc_listener =
								sess_assi_conn_params->tc_listener;

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, sess_assi_conn_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiResumeSessionCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiResumeSessionCfg(
			MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS * resume_session_params,
			uint16_t										num_args)
{
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiResumeSessionCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("resume_session_params:[0x%x], num_args:[%d]",
						resume_session_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != resume_session_params)
	{
		g_mock_mhc_global_data.rs_params.num_ev_args =
						resume_session_params->num_ev_args;

		g_mock_mhc_global_data.rs_params.tc_listener =
						resume_session_params->tc_listener;

		for(ev_ct = 0;
			ev_ct < resume_session_params->num_ev_args;
			ev_ct++)
		{
			g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].ret_val =
						resume_session_params->rs_ev_cfg[ev_ct].ret_val;

			g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].event_id =
						resume_session_params->rs_ev_cfg[ev_ct].event_id;

			g_mock_mhc_global_data.rs_params.rs_ev_cfg[ev_ct].delay_in_ms =
						resume_session_params->rs_ev_cfg[ev_ct].delay_in_ms;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, resume_session_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);

}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiDestroySessionCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiDestroySessionCfg(
			MOCK_MHC_API_SESSION_DESTROYSESSION_CFG_PARAMS *destroy_session_params,
			uint16_t										num_args)
{
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiDestroySessionCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("destroy_session_params:[0x%x], num_args:[%d]",
						destroy_session_params, num_args));

	num_args = num_args; /* to avoide PC LINT warning */

	if(NULL != destroy_session_params)
	{
		g_mock_mhc_global_data.ds_params.num_ev_args =
								destroy_session_params->num_ev_args;

		g_mock_mhc_global_data.ds_params.tc_listener =
								destroy_session_params->tc_listener;

		for(ev_ct = 0;
			ev_ct < destroy_session_params->num_ev_args;
			ev_ct++)
		{
			g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].ret_val =
								destroy_session_params->ds_ev_cfg[ev_ct].ret_val;

			g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].event_id =
								destroy_session_params->ds_ev_cfg[ev_ct].event_id;

			g_mock_mhc_global_data.ds_params.ds_ev_cfg[ev_ct].delay_in_ms =
								destroy_session_params->ds_ev_cfg[ev_ct].delay_in_ms;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("invalid param, destroy_session_params == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiOpenModuleByNameCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiOpenModuleByNameCfg(
			MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS *	open_mod_byname_param,
			uint16_t								num_args)
{
	uint16_t			ret_ct = 0;
	uint16_t			ev_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiOpenModuleByNameCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("open_mod_byname_param:[0x%x], num_args:[%d]",
						open_mod_byname_param, num_args));

	num_args = num_args; /* currently not used, to avoide PC LINT warning */

	if(NULL != open_mod_byname_param)
	{
		mock_mhc_status = MOCK_MHC_CopyFileDetailsCfg(
										&(open_mod_byname_param->file_details_cfg),
										&(g_mock_mhc_global_data.ombn_params.file_details_cfg));
		if(MOCK_MHC_STATUS_OK == mock_mhc_status)
		{
			g_mock_mhc_global_data.ombn_params.num_ret_args =
					open_mod_byname_param->num_ret_args;

			g_mock_mhc_global_data.ombn_params.tc_listener =
					open_mod_byname_param->tc_listener;

			for(ret_ct = 0;
				ret_ct < g_mock_mhc_global_data.ombn_params.num_ret_args;
				ret_ct++)
			{
				g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].ret_val =
					open_mod_byname_param->ombn_ret_cfg[ret_ct].ret_val;

				g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].num_ev_args =
					open_mod_byname_param->ombn_ret_cfg[ret_ct].num_ev_args;

				for(ev_ct = 0;
					ev_ct < g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].num_ev_args;
					ev_ct++)
				{
					g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].event_id =
								open_mod_byname_param->ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].event_id;

					g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].delay_in_ms =
								open_mod_byname_param->ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].delay_in_ms;

					g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].payload =
								open_mod_byname_param->ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].payload;

					g_mock_mhc_global_data.ombn_params.ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].payload_length =
								open_mod_byname_param->ombn_ret_cfg[ret_ct].ombn_ev_cfg[ev_ct].payload_length;
				}
			}

			mock_mhc_status = MOCK_MHC_STATUS_OK;
		}
		else
		{
			MOCK_MHC_LOG_ERR(("--ERR-- Error in MOCK_MHC_CopyFileDetails"));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- Invalid parameter, open_mod_byname_param == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_CopyFileDetailsCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_CopyFileDetailsCfg(
							MOCK_MHC_FILE_DETAILS_CFG *src_file_details_cfg,
							MOCK_MHC_FILE_DETAILS_CFG *dst_file_details_cfg)
{
	uint16_t			file_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_CopyFileDetailsCfg"));
	MOCK_MHC_LOG_FN_ENTRY();

	if((NULL != src_file_details_cfg) && (NULL != dst_file_details_cfg))
	{
		dst_file_details_cfg->file_count = src_file_details_cfg->file_count;

		strcpy(	(char *)dst_file_details_cfg->src_storage_path,
				(char *)src_file_details_cfg->src_storage_path);

		for(file_ct = 0;
			file_ct < src_file_details_cfg->file_count;
			file_ct++)
		{
			strcpy(	(char *)dst_file_details_cfg->file_info[file_ct].file_name,
					(char *)src_file_details_cfg->file_info[file_ct].file_name);

			dst_file_details_cfg->file_info[file_ct].file_handle =
							src_file_details_cfg->file_info[file_ct].file_handle;

			dst_file_details_cfg->file_info[file_ct].version =
							src_file_details_cfg->file_info[file_ct].version;

			dst_file_details_cfg->file_info[file_ct].event_id =
							src_file_details_cfg->file_info[file_ct].event_id;

			dst_file_details_cfg->file_info[file_ct].delay_in_ms =
							src_file_details_cfg->file_info[file_ct].delay_in_ms;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- Invalid parameter, src_file_details_cfg:[0x%x], dst_file_details_cfg:[0x%x]",
									src_file_details_cfg, dst_file_details_cfg));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiCloseModuleCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiCloseModuleCfg(
				MOCK_MHC_API_MODULE_CM_PARAMS * close_mod_param,
				uint16_t						num_args)
{
	uint8_t				ret_ct = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiCloseModuleCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("close_mod_param:[0x%x], num_args:[%d]",
						close_mod_param, num_args));

	num_args = num_args; /* to avoide PC Lint warning */

	if(NULL != close_mod_param)
	{
		g_mock_mhc_global_data.cm_params.num_ret_args =
										close_mod_param->num_ret_args;

		g_mock_mhc_global_data.cm_params.event_id =
										close_mod_param->event_id;

		g_mock_mhc_global_data.cm_params.delay_in_ms =
										close_mod_param->delay_in_ms;

		g_mock_mhc_global_data.cm_params.tc_listener =
										close_mod_param->tc_listener;

		for(ret_ct = 0;
			ret_ct < g_mock_mhc_global_data.cm_params.num_ret_args;
			ret_ct++)
		{
			g_mock_mhc_global_data.cm_params.cm_ret_cfg[ret_ct].ret_val =
						close_mod_param->cm_ret_cfg[ret_ct].ret_val;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- Invalid parameter, close_mod_param == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiDeleteModuleCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiDeleteModuleCfg(
				MOCK_MHC_API_MODULE_DM_PARAMS *	delete_mod_param,
				uint16_t						num_args)
{
	uint8_t				ret_ct = 0;
	MOCK_MHC_STATUS 	mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiDeleteModuleCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("delete_mod_param:[0x%x], num_args:[%d]",
						delete_mod_param, num_args));

	num_args = num_args; /* to avoide PC Lint warning */

	if(NULL != delete_mod_param)
	{
		g_mock_mhc_global_data.dm_params.num_ret_args =
										delete_mod_param->num_ret_args;

		g_mock_mhc_global_data.dm_params.event_id =
										delete_mod_param->event_id;

		g_mock_mhc_global_data.dm_params.delay_in_ms =
										delete_mod_param->delay_in_ms;

		g_mock_mhc_global_data.dm_params.tc_listener =
										delete_mod_param->tc_listener;

		for(ret_ct = 0;
			ret_ct < g_mock_mhc_global_data.dm_params.num_ret_args;
			ret_ct++)
		{
			g_mock_mhc_global_data.dm_params.dm_ret_cfg[ret_ct].ret_val =
						delete_mod_param->dm_ret_cfg[ret_ct].ret_val;
		}

		mock_mhc_status = MOCK_MHC_STATUS_OK;
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- Invalid parameter, delete_mod_param == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ApiMonitorModuleCfg
 * Description   :
 *
 *****************************************************************************/
static MOCK_MHC_STATUS MOCK_MHC_ApiMonitorModuleCfg(
			MOCK_MHC_API_MODULE_MM_PARAMS * monitor_mod_param,
			uint16_t						num_args)
{
	uint8_t				ev_ct = 0;
	MOCK_MHC_STATUS 	mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ApiMonitorModuleCfg"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("monitor_mod_param:[0x%x], num_args:[%d]",
						monitor_mod_param, num_args));

	num_args = num_args; /* to avoide PC Lint warning */

	if(NULL != monitor_mod_param)
	{
		g_mock_mhc_global_data.mm_params.num_ev_args =
								monitor_mod_param->num_ev_args;

		g_mock_mhc_global_data.mm_params.num_updates =
								monitor_mod_param->num_updates;

		g_mock_mhc_global_data.mm_params.tc_listener =
								monitor_mod_param->tc_listener;

		/* BB: check below copy func is required or not */
		mock_mhc_status = MOCK_MHC_CopyFileDetailsCfg(
										&(monitor_mod_param->file_details_cfg),
										&(g_mock_mhc_global_data.mm_params.file_details_cfg));
		if(mock_mhc_status == MOCK_MHC_STATUS_OK)
		{
			for(ev_ct = 0;
				ev_ct < g_mock_mhc_global_data.mm_params.num_ev_args;
				ev_ct++)
			{
				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ret_val =
									monitor_mod_param->mm_ev_cfg[ev_ct].ret_val;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_event_id =
										monitor_mod_param->mm_ev_cfg[ev_ct].ver_event_id;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ver_no =
										monitor_mod_param->mm_ev_cfg[ev_ct].ver_no;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].enable_event_id =
									monitor_mod_param->mm_ev_cfg[ev_ct].enable_event_id;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].ombn_event_id =
									monitor_mod_param->mm_ev_cfg[ev_ct].ombn_event_id;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].disable_event_id =
									monitor_mod_param->mm_ev_cfg[ev_ct].disable_event_id;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].delay_in_ms =
									monitor_mod_param->mm_ev_cfg[ev_ct].delay_in_ms;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].payload =
									monitor_mod_param->mm_ev_cfg[ev_ct].payload;

				g_mock_mhc_global_data.mm_params.mm_ev_cfg[ev_ct].payload_length =
									monitor_mod_param->mm_ev_cfg[ev_ct].payload_length;
			}

			mock_mhc_status = MOCK_MHC_STATUS_OK;
		}
		else
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_CopyFileDetailsCfg .. Failed"));
		}
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- Invalid parameter, monitor_mod_param == NULL"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}

