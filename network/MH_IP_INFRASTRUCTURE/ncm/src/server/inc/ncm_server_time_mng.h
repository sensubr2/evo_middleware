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

#ifndef _NCM_SERVER_TIME_MNG_H_
#define _NCM_SERVER_TIME_MNG_H_



#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_TIME_MNG
 * @{
 */


/**************************/
/*        Include         */
/**************************/

#include <ncm_common.h>
#include <ncm_server_conf_time.h>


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


/*! @brief  Set the Time Manager configuration. */
SYSTEM_STATUS ncm_server_time_mng_set_config(const ncm_server_conf_time_t * config);


/*! @brief  Return a pointer to the Time Manager configuration.
 * This config cannot be modified. */
const ncm_server_conf_time_t * ncm_server_time_mng_get_config_instance(void);


/*! @brief  Get a copy of the Time Manager configuration. */
SYSTEM_STATUS ncm_server_time_mng_get_config(ncm_server_conf_time_t ** config);


/*! @brief  Initialize the Time Manager. */
SYSTEM_STATUS ncm_server_time_mng_init(void);


/*! @brief  Terminate the Time Manager. */
SYSTEM_STATUS ncm_server_time_mng_term(void);


/*! @brief  Reset the default Time configuration as in ncm_default_factory.cfg. */
SYSTEM_STATUS ncm_server_time_mng_reset_default_config(void);


/*! @} */ /* NCM_SERVER_TIME_MNG */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_TIME_MNG_H_ */
