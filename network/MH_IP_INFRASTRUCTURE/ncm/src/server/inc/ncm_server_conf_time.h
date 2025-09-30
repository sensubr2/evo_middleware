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

#ifndef _NCM_SERVER_TIME_H_
#define _NCM_SERVER_TIME_H_



#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_TIME
 * @{
 */


/**************************/
/*        Include         */
/**************************/
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_time.h>
#include <ncm_common.h>

#include <ncm_network_config.h>         /* ncm_server_conf_time_t */


/***************************************************************************
 *          Defines
 ***************************************************************************/


/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/



/***************************************************************************
 *          Functions
 ***************************************************************************/


/*! @brief  Enable or disable the time synchronization. */
SYSTEM_STATUS ncm_server_conf_time_set_enable(
        ncm_server_conf_time_t   ** timeConf,
        bool                        enable);


/*! @brief  Get the enable state of the time synchronization. */
SYSTEM_STATUS ncm_server_conf_time_get_enable(
        const ncm_server_conf_time_t  * timeConf,
        bool                          * enable);


/*! @brief  Set the time servers list. */
SYSTEM_STATUS ncm_server_conf_time_set_servers(
        ncm_server_conf_time_t   ** timeConf,
        const NCM_URL_t             primaryServerURL,
        const NCM_URL_t             secondaryServerURL);


/*! @brief  Get the time servers list. */
SYSTEM_STATUS ncm_server_conf_time_get_servers(
        const ncm_server_conf_time_t  * timeConf,
        NCM_URL_t                       primaryServerURL,
        NCM_URL_t                       secondaryServerURL);


SYSTEM_STATUS ncm_server_conf_time_set_period(
        ncm_server_conf_time_t    * timeConf,
        NCM_Time_t                  period);


SYSTEM_STATUS ncm_server_conf_time_get_period(
        const ncm_server_conf_time_t  * timeConf,
        NCM_Time_t                    * period);


SYSTEM_STATUS ncm_server_conf_time_set_request_timeout(
        ncm_server_conf_time_t    * timeConf,
        NCM_Time_t                  reqTimeout);


SYSTEM_STATUS ncm_server_conf_time_get_request_timeout(
        const ncm_server_conf_time_t  * timeConf,
        NCM_Time_t                    * reqTimeout);


SYSTEM_STATUS ncm_server_conf_time_set_retry_delay(
        ncm_server_conf_time_t    * timeConf,
        NCM_Time_t                  retryDelay);


SYSTEM_STATUS ncm_server_conf_time_get_retry_delay(
        const ncm_server_conf_time_t  * timeConf,
        NCM_Time_t                    * retryDelay);


SYSTEM_STATUS ncm_server_conf_time_server_set_enable(
        ncm_server_conf_time_t    * timeConf,
        bool                        enable);


SYSTEM_STATUS ncm_server_conf_time_server_get_enable(
        const ncm_server_conf_time_t  * timeConf,
        bool                          * enable);


/*! @brief  Apply the new time configuration. */
SYSTEM_STATUS ncm_server_conf_time_apply(
        const ncm_server_conf_time_t  * oldTimeConf,
        const ncm_server_conf_time_t  * newTimeConf);


/*! @brief  Create and init a new time configuration. */
SYSTEM_STATUS ncm_server_conf_time_create(
        ncm_server_conf_time_t       ** timeConf);


/*! @brief  Copy the time configuration. If #destTimeConf is already allocated,
 * its content will just be erased with content of #srcTimeConf.
  */
SYSTEM_STATUS ncm_server_conf_time_copy(
        ncm_server_conf_time_t       ** destTimeConf,
        const ncm_server_conf_time_t  * srcTimeConf);


/*! @brief  Delete the time configuration. */
SYSTEM_STATUS ncm_server_conf_time_delete(
        ncm_server_conf_time_t       ** timeConf);


/*! @} */ /* NCM_SERVER_TIME */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_TIME_H_ */
