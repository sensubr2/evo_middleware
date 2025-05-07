/*****************************************************************************
 * *  Copyright (c) 2020  : SYNAMEDIA
 * *
 * *  P R O P R I E T A R Y        C O N F I D E N T I A L
 * *
 * *  The copyright of this document is vested in SYNAMEDIA Limited without
 * *  whose prior written permission its contents must not be published,adapted
 * *  or reproduced in any form or disclosed or issued to any third party.
 * ******************************************************************************
 * *
 * *  Project Name        :  [DAI][DTH][DAI-SDK]
 * *  Task/Module Name    :  DAI SDK
 * *  File Name           :  api_dai_sdk.h
 * *
 * *  Description         :  Defines APIs and related data structures to notify
 * *                         xconnection data to DAI SDK MPL Controller.
 * *
 * ******************************************************************************/
#ifndef API_DAI_SDK_H
#define API_DAI_SDK_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*
 * \brief This enum defines xconnection related callback
 * types notified to DAI SDK Session control by Evo middleware.
 */
typedef enum _E_XCONN_DAI_SESSION_EVENT
{
    E_XCONN_DAI_SESSION_EVENT_NONE                     = 0,         /*!< @brief Dummy illegal value */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE          = 1,         /*!< @brief live xconnection create request */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATED         = 2,         /*!< @brief live xconnection created */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURE       = 3,         /*!< @brief live xconnection prepare request */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED      = 4,         /*!< @brief live xconnection prepared */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN             = 5,         /*!< @brief live xconnection Run request */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUNNING         = 6,         /*!< @brief live xconnection Running */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP            = 7,         /*!< @brief live xconnection Stop request */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOPPED         = 8,         /*!< @brief live xconnection Stopped */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE            = 9,         /*!< @brief live xconnection Free request */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREED           = 10,        /*!< @brief live xconnection Freed */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROY         = 11,        /*!< @brief live xconnection Destroy request */
    E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED       = 12,        /*!< @brief live xconnection Destroyed */
    E_XCONN_DAI_SESSION_EVENT_ON_FAILURE               = 13,        /*!< @brief live failure (Signal loss, CA error , etc) */
    E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT           = 14,        /*!< @brief live xconnection Audio video component selected */
    E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL          = 15,        /*!< @brief live xconnection Audio video component control like start and stop */
    E_XCONN_DAI_SESSION_EVENT_ON_FRAME_PRESENTED       = 16,        /*!< @brief live xconnection Video started running*/
    E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE            = 17,        /*!< @brief live xconnection PMT update received*/
    E_XCONN_DAI_SESSION_EVENT_ON_CA_INFO               = 18,        /*!< @brief live xconnection CA info received*/
    E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED          = 19,        /*!< @brief live xconnection clock primed*/
    E_XCONN_DAI_SESSION_EVENT_ON_VIDEO_PARAMS_UPDATE   = 20         /*!< @brief live xconnection video params update*/
} E_XCONN_DAI_SESSION_EVENT;

/*
 * \brief This enum defines Failure types given to DAI SDK Session controller by Evo middleware.
 */
typedef enum _E_XCONN_DAI_SESSION_FAILURE_TYPE
{
    E_XCONN_DAI_SESSION_FAILURE_TYPE_NONE               = 0,         /*!< @brief Dummy illegal value */
    E_XCONN_DAI_SESSION_FAILURE_TYPE_SIGNAL_LOSS        = 1,         /*!< @brief live xconnection signal lost */
    E_XCONN_DAI_SESSION_FAILURE_TYPE_CARD_ERROR         = 2,         /*!< @brief live xconnection Card error */
    E_XCONN_DAI_SESSION_FAILURE_TYPE_CA_ERROR           = 3,         /*!< @brief live xconnection CA Error */
    E_XCONN_DAI_SESSION_FAILURE_TYPE_PMT_TIMEOUT        = 4,         /*!< @brief live xconnection PMT Timeout */
} E_XCONN_DAI_SESSION_FAILURE_TYPE;

