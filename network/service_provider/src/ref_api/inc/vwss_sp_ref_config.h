/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF LIB
*  Task/Module Name    : SP
*  File Name           : vwss_sp_ref_config.h
*  Author              : vamsi uppu
*  Originated          : 24-10-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF Config module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_CONFIG_H__
#define __VWSS_SP_REF_CONFIG_H__

/******************************************************************************
 *  Function Name : VWSS_SP_REF_Config_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_REF_Config_ProcessRequest(
                                        VWSS_SP_REQUEST_PARAMS *request_params);

#endif /* __VWSS_SP_REF_CONFIG_H__ */

