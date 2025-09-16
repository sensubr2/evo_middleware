/*
    Copyright (c) NDS Limited 2009
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_PBAG_H
#define MSM_PBAG_H
#include "mcm_common.h"
#include "systemstring.h"

/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_PBAG
 *   @{
 *      This Interface allows clients of Media Streaming Management (MSM) to manage 
 *      the parameter bag. Note there is also MSM_PARAM_BAG which is something else.
******************************************************************************/
/** @brief type of MSM_PBAG handles */
typedef unsigned long MSM_PBAG;

/** @brief different typees of the PBAG */
typedef enum _MSM_PBAG_TYPE {
	MSM_PBAG_TYPE_UNDEF,
	MSM_PBAG_TYPE_HTTP_RESPONSE_APP_INFO,
	MSM_PBAG_TYPE_HSS_PROXY_INFO,
	MSM_PBAG_TYPE_LAST
} MSM_PBAG_TYPE;

/** @brief MSM_PBAG structure */
typedef struct _MSM_PBAG_STRUCT
{
	MSM_PBAG_TYPE type;
	union {
		SYSTEMSTRING_Handle s_handle;
	}data;
	bool used;
} MSM_PBAG_STRUCT;

/*===========================================================================*/
/**  @brief Create new bag
 *
 *  @param[out] p_pbag - pointer to newly created bag
 *  @param[in] type - the requested type of the new bag
 *  @param[in] mso_status - State transition status, usually
 *             MCM_MEDIASTATUS_UPDATE_OK indicating that the status has
 *             changed, otherwise an error.
 *  @param[in] mso_handle - the handle to the Media Status Object.
 *
 *  @retval #MSM_STATUS_OK upon successful completion.
 *  @retval #MSM_STATUS_ERROR on any error.
 */
SYSTEM_STATUS MSM_PBAG_Create(MSM_PBAG *p_pbag, MSM_PBAG_TYPE type);
/*===========================================================================*/
/**  @brief Set the CDS Id (to be used as App Info)
 *
 *  @param[in] pbag - the handle of the bag to update
 *  @param[in] cds_id - the Content Delivery Service Id to store in the bag
 *  @retval #MSM_STATUS_OK upon successful completion.
 *  @retval #MSM_STATUS_ERROR on any error.
 */
SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoCdsId(MSM_PBAG pbag, SYSTEMSTRING_Handle cds_id); /* cds_id is a system string object containing a raw string identifying the event. MSM will format the header. */
/*===========================================================================*/
/**  @brief Set the URI (to be used in App Info)
 *
 *  @param[in] pbag - the handle of the bag to update
 *  @param[in] public_uri - the URI to store in the bag
 *  @retval #MSM_STATUS_OK upon successful completion.
 *  @retval #MSM_STATUS_ERROR on any error.
 */
SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoPublicUri(MSM_PBAG pbag, SYSTEMSTRING_Handle public_uri); /* public_uri is a system string object containing a raw string identifying the public uri of the event. MSM will format the header. */
/*===========================================================================*/
/**  @brief Set the rating (to be used in App Info)
 *
 *  @param[in] pbag - the handle of the bag to update
 *  @param[in] rating - the rating to store in the bag
 *  @retval #MSM_STATUS_OK upon successful completion.
 *  @retval #MSM_STATUS_ERROR on any error.
 */
SYSTEM_STATUS MSM_PBAG_SetHttpResponseAppInfoRating (MSM_PBAG pbag, unsigned int rating); /* rating is an integer identifying the rating for the current event. MSM will format the header. */
/*===========================================================================*/
/**  @brief Add the App Info header to next http sent
 *
 *  @param[in] h_media_connection - the media connection the header will be used on
 *  @param[in] pbag - the pbag to get the header [parts] from
 *  @retval #MSM_STATUS_OK upon successful completion.
 *  @retval #MSM_STATUS_ERROR on any error.
 */
SYSTEM_STATUS MSM_AddHeaderToHttpResponse(MCM_MEDIACONN_HANDLE h_media_connection, MSM_PBAG pbag);
/*===========================================================================*/
/** @brief Set the HTTP Smooth Streaming proxy URI
 *
 * @param[in] pbag - the handle of the bag to update
 * @param[in] proxy_uri - the URI of the proxy server to store in the bag
 * @retval #MSM_STATUS_OK upon successful completion.
 * @retval #MSM_STATUS_ERROR on any error.
 */
SYSTEM_STATUS MSM_PBAG_SetHSSProxyUri(MSM_PBAG pbag, SYSTEMSTRING_Handle proxy_uri);
/*===========================================================================*/
/** @brief Apply HTTP Smooth Streaming proxy parameters
 *
 *  @param[in] pbag - the pbag containing the parameters to be set
 */
SYSTEM_STATUS MSM_ApplyHSSProxyParameters(MSM_PBAG pbag);

SYSTEM_STATUS MSM_PBAG_Free(MSM_PBAG pbag);

/** @} 
    * End of group belonging
    */

#endif /*MSM_PBAG_H*/
