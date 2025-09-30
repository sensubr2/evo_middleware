/*****************************************************************************
*  Copyright (c) 2015  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DBO_PPS
*  File Name         : dbo_pps_task.h
*  Author            : Dilip K
*  Originated        :
*
*  Description       : Task for the PPS on-demand manager
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef _DBO_PPS_TASK_H_
#define _DBO_PPS_TASK_H_

/**
 * typedefs
 */
/*This structure contains alarm handle corresponding to PPS plugin session*/
typedef struct dbo_pps_search_req_timeout_
{
    DBO_SEARCH_PLUGIN_INFO      *plugin_info;
    SYSTEMALARM_ALARM_HANDLE    alarm_hndl;
}DBO_PPS_SEARCH_REQ_TIMEOUT;

/*This structure contains info corresponding to PPSC response*/
typedef struct dbo_pps_req_response_info_
{
    PPSC_API_REQUEST_HANDLE  request_handle;
    PPSC_API_STATUS          status;
    PPSC_TAG                 user_data;
    PPSC_API_REQUEST_TYPE    request_type;
    union
    {
        PPSC_API_ERROR_INFO         error_info;
        PPSC_API_JSON_RESPONSE      json_resp;
    } info;
}DBO_PPS_REQ_RESPONSE_INFO;

/*Structure contains PPS plugin info corresponding to PPSC request handle*/
typedef struct dbo_pps_plugin_info_
{
    PPSC_API_REQUEST_HANDLE             request_handle;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info;
}DBO_PPS_PLUGIN_INFO;

/**
 * extern variables
 */
extern SYSTEMITC_API_QUEUE g_dbo_pps_queue_handle;

/**
 * function prototypes
 */
/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessCreateSearchRequest
 *  Description   : This function handler will create search request with PPS by
 *                  making use of provided filter and sort params.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_PPS_ProcessCreateSearchRequest(void   *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessPerformSearchRequest
 *  Description   : This function handler will perform search request with PPS by
 *                  making use of provided retrieval parameters.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_PPS_ProcessPerformSearchRequest(void  *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessDestroySearchRequest
 *  Description   : This function handler will destroy search request and release
 *                  internal resources.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_PPS_ProcessDestroySearchRequest(void  *handler_param);

/*******************************************************************************
 *
 *  Function Name : CreateDBOPPSEventQueue
 *  Description   : This function initializes SYSTEM-ITC component and creates
 *                  ITC message queue for interactions with DBO-PPS Task.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully create ITC message
 *                  queue for DBO-PPS Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS CreateDBOPPSEventQueue(void);

/*******************************************************************************
 *
 *  Function Name : DestroyDBOPPSEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with DBO-PPS Task, and terminates the ITC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for DBO-PPS Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DestroyDBOPPSEventQueue(void);

/*******************************************************************************
 *
 *  Function Name : CreateDBOPPSTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, and
 *                  creates a thread/task for DBO-PPS component. Mandatory
 *                  thread parameters like STACKSIZE, PRIORITY are read from
 *                  DBO_CONFIG_FILE. Absence of this config-file(in /NDS/config)
 *                  or absence of mandatory parameters leads to failure.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if DBO-PPS Task is succesfully created.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS CreateDBOPPSTask(void);

#endif  /* _DBO_PPS_TASK_H_ */

