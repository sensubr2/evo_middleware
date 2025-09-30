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

#ifndef _NCM_SERVER_XMOCA_H_
#define _NCM_SERVER_XMOCA_H_



#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_XMOCA
 * @{
 */


/**************************/
/*        Include         */
/**************************/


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

/*! @brief  Initialize the MoCA capabilities of the interface when possible. */
SYSTEM_STATUS ncm_server_xmoca_interface_init(
        ncm_server_interface_status * interface);

/*! @brief  Uninitialize the MoCA capabilities of the interface. */
SYSTEM_STATUS ncm_server_xmoca_interface_uninit(
        ncm_server_interface_status * interface);

/*! @brief  Initialize the MoCA helper. */
SYSTEM_STATUS ncm_server_xmoca_main_init(
        SYSTEMUTIL_CTX_Context  ctx);

/*! @brief  Terminate the MoCA helper. */
SYSTEM_STATUS ncm_server_xmoca_main_term(void);


/*! @} */ /* NCM_SERVER_XMOCA */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_XMOCA_H_ */
