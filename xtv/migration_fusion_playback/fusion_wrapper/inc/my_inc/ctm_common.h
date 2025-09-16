/*****************************************************************************\
Copyright (c) NDS Limited 2007

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Type definition which are common to all CTM APIs
\*****************************************************************************/

#ifndef __CTM_TYPES_H__
#define __CTM_TYPES_H__

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xtv1_037.h" /* ImpExp uses XPROGRAM_ID */
#include "xtvser_common.h" /* ImpExp uses XMSG */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* TEMP */
#define _CTM_FT_MODULE (1234)

/** @brief CTM could not allocate an object for the request */
#define CTM_ERR_CANT_ALLOCATE		X_ERR_CREATE(_CTM_FT_MODULE,XSTATUS_OVER_SIZE,"")
/** @brief Feature not implemented */
#define CTM_ERR_NOT_IMPLEMENTED		X_ERR_CREATE(_CTM_FT_MODULE,XSTATUS_NOT_SUPPORTED,"")
/** @brief Illegal handle used as a parameter */
#define CTM_ERR_INVALID_HANDLE		X_ERR_CREATE(_CTM_FT_MODULE,XSTATUS_INVALID_HANDLE,"")
/** @brief Invalid values given to function parameter, which breaks some condition */
#define CTM_ERR_INVALID_PARAMS		X_ERR_CREATE(_CTM_FT_MODULE,XSTATUS_INVALID_PARAMS,"")
/** @brief CTM cannot perform the operation because transfer is not currently running */
#define CTM_ERR_TRANSFER_NOT_RUNNING	X_ERR_CREATE(_CTM_FT_MODULE,XSTATUS_IS_CLOSED,"")

/** @brief Handle to a session with the CTM */
typedef XULONG CTM_SESSION_HANDLE;
/** @brief Illegal CTM session handle */
#define CTM_SESSION_HANDLE_ILLEGAL			(0xFFFFFFFF)

/** @brief Handle to a content transfer (metadata or stream) */
typedef XULONG CTM_TRANSFER_HANDLE;
/** @brief Illegal content transfer handle */
#define CTM_TRANSFER_HANDLE_ILLEGAL		(0xFFFFFFFF)
/**
*  @brief Types of content that can be transferred via the CTM
*/
typedef enum _CTM_CONTENT_TYPE {
	E_CTM_CONTENT_TYPE_UNDEF = 0,

	/** @brief Content metadata */
	E_CTM_CONTENT_TYPE_METADATA,

	/** @brief Content stream */
	E_CTM_CONTENT_TYPE_STREAM,

	E_CTM_CONTENT_TYPE_LAST
} CTM_CONTENT_TYPE;

/*===========================================================================*/
/**
	@brief Retrieves transfer handles for given session and type

	@param[in] session Handle to the CTM session object
	@param[in] type Type of content whose transfer is searched
	@param[out] pTransfer_array Array of found transfer handles.
	@param[in] transfer_array_size Size allocated by caller.
	@param[out] pActual_transfer_num Number of retrieved transfers.
	@return XSTATUS_OK If download can be started.
	@return CTM_ERR_INVALID_HANDLE In case the session handle is invalid.
	@return Other XSTATUS values if an error occurred.
*/
    XSTATUS CTM_SessionFindTransferByType(CTM_SESSION_HANDLE session, CTM_CONTENT_TYPE type, CTM_TRANSFER_HANDLE *pTransfer_array,
											int transfer_array_size, int *pActual_transfer_num);
/*===========================================================================*/



#ifdef __cplusplus
}
#endif

#endif /* __CTM_TYPES_H__ */

