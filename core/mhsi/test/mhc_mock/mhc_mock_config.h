/*****************************************************************************
 * File Name : mhc_mock_config.h
 * Purpose   : Contains config declerations for MHC MOCK
 *
 *****************************************************************************/
#ifndef __INC_MHC_MOCK_CFG__
#define __INC_MHC_MOCK_CFG__

#include "apimhc.h"
#include "mhc_mock_internal.h"


/* Below defines are maintained if any MHC api want to
 * return more then one return status or event to MHSI,
 * currently only one return status is configured by testcase,
 * need to increase the define values on above info */
#define MOCK_MHC_CC_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_DC_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_CS_CFG_ARRAY_SIZE				(5)
#define MOCK_MHC_SS_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_RS_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_DS_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_OMBN_CFG_ARRAY_SIZE			(1)
#define MOCK_MHC_CM_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_DM_CFG_ARRAY_SIZE				(1)
#define MOCK_MHC_MM_CFG_ARRAY_SIZE				(1)

/* application name length */
#define MOCK_MHC_CFG_MAX_APP_NAME_LENGTH		(MHC_API_MAX_APPLICATION_NAME_LENGTH)

/* max num of db files in database folder provided
 * by testcase, need to increase if num files are >40 */
#define MOCK_MHC_NUM_OF_MODULES					(60)

/* max file name length, need to increase as file name length increases */
#define MOCK_MHC_MAX_FILE_PATH_LENGTH			(64)


/* Function pointer to the test case listener. This listener is registered
 * with MHC MOCK config. This listener would post payload for test case */
typedef void (* MOCK_MHC_TC_LISTENER)(void * arg, uint32_t num_args);


/* enum for each MHC api */
typedef enum MOCK_MHC_CFG_ITEM
{
	MOCK_MHC_API_INIT_CFG = 0,					/* 0 */
	MOCK_MHC_API_TERM_CFG,						/* 1 */
	MOCK_MHC_API_CLIENT_CREATECLEINT_CFG,		/* 2 */
	MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG,		/* 3 */
	MOCK_MHC_API_SESSION_CREATESESSION_CFG,		/* 4 */
	MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG,	/* 5 */
	MOCK_MHC_API_SESSION_ASSIGNCONN_CFG,		/* 6 */
	MOCK_MHC_API_SESSION_RESUMESESSION_CFG,		/* 7 */
	MOCK_MHC_API_SESSION_DESTROYSESSION_CFG,	/* 8 */
	MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG,	/* 9 */
	MOCK_MHC_API_MODULE_CLOSEMODULE_CFG,		/* 10 */
	MOCK_MHC_API_MODULE_DELETEMODULE_CFG,		/* 11 */
	MOCK_MHC_API_MODULE_MONITORMODULE_CFG		/* 12 */
}MOCK_MHC_CFG_ITEM;


/* structure declerations for configuring MHC MOCK apis for
 * return_status, event_ids ....  etc */
/* mhc init cfg struct */
typedef struct MOCK_MHC_API_INIT_CFG_PARAMS
{
	MHC_API_STATUS			ret_val;		/* return status */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */
}MOCK_MHC_API_INIT_CFG_PARAMS;


/* mhc term cfg struct */
typedef struct MOCK_MHC_API_TERM_CFG_PARAMS
{
	MHC_API_STATUS			ret_val;		/* return status */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */
}MOCK_MHC_API_TERM_CFG_PARAMS;


/* client - create client cfg struct */
typedef struct MOCK_MHC_API_CLIENT_CREATECLIENT_CFG_PARAMS
{
	uint16_t 				num_ret_args;	/* num times cfg data to be config for return status */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		uint8_t				app_name[MOCK_MHC_CFG_MAX_APP_NAME_LENGTH];	/* app name, TC to cfg */
		uint16_t			num_ev_args;	/* num times cfg info data to be config for events */

		struct
		{
			MHC_API_EVENT	event_id;		/* event id */
			uint32_t		delay_in_ms;	/* delay set to alarm for posting event to client */
			MHC_API_HANDLE	client_handle;	/* client handle */
			void *			payload;		/* payload - currently not used */
			uint16_t		payload_length;	/* payload len - currently not used */
		}cc_ev_cfg[MOCK_MHC_CC_CFG_ARRAY_SIZE];

	}cc_ret_cfg[MOCK_MHC_CC_CFG_ARRAY_SIZE];

}MOCK_MHC_API_CLIENT_CREATECLIENT_CFG_PARAMS;


