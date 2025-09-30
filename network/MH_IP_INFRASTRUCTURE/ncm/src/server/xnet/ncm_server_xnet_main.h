#ifndef _NCM_SERVER_XNET_MAIN_H_
#define _NCM_SERVER_XNET_MAIN_H_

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

#include <ncm.h>
#include <ncm_types.h>



/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Return true if platform supports V6. */
bool ncm_server_xnet_is_v6_supported(void);

/*! @brief  Return true if platform supports autoconf. */
bool ncm_server_xnet_is_autoconf_supported(void);

/*! @brief  Convert errno */
SYSTEM_STATUS ncm_server_xnet_common_convert_errno(int xerrno);


/*! @brief  Initialize the network helper. */
SYSTEM_STATUS ncm_server_xnet_main_init(
        uint32_t                priority,
        SYSTEMUTIL_CTX_Context  ctx);

/*! @brief  Terminate the network helper. */
SYSTEM_STATUS ncm_server_xnet_main_term(void);


#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_XNET_MAIN_H_ */
