/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  CORE
*  Task/Module Name     :  SAC support internal usage
*  File Name                  :  sac_support_internal.h
*  Author                      :  Sandesh Shivalingaiah
*  Originated                 :  22 March 2013
*
*  Description               :  SAC support internal usage
*
******************************************************************************/

#ifndef SAC_SUPPORT_INTERNAL_H
#define SAC_SUPPORT_INTERNAL_H

/*! \file sac_support_internal.h
 *  \brief SAC support internal usage.
 */

/**************
 * Macros *
 **************/
/* Generic */
#define IS_LENGTH_ZERO(v)       (0 == (v))

/* Default number of SAC4 objects. */
#define DEFAULT_NUM_OF_SAC_OBJECTS  (8)

/* If PROXIMITY Control is enabled use the configuration defined in apicaprv.h else
   0. */
#ifdef ENABLE_PROXIMITY_SUPPORT
    #define NUM_OF_PROXIMITY_SAC_OBJECTS  (MAX_NUM_HOUSEHOLD_DEVICES)
#else
    #define NUM_OF_PROXIMITY_SAC_OBJECTS  (0)
#endif

/* Max number of session objects in the session list. If some feature wants more SAC4 session,
    they should add according to their requirement. */
#define NUM_OF_SAC_OBJECTS  (DEFAULT_NUM_OF_SAC_OBJECTS + NUM_OF_PROXIMITY_SAC_OBJECTS)

/**************
 * prototypes *
 **************/
/*! \ingroup sac_support functions
 * @{
 */
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateSAC4Session
 *  Description      : This creates SAC4 session
 *
 *  Parameters     : [IN]: p_sac4_session_config
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_CreateSAC4Session (SAC4_SESSION_CONFIG *p_sac4_session_config,
                                                        VGC_DRM_HANDLE *p_session_handle);


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroySACSession
 *  Description      : This is called by the client to destroy SAC session.
 *
 *  Parameters     : [IN]: sac_type
 *                        [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_DestroySAC4Session(VGC_DRM_HANDLE session_handle);


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ValidateSAC4SessionInfo
 *  Description      : Validates SAC4 session info.
 *
 *  Parameters     : [IN]: p_sac4_session_config
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_ValidateSAC4SessionInfo(SAC4_SESSION_CONFIG *p_sac4_session_config);


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_JoinRunningSessionById
 *  Description      : Joins the current session handle with the session id
 *
 *  Parameters     : [IN: p_sac4_join_session_by_id_info
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_JoinRunningSessionById(SAC4_JOIN_SESSION_BY_ID_INFO *p_sac4_join_session_by_id_info,
                                                                VGC_DRM_HANDLE *p_session_handle);


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PerformProximityCheck
 *  Description      : This is called by the client to perform proximity check.
 *                         Status is returned asynchronously via session CB.
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_PerformProximityCheck(VGC_DRM_HANDLE session_handle);

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetProximityInfo
 *  Description   : This is called by the client to fetch the proximity check info.
 *
 *  Parameters    : [IN]: session_handle
 *                  [OUT]: p_proximity_info
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_GetProximityInfo(VGC_DRM_HANDLE session_handle,
    PROXIMITY_CHECK_INFO *p_proximity_info);

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSessionId
 *  Description      : This is called by the client to get session id.
 *
 *  Parameters     : [IN]: session_handle
 *                        [OUT]: p_session_id
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_GetSessionId(VGC_DRM_HANDLE session_handle, ULONG *p_session_id);

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ValidateSAC4CryptoInfo
 *  Description      : Validates the crypto info
 *
 *  Parameters     : [IN]: p_sac4_crypto_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_ValidateSAC4CryptoInfo(SAC4_CRYPTO_INFO *p_sac4_crypto_info);

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_EncryptHomeNetworkMessage
 *  Description      : Encrypt the message
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac4_crypto_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_EncryptHomeNetworkMessage(VGC_DRM_HANDLE session_handle,
                                                                    SAC4_CRYPTO_INFO *p_sac4_crypto_info);

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DecryptHomeNetworkMessage
 *  Description      : This is called by the client to decrypt the message.
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac4_decryption_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_DecryptHomeNetworkMessage(VGC_DRM_HANDLE session_handle,
                                                                    SAC4_CRYPTO_INFO *p_sac4_crypto_info);


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionCreateSAC4
 *  Description      : This handles event CA_EV_VG_CREATE_SAC4 to create SAC4 session with peer device
 *
 *  Parameters     : [IN]: payload
 *
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_ActionCreateSAC4(void *payload);


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionPerformProximityCheck
 *  Description      : This handles event CA_EV_VG_PERFORM_PROXIMITY_CHECK
 *
 *  Parameters     : [IN]: payload
 *
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_ActionPerformProximityCheck(void *payload);

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_NWIPNotificationHdlr
 *  Description   : This handles event CASM_EV_NW_IP_STATUS_UPDATE
 *
 *  Parameters    : [IN]: payload
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void VGDRM_Support_NWIPNotificationHdlr(void *payload); /*ULive01942331*/

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetCurrentProximityInfo
 *  Description   : This handles event CASM_EV_NW_IP_STATUS_UPDATE
 *
 *  Parameters    : [OUT] no_of_proximity_info - No of Proximity Info filled
 *                  [OUT]: p_proximity_info - Filled array of Proximity info
 *
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_GetCurrentProximityInfo(UBYTE *no_of_proximity_info, PROXIMITY_CHECK_INFO *p_proximity_info);

#endif /*#ifdef SAC_SUPPORT_INTERNAL_H*/