/* client - destroy client cfg struct */
typedef struct MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG_PARAMS
{
	uint16_t				num_ev_args;	/* num times cfg data to be config for events */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		MHC_API_EVENT		event_id;		/* event id */
		uint32_t			delay_in_ms;	/* delay set to alarm for posting event to client */
	}dc_ev_cfg[MOCK_MHC_DC_CFG_ARRAY_SIZE];

}MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG_PARAMS;


/* session - create session cfg struct */
typedef struct MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS
{
	uint16_t				num_ret_args;	/* num times cfg data to be config for return status */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		uint16_t			num_ev_args;	/* num times cfg data to be config for events */

		struct
		{
			MHC_API_EVENT	event_id;		/* event id */
			uint32_t		delay_in_ms;	/* delay set to alarm for posting event to client */
			MHC_API_HANDLE	session_handle;	/* session handle */
			void *			payload;		/* payload - currently not used */
			uint16_t		payload_length;	/* payload len - currently not used */
		}cs_ev_cfg[MOCK_MHC_CS_CFG_ARRAY_SIZE];

	}cs_ret_cfg[MOCK_MHC_CS_CFG_ARRAY_SIZE];

}MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS;


/* session - suspend session cfg struct */
typedef struct MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS
{
	uint16_t				num_ev_args;	/* num times cfg data to be config for events */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		MHC_API_EVENT		event_id;		/* event id */
		uint32_t			delay_in_ms;	/* delay set to alarm for posting event to client */
	}ss_ev_cfg[MOCK_MHC_SS_CFG_ARRAY_SIZE];

}MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS;


/* session - assign conenction cfg struct */
typedef struct MOCK_MHC_API_SESSION_ASSIGNCONN_CFG_PARAMS
{
	MHC_API_STATUS			ret_val;		/* return status */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */
}MOCK_MHC_API_SESSION_ASSIGNCONN_CFG_PARAMS;


/* session - resume session cfg struct */
typedef struct MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS
{
	uint16_t				num_ev_args;	/* num times cfg data to be config for events */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		uint32_t			event_id;		/* event id */
		uint32_t			delay_in_ms;	/* delay set to alarm for posting event to client */
	}rs_ev_cfg[MOCK_MHC_RS_CFG_ARRAY_SIZE];

}MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS;


/* session - destroy session cfg struct */
typedef struct MOCK_MHC_API_SESSION_DESTROYSESSION_CFG_PARAMS
{
	uint16_t				num_ev_args;	/* num times cfg data to be config for events */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		MHC_API_EVENT		event_id;		/* event id */
		uint32_t			delay_in_ms;	/* delay set to alarm for posting event to client */
	}ds_ev_cfg[MOCK_MHC_DS_CFG_ARRAY_SIZE];

}MOCK_MHC_API_SESSION_DESTROYSESSION_CFG_PARAMS;


/* module - database files location and details */
typedef struct MOCK_MHC_FILE_DETAILS_CFG
{
	uint16_t		file_count;				/* total number of db files in database folder from testcase */
	char            src_storage_path[MOCK_MHC_MAX_FILE_PATH_LENGTH]; /* source storage path from testcase */

	struct
	{
		char        file_name[MOCK_MHC_MAX_FILE_PATH_LENGTH];	/* db module name */
		uint32_t    file_handle;			/* module handle */
		uint32_t    version;				/* module version */
		uint32_t    event_id;				/* event id for each module */
		uint32_t    delay_in_ms;			/* delay set to alarm for each module */
	}file_info[MOCK_MHC_NUM_OF_MODULES];
}MOCK_MHC_FILE_DETAILS_CFG;


/* module - open module by name cfg struct */
typedef struct MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS
{
	uint16_t					num_ret_args;	/* num times cfg data to be config for return status */
	MOCK_MHC_FILE_DETAILS_CFG	file_details_cfg; /* db files details */
	MOCK_MHC_TC_LISTENER		tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
		uint16_t			num_ev_args;	/* num times cfg data to be config for events */

		struct
		{
			MHC_API_EVENT	event_id;		/* event id */
			uint32_t		delay_in_ms;	/* delay set to alarm for posting event to client */
			void *			payload;		/* payload - currently not used */
			uint16_t		payload_length;	/* payload len - currently not used */
		}ombn_ev_cfg[MOCK_MHC_OMBN_CFG_ARRAY_SIZE];

	}ombn_ret_cfg[MOCK_MHC_OMBN_CFG_ARRAY_SIZE];

}MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS;


