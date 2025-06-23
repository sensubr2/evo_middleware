/******************************************************************************
*           Copyright (c) 2014       : CISCO VIDEO TECHNOLOGIES               *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO Ltd.                      *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner (PPM)                               *
*  Task/Module Name    :  PPM Client                                          *
*  File Name           :  ppm_requestor.h                                     *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  PPM requestor module, to execute the internal PPM   *
*                         requests                                            *
******************************************************************************/
#ifndef __PPM_REQUESTOR_H__
#define __PPM_REQUESTOR_H__

/*****************************************************************************
*
* Function Name :   PPM_Requestor_Execute
* Description   :   Method to process internal PPM request,API is async,
*                   request handle will be destroyed in natppm.c, once we get
*                   the response from PPM
* Parameters    :   request_type       - request type for the operation
*                   ppm_request_info   - Associated request params
*                   request_handle     - request handle for the request
*
* Returns       :   PPM_STATUS
*
*****************************************************************************/
PPM_STATUS PPM_REQUESTOR_Execute(_in_ PPM_API_REQUEST_OPERATION_TYPE request_type,
    _in_ PPM_REQUEST_INFO *ppm_request_info, _out_ PPM_API_REQUEST_HANDLE *request_handle);

/*****************************************************************************
*
* Function Name :   PPM_REQUESTOR_Execute_SessionDestroy
* Description   :   Method to destroy session through PPM, API is async,
*                   request handle will be destroyed in natppm.c, once we get
*                   the response from PPM
* Parameters    :   stop_option - Stop option for session destroy
*
* Returns       :   PPM_STATUS
*
*****************************************************************************/
PPM_STATUS PPM_REQUESTOR_Execute_SessionDestroy(PPM_API_SESSION_STOP_OPTION stop_option);

#endif /* __PPM_REQUESTOR_H__ */

