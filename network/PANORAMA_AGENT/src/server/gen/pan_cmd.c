/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*
	Command execution API implementation
*/

/*****************************************************************************\
  Include files
\*****************************************************************************/

#include "pan_cmd.h"
#include "panmw_common.h"
#include "pan_common.h"

#include "panmw.h"
#include "pan_utils.h"
#include "pan_mt.h"

#include <string.h>

/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define MAX_CMD_LENGTH			(64U)		/* max cmd length. for KDG the max is 64 */

#define MAX_CMD_KEY_LENGTH		(50U)		/* max key length. for KDG the max is 32 */

#define MAX_CMDS_EXEC			(10U)		/* max concurrent commands execution */

#define MAX_CMDS_RESULTS		(1U)		/* max commands results stored for Get purpose.
										  For now, in KDG,  "speed test" is the only command */

#define MAX_CMD_PARAMS			(16U)		/* max number of parameters per cmd to exceute. for KDG the max is 16 */


/* commnad info */
typedef struct CMD_INFO_TAG {
	PANMW_REQ_H			reqH; /* request handle against the MW */
	char			cmd[MAX_CMD_LENGTH+1U];
	char			cmd_key[MAX_CMD_KEY_LENGTH];
	PANMW_CMD_ARG 		*argv;
	uint32_t			argc;
	bool			notify_complete;
	PAN_CMD_CB			notify_cb;
} CMD_INFO;

/* struct for context switch when MW calls PANMW_M2P_Cmd_Response or PAN_CMD_Failure_Response */
typedef struct CND_RESPONSE_TAG {
	PANMW_REQ_H	reqH;
	bool is_ok_response;
	char ok_result[PAN_CMD_MAX_RESULT_LENGTH];
	PANMW_STAT status;
} CMD_RESPONSE;


/* commnad execution results, saved to enable Get requests.  */
typedef struct CMDS_RESULTS_TAG {
	char				cmd[MAX_CMD_LENGTH+1U];
	bool				is_ok_response;
	char				ok_result[PAN_CMD_MAX_RESULT_LENGTH];
} CMDS_RESULTS;
/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

#ifdef PAN_LEGACY_RPC
static SYSTEM_STATUS FindEmptyCmdEntry(uint32_t *p_empty_cmd_idx);
static void InitCmdInfoEntry (CMD_INFO *p_cmd_info);
static void AddCmdInfoEntry (CMD_INFO cmd_info, uint32_t idx);
static SYSTEM_STATUS RemoveCmdInfoEntry (PANMW_REQ_H reqH);
static void InitCmdList (void);
static CMD_INFO* GetCmdInfoFromReqH (PANMW_REQ_H reqH);
static SYSTEM_STATUS BuildParamsList(const char * cmd_data, uint32_t *pArgc, PANMW_CMD_ARG *pArgv[]);
static void HandleMwResponse(void *data);
#endif

/******************************************************************************\
  \Variables
\******************************************************************************/
CMD_INFO cmd_list[MAX_CMDS_EXEC];
CMDS_RESULTS cmd_results[MAX_CMDS_RESULTS];

/******************************************************************************\
  \Functions bodies
\******************************************************************************/
/************************************************************************/
/* PANMW Public														 */
/************************************************************************/

#ifdef PAN_LEGACY_RPC
void PANMW_M2P_Cmd_Response(PANMW_REQ_H reqH, const char* result)
{
	CMD_RESPONSE res;

	PANOS_DECLARE_FUNCTION("PANMW_M2P_Cmd_Response");

	E_CND(g_init_flag);

	PANOS_LOG_INFO("response for reqH=0x%x. result=%s", reqH, result);

	/* pass response to rpa after context switch */
	memset(&res, 0, sizeof(res));
	res.reqH = reqH;
	res.is_ok_response = true;
	if(result)
	{
		strncpy(res.ok_result, result, PAN_CMD_MAX_RESULT_LENGTH-1U);
	}
	res.status = PANMW_STAT_OK;

	(void)PAN_MT_CallByVal (HandleMwResponse, &res, sizeof(res));
E_EXIT:
	return;
}

/************************************************************************/
/* PAN_CMD Public														 */
/************************************************************************/

