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
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  sac_support.h
*  Author              :  Sandesh Shivalingaiah
*  Originated          :  22 March 2013
*
*  Description         :  CA Interface for SAC support
*
******************************************************************************/

#ifndef SAC_SUPPORT_H
#define SAC_SUPPORT_H

/*! \file sac_support.h
 *  \brief CA Interface for SAC support.
 */

#ifndef VGDRM_STATUS_DEFINED
/**************
 *  Defines         *
 **************/

/*! \ingroup sac_support defines
 * @{
 */
#define VGDRM_STATUS_DEFINED /*!<  Status of VGDRM status defined */
/*! @} */

/*! \ingroup sac_support typedefs
 * @{
 */
/*! \brief  Return Status*/
typedef int CA_VGDRM_STATUS;
/*! @} */
#endif
/*! \ingroup sac_support return_status
 * @{
 */
#define CA_VGDRM_STATUS_OK                     (OK) /* Successful */
#define CA_VGDRM_STATUS_FAIL                   0x01 /* Operation failed */
#define CA_VGDRM_STATUS_OUT_OF_RESOURCES       0x02 /* Failed because of insufficient resources */
#define CA_VGDRM_STATUS_INVALID_REQUEST        0x03 /* One or more parameters are invalid */
#define CA_VGDRM_STATUS_NOT_SUPPORTED          0x04 /* Requested object type does not support client notifications */
#define CA_VGDRM_STATUS_OBJECT_NOT_FOUND       0x05 /* Object is not found */
#define CA_VGDRM_STATUS_NOT_IMPLEMENTED        0x06 /* Functionality not implemented */
/*! @} */

/*! \ingroup sac_support defines
 * @{
 */
/* Invalid object id */
#define INVALID_VG_DRM_OBJECT_ID            (0U)
/* Invalid session id */
#define INVALID_VG_DRM_SESSION_ID           (0U)
/*! @} */


/**************
 *  typedefs  *
 **************/
/*! \ingroup sac_support typedefs
 * @{
 */
typedef void* SAC_TAG;

/*! \brief  SAC session handle*/
typedef ULONG SAC_SESSION_HANDLE;

/*! \brief   Type of SAC */
typedef enum sac_session_type
{
    SAC_SESSION_TYPE_UNKNOWN,
    SAC_SESSION_TYPE_2_0,
    SAC_SESSION_TYPE_4_0,
    SAC_SESSION_TYPE_4_1,
    SAC_SESSION_TYPE_MAX
} SAC_SESSION_TYPE;

/*! \brief   sac status given to the client */
typedef enum vgdrm_client_sac_status
{
    VGDRM_CLIENT_SAC_STATUS_OK,                         /*STB is registered successfully with Server*/
    VGDRM_CLIENT_SAC_STATUS_ERROR,                      /*Session establishment has failed*/
    VGDRM_CLIENT_SAC_STATUS_USER_CREDENTIALS_ERROR,     /*User credentials are not setup in the Server*/
    VGDRM_CLIENT_SAC_STATUS_COMMUNICATION_ERROR,        /*STB isn't able to connect to Server*/
    VGDRM_CLIENT_SAC_STATUS_INVALID_CREDENTIALS_ERROR,  /*STB chipId not understood by Server*/
    VGDRM_CLIENT_SAC_STATUS_SEC_DEVICE_ERROR,           /*Session can't be established without the security device, which is not found or malfunctioning*/
    VGDRM_CLIENT_SAC_STATUS_DEVICE_PROBLEM_ERROR,       /*There is an internal device problem. Ex:STB card not part of the HouseHold*/
    VGDRM_CLIENT_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR,/*The limit for the maximum number of devices associated within a domain has been reached*/
    VGDRM_CLIENT_SAC_STATUS_SECURITY_ERROR,             /*Head-end doesn't understand the STB identity*/
    VGDRM_CLIENT_SAC_STATUS_TIMEOUT_ERROR,              /*Request over session failed b/c response wasn't received in the required time*/
    VGDRM_CLIENT_SAC_STATUS_SERVER_ERROR,               /*DRM can't get it's information from server because of server error*/
    VGDRM_CLIENT_SAC_STATUS_OUT_OF_RESOURCE,            /*There are not enough resources for this session to function properly*/
    VGDRM_CLIENT_SAC_STATUS_SERVER_BUSY,                /*Server is busy*/
    VGDRM_CLIENT_SAC_STATUS_UNKNOWN_ERROR               /*Other error types which application is not interested in*/
} VGDRM_CLIENT_SAC_STATUS;

