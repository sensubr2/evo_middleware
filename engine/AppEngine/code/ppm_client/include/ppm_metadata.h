/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner                                     *
*  Task/Module Name    :  Meatadata part for PPM Module                       *
*  File Name           :  ppm_metadata.h                                      *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with fetching metadata from       *
*                      :  AppEngine.                                          *
******************************************************************************/

#ifndef _PPM_METADATA_H_
#define _PPM_METADATA_H_

/*****************************************************************************
*
* Function Name :   PPM_METADATA_SetRequestMetadata
* Description   :   Set required metadata required to execute request.
*
* Parameters    :   req_handle - Request handle (referance) for PPM request.
*                   req_info   - Request params set by application.
*
* Returns       :   STATUS
*
*****************************************************************************/
PPM_STATUS PPM_METADATA_SetRequestMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_REQUEST_INFO *req_info);

#endif /* _PPM_METADATA_H_ */