#endif
/*===========================================================================*/
SYSTEM_STATUS PAN_CMD_Init(void)
{
	PANOS_DECLARE_FUNCTION("PAN_CMD_Init");

#ifdef PAN_LEGACY_RPC
	InitCmdList();
#endif

	return PAN_STATUS_OK;
}

/*===========================================================================*/
void PAN_CMD_Term(void)
{
	PANOS_DECLARE_FUNCTION("PAN_CMD_Term");
}

#ifdef PAN_LEGACY_RPC
/*===========================================================================*/
SYSTEM_STATUS PAN_CMD_Exec(const char * cmd,
						   const char * cmd_data,
						   const char* cmd_key,
						   bool notify_complete,
						   PAN_CMD_CB noify_cb)

{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANMW_REQ_H reqH = 0U;
	CMD_INFO cmd_entry;
	uint32_t empty_cmd_idx = 0;
	PANMW_STAT mw_stat;

	PANOS_DECLARE_FUNCTION("PAN_CMD_Exec");

	E_CND (strlen(cmd)		< MAX_CMD_LENGTH);
	E_CND (strlen(cmd_key)	< MAX_CMD_KEY_LENGTH);

	stat = FindEmptyCmdEntry (&empty_cmd_idx);
	E_AB(stat);

	/* generate request handle */
	reqH = PAN_UTIL_GenerateReqH (MODULE_PAN_CMD);
	E_CND (reqH != PANMW_REQ_H_ILLEGAL);
	PANOS_LOG_INFO("cmd=%s, cmd_key=%s, cmd_data=%s, notify_complete=%d, reqH=0x%x",
							cmd, cmd_key, cmd_data, notify_complete, reqH);

	/* parse cmd_data and build the params array */
	stat = BuildParamsList(cmd_data, &cmd_entry.argc, &cmd_entry.argv);
	E_AB(stat);

	/* save request in cmds array */
	cmd_entry.reqH = reqH;
	strncpy_safe(cmd_entry.cmd, cmd, MAX_CMD_LENGTH);
	strncpy_safe(cmd_entry.cmd_key, cmd_key, MAX_CMD_KEY_LENGTH);
	cmd_entry.notify_complete = notify_complete;
	cmd_entry.notify_cb = noify_cb;
	AddCmdInfoEntry (cmd_entry, empty_cmd_idx);

	/* call the MW to exceute the command */
	mw_stat = PANMW_P2M_Cmd(reqH, cmd, cmd_entry.argv, cmd_entry.argc);
	if (mw_stat == PANMW_STAT_INVALID_ARGUMENTS)
	{
		PANOS_LOG_INFO("MW returned PANMW_STAT_INVALID_ARGUMENTS");
		stat = PAN_STATUS_INVALID_ARGUMENTS;

		/* free cmd */
		(void) RemoveCmdInfoEntry (reqH);
	}
	else {
		stat = PAN_STATUS_OK;
	}

E_EXIT:

	PANOS_LOG_INFO("ended. stat=0x%x", stat);

	return stat;
}

/*===========================================================================*/
void PAN_CMD_Failure_Response (PANMW_REQ_H reqH, PANMW_STAT status)
{
	CMD_RESPONSE res;

	PANOS_DECLARE_FUNCTION("PAN_CMD_Failure_Response");

	PANOS_LOG_INFO("response for reqH=0x%x. status=%d", reqH, status);

	/* pass response to rpa after context switch */
	memset(&res, 0, sizeof(res));
	res.reqH = reqH;
	res.is_ok_response = false;
	res.ok_result[0]='\0';
	res.status = status;

	(void)PAN_MT_CallByVal (HandleMwResponse, &res, sizeof(res));
}

/************************************************************************/
/* Private functions													   */
/************************************************************************/

/*===========================================================================*/
static SYSTEM_STATUS FindEmptyCmdEntry(uint32_t *p_empty_cmd_idx)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	uint32_t i;
	
	PANOS_DECLARE_FUNCTION("FindEmptyCmdEntry");

	for(i=0U; i<MAX_CMDS_EXEC; i++)
	{
		if(cmd_list[i].reqH == PANMW_REQ_H_ILLEGAL)
		{
			stat = PAN_STATUS_OK;
			*p_empty_cmd_idx = i;
			break;
		}
	}

	if(i == MAX_CMDS_EXEC)
	{
		PANOS_LOG_ERROR("Number of opened cmds has reached it's top value (%d).", MAX_CMDS_EXEC);
	}

	return stat;
}

