/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :    Sky Mexico
*  Task/Module Name    :    FTM
*  File Name           :    apiftm.h
*  Author              :    Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :    Frequency Translation Module
*
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/


#ifndef APIFTM_H
#define APIFMT_H

/*! \file apiftm.h
 *  \brief API for the Frequency Translation Module (FTM)
 *
 *  The FTM module provides an interface to the EPG Engine, to register an
 *  FTM device, and get configuration/setup information back from
 *  the device
 */

/******************************************************************************
                           Enums and Typedefs
 *****************************************************************************/

/*! \ingroup apiftm_enums
 * @{
 */

/*! \brief FTM API function return values */
typedef enum ftm_status
{
    FTM_STATUS_OK = 0UL,          /*!< Succeeded */
    FTM_STATUS_NOT_OK,            /*!< A problem occured */
    FTM_STATUS_FTM_NOT_ENABLED,   /*!< FTM Not Enabled */
    FTM_STATUS_TIMEOUT,           /*!< A timeout occured */
    FTM_STATUS_HDI_ERROR,         /*!< A Driver fault occured */
    FTM_STATUS_BAD_PARAMETER,     /*!< Invalid Parameter */
    FTM_STATUS_ERROR,             /*!< An Error occured */
    FTM_STATUS_NOT_AVAILABLE,     /*!< FTM Not available */
    FTM_STATUS_NOT_REGISTERED     /*!< FTM Not registered */
} FTM_STATUS;

/*! \brief FTM registration status values */
typedef enum _ftm_registration_status
{
    FTM_UNINITIALISED_REGISTRAION,  /*!< FTM not initialsied */
    FTM_IDLE,                       /*!< FTM not in use */
    FTM_REGISTERED,                 /*!< FTM successfully registered */
    FTM_NOT_REGISTERED,             /*!< FTM not registered successfully */
    FTM_NO_MORE_ADDRESS             /*!< FTM not registered because of address unavailability */
}FTM_REGISTRATION_STATUS;

/* States for each tuner */
typedef enum _ftm_tuner_states
{
    FTM_TUNER_STATE_NOT_USED = 0UL,  /*!< Tuner not in use */
    FTM_TUNER_STATE_UNINITIALISED,   /*!< Tuner not initialsied */
    FTM_TUNER_STATE_REGISTERED,      /*!< Tuner successfully registered */
    FTM_TUNER_STATE_FAILED,          /*!< Tuner not registered successfully */
    FTM_TUNER_STATE_NO_MORE_ADDRESS  /*!< Tuner not registered because of address unavailability */
} FTM_TUNER_STATES;

/*! \brief FTM detection status values */
typedef enum _ftm_detection_status
{
    FTM_DETECTED,               /*!< FTM Detected */
    FTM_NOT_DETECTED,           /*!< FTM Not Detected */
    FTM_DETECTION_UNKNOWN,      /*!< FTM Detection not yet determined */
    FTM_NO_HW_SUPPORT			/*!< Hardware doesn't support FTM */
}FTM_DETECTION_STATUS;

/*! \brief FTM connection status  */
typedef enum _ftm_connection_status
{
    FTM_IS_CONNECTED,            /*!< FTM is connected */
    FTM_IS_DISCONNECTED          /*!< FTM is disconnectedd  */
}FTM_CONNECTION_STATUS;

/*! @} */


/*! \ingroup apiftm_structures
 * @{
 */

/*! \brief Payload for EV_FTM_TUNER_STATUS
 * \sa EV_FTM_STATUS
 * \sa APIFTMEnableEvents
 */
typedef struct _ev_pl_ftm_status
{
    DEVICE_NO tuner_id;                       /*!< Tuner ID */
    FTM_TUNER_STATES tuner_status;  /*!< Tuner Status */
    ULONG channel_frequency; /*!< CHannel Frequency */
}PL_FTM_TUNER_STATUS;

/*! \brief Payload for EV_FTM_DETECTION_STATUS
 * \sa EV_FTM_DETECTION_STATUS
 * \sa APIFTMConnect
 */
typedef struct _ev_pl_ftm_detection_status
{
    FTM_DETECTION_STATUS ftm_detected;  /*!< FTM Detection Status */
}PL_FTM_DETECTION_STATUS;


/*! \brief FTM System Information structure
 *  \sa APIFTMGetAvailable
 */
typedef struct _ftm_system_info
{
    BOOLEAN available;                  /*!< Is an FTM available */
    FTM_REGISTRATION_STATUS status;     /*!< Is the FTM Idle, Registered, etc */
    FTM_DETECTION_STATUS detected;      /*!< Has FTM been detected */
    NDS_TIME update_time;               /*!< When was the FTM last updated? currently unused */
    UBYTE manufacturer_id;              /*!< Manufacturer ID for the FTM */
    USHORT model_id;                    /*!< FTM Model No */
    ULONG bank_1_version;               /*!< Flash bank 1 software version */
    ULONG bank_2_version;               /*!< Flash bank 2 software version */
    ULONG rtl_version;                  /*!< Run Time library software version */
    ULONG ftm_serial_number;            /*!< FTMs serial number */
    ULONG caps_version;                 /*!< Caps version */
    UBYTE channels_supported;           /*!< Channels supported by the FTM */
    UBYTE bank_in_use;                  /*!< Flash bank in use (1/2) */
}FTM_SYSTEM_INFO;

/*! \brief FTM tuner status information structure
 *  \sa APIFTMGetTunerStateInformation
 */
