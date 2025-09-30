#ifndef _NCM_SERVER_NTP_H_
#define _NCM_SERVER_NTP_H_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
*/


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/
#include <ncm_types.h>



/***************************************************************************
 *          Structures
 ***************************************************************************/

/*!
 * @brief  Initialization parameters for NTP module.
 */
typedef struct
{
    bool        isEnabled;          /*<! @brief  True if the time synchronization is enabled. False otherwise. */
    NCM_URL_t   primaryServerURL;   /*<! @brief  URL of the primary time server. Set to zero if not used. */
    NCM_URL_t   secondaryServerURL; /*<! @brief  URL of the secondary time server. Set to zero if not used.*/
    NCM_Time_t  period;             /*<! @brief  Synchronization period in seconds. */
    NCM_Time_t  reqTimeout;         /*<! @brief  Timeout for a synchronization request in seconds. */
    NCM_Time_t  retryDelay;         /*<! @brief  Delay in seconds before retrying synchronization in case of failure. */

} ncm_server_ntp_params_t;



/***************************************************************************
 *          Functions
 ***************************************************************************/

/*!
 * @brief  Initialize the NTP module with given parameters.
 */
SYSTEM_STATUS ncm_server_ntp_init(const ncm_server_ntp_params_t * params);

/*!
 * @brief  Terminate the NTP module.
 */
SYSTEM_STATUS ncm_server_ntp_term(void);


/*! @brief  Starts NTP server. */
SYSTEM_STATUS ncm_server_ntp_server_init(void);


/*! @brief  Stops NTP server. */
SYSTEM_STATUS ncm_server_ntp_server_term(void);


#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_NTP_H_ */
