/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Porting header file
*  File Name           : mhc_port.h
*  Author              : Ramesh Babu P
*  Originated          : 31/10/2008
*
*  Description         : All MHC porting related things should be added here
*                        So to port MHC to any middle ware this file
*                        and mhc_port.c have to be changed
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

#ifndef __INC_MHC_PORT__
#define __INC_MHC_PORT__

/*! \file mhc_port.h
 *  \brief  Port header file for MH Carousel component. It provides all the
 *          configuration parameter of MHC. It also list all the function that
 *          needs to be exposed by middleware or underlying OS for MHC.
 *
 *          Note:
 *          This file must not be changed with respect to any middleware or OS.
 *          mhc_config.h is specific to middleware and can be changed based on
 *          requirements.
 */

#include "systemutil_thread.h"
/******************************************************************************
###############################################################################
#                   MHC Configuration Area                                    #
###############################################################################
******************************************************************************/

/*!
 *  \brief   Invalid value for the section version number for MHC data.
 *           This shall be used by MHC while making section request to the middleware.
 *             Default value for these define is 0xFF.
 *
 *           As per MHC spec, it is 5bit data; so, the valid veersion number range
 *           would be 0 ~ 31 in decimal (0 ~0x1F in hex)
 */
#ifndef MHC_INVALID_SECTION_VERSION_NUMBER
#define MHC_INVALID_SECTION_VERSION_NUMBER (0xFF)
#endif
/******************************************************************************
###############################################################################
#               MHC Diagnostics Configuration Area                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief   This section lists the defines that will be used to diagnosis purpose.
 *           All of this defines are optional and are required only if debug
 *           level is greater than 0 (DIAG_DEBUG_LEVEL > 0).
 *           The values of the following defines can be overridden through
 *           mhc_config.h file of middleware.
 */

/*! @} */

/******************************************************************************
###############################################################################
#                       General enumerations                                  #
###############################################################################
******************************************************************************/
/*! \ingroup mhc_port_enums
 * @{
 */

/*! \brief  Enumeration to list various callback registered with middleware  */
typedef enum MHC_CALLBACK_TYPE
{
    MHC_CALLBACK_TYPE_START = 0,                   /*!< Not to be used by client, It's
                                                   only to validate user input. */

    MHC_CALLBACK_TYPE_PMT_UPDATE = 1,              /*!< 1. PMT update callback function. */

    MHC_CALLBACK_TYPE_MEDIA_CONNECTION_UPDATE = 2, /*!< 2. Media connection update
                                                       callback function. */

    MHC_CALLBACK_TYPE_END = 0xffff                  /*!< Not to be used by client, It's
                                                     only to validate user input. */
} MHC_CALLBACK_TYPE;

/*! \brief   MHC Section collection state
 *           This shall be used by middleware to post the status of section to
 *           MHC via registered callback function.
 */
typedef enum MHC_SECTION_STATE
{
    MHC_SECTION_STATE_START = 0,              /*!< Not to be used by client,It's
                                              only to validate user input.    */

    MHC_SECTION_STATE_ACQUIRED= 1,            /*!< 1. A new section is acquried.   */

    MHC_SECTION_STATE_VERSION_UNCHANGED = 2,  /*!< 2. Section version is not changed*/

    MHC_SECTION_STATE_END = 0xffff            /*!< Not to be used by client, It's
                                              only to validate the userinput. */
} MHC_SECTION_STATE;

/*
 *    This enumeration lists media connection state.
 */
typedef enum MHC_MEDIA_CONN_STATE
{
    MHC_MEDIA_CONN_STATE_START = 0,     /*!< Not to be used by client, It's
                                                only to validate the user
                                                input. */
    MHC_MEDIA_CONN_STATE_OK = 1,        /*!< 1. Media connection created. */
    MHC_MEDIA_CONN_STATE_NOT_OK = 2,    /*!< 2. Media connection opened. */
    MHC_MEDIA_CONN_STATE_END = 0xffff   /*!< Not to be used by client,
                                            It's only to validate the user
                                            input. */
} MHC_MEDIA_CONN_STATE;

/*
 *   This enumeration lists media connection state.
 */
