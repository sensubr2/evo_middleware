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

#ifndef _NCM_SERVER_DIAG_H_
#define _NCM_SERVER_DIAG_H_



#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_DIAG
 * @{
 */


/**************************/
/*        Include         */
/**************************/

//#include <diagctl_svr.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/

#ifndef DIAG_RELEASE
#define NCM_LOG_DIAG_SVR_NOTIFY_IP_ENABLED( )   DIAG_SVR_NOTIFY_IP_ENABLED()    /* Enable IP in DIAG */
#else
#define NCM_LOG_DIAG_SVR_NOTIFY_IP_ENABLED( )
#endif

#if !defined (DIAG_RELEASE) && !defined (NCM_NO_DIAG_NOTIFY_IP_DISABLED)
#define NCM_LOG_DIAG_SVR_NOTIFY_IP_DISABLED( )  DIAG_SVR_NOTIFY_IP_DISABLED()   /* Disable IP in DIAG */
#else
#define NCM_LOG_DIAG_SVR_NOTIFY_IP_DISABLED( )
#endif



/*! @} */ /* NCM_SERVER_DIAG */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_DIAG_H_ */
