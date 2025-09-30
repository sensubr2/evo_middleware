/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_task.c
 *  \brief CMDC On Demand Database Manager module.
 *
 *  Task for the CMDC on-demand manager.
 *  \author Nagarjuna Emani
 *
 */
#ifndef _DBO_CMDC_TASK_H_
#define _DBO_CMDC_TASK_H_

/**
 * typedefs
 */
typedef struct dbo_cmdc_req_response_info_
{
    CMDC_API_Notify_Response_t  response;
    CMDC_API_Error_Response_t   error_info;
}DBO_CMDC_REQ_RESPONSE_INFO;

typedef struct dbo_cmdc_search_req_timeout_
{
    DBO_SEARCH_PLUGIN_INFO      *plugin_info;
    SYSTEMALARM_ALARM_HANDLE    alarm_hndl;
}DBO_CMDC_SEARCH_REQ_TIMEOUT;


/**
 * extern variables
 */
extern CMDC_API_Client_Handle g_dbo_cmdc_client_hndl;
extern SYSTEMITC_API_QUEUE g_dbo_cmdc_queue_handle;


/**
 * function prototypes
 */
/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessCreateSearchRequest
 *  Description   : This function handler will create search request with CMDC by
 *                  making use of provided filter and sort params.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_CMDC_ProcessCreateSearchRequest(void   *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessPerformSearchRequest
 *  Description   : This function handler will perform search request with CMDC by
 *                  making use of provided retrieval parameters.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_CMDC_ProcessPerformSearchRequest(void  *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessDestroySearchRequest
 *  Description   : This function handler will destroy search request and release
 *                  internal resources.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_CMDC_ProcessDestroySearchRequest(void  *handler_param);


extern void DBO_CMDC_ProcessStartAutocompleteRequest(void   *handler_param);
extern void DBO_CMDC_ProcessStopAutocompleteRequest(void   *handler_param);
extern void DBO_CMDC_ProcessDestroyAutocompleteRequest(void   *handler_param);


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateSearchPropertyCollection
 *  Description   : This function will create search property collection handle
 *                  for list of content list properties.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the handle is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create the handle.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CMDC_CreateSearchPropertyCollection(void);

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_CreateGridPropertyCollection
 *  Description   : This function will create grid property collection handle
 *                  for grid list properties.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the handle is created successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to create the handle.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CMDC_CreateGridPropertyCollection(void);

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_RegisterWithCMDC
 *  Description   : This function initializes CMDC-C module and registers DBO
 *                  as one of the client to CMDC-C. DBO module uses the client
 *                  handle given by CMDC-C for further operations(e.g making
 *                  request to CMDC etc).
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to register with CMDC-C
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CMDC_RegisterWithCMDC(void);

/*******************************************************************************
 *
 *  Function Name : CreateDBOCMDCEventQueue
 *  Description   : This function initializes SYSTEM-ITC component and creates
 *                  ITC message queue for interactions with DBO-CMDC Task.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully create ITC message
 *                  queue for DBO-CMDC Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS CreateDBOCMDCEventQueue(void);

/*******************************************************************************
 *
 *  Function Name : DestroyDBOCMDCEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with DBO-CMDC Task, and terminates the ITC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for DBO-CMDC Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DestroyDBOCMDCEventQueue(void);

/*******************************************************************************
 *
 *  Function Name : CreateDBOCMDCTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, and
 *                  creates a thread/task for DBO-CMDC component. Mandatory
 *                  thread parameters like STACKSIZE, PRIORITY are read from
 *                  DBO_CONFIG_FILE. Absence of this config-file(in /NDS/config)
 *                  or absence of mandatory parameters leads to failure.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if DBO-CMDC Task is succesfully created.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS CreateDBOCMDCTask(void);

#endif  /* _DBO_CMDC_TASK_H_ */

