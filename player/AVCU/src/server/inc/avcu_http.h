/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_HTTP_H_
#define AVCU_HTTP_H_

#ifdef __cplusplus
extern "C" {
#endif


#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "system_common.h"
#endif


/** @brief Handle to the context */
/* For fixing Warning Type - [[-Wpointer-to-int]] */
typedef uintptr_t  AVCU_HTTP_CONTEXT_HANDLE;
#define AVCU_HTTP_CONTEXT_HANDLE_ILLEGAL         (0xFFFFFFFFU)	/*!< @brief Illegal handle. */

typedef void(*AVCU_HTTP_ERROR_NOTIFY_FUNC) (AVCU_API_CONTEXT_HANDLE avcu_context, SYSTEM_STATUS status, AVCU_BOOL b_direct_notification);

/*
  Stall context can be done in two options
  	1. Cancel download and restart it later
  	2. Stall the http context itself in http layer
  Currently we supporting only the first method, thus we will stall the context only in case
  the server support range request.
*/
#define DOES_SERVER_CAN_BE_STALLED(server_caps)	(server_caps & AVCU_COMMON_HTTP_SERVER_CAPS_RANGE_SUPPORTED)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/**  @brief  Initialize AVCU http module
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_Init(void);

/**  @brief  Register AVCU http error notification function, it will be used for all http contexts
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_RegisterErrorNotifyFunc(AVCU_HTTP_ERROR_NOTIFY_FUNC error_notify_func);

/**  @brief Create http and avformat contexts, and attache avformat context to the http context.
 *  @param[in] url						target url for the context.
 *  @param[in] p_param_bag			param bag storing parameters for opening the context.
 *  @param[in] master_hdl				master avcu  api handle related with this http context.
 *  @param[out] p_handle				pointer to store the created http context
 *  @param[out] pp_avformat_context		pointer to store the created avformat context
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_CreateContext(const char *url, const AVCU_API_PARAM_BAG *p_param_bag, AVCU_API_CONTEXT_HANDLE master_hdl, AVCU_HTTP_CONTEXT_HANDLE *p_handle, AVFormatContext **pp_avformat_context);


/**  @brief Stall http context reading process.
 *  @param[in] handle		context handle for stall.
 *  @param[in] enable		bool indicating to enable/disable stalling.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_StallContext(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_BOOL enable);

/**  @brief Halt http context reading process, and will exitoperation in progress if required.
 *  @param[in] handle		context handle for halt.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_HaltContext(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_BOOL enable);


/**  @brief Destroy http context and avformat context attahced to it.
 *  @param[in] handle		context handle for destroy.
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_DestroyContext(AVCU_HTTP_CONTEXT_HANDLE handle);


/**  @brief retrieve the server capabilities from the http context
 *  @param[in] handle			context handle.
 *  @param[in] p_server_caps	server capabilities pointer to load
 *  @retval #AVCU_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_HTTP_GetServerCaps(AVCU_HTTP_CONTEXT_HANDLE handle, AVCU_COMMON_HTTP_SERVER_CAPS *p_server_caps);

#ifdef __cplusplus
}
#endif

#endif /* AVCU_HTTP_H_ */