/*===========================================================================*/
static void InitCmdInfoEntry (CMD_INFO *p_cmd_info)
{
	uint32_t i;

	p_cmd_info->reqH = PANMW_REQ_H_ILLEGAL;
	
	for(i=0U; i<p_cmd_info->argc; i++)
	{
		PANOS_VZFree(p_cmd_info->argv[i].name);
		PANOS_VZFree(p_cmd_info->argv[i].value);
	}
	p_cmd_info->argc = 0U;
	p_cmd_info->notify_complete = false;
	p_cmd_info->notify_cb = NULL;
}


/*===========================================================================*/
static void AddCmdInfoEntry (CMD_INFO cmd_info, uint32_t idx)
{
	cmd_list[idx] = cmd_info;
}

/*===========================================================================*/
static SYSTEM_STATUS RemoveCmdInfoEntry (PANMW_REQ_H reqH)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	uint32_t i;
	
	PANOS_DECLARE_FUNCTION("RemoveCmdInfoEntry");

	for(i=0U; i<MAX_CMDS_EXEC; i++)
	{
		if(cmd_list[i].reqH == reqH)
		{
			InitCmdInfoEntry (&cmd_list[i]);
			stat = PAN_STATUS_OK;
			break;
		}
	}
	if (i == MAX_CMDS_EXEC)
	{
		PANOS_LOG_WARN("reqH: %d, not found", reqH);
	}
	return stat;
}


/*===========================================================================*/
static void InitCmdList (void)
{
	uint32_t i;
	
	for(i=0U; i<MAX_CMDS_EXEC; i++)
	{
	cmd_list[i].reqH = PANMW_REQ_H_ILLEGAL;
	cmd_list[i].argv = NULL;
	cmd_list[i].argc = 0U;
	cmd_list[i].notify_complete = false;
	cmd_list[i].notify_cb = NULL;
	}
}


/*===========================================================================*/
static CMD_INFO* GetCmdInfoFromReqH (PANMW_REQ_H reqH)
{
	uint32_t i;
	
	PANOS_DECLARE_FUNCTION("GetCmdInfoFromReqH");

	for(i=0U; i<MAX_CMDS_EXEC;i++)
	{
		if(cmd_list[i].reqH == reqH) {
			return (&cmd_list[i]);
		}
	}

	PANOS_LOG_WARN("reqH: %d, not found", reqH);
	return NULL;
}

/*===========================================================================*/
static void HandleMwResponse(void *data)
{
	const CMD_RESPONSE *p_res = (const CMD_RESPONSE *)data;
	CMD_INFO *p_cmd_info;
	CMDS_RESULTS *p_cmd_result;

	PANOS_DECLARE_FUNCTION("HandleMwResponse");

	/* find request handle in cmd list */
	p_cmd_info =  GetCmdInfoFromReqH (p_res->reqH);
	PANOS_LOG_ASSERT (p_cmd_info != NULL);
	
	if (p_cmd_info != NULL)
	{
		/* pass response to rpa */
		if ((p_cmd_info->notify_complete) &&
			(p_cmd_info->notify_cb != NULL))
		{
			if (p_res->is_ok_response == true)
			{
				p_cmd_info->notify_cb (p_cmd_info->cmd_key, PAN_STATUS_OK);

			}
			else
			{
				p_cmd_info->notify_cb (p_cmd_info->cmd_key, PAN_STATUS_FAILURE);
			}

		}

		/* save cmd result for later Get requests */
		p_cmd_result = &cmd_results[0]; 		/* we assume we have only one command, and don't try to add/locate it */
		strncpy_safe(p_cmd_result->cmd, p_cmd_info->cmd, MAX_CMD_LENGTH);
		strncpy_safe(p_cmd_result->ok_result, p_res->ok_result, PAN_CMD_MAX_RESULT_LENGTH);
		p_cmd_result->is_ok_response = p_res->is_ok_response;

		/* free cmd entry */
		InitCmdInfoEntry (p_cmd_info);
	}
	PANOS_LOG_INFO("reqH: 0x%x, ended", p_res->reqH);
}