/*! \brief  RTT Status returned as part of the proximity check information. */
typedef enum rtt_status
{
    RTT_STATUS_INVALID = 0,                   /* indicate that the first proximity did not finish yet or the session status is not STATUS_OK
                                                 (except of communication error), therefore the 'last_rtt' parameter is not relevant */
    RTT_STATUS_VALID = 1,                     /* indicate that the 'last_rtt' parameter is valid */
    RTT_STATUS_COMMUNICATION_ERROR = 2        /* indicate that the session status is a communication error, therefore the 'last_rtt' parameter is not relevant */
} RTT_STATUS;

/*! \brief   Session callback associated with each sac object created by the client */
typedef void (*CLIENT_SESSION_CB)(SAC_SESSION_HANDLE session_handle, VGDRM_CLIENT_SAC_STATUS status);

/*! \brief   Memory allocation callback function pointer to be used by CASM to alloacte memory from the client memory pool */
typedef SAC_TAG (*SAC_MALLOC_CB)(ULONG data_len);

/*! \brief   Memory deallocation callback function pointer to be used by CASM/Client to dealloacte memory to the client memory pool */
typedef void (*SAC_FREE_CB)(SAC_TAG p_data);


/*! @}  */

/**************
 *  structs   *
 **************/
/*! \ingroup sac_support structs
 * @{
 */
/*! \brief   SAC4 configuration */
typedef struct sac4_session_config
{
    UBYTE              *p_server_ip;
    USHORT              port_num;
    UBYTE              *p_server_target;
    CLIENT_SESSION_CB   session_callback;
} SAC4_SESSION_CONFIG;

/*! \brief   SAC2 configuration */
typedef struct sac2_session_config
{
    UBYTE  *target_url;       /* IP address or host name */
    USHORT  port_num;         /* Port number */
} SAC2_SESSION_CONFIG;

/*! \brief   SAC session configuration */
typedef struct sac_session_config
{
    SAC_SESSION_TYPE sac_type;
    union
    {
        SAC2_SESSION_CONFIG *p_sac2_session_config; /*IN*/
        SAC4_SESSION_CONFIG *p_sac4_session_config; /*IN*/
    } sac_config;
}SAC_SESSION_CONFIG;

/*! \brief SAC2 packet info */
typedef struct sac2_packet_info
{
    ULONG   http_header_len;
    ULONG   http_body_len;
    UBYTE   *http_headers_info;
    UBYTE   **data_items;
    ULONG   *data_item_len;
    ULONG   num_data_items;
    ULONG   http_status;
} SAC2_PACKET_INFO;

/**  @brief SAC4 packet info */
typedef struct sac4_packet_info
{
    UBYTE  *p_input_msg;
    UBYTE **p_output_msg;
    ULONG  *p_msg_len; /* IN and OUT parameter */
} SAC4_PACKET_INFO;

/*!  \brief SAC4 crypto info-This is common for both SAC4 encryption and decryption*/
typedef struct sac4_crypto_info
{
    SAC4_PACKET_INFO *p_sac4_packet_info;
    SAC_MALLOC_CB     malloc_cb;
    SAC_FREE_CB       free_cb;
} SAC4_CRYPTO_INFO;

/*!  \brief SAC2 encryption info */
typedef struct sac2_encryption_info
{
    SAC2_SESSION_CONFIG   *p_sac2_session_config ;
    SAC2_PACKET_INFO      *p_sac2_packet_info;
    SAC_MALLOC_CB         malloc_cb;
    SAC_FREE_CB           free_cb;
} SAC2_ENCRYPTION_INFO;

/*!  \brief SAC Encryption Info */
typedef struct sac_encryption_info
{
    SAC_SESSION_TYPE session_type;
    union
    {
        SAC2_ENCRYPTION_INFO    *p_sac2_encrypt_info;
        SAC4_CRYPTO_INFO        *p_sac4_crypto_info;
    } encryption_info;
} SAC_ENCRYPTION_INFO;

/*!  \brief SAC2 decryption info */
typedef struct sac2_decryption_info
{
    SAC2_PACKET_INFO      sac2_packet_info;
} SAC2_DECRYPTION_INFO;

/*!  \brief SAC Decryption Info */
typedef struct sac_decryption_info
{
    SAC_SESSION_TYPE session_type;
    union
    {
        SAC2_DECRYPTION_INFO    *p_sac2_decrypt_info;
        SAC4_CRYPTO_INFO        *p_sac4_crypto_info;
    } decryption_info;
} SAC_DECRYPTION_INFO;

/*! \brief   SAC4 join running session by id configuration */
typedef struct sac4_join_session_by_id_info
{
    ULONG session_id;
} SAC4_JOIN_SESSION_BY_ID_INFO;