typedef enum MHC_MEDIA_CONN_TYPE
{
    MHC_MEDIA_CONN_TYPE_START = 0,     /*!< Not to be used by client, It's
                                            only to validate the user
                                            input. */
    MHC_MEDIA_CONN_TYPE_LIVE = 1,      /*!< 1. Media connection is live. */
    MHC_MEDIA_CONN_TYPE_RECORD = 2,    /*!< 2. Media connection is Record. */
    MHC_MEDIA_CONN_TYPE_PLAYBACK = 3,  /*!< 3. Media connection is playback. */
    MHC_MEDIA_CONN_TYPE_SI = 4,        /*!< 4. Media connection on which SI is
                                           is acquired, it can be a
                                           connection without av decoders
                                           like NULL connection in
                                           evolution middleware. */
    MHC_MEDIA_CONN_TYPE_END = 0xffff   /*!< Not to be used by client, It's
                                           only to validate the user
                                           input. */
} MHC_MEDIA_CONN_TYPE;

/*
 * generic system related event list to give update for middleware
 * Typical updates are like MC, PMT handling, DIAG etc. This list shall be
 * extended whenever new requirements comes.
 */
typedef enum _MHC_API_SYSTEM_EVENT_
{
    MHC_API_SYSTEM_EVT_START = 0x00,

    MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_OK = 0x01,
                     /* When MHC receives MHC_MEDIA_CONN_STATE_NOT_OK,
                        MHC suspended the active SFM session successfully
                        (to release the section filters) */

    MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_NOT_OK = 0x02,
                     /* When MHC receives MHC_MEDIA_CONN_STATE_NOT_OK,
                        MHC faced some error while suspending the active
                        SFM session(i.e, some issue to release section filters) */

    MHC_API_SYSTEM_EVT_END = 0xFFFF

} MHC_API_SYSTEM_EVENT;


/*! @} */

/*******************************************************************************
*                    Typedefs needs to provided by middleware                  *
*******************************************************************************/
/*! \ingroup mhc_port_typedefs
 * @{
 */

/*!
 *  \brief This defines are expected from middleware. It can be defined in
 *         mhc_config.h of respective middleware file if not provided in
 *         existing middleare.
 *
 *         Note: This are shown here only to display the MHC expectation
 *               for each of them.
 */
/*   SHOULD NOT BE UNCOMMENTED
            typedef unsigned char uint8_t;
            typedef unsigned short int uint16_t;
            typedef unsigned long int uint32_t;
            typedef enum _BOOLEAN_
            {
                FALSE = 0,
                TRUE = 1
            } BOOLEAN;

            Note: This is not defined here to avoid redeclaration error.
            Some of the existing middleware do support support above typedefs,
            so it can be used as is.
*/

/******************************************************************************
###############################################################################
#                       General Typedefs                                      #
###############################################################################
******************************************************************************/
/*!
 *  \brief Function prototype to get the PMT acquire/update notification.
 *         This function should provide the media connection number for
 *         which the pmt is acquried/updated.This function pointer is registered
 *         from MHC to middleware during active run level.
 */
typedef MHC_API_STATUS (*MHCX_PMT_UPDATE)(
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_MEDIA_CONN_TYPE         media_connection_type,
                            uint16_t                    pmt_data_length,
                            uint8_t *                   pmt_data,
                            uint8_t                     pmt_version );

/*!
 *  \brief Function prototype to get media connection state change. It shall
 *         inform about the media connection state as one of value from
 *         "MHC_API_MEDIA_CONN_STATE".
 */
typedef MHC_API_STATUS (*MHCX_MEDIA_CONNECTION_UPDATE)(
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_MEDIA_CONN_TYPE         media_connection_type,
                            MHC_MEDIA_CONN_STATE        new_state);

/*!
 *  \brief Function prototype to be called when alarm timeouts. It must
 *         provide alarm handle for which alarm times out.
 */
typedef MHC_API_STATUS (*MHCX_ALARM_CALLBACK) (MHC_API_TAG handle);

/*!
 *  \brief Function prototype register as call back function for section
 *         acquisition.
 */
typedef MHC_API_STATUS (*MHCX_SECTION_CALLBACK) (
                            MHC_API_TAG         request_handle,
                            MHC_API_HANDLE      module_handle,
                            MHC_SECTION_STATE   section_state,
                            MHC_API_TAG         section_handle,
                            uint8_t *           section_data,
                            uint16_t            section_length);

/*!
 *  \brief – Event handler callback function to be called by MHC task
 *           for every event posted to the MHC
 */
