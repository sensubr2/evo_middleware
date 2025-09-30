/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : dupmc_http.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
typedef enum
{
    DUPM_HTTP_REQUEST_METHOD_UNDEF,
    DUPM_HTTP_REQUEST_METHOD_GET,
    DUPM_HTTP_REQUEST_METHOD_POST,
    DUPM_HTTP_REQUEST_METHOD_LAST_VALUE
}DUPM_HTTP_REQUEST_METHOD;

STATUS DUPMC_SendHTTPRequest(DUPM_API_PROPERTY prop,DUPM_API_HANDLE request_handle);

SYSTEM_STATUS DUPM_InitialiseHTTP(void);

STATUS DUPMC_CreateProvRequestURL(void);

STATUS DUPMC_CreateGetEnabledServicesURL(void);

STATUS DUPMC_HTTPDataReceived(PL_DUPM_TASK_MSG *msg);

STATUS DUPMC_HTTPAsyncCallback(PL_DUPM_TASK_MSG *msg);

BOOLEAN DUPMC_IsValidSecurityMode(ULONG mode);