/*! \brief   Proximity check information */
typedef struct proximity_check_info
{
    ULONG last_try_time;    /* the last time a proximity try was done in SVP time i.e. is number of minutes with reference from Jan 1,1997. */
    RTT_STATUS rtt_status;  /* indicates if the 'last_rtt' data is valid. see 'RTT_STATUS' for optional values. */
    ULONG last_rtt;         /* relevant only if 'rtt_status' is RTT_STATUS_VALID. the minimal RTT in the last proximity try in milliseconds. */
} PROXIMITY_CHECK_INFO;

/*! @} */


/**************
 * prototypes *
 **************/
/*! \ingroup sac_support functions
 * @{
 */
/***************************************************************************************************
 *
 *  Function Name : CA_DRM_CreateSACSession
 *  Description      : This is called by the client to create SAC session.
 *                         Note: If SAC2 session type is supplied as input, this API only creates SAC2 session handle, which is sync.
 *                         No SAC2 channel will be establised by this API.
 *                         If SAC4 session type is supplied as input, this API establishes SAC4 channel, which is async, but SAC4
 *                         session handle will returned immediately to the caller.
 *
 *  Parameters     : [IN]: p_sac_session_config
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_CreateSACSession(SAC_SESSION_CONFIG *p_sac_session_config,
                                                SAC_SESSION_HANDLE *p_session_handle);

/***************************************************************************************************
 *
 *  Function Name : CA_DRM_DestroySACSession
 *  Description      : This is called by the client to destroy SAC session. It is sync API.
 *
 *  Parameters     : [IN]: sac_type
 *                        [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_DestroySACSession(SAC_SESSION_TYPE sac_type, SAC_SESSION_HANDLE session_handle);

/***************************************************************************************************
 *
 *  Function Name : CA_DRM_JoinRunningSessionById
 *  Description      : This is called by the client to join a running session id.
 *
 *  Parameters     : [IN]: p_sac4_join_session_by_id_info
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_JoinRunningSessionById(SAC4_JOIN_SESSION_BY_ID_INFO *p_sac4_join_session_by_id_info,
                                                       SAC_SESSION_HANDLE *p_session_handle);

/***************************************************************************************************
 *
 *  Function Name : CA_DRM_PerformProximityCheck
 *  Description      : This is called by the client to perform proximity check. It is async API.
 *                         Status is returned asynchronously via session CB.
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_PerformProximityCheck(SAC_SESSION_HANDLE session_handle);

/***************************************************************************************************
 *
 *  Function Name : CA_DRM_Support_GetSessionId
 *  Description      : This is called by the client to get session id. It is sync API.
 *
 *  Parameters     : [IN]: session_handle
 *                        [OUT]: p_session_id
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_GetSessionId(SAC_SESSION_HANDLE session_handle, ULONG *p_session_id);

/***************************************************************************************************
 *
 *  Function Name : CA_DRM_EncryptPacket
 *  Description      : This is called by the client to encrypt the message. It is sync API.
 *                         Note: The client should free the memory allocated for output msg, only if the opeartion succeeds.
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac_decryption_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_EncryptPacket(SAC_SESSION_HANDLE session_handle,
                                            SAC_ENCRYPTION_INFO *p_sac_encryption_info);

/**************************************************************************************************
 *
 *  Function Name : CA_DRM_DecryptPacket
 *  Description      : This is called by core to encrypt the message. It is sync API.
 *                         Note: The client should free the memory allocated for output msg, only if the opeartion succeeds.
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac_decryption_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_DecryptPacket(SAC_SESSION_HANDLE session_handle,
                                            SAC_DECRYPTION_INFO *p_sac_decryption_info);

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetProximityInfo
 *  Description   : This is called by the client to fetch the proximity check info.
 *
 *  Parameters    : [IN]: session_handle
 *                  [OUT]: p_proximity_info
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS CA_DRM_GetProximityInfo(SAC_SESSION_HANDLE session_handle,
    PROXIMITY_CHECK_INFO *p_proximity_info);

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetCurrentProximityInfo
 *  Description   : This is called by the client to fetch the proximity check info.
 *
 *  Parameters    : [OUT]: no_of_proximity_info
 *                  [OUT]: p_proximity_info
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS CA_DRM_GetCurrentProximityInfo(UBYTE *no_of_proximity_info, PROXIMITY_CHECK_INFO *p_proximity_info);

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetMaxNoOfSACObjectSupported
 *  Description   : This is called by the client to get maximum number of SAC Objects supported
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : Max number of SAC objects
 *
 ******************************************************************************/
UBYTE CA_DRM_GetMaxNoOfSACObjectSupported(void);

#endif /*#ifdef SAC_SUPPORT_H*/