/* module - close module cfg struct */
typedef struct MOCK_MHC_API_MODULE_CM_PARAMS
{
	uint8_t					num_ret_args;	/* num times cfg data to be config for return status */
	MHC_API_EVENT			event_id;		/* event id */
	uint32_t				delay_in_ms;	/* delay set to alarm for posting event to client */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
	}cm_ret_cfg[MOCK_MHC_CM_CFG_ARRAY_SIZE];

}MOCK_MHC_API_MODULE_CM_PARAMS;


/* module - delate module cfg struct */
typedef struct MOCK_MHC_API_MODULE_DM_PARAMS
{
	uint8_t					num_ret_args;	/* num times cfg data to be config for return status */
	MHC_API_EVENT			event_id;		/* event id */
	uint32_t				delay_in_ms;	/* delay set to alarm for posting event to client */
	MOCK_MHC_TC_LISTENER	tc_listener;	/* test case listener to be called in mhc mock */

	struct
	{
		MHC_API_STATUS		ret_val;		/* return status */
	}dm_ret_cfg[MOCK_MHC_DM_CFG_ARRAY_SIZE];

}MOCK_MHC_API_MODULE_DM_PARAMS;


/* module - monitor module cfg struct */
typedef struct MOCK_MHC_API_MODULE_MM_PARAMS
{
	uint8_t						num_ev_args;	/* num times cfg data to be config for events */
	MOCK_MHC_FILE_DETAILS_CFG	file_details_cfg;	/* db files details */
	MOCK_MHC_TC_LISTENER		tc_listener;	/* test case listener to be called in mhc mock */
    uint8_t                     num_updates;    /* The number of updates that have to be given to MHSI. */
	struct
	{
		MHC_API_STATUS	ret_val;			/* return status */
		MHC_API_EVENT	ver_event_id;		/* version event */
		uint32_t		ver_no;				/* version no configured here should be same as in file_details_cfg */
		MHC_API_EVENT	enable_event_id;	/* monitor enable event */
		MHC_API_EVENT	ombn_event_id;		/* module opened event */
		MHC_API_EVENT	disable_event_id;	/* monitor disable event */
		uint32_t		delay_in_ms;		/* delay set to alarm for posting all 3 events to client */
		void *			payload;			/* payload - currently not used */
		uint16_t		payload_length;		/* payload len - currently not used */
	}mm_ev_cfg[MOCK_MHC_MM_CFG_ARRAY_SIZE];

}MOCK_MHC_API_MODULE_MM_PARAMS;


/* Global struct to copy all cfgs */
typedef struct MOCK_MHC_API_GLOBAL_DATA
{
	MOCK_MHC_API_INIT_CFG_PARAMS					init_params;
	MOCK_MHC_API_TERM_CFG_PARAMS					term_params;
	MOCK_MHC_API_CLIENT_CREATECLIENT_CFG_PARAMS		cc_params;
	MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG_PARAMS	dc_params;
	MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS	cs_params;
	MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS	ss_params;
	MOCK_MHC_API_SESSION_ASSIGNCONN_CFG_PARAMS		ass_conn_ses_params;
	MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS	rs_params;
	MOCK_MHC_API_SESSION_DESTROYSESSION_CFG_PARAMS	ds_params;
	MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS				ombn_params;
	MOCK_MHC_API_MODULE_CM_PARAMS					cm_params;
	MOCK_MHC_API_MODULE_DM_PARAMS					dm_params;
	MOCK_MHC_API_MODULE_MM_PARAMS					mm_params;

}MOCK_MHC_API_GLOBAL_DATA;


/* Copy to configs to global structure MOCK_MHC_API_GLOBAL_DATA */
MOCK_MHC_STATUS MOCK_MHC_ConfigureApis(MOCK_MHC_CFG_ITEM cfg_item, void *args, uint16_t num_args);


#endif /* __INC_MHC_MOCK_CFG__ */