typedef MHC_API_STATUS (*MHCX_EVENT_CALLBACK) (
                            uint32_t           event,
                            void *             event_payload,
                            uint16_t           payload_length );
/*! @} */

/******************************************************************************
###############################################################################
#                   General Unions & Structures                               #
###############################################################################
******************************************************************************/
/*! \ingroup mhc_port_structs
 * @{
 */
/*!
 *   \brief Structure to store the callback registeration information.
 */
typedef struct MHC_REGISTER_INFO {
    MHC_CALLBACK_TYPE type; /*!< Type of registration based on this we can
                                 select one of the union member */
    union {
        MHCX_PMT_UPDATE              pmt_update; /*!< PMT update callback */
        MHCX_MEDIA_CONNECTION_UPDATE media_connection_update;/*!< media
                                                  connection update callback */
    } callback;
} MHC_REGISTER_INFO;

/*! @} */

/******************************************************************************
###############################################################################
#                        General Function prototypes.                         #
###############################################################################
******************************************************************************/
/*! \ingroup mhc_port_functions
 * @{
 */
/******************************************************************************
*  Function Name : MHCP_RegisterCallback
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to register the
*                  callback fnuctions with the middleware to get the required
*                  notification.
*                  Currently we have two types of registrations as:
*                  1. PMT notification: This should be used when there is a
*                     new pmt data or pmt update happens for the media
*                     connection.
*                  2. Media connection state: This shall be called when ever
*                     there is a change in the media connection state change.
*
*  \param[in]      register_info - Registeration information as per
*                    "MHC_REGISTER_INFO".
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                      MHC_API_STATUS_OK - Request executed successfully.
*                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Given callback shall be registered with the middleware.
*
****************************************************************************/
MHC_API_STATUS MHCP_RegisterCallback (
                        MHC_REGISTER_INFO register_info );

/******************************************************************************
*  Function Name : MHC_API_SYSTEM_LISTENER_CALLBACK
******************************************************************************/
/*!
*  \brief          Function pointer for generic system listener. Interested
*                  middleware has to implement this listener and register
*                  with MHC.
*
*                  if this listener is registered, MHC will update the defined
*                  system events to middleware with appropriate payload and
*                  other details
*
*  \param[in]      media_connection - mediaconnection on which system event posted.
*
*  \param[in]      system_event, as of now only below two are supported in
*                  MHC_API_SYSTEM_EVENT as
*                      MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_OK,
*                      MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_NOT_OK
*
*  \param[in]      event_payload - payload structure if applicable for that event
*  \param[in]      payload_length - length of payload struct, if exist
*
*  \return         void
*
*  \pre            Middleware should implement this listener before registering.
*
*  \post           Given listener shall be registered with the MHC.
*
****************************************************************************/
typedef void (*MHC_API_SYSTEM_LISTENER_CALLBACK) (
                        MHC_API_MEDIA_CONNECTION media_connection,
                        MHC_API_SYSTEM_EVENT     system_event,
                        void *                   event_payload,
                        uint16_t                 payload_length );

/******************************************************************************
*  Function Name : MHC_API_Listener_Register
*****************************************************************************/
/*!
*  \brief          This function shall be used by middleware to register the
*                  listener callback with MHC to get the required system
*                  related updates from MHC.
*                  Currently we have single generic listener for middleware as
*                  MHC_API_SYSTEM_LISTENER_CALLBACK.
*
*  \param[in]      system_listener - function pointer to register
*                    middleware listener.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                      MHC_API_STATUS_OK - Request executed successfully.
*                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
****************************************************************************/
MHC_API_STATUS MHC_API_Listener_Register (
                       MHC_API_SYSTEM_LISTENER_CALLBACK system_listener );

/*******************************************************************************
* Function Name: MHCP_IsMediaConnectionValid
*******************************************************************************/
/**
 * @brief Check if given media connection handle is valid.
 *
 * @param[in]   h_mc    Media connection handle.
 *
 * @return true    Media connection handle is valid.
 * @return false   Media connection handle is invalid.
 */
bool MHCP_IsMediaConnectionValid(MHC_API_MEDIA_CONNECTION h_mc);

/*! @} */
#endif /* __INC_MHC_PORT__ */

#ifdef __cplusplus

}

#endif /* __INC_MHC_PORT__ */

