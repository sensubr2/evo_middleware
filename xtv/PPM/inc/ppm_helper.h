/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_helper.h
 *       Author       : Shrinivas Kamath M,
 *       Created      : 07/14/2014 02:13:11 PM
 *       Originated   :
 *       Description  : PPM helper to create and exectre simple PPM requests in
 *                      caller context.
 *
 ******************************************************************************/
#ifndef __PPM_HELPER_H__
#define __PPM_HELPER_H__

typedef struct {
    PPM_API_CLIENT_HANDLE                   client_handle;          /* request handle */
    PPM_API_REQUEST_OPERATION_TYPE          operation_type;         /* operation type */
    PPM_API_PARAMETER                      *ppm_params;             /* request param as array */
    uint32_t                                count;                  /* number of params (array size) */
    PPM_API_EXECUTION_RESPONSE_LISTENER     response_clbk;          /* response callback */
    PPM_API_USER_TAG                        tag;                    /* cookie verify at response */
    PPM_API_MULTI_REQUEST_PARAMS            *multi_request_params;
    uint32_t                                request_count;
} PPM_HELPER_PARAMS;

/* @brief : PPM helper to create and exectre simple PPM requests in caller context */
PPM_API_STATUS PPM_HELPER_Execute(PPM_HELPER_PARAMS            *ppm_helper_params,
                                  PPM_API_REQUEST_HANDLE       *request_handle);

#endif /* __PPM_HELPER_H__ */