/*
 * \brief This enum defines CA info types given to DAI SDK MPL by Evo middleware.
 */
typedef enum _E_XCONN_DAI_SESSION_CA_INFO_TYPE
{
    E_XCONN_DAI_SESSION_CA_INFO_TYPE_NONE               = 0,         /*!< @brief Dummy illegal value */
    E_XCONN_DAI_SESSION_CA_INFO_TYPE_CARD_REMOVED       = 1,         /*!< @brief live xconnection card removed */
    E_XCONN_DAI_SESSION_CA_INFO_TYPE_CARD_INSERTED      = 2,         /*!< @brief live xconnection card inserted */
    E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_LOCKED     = 3,         /*!< @brief live xconnection channel locked */
    E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_UNLOCKED   = 4,         /*!< @brief live xconnection channel unlocked */
} E_XCONN_DAI_SESSION_CA_INFO_TYPE;

/*
 * \brief This enum defines Component control operation.
 */
typedef enum _E_XCONN_DAI_SESSION_COMP_CONTROL
{
    E_XCONN_DAI_SESSION_CONTROL_NONE               = 0,         /*!< @brief Dummy illegal value */
    E_XCONN_DAI_SESSION_CONTROL_START              = 1,         /*!< @brief Start the component (Video/Audio) */
    E_XCONN_DAI_SESSION_CONTROL_STOP               = 2,         /*!< @brief Stop running component (Video/Audio) */
} E_XCONN_DAI_SESSION_COMP_CONTROL;


/*
 * \brief This struct defines information to be provided for dai-mpl-session .
 */
typedef struct _XCONN_DAI_SESSION_EVENT_DATA
{
    XCONNECTION                       xconn;
    XCONNTYPE                         xconn_type;
    SERVICE_REF                       service_ref;
    E_XCONN_DAI_SESSION_FAILURE_TYPE  failure_type;
    USHORT                            es_pid;
    USHORT                            splice_pid;   /* Splice pid to be filled for ON_FRAME_PRESENTED event */
    UBYTE                             encoding_type;
    UBYTE                             stream_type;
    uint16_t                          pcr_pid;
    COMPONENT_TYPE                    comp_type;
    E_XCONN_DAI_SESSION_COMP_CONTROL  comp_control;
    E_XCONN_DAI_SESSION_CA_INFO_TYPE  ca_info_type;
    USHORT                            vert_size;
    USHORT                            horiz_size;
    ASPECT_RATIOS                     aspect_ratio;
    FRAME_RATES                       fr;
    BOOLEAN                           is_sat_frontend;  /* Current AV source is Satellite Frontend or not */
} XCONN_DAI_SESSION_EVENT_DATA;

/*
 * \brief This enum defines substitution status
 */
typedef enum _E_XCONN_DAI_SESSION_AD_SUBST_STATUS
{
    E_XCONN_DAI_SESSION_AD_SUBST_STATUS_NONE               = 0,         /*!< @brief Dummy illegal value */
    E_XCONN_DAI_SESSION_LIVE_TO_SUBST_TRANSITION           = 1,         /*!< @brief Live to substitution transition */
    E_XCONN_DAI_SESSION_SUBST_TO_LIVE_TRANSITION           = 2,         /*!< @brief substitution to Live transition */
} E_XCONN_DAI_SESSION_AD_SUBST_STATUS;

typedef struct _XCONN_DAI_SESSION_AD_SUBST_EVENT
{
    E_XCONN_DAI_SESSION_AD_SUBST_STATUS transition_type;
    XCONNECTION                         xconn;
} XCONN_DAI_SESSION_AD_SUBST_EVENT;


/******************************************************************************
 *  Function Name : XCONN_DAI_SESSION_CLBK
 *****************************************************************************/
 /*!
 *  \brief      Function pointer of DAI MPL Session control Manager callback function.
 *
 *  \param[in]  event          - callback type event.
 *  \param[in]  data           - callback related data
 *.
 *  \return     None
 *
 *****************************************************************************/
