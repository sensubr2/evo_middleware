#ifndef VWSC_CONFIG_H
#define VWSC_CONFIG_H

/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#include <dirent.h>
#include "vwsc_common.h"

EXTERN_C_BEGIN

/** @brief Read the values from memory_configuration and list_configuration sections in vws.cfg. */
SYSTEM_STATUS VWSC_Read_InitialisationValues(void);

/** @brief Read the values from restful_configuration. */
SYSTEM_STATUS VWSC_Read_RestfulConfiguration(void);

/** @brief set server ip address */
SYSTEM_STATUS VWSC_Update_ServerIPAddress(VWSC_SERVER_TYPE server_type,
                                                            char *server_ip);



/** @brief Free internal allocated memory */
void VWSC_Free_ConfigValues(void);

/** -------------------------------------------------------------------------------- **/
/** @brief VWSC Callback called by VWSS, once Network (SPM) provides CMDC and VWS Http Servers URIs (IP+Port)
 *  @param[out] a_VwsUrl   – VWS HTTP URI ip+port {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[out] a_CmdcUrl  – CMDC HTTP URI ip+port {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[out] a_SgwUrl   – SGW SERVER URI ip+port {SIZENULL SIZECONST(UNDEFINED)}
 *  @param[in] userData – user data that was passed at registration
 *  @retval : VWS_STATUS_OK or VWS_STATUS_ERROR
 */
void VWSC_Read_HttpInitialisationValues(char *a_VwsUrl, char *a_CmdcUrl, char *a_SgwUrl, void *userData);


EXTERN_C_END

#endif   /* VWSC_CONFIG_H */

