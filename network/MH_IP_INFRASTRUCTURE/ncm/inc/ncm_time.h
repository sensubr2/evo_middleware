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

#include <ncm_types.h>

/*!
 * @addtogroup  NCM_TIME
 * @{
 */

#ifndef _NCM_TIME_H_
#define _NCM_TIME_H_


/*!
 * @brief  Enable or disable the time synchronization.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  enable        Enable flag.
 *
 * @retval #NCM_STATUS_OK                    The time synchronization has been enabled with success.
 * @retval #NCM_STATUS_FAILURE               The time synchronization could not be enabled.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_TIME_SetEnableState( sess, true );
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to enable the time synchronization: %#x", l_status));
 *      }
 *
 *  }
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_TIME_SetEnableState(
          NCM_SESSION_Handle_t      sessionHandle,
          bool                      enable );


/*!
 * @brief  Get the enable state of the time synchronization.
 *
 * @param[in]  sessionHandle    Session Handle.
 * @param[out] enable           True if the time synchronization is enabled. False otherwise..
 *
 * @retval #NCM_STATUS_OK                    The time synchronization has been enabled with success.
 * @retval #NCM_STATUS_FAILURE               Internal error.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      bool          l_enable;
 *
 *      l_status = NCM_TIME_GetEnableState( sess, &l_enable );
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to retrieve the enable state of the time synchronization: %#x", l_status));
 *      }
 *      else
 *      {
 *          NCM_TESTS_LOG_INFO(("Time synchronization enable state: %s", l_enable ? "enabled" : "disabled"));
 *      }
 *  }
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_TIME_GetEnableState(
          NCM_SESSION_Handle_t      sessionHandle,
          bool                    * enable );


/*!
 * @brief  Set the time servers list.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle        Session Handle.
 * @param[in]  primaryServerURL     URL of the primary time server. Can be NULL if not used.
 * @param[in]  secondaryServerURL   URL of the secondary time server. Can be NULL if not used.
 *
 * @retval #NCM_STATUS_OK                    The time synchronization has been enabled with success.
 * @retval #NCM_STATUS_FAILURE               Internal error.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_TIME_SetServers( sess, "pool.ntp.org", NULL );
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to set the time server: %#x", l_status));
 *      }
 *  }
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_TIME_SetServers(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_URL_t           primaryServerURL,
        const NCM_URL_t           secondaryServerURL );


/*!
 * @brief  Get the time servers list.
 *
 * @param[in]  sessionHandle        Session Handle.
 * @param[out] primaryServerURL     URL of the primary time server. NULL if not used.
 * @param[out] secondaryServerURL   URL of the secondary time server. NULL if not used.
 *
 * @retval #NCM_STATUS_OK                    The time synchronization has been enabled with success.
 * @retval #NCM_STATUS_FAILURE               Internal error.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_URL_t     l_primaryServerURL;
        NCM_URL_t     l_secondaryServerURL;
 *
 *      l_status = NCM_TIME_GetServers( sess, l_primaryServerURL, l_secondaryServerURL );
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to get the time servers: %#x", l_status));
 *      }
 *      else
 *      {
 *          NCM_TESTS_LOG_INFO(("The time servers are: %s and %s", l_primaryServerURL, l_secondaryServerURL));
 *      }
 *  }
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_TIME_GetServers(
        NCM_SESSION_Handle_t      sessionHandle,
        NCM_URL_t                 primaryServerURL,
        NCM_URL_t                 secondaryServerURL );


/*! @} */ /* NCM_TIME */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_TIME_H_ */