/*===========================================================================*/
static SYSTEM_STATUS BuildParamsList (const char * cmd_data_original, uint32_t *pArgc, PANMW_CMD_ARG *pArgv[])
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	char name_sep[] = "Name=";			/* seperating charaters between data parameters */
	char value_sep[]= "Value=";			/* seperating charaters between data parameters */
	char data_sep[] = " ";
	char *token;
	PANMW_CMD_ARG temp_params[MAX_CMD_PARAMS];  /* we assume max number of parameters. If we want to avoid this assumption
							 Two passes should be made. first for counting number off parameter, and
							 second for allocating them.*/
	unsigned int idx=0U, i;
	char *name_ptr;								/* pointer to Name=*/
	char *value_ptr;							/* pointer to Value=*/
	char *name_content;						/* pointer to name_val in  Name=name_val */
	char *value_content;						/* pointer to value_val in Value=value_val */
	char *cmd_data = NULL;
	
	PANOS_DECLARE_FUNCTION("BuildParamsList");

	/* init temp_params array */
	for (i =0U; i < MAX_CMD_PARAMS; i ++)
	{
	temp_params[i].name  = NULL;
	temp_params[i].value = NULL;
	}

	/*
	  Parse cmd_data and build the params array
	  The format of cmd_data is expected to be of the form:
	  Name=a Value=1 Name=b Value=2 Name=c Value=3
	*/

	*pArgc = 0U;
	if (cmd_data_original[0] != '\0')
	{
		/* copy original cmd_data, since it is goint to be changed by strtok */
		cmd_data = PANOS_StrDup(cmd_data_original);
		E_CND (cmd_data != NULL);
		
		token = (char*)strtok(cmd_data, data_sep);
		
		while (token != NULL)
		{
			idx++;

			PANOS_LOG_INFO("token: %s", token);
			
			/* token is of format Name=a */
			name_ptr = strstr(token, name_sep);
			E_AB_SET(name_ptr != NULL, stat, PAN_STATUS_FAILURE);
			name_content = name_ptr + strlen(name_sep); /* go to end of Name=*/
			
			PANOS_LOG_INFO("name_ptr= [%s] name_content= [%s]", name_ptr, name_content);
		
			temp_params[idx-1U].name = PANOS_StrDup(name_content);
			E_CND (temp_params[idx-1U].name != NULL);
		
			/* look for param-token in format of Value=a */
			token = (char*)strtok(NULL, data_sep);
			if (token != NULL)
			{
				PANOS_LOG_INFO("token: %s", token);
		
				value_ptr = strstr(token, value_sep);
				E_AB_SET(value_ptr != NULL, stat, PAN_STATUS_FAILURE);
				value_content = value_ptr + strlen(value_sep); /* go to end of Value=*/
		
				PANOS_LOG_INFO("value_ptr= [%s],value_content= [%s]", value_ptr, value_content);
		
				temp_params[idx-1U].value = PANOS_StrDup(value_content);
				E_CND (temp_params[idx-1U].value != NULL);
		
				token = (char*)strtok(NULL, data_sep);
			}
			else
			{
				PANOS_LOG_FATAL("name=%s without value", temp_params[idx-1U].name);
				stat = PAN_STATUS_FAILURE;
				E_GO;
			}
		} /* while */
	} /* if cmd_data_original[0] != '\0' */
	
	/* copy data */
	if (idx > 0U)
	{
		*pArgv = (PANMW_CMD_ARG *)PANOS_Alloc(sizeof(PANMW_CMD_ARG) * idx);
		E_CND (*pArgv != NULL);
	
	PANOS_LOG_INFO("argc=%u", idx);
	
	*pArgc = idx;
	for ( i = 0U ; i < idx ; i++)
	{
		(*pArgv)[i].name  = temp_params[i].name;
		(*pArgv)[i].value = temp_params[i].value;
		PANOS_LOG_INFO("%d] name=%s, value=%s", i, (*pArgv)[i].name, (*pArgv)[i].value);
		}
	}

E_EXIT:
	PANOS_VZFree(cmd_data);
	/* cleanup in case of error */
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		for (i=0U; i< idx; i++)
		{
			PANOS_VZFree(temp_params[i].name);
			PANOS_VZFree(temp_params[i].value);
		}
	}
	return stat;
}
#endif