typedef void (*XCONN_DAI_SESSION_CLBK)(E_XCONN_DAI_SESSION_EVENT event,
                                       XCONN_DAI_SESSION_EVENT_DATA data);


/*****************************************************************************
 *  Function Name : XCONN_RegisterDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Called by DAI SDK to add a xconnection monitoring session.
 *
 *  \param[in]  callback - Callback function pointer
 *
 *  \return     OK      - xconnection monitor added successfully.
 *              NOT_OK  - failure.
 *
 *  NOTE:      If callback = NULL will de-register the previous callback.
 *
 *****************************************************************************/
STATUS XCONN_RegisterDAISessionCallback(XCONN_DAI_SESSION_CLBK callback);

/*****************************************************************************
 *  Function Name : XCONN_GetDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Gets the callback function pointer registered by DAI SDK
 *
 *  \param[out] callback - pointer to Callback function
 *
 *  \return     OK      - If successful.
 *              NOT_OK  - failure.
 *
 *
 *****************************************************************************/
STATUS XCONN_GetDAISessionCallback(XCONN_DAI_SESSION_CLBK *callback);

/*******************************************************************************
 *  Function Name : XCONN_IsSubstitutionRunning
 ******************************************************************************/
 /*!
 *  \brief          This function returns if substitution is running or not.
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         TRUE if substitution is running
 *                  FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN XCONN_IsSubstitutionRunning(void);

/*******************************************************************************
 *  *  Function Name : XCONN_NotifySubstitutionStatus
 *   ******************************************************************************/
 /*!
 *  \brief          This function is ad substitution status notification from da-sdk
 *                  depending on type of notification suitable handling is done
 *
 *  \param[in]      subst_status - ad substitution status.
 *  \param[out]     None
 *
 *  \return         OK if success
 *                  NOT_OK in case of any failures
 *
 ******************************************************************************/
STATUS XCONN_NotifySubstitutionStatus( XCONN_DAI_SESSION_AD_SUBST_EVENT *subst_payload);

/*******************************************************************************
 *  Function Name : APIDaiSdkSetCAInfo
 ******************************************************************************/
 /*!
 *  \brief          This function is to send CA ERROR status notification to da-sdk-mpl
 *
 *  \param[in]      ca_info_type - CA INFO types enum.
 *  \param[out]     None
 *
 *  \return         OK if success
 *                  NOT_OK in case of any failures
 *
 ******************************************************************************/
STATUS APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type);

/*******************************************************************************
 *
 *  Function Name : XCIsLiveXConnection
 *  Description   : Checks the given xcon is Liveviewing xcon or not
 *
 *  Parameters    : xconnection
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsLiveXConnection(XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : XCSetLiveSubstitutionAvailableStatus
 *  Description   : Update substitution enabled flag for the Live xcon
 *
 *  Parameters    : xconnection, isLiveSubstAvailable
 *  Returns       : OK - Updated the flag
 *                  NOT_OK - Failed to update
 *
 ******************************************************************************/
STATUS XCSetLiveSubstitutionAvailableStatus(XCONNECTION xconnection,
                                            BOOLEAN isLiveSubstAvailable);

/*******************************************************************************
 *
 *  Function Name : XCIsLiveSubstitutionAvailable
 *  Description   : Checks the given xcon supports live substitution or not
 *
 *  Parameters    : xconnection
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsLiveSubstitutionAvailable(XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : XCGetSCDSharedLiveXcon
 *  Description   : This API will return the SCD shared live xcon.
 *
 *  Parameters    : scd_xconn
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
XCONNECTION XCGetSCDSharedLiveXcon (XCONNECTION scd_xconn);

#ifdef __cplusplus
}
#endif

#endif /* API_DAI_SDK_H */