typedef struct _ftm_tuner_state_info
{
    FTM_TUNER_STATES tuner_state;       /*!< tuner registration status */
    UBYTE ftm_tuner_address;            /*!< FTM address assigned to tuner */
    USHORT port_id;                     /*!< tuning port (on FTM switch) */
    ULONG signal_frequency;             /*!< tuning frequency (ftm carrier) */
    BOOLEAN tone_control;               /*!< tone control on or off */
    UBYTE polarisation;                 /*!< tuning polarisation */
    DEVICE_NO core_tuner_id;            /*!< core id of tuner */
    ULONG channel_frequency;            /*!< tuning frequency (current channel) */
}FTM_TUNER_STATE_INFO;

/*! @} */


/******************************************************************************
                            Function Declarations
******************************************************************************/


/*! \ingroup apiftm_functions
 * @{
 */

/******************************************************************************
 *  Function Name : APIFTMGetAvailable()
 *****************************************************************************/
/*!
 *  \brief  Determine if FTM device is attached
 *
 *          This API is used by the EPGEngine to determine if an FTM device is
 *          available, and if so, the function gets the FTM system
 *          information.
 *
 *  \param[out] ftm_info The FTM system information
 *
 *  \return FTM_STATUS
 *	        \li FTM_STATUS_OK - FTM Information obtained successfully
 *			\li FTM_STATUS_NOT_AVAILABLE - FTM Not connected
 *			\li FTM_STATUS_ERROR - An Error Occured
 *
 *****************************************************************************/
FTM_STATUS APIFTMGetAvailable(FTM_SYSTEM_INFO *ftm_info);


/******************************************************************************
 *  Function Name : APIFTMEnableEvents()
 *****************************************************************************/
/*!
 *  \brief  Enables the receipt of events from the SWM. This function will also
 *	        send a FTM status event for each tuner.
 *
 *  \return FTM_STATUS
 *			\li FTM_STATUS_OK - Successfully enabled the receipt of events
 *			from SWM
 *
 *  \sa PL_FTM_TUNER_STATUS
 *
 *****************************************************************************/
FTM_STATUS APIFTMEnableEvents(void);


/******************************************************************************
 *  Function Name : APIFTMConnect()
 *****************************************************************************/
/*!
 *  \brief  This API will initiate the SWM detection process and return
 *		    the EV_FTM_DETECTION_STATUS event to indicate if FTM is detected
 *		    or if hardware does not support FTM.
 *
 *		    If the FTM is detected, it will proceed to register the specified number
 *		    of tuners and retrieve the FTM model info. It will send EV_FTM_STATUS
 *		    event for each tuners indicating if the tuner has been registered
 *		    successfully.
 *
 *  \param[in] retry    Poll FTM Availibility if set to true
 *
 *  \return STATUS
 *			\li OK - SWM detection process started OK
 *
 *****************************************************************************/
STATUS APIFTMConnect(BOOLEAN retry);

/******************************************************************************
 *  Function Name : APIFTMCancelConnect()
 *****************************************************************************/
/*!
 *  \brief  This API will cancel the SWM detection process started by
 *		    APIFTMConnect
 *
 *  \return STATUS
 *			\li OK -   Cancels FTM detection started by APIFTMConnect, state
 *			machine transitions to the IDLE state
 *
 *****************************************************************************/
STATUS APIFTMCancelConnect(void);

/******************************************************************************
 *  Function Name : APIFTMGetTunerStateInformation()
 *
 *****************************************************************************/
/*!
 *  \brief  Obtains ftm status information to be displayed in the Diagnostics
 *
 *  \param[in]  tuner_id Core tuner id for the tuner information is
 *	            required for.
 *  \param[out] tuner_info  Pointer to structure to populate with
 *              status information
 *
 *  \return FTM_STATUS
 *			\li FTM_STATUS_OK - if everything suceeds and information returned
 *			is valid
 *		    \li FTM_STATUS_BAD_PARAMETER -if null pointer passed for tuner
 *          info, or tuner id is out of range
 *  \sa FTM_TUNER_STATE_INFO
 *****************************************************************************/
FTM_STATUS APIFTMGetTunerStateInformation(DEVICE_NO tuner_id,FTM_TUNER_STATE_INFO* tuner_info);

/******************************************************************************
 *  Function Name : APIFTMIsTunerRegistered
 *
 *****************************************************************************/
/*! \brief  Determines whether the specified tuner is registered with the SWM switch.
 *
 *  \param[in]  tuner_no Tuner number
 *
 *  \return TRUE  - Tuner is registered
 *  \return FALSE - Tuner is not registered
 *****************************************************************************/
BOOLEAN APIFTMIsTunerRegistered(DEVICE_NO tuner_no);

/******************************************************************************
 *  Function Name : APIFTMGetConnectionStatus
 *
 *****************************************************************************/
/*! \brief  Determines whether FTM is currently connected or not.
 *
 *  \param[out] connection_status 	 Enum representing FTM connection status
 *              \li FTM_IS_CONNECTED - if swm is connected
 *              \li FTM_IS_DISCONNECTED - if swm is not connected
 *
 *  \return FTM_STATUS
 *          \li FTM_STATUS_OK - if everything suceeds and information returned
 *          is valid
 *          \li FTM_STATUS_BAD_PARAMETER -if null pointer passed for ftm_connection_status
 *          \li FTM_STATUS_FTM_NOT_ENABLED -ftm was not enable.
 *
 *****************************************************************************/
FTM_STATUS APIFTMGetConnectionStatus(FTM_CONNECTION_STATUS *ftm_connection_status);


/*! @} */

#endif /* APIFTM_H */

