#ifndef _VWSC_OAUTH_H_
#define _VWSC_OAUTH_H_

/*******************************************************************************
 *            Copyright (c) 2020       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file vwsc_oauth.h
 *  \brief OAUTH2 based authentication interface.
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

/* Authorization Bearer header */
#define VWSC_AUTHORIZATION_BEARER   "Authorization: Bearer "

/* Forming the access token header */
#define VWSC_OAUTH_ACCESS_TOKEN_HEADER(HEADER, LENGTH)  \
            snprintf((char *)HEADER, LENGTH, VWSC_AUTHORIZATION_BEARER"%s", VWSC_OAUTH_GetAccessToken());

SYSTEM_STATUS VWSC_OAUTH_Init(void);

/*! \brief Method to check whether SG (sesssion guard) authorizaton enabled via OAuth.
 *  \param none
 *  \retval bool
 *      true if SG authorization enabled via OAuth.
 *      false if SG authorization enabled via sg cookie.
 */
bool VWSC_OAUTH_IsSGauthorizationViaOAUTH(void);

/*! \brief Method to check whether OAuth token exchange authorization supported irrespective of SG authorization enabled.
 *  \param none
 *  \retval bool
 *      true if OAuth token exchange supported.
 *      false if OAuth token exchange not supported.
 */
bool VWSC_OAUTH_IsAuthorizationForTokenExchangeSupported(void);

/*! \brief Method to check OAuth access token validity.
 *  \param none
 *  \retval bool
 *      true if access token available and valid.
 *      false if access token not available or expired.
 */
bool VWSC_OAUTH_IsAccessTokenValid(void);

/*! \brief Method to check OAuth Access token renewal progress state
 *  \param none
 *  \retval bool
 *      true if access token renewal inprogress.
 *      false if access token renewal not started.
 */
bool VWSC_OAUTH_IsAccessTokenRenewalInProgress(void);

/*! \brief Method to get the OAuth Access token.
 *  valid based on VWSC_OAUTH_IsAccessTokenValid()
 *  \param none
 *  \retval char *token
 *      true if access token renewal inprogress.
 *      false if access token renewal not started.
 */
char *VWSC_OAUTH_GetAccessToken(void);

/*! \brief Method to start/trigger the access token renewal/acquiring process.
 *
 *  \param conn
 *  \param req_info
 *  \retval SYSTEM_STATUS
 *      VWS_STATUS_OK if access token renewal process initiated.
 *      VWS_STATUS_ERROR if failed to create request info or failed to send request.
 */
SYSTEM_STATUS VWSC_OAUTH_DeviceAssertion(VWSC_Connection_t *conn, void *req_info);

/*! \brief Internal method to process the http write data from SG_Task context.
 *          Event handling for HTTP_API_WriteCallback_t of OAUTH_HTTP_API_WriteCallback
 *
 *  \param payload
 *  \param payload_size
 *  \retval SYSTEM_STATUS
 *      VWS_STATUS_OK if write data added in dlist.
 *      VWS_STATUS_ERROR if failed to create request info or failed to send request.
 *      VWS_STATUS_INVALID_PARAMETER if invalid payload received.
 */
SYSTEM_STATUS VWSC_OAUTH_HandleHttpWriteCb(void *payload, UBYTE payload_size);

/*! \brief Internal method to process the http async callback from SG_Task context.
 *          Event handling for HTTP_API_ASYNC_NotificationCB_t of OAUTH_HTTP_API_AsyncCallback
 *
 *  \param payload
 *  \param payload_size
 *  \retval SYSTEM_STATUS
 *      VWS_STATUS_OK if write data added in dlist.
 *      VWS_STATUS_ERROR if failed to create request info or failed to send request.
 *      VWS_STATUS_INVALID_PARAMETER if invalid payload received.
 */
SYSTEM_STATUS VWSC_OAUTH_HandleHttpAsyncCb(void *payload, UBYTE payload_size);
#endif /* _VWSC_OAUTH_H_ */

