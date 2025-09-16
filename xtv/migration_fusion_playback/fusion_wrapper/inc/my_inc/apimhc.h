/*****************************************************************************
*  Copyright (c) 1997-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : MH.Carousel
*  File Name        : apimhc.h
*  Author           : D. G. Patel
*  Originated       :
*
*  Description      :  API header file for MH.Carousel component. It exposes
*                      all the deta structures and functions of MHC module.
*
******************************************************************************/
#ifdef __cplusplus

extern "C" {

#endif

#ifndef __INC_API_MHC__
#define __INC_API_MHC__

#include <stdint.h>
#include <stdbool.h>

/*! \file apimhc.h
 *  \brief  API header file for MH Carousel component. It provides all the
 *          exposed data structures and interfaces from MHC.
 */
/*lint -e717*/ /* To remove do...while(false); PC lint Warning */
/*lint -e830*/ /* To remove PC warning for the Function which got called
                 from other Modules(CMCs) */

/******************************************************************************
###############################################################################
#                                 Defines of MHC.                             #
###############################################################################
******************************************************************************/
#if !defined (MHC_COMP_ID)

/*! \brief Media Highway Carousel Component ID. */
#define MHC_COMP_ID  ((uint32_t)0x50) /*!< Media Highway Carousel Component ID. */

#endif

#if defined (SYSTEM_MAKE_COMPONENT_STATUS)

/*! \brief Macro to generate error status. */
#define MHC_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
        SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS)

#else

/*! \brief Macro to generate error status. */
#define MHC_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)( ( (COMP_COMP_ID & (uint32_t)0x3FF) << 22) \
            | ( (SEVERITY & (uint32_t)0x3) << 16) \
            | (( (uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) \
            | (( (uint32_t)STATUS & (uint32_t)0xFFF) ) ))

#endif

/*! \brief  Various interface ID's of MHC. */
#define MHC_IF_ID_GENERAL    (1) /*!< General Interface ID. */
#define MHC_IF_ID_INIT       (2) /*!< Init Interface ID. */
#define MHC_IF_ID_CLIENT     (3) /*!< Client Interface ID. */
#define MHC_IF_ID_SESSION    (4) /*!< Session Interface ID. */
#define MHC_IF_ID_MODULE     (5) /*!< Module Interface ID. */

/*
 * Defined the severity to default values if not provided by middleware
 * header file.
 */
/*! \brief  Various severity level of MHC. */
/*lint -e767*/ /* To remove PC Lint for macro 'Symbol' defined differently */
#if defined (SEVERITY_NONE)
#define MHC_SEVERITY_NONE           (SEVERITY_NONE)
#else
#define MHC_SEVERITY_NONE           (0)
#endif

#if defined (SEVERITY_WARNING)
#define MHC_SEVERITY_WARNING        (SEVERITY_WARNING)
#else
#define MHC_SEVERITY_WARNING        (1)
#endif

#if defined (SEVERITY_SEVERE)
#define MHC_SEVERITY_SEVERE         (SEVERITY_SEVERE)
#else
#define MHC_SEVERITY_SEVERE         (2)
#endif

#if defined (SEVERITY_FATAL)
#define MHC_SEVERITY_FATAL          (SEVERITY_FATAL)
#else
#define MHC_SEVERITY_FATAL          (3)
#endif
/*lint +e767*/
/*!
 *  \brief  Maximum length of the application name including NULL. The
 *          application name is given by the client during create call and
 *          also this is the name extracted from root container by the MHC.
 */
#define MHC_API_MAX_APPLICATION_NAME_LENGTH   (32U)

/*!
 *  \brief  Maximum length of the file path. This is provided by the client in
 *          open module call.
 */
#define MHC_API_MAX_FILE_PATH_LENGTH          (0xFFU)

/*!
 *  \brief  Invalid component tag value as per ETSI EN 300 468 v1.6.1 (2004-11).
 */
#define MHC_API_INVALID_COMPONENT_TAG         (0U)

/*!
 *  \brief  Invalid media connection.
 */
#define MHC_API_INVALID_MEDIA_CONNECTION      (0U)

/*!
 *  \brief  Invalid PID value.
 */
#define MHC_API_INVALID_PID                   (0xFFFFU)

/*!
 *  \brief  Lowest possible PID value.
 */
#define MHC_API_VALID_PID_START               (0x0U)

/*!
 *  \brief  Highest possible PID value.
 */
#define MHC_API_VALID_PID_END                 (0x1FFFU)

/*!
 *  \brief  Invalid handle value.
 */
#define MHC_API_INVALID_HANDLE                 (0U)

/*!
 *  \brief  Maximum string length.
 */
#define MHC_API_MAX_STRING_LENGTH              (0xFFU)

/*!
 *  \brief  Maximum receiver byte mask length for named module.
 */
#define MHC_API_MAX_RECV_MASK_LENGTH           (4U)

/*!
 *  \brief  Default timeout value for application container in milliseconds.
 */
#define MHC_API_DEFAULT_AC_TIMEOUT             (5000U) /* 5 seconds */

/*!
 *  \brief  Default module timeout value in milliseconds.
 */
#define MHC_API_DEFAULT_MODULE_TIMEOUT         (60000U) /* 1 min */

/*!
 * \brief   Maximum number of application found in application container(8bits)
 */
#define MHC_MAX_NUM_APPLICATIONS_IN_AC          (255U)

/*!
 *  \brief  Invalid user context.
 */
#define MHC_API_INVALID_USER_CONTEXT            (0U)

/*!
 *  \brief  Invalid application ID value.
 *          Note: This value can be changed once we update the MHC spec, as '0'
 *          is alsoa valid application id. This can be used temporarly becuase
 *          no client is requesting ROOT container from MHC.
 */
#define MHC_API_INVALID_APPLICATION_ID          (0U)

/******************************************************************************
###############################################################################
#     MHC Status codes either return as interface call or posted to client    #
###############################################################################
******************************************************************************/

/*!
 *  \brief  Requested operations was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define MHC_API_STATUS_OK \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_GENERAL, \
                MHC_SEVERITY_NONE,  0x00000000))

/*!
 *  \brief  There was an unknown error occurred while executing the request.
 */
#define MHC_API_STATUS_NOT_OK \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_GENERAL, \
                MHC_SEVERITY_SEVERE, 0x00000001))

/*!
 *  \brief  One of the parameter is not valid for the request. Possible reasons
 *          for this error are:
 *              1. NULL Pointer as parameter,
 *              2. Value out of expected range (especially enumerations values).
 */
#define MHC_API_STATUS_INVALID_PARAMETER \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_GENERAL, \
                MHC_SEVERITY_SEVERE, 0x00000002))

/*!
 *  \brief  Given handle is invalid or NULL. The handle type depends on the
 *          request call.
 */
#define MHC_API_STATUS_INVALID_HANDLE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_GENERAL, \
                MHC_SEVERITY_SEVERE, 0x00000003))

/*!
 *  \brief  Request type is not support in the current state of the session
 *          or module.
 */
#define MHC_API_STATUS_INVALID_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_GENERAL, \
                MHC_SEVERITY_SEVERE, 0x00000004))

/*!
 *  \brief  MH Carousel is already initialized, could not process initialize
 *          request. This would be return if MHC is initialized more than once.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MHC_ALREADY_INITIALIZED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                MHC_SEVERITY_WARNING, 0x00000005))

/*!
 *  \brief  Could not create required resource for MH Carousel i.e., task,
 *          semaphore, or queue create has failed. This can be a return during
 *          the run level request for the MHC. This is a FATAL error due to
 *          which MHC cannot be initialized.
 */
#define MHC_API_STATUS_RESOURCE_CREATION_FAILED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                MHC_SEVERITY_FATAL,   0x00000006))

/*!
 *  \brief  This error is returned when client tries to access MHC without
 *          initialization.To avoid this error, client needs to initialize MHC
 *          before using its functionalities.
 */
#define MHC_API_STATUS_MHC_NOT_INITIALIZED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                MHC_SEVERITY_FATAL,   0x00000007))

/*!
 *  \brief  This error code indicates that MHC has lost the media connection.
 *          This would be the payload for session suspended event. Media
 *          connection is considered to be lost when it stops, closed,
 *          destroyed or freed.
 */
#define MHC_API_STATUS_MEDIA_CONNECTION_LOST \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                MHC_SEVERITY_FATAL,   0x00000008))

/*!
 *  \brief  This error code indicates that MHC has gain the media connection.
 *          This would be the payload for session resumed event.
 *          Media connection is considered to be gained when it starts or runs.
 */
#define MHC_API_STATUS_MEDIA_CONNECTION_GAIN \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                MHC_SEVERITY_FATAL,   0x00000009))

/*!
 *  \brief  This error indicates that the requested information could not be
 *          stored in the buffer provided by the client/caller.
 *          Client should try to request the same information with more buffer
 *          size.Upon this error MHC will not take any action.
 */

#define MHC_API_STATUS_BUFFER_INSUFFICIENT \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                MHC_SEVERITY_FATAL,   0x00000010))
/*!
 *  \brief  This error is reported when the request is made with a wrong
 *            xconnection which is non exsistent.
 */

#define MHC_API_STATUS_MEDIA_CONNECTION_INVALID \
                (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                    MHC_SEVERITY_FATAL,   0x00000011))

/*!
 *  \brief  This error is reported when the session is suspended as
 *            the given application is not found in the new acquired root.
 */

#define MHC_API_STATUS_APPLICATION_NOT_FOUND \
                (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                    MHC_SEVERITY_FATAL,   0x00000012))

/*!
 *  \brief  This error is reported when the session is suspended as the
 *            session is not having valid application ID or PID value.
 */

#define MHC_API_STATUS_APP_ID_OR_PID_INVALID \
                (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_INIT, \
                    MHC_SEVERITY_FATAL,   0x00000013))

/*!
 *  \brief  This error indicates that the requested feature is not supported.
 *          This may be because of wrong config parameters or the feature is
 *          really not supported for now.
 */
#define MHC_API_STATUS_FEATURE_NOT_SUPPORTED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_GENERAL, \
                MHC_SEVERITY_SEVERE, 0x00000014))

/*!
 *  \brief  Application name is either null or name string does not terminate
 *          with '\0'.This error is return during new client create request.
 *          To avoid this error, client must provide proper application name.
 */
#define MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_CLIENT, \
                MHC_SEVERITY_SEVERE,   0x00000101))

/*!
 *  \brief  Given application name in the client create request is already
 *          registered.Upon this error no action is taken by MHC.
 */
#define MHC_API_STATUS_CLIENT_ALREADY_CREATED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_CLIENT, \
                MHC_SEVERITY_SEVERE,   0x00000102))

/*!
 *  \brief  Maximum number of clients supported by the MHC is already created.
 *          No more client create request can be processed.
 */
#define MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_CLIENT, \
                MHC_SEVERITY_SEVERE,   0x00000103))

/*!
 *  \brief  Delete request for given client is in progress.
 *          No more client delete request can be processed.
 */
 #define MHC_API_STATUS_CLIENT_DELETE_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_CLIENT, \
                MHC_SEVERITY_SEVERE,   0x00000104))

/*!
 *  \brief  Maximum number of sessions supported by MHC is already created.
 *          No more session create request can be honored.
 *          Client can destroy unused session to avoid this error.
 */
#define MHC_API_STATUS_SESSION_MAX_SESSIONS_CREATED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_WARNING, 0x00000201))

/*!
 *  \brief  This error can be due to invalid media connection provided in the
 *          assign media connection call.
 */
#define MHC_API_STATUS_SESSION_INVALID_MEDIA_CONNECTION \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_WARNING, 0x00000202))

/*!
 *  \brief  This error indicates that the requested operation on the given
 *          session cannot be processed as session is in SUSPENDED state.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_WARNING, 0x00000203))

/*!
 *  \brief  This error indicates that the requested operation cannot be
 *          processed as previous session suspend request is in progress.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_SESSION_SUSPEND_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_WARNING, 0x00000204))

/*!
 *  \brief  This error indicates that the requested operation cannot be
 *          processed as previous destroy session request is in progress.
 *          Upon this error no action is taken by MHC, it continues with the
 *          deletion process.
 */
#define MHC_API_STATUS_SESSION_DESTROY_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_SEVERE, 0x00000205))

/*!
 *  \brief  This error code indicates that MHC is in process of destroying the
 *          given session (due to the deletion of the client which created
 *          this session) and so no further request can be made for the session.
 *          Upon this error no action is taken by MHC, it continues with the
 *          deletion process.
 *
 *          Note: Upon the completion of session purging, no notification is
 *          sent to the client as the session is purged due to deletion of the
 *          client.If client needs a notification, it is recommended to delete
 *          all the sessions (explicitly) before deleting the client itself.
 */
#define MHC_API_STATUS_SESSION_PURGING_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_SEVERE, 0x00000206))

/*!
 *  \brief  This error indicates that the requested operation cannot be
 *          processed as the session is NOT in SUSPENDED state.
 *          Upon this error no action is taken by MHC.
 */
#define MHC_API_STATUS_SESSION_NOT_IN_SUSPENDED_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_WARNING, 0x00000207))

/*!
 *  \brief  This error code indicates that MHC is in process of resuming the
 *          given session and so it cannot process the requested operation.
 *          Upon this error no action is taken by MHC, it continues with the
 *          previous resume operation.
 */
#define MHC_API_STATUS_SESSION_RESUME_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_SESSION, \
                MHC_SEVERITY_WARNING, 0x00000208))

/*!
 *  \brief  Maximum number of modules supported by MHC is already requested.
 *          No more new module request can be processed.
 *          Client can delete the previously opened module to avoid this error.
 */
#define MHC_API_STATUS_MODULE_MAX_MODULES_CREATED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_WARNING, 0x00000301))

/*!
 *  \brief  This error indicates that the requested operation cannot be
 *          processed as MHC is in process of opening the given module.
 *          Upon this error no action is taken by MHC, it continues with
 *          the previous open request.
 */
#define MHC_API_STATUS_MODULE_OPEN_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000302))
/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          performed as module is already being monitored.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_ALREADY_MONITORED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000303))

/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          performed as module is not enabled.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_NOT_MONITORED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000304))


/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          preformed as module is in SCHEDULED state.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_IN_SCHEDULED_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000305))

/*!
 *  \brief  This error code indicates that the requested operation
 *          cannot be preformed as module is in SUSPENDED state.
 *          Client can resume the session to avoid this error.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_IN_SUSPENDED_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000306))

/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          preformed as module is in UPDATING state.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_IN_UPDATING_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE,0x00000307))

/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          preformed as the previous close module request is in progress.
 *          Upon this error no action will be taken by MHC, it continues with
 *          the previous close request.
 */
#define MHC_API_STATUS_MODULE_CLOSE_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000308))

/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          preformed as the previous delete module request is in progress.
 *          Upon this error no action will be taken by MHC, it continues with
 *          the previous delete request.
 */
#define MHC_API_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000309))

/*!
 *  \brief  This error code indicates that MHC is in process of deleting the
 *          given module (due to the deletion of the session) and so no
 *          further request can be made for the module.
 *          Upon this error no action is taken by MHC, it continues with the
 *          deletion process.
 *
 *          Note: Upon the completion of module purging, no notification is sent
 *          to the client as the module is purged due to deletion of the session.
 *          If client needs a notification, it is recommended to delete all the
 *          modules (explicitly) before deleting the session/client itself.
 */
#define MHC_API_STATUS_MODULE_PURGING_IN_PROGRESS \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000310))

/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          preformed as module is in CLOSED state.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_IN_CLOSED_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000311))

/*!
 *  \brief  This error code indicates that the requested operation cannot be
 *          preformed as module is in OPENED state.
 *          Upon this error no action will be taken by MHC.
 */
#define MHC_API_STATUS_MODULE_IN_OPENED_STATE \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000312))

/*!
 *  \brief  This error indicate that module information does not match the
 *          actual module size. This can happen when client provided a wrong
 *          module size during OpenRequest(). This error will be triggered once
 *          MHC receives first section of the module.
 *          Upon this error, MHC will delete the module and a notification
 *          will be sent to client via listener.
 *
 *          Note:
 *          This error code will be a payload for
 *              "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" event sent to
 *              the client.
 *          This error code can only come for module that has less than
 *              255 sections.
 *          Upon this error, client can request to open the module with
 *              correct module size.
 *          Upon this error, MHC will purge the module details; therefore
 *              module handle given by the MHC will not longer be valid.
 *          This error will not be sent if there is version update that
 *              causes the module size to change. In such case MHC will
 *              collect the new version data and inform client about the new
 *              module size via "MHC_API_EVENT_MODULE_VERSION_CHANGED"
 *              event.
 */
#define MHC_API_STATUS_MODULE_SIZE_INVALID \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000313))

/*!
 *  \brief  This error indicate that module information does not match the
 *          actual module data. This can happen when client provided a wrong
 *          block size during OpenRequest(). This error will be triggered once
 *          MHC receives first section of the module.
 *          Upon this error, MHC will delete module and a notification
 *          will be sent to client via listener.
 *
 *          Note:
 *          This error code will be a payload for
 *              "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" event sent to the
 *              client.
 *          Upon this error, client can request to open the module with
 *              correct block size for the module.
 *          Upon this error, MHC will purge the module details; therefore
 *              module handle given by the MHC will not longer be valid.
 *          It expected that the block size for module will not change upon
 *              the version change, if it changes then MHC will delete the
 *              module and an event "MHC_API_EVENT_MODULE_ACQUISITION_FAILED"
 *              with current error code as payload will be sent to the client.
 *              Upon which client can open module with new module information.
 */
#define MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE,0x00000314))

/*!
 *  \brief  This error indicates that the requested operation cannot be performed
 *          as an application container for the session is not found in the
 *          transport stream. This will be returned only if application container
 *          acquisition times out during acquisition.
 *          Upon this error MHC will reschedule application container
 *          acquisition.Upon this error client can hold their query till they
 *          get "MHC_API_EVENT_SESSION_AC_ACQUIRED" notification from MHC.
 */
#define MHC_API_STATUS_AC_NOT_FOUND \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000401))

/*!
 *  \brief  This error indicates that requested operation cannot be performed
 *          as an application container for the session is not acquired by the MHC
 *          MHC is in the process of acquiring the application container
 *          (it may be partially acquired or just scheduled).
 *          Upon this error MHC will wait till application container gets
 *          acquired or it times out.
 *          Upon this error client can hold their query till they get
 *          "MHC_API_EVENT_SESSION_AC_ACQUIRED" notification from MHC.
 *
 */
#define MHC_API_STATUS_AC_NOT_ACQUIRED \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000402))

/*!
 *  \brief  This error indicates that the requested operation cannot be performed
 *          as the sub-container is not found in the current application
 *          container for the given session.Upon this error MHC will not take
 *          any action.Upon this error client can check the input parameter and
 *          try again.
 */
#define MHC_API_STATUS_SC_NOT_FOUND \
            (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID, MHC_IF_ID_MODULE, \
                MHC_SEVERITY_SEVERE, 0x00000403))

/******************************************************************************
###############################################################################
#       MHC Defines for Events Posted to the Client Via Listener.             #
###############################################################################
******************************************************************************/

/* Base address mask and value of MHC event. CCE - Carousel Component Event. */
/*!
 *  \brief  MH Carousel notification event base value. This value along with
 *          the mask (below) can be used to filter MHC event, if there is a
 *          common event handler (listener) on client side.
 */
 /* CQ 558569 */ /* Resolving misra warnings */
#define MHC_API_EVENT_BASE      (0x0CCE0000U)

/*!
 *  \brief  MH Carousel notification event mask. This value along with
 *          the event base (above) can be used to filter MHC event, if there is
 *          a common event handler (listener) on client side.
 */
#define MHC_API_EVENT_MASK      (0xFFFF0000U)

/*
 * The following events are posted to client via notification function.
 * Each of these events may have different payload type as described below.
 * Payload is one of the parameter of the listener call.
 */
/*!
 *  \brief  This event is posted to the client via listener once the given
 *          application is found in the currently acquired root container.
 *          Payload is a pointer to MHC_API_APPLICATION_INFO. Using this client
 *          can get all information related to the application like
 *          media_connection(on which the root was found), root_pid,
 *          root_timeout, application name, application ID, block size,
 *          application pid and application block size.
 *
 *          Note:
 *          Root can be requested by any client, but the notifications are
 *          sent to all the MHC client, once it is acquired.
 *          This event will be posted every time the root container is
 *          acquired / updated.
 *          Upon this event client can create new session to get the
 *          required module or resume the previously suspended
 *          session for the given media connection.
 *          Root PID value can be used by the client to create the session to
 *          acquire all the module available on the same PID as ROOT. This can
 *          also be used by client if it needs the complete root container data
 *          (as raw bytes).
 */
#define MHC_API_EVENT_CLIENT_APPLICATION_FOUND \
            (MHC_API_EVENT_BASE + 0x00000101U)

/*!
 *  \brief  This event is posted to the client via listener once the given
 *          application is not found in the currently acquired root
 *          container. Payload is pointer to the MHC_API_APPLICATION_INFO
 *          structure, it provides a valid media connection but rest of
 *          the application information is not valid and shall be ignored
 *          by the client.Upon this event MHC will only suspend all the session
 *          related to the media connection.
 *
 *          Note:
 *          Application information values shall be ignored by the client.
 *          Only media_connection is valid.
 *          Upon this event client has to to delete the session(s) for the given
 *          media connection if required as MHC will only suspend the session.
 */
#define MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND \
            (MHC_API_EVENT_BASE + 0x00000102U)

/*!
 *  \brief  This event indicates that the client destroy request completed.
 *          Payload is value of type MHC_API_STATUS. Payload indicates the
 *          success or failure of the request. In success case payload will have
 *          "MHC_API_STATUS_OK' as status and all other values indicate an
 *          error or a warning.
 */
#define MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS \
            (MHC_API_EVENT_BASE + 0x00000103U)

/*!
 *  \brief  This event indicates that the session destroy request completed.
 *          Payload is value of type MHC_API_STATUS.
 *          Payload indicate the success or failure of the request.
 *          In success case payload will have "MHC_API_STATUS_OK" as status.
 *          all other values indicate an error or a warning.
 */
#define MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS \
            (MHC_API_EVENT_BASE + 0x00000201U)

/*!
 *  \brief  This event indicates session suspend request completed.
 *          Payload is value of type MHC_API_STATUS.
 *          Payload indicate the success or failure of the request.
 *          In success case payload will have "MHC_API_STATUS_OK' as status.
 *          all other values indicate an error or a warning.
 */
#define MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS \
            (MHC_API_EVENT_BASE + 0x00000202U)

/*!
 *  \brief  This event indicates session resume request completed.
 *          Payload is value of type MHC_API_STATUS.
 *          Payload indicate the success or failure of the request.
 *          In success case payload will have "MHC_API_STATUS_OK' as status.
 *          all other values indicate an error or a warning.
 */
#define MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS \
            (MHC_API_EVENT_BASE + 0x00000203U)

/*!
 *  \brief  This event indicates application container is acquired for the
 *          given session.Payload is ptr to byte value indicating the
 *          application version received by MHC.
 */
#define MHC_API_EVENT_SESSION_AC_ACQUIRED \
            (MHC_API_EVENT_BASE + 0x00000204U)

/*!
 *  \brief  This event indicates application container is timed out for the given
 *          session. Payload will be set to NULL.
 */
#define MHC_API_EVENT_SESSION_AC_TIMED_OUT \
            (MHC_API_EVENT_BASE + 0x00000205U)

/*!
 *  \brief  This event is posted once a new version data of the application
 *          container is acquired by the MHC.
 *          Payload is ptr to byte value indicating the new version received
 *          by MHC.
 */
#define MHC_API_EVENT_SESSION_AC_VERSION_CHANGED \
            (MHC_API_EVENT_BASE + 0x00000206U)

/*!
 *  \brief  This event is posted once a application is not found either due to headend changes or
 *          application is not found in the root.
 */

#define MHC_API_EVENT_SESSION_SUSPENDED  \
            (MHC_API_EVENT_BASE + 0x00000207U)

/*!
 *  \brief  This event indicates the requested module is opened (acquired)
 *          successfully. Payload is pointer to MHC_API_MODULE_DATA.
 *          Payload contains information like module
 *          data length ()size,version and a pointer to module data in case of
 &          memory module or a pointer to the null terminating file name in
 *          case of file module..
 *
 *          Note:
 *          In case of module to file, client should read the data from
 *          the file on this notification.
 *          Module state will be "OPENED" after this notification; it is
 *          advised to close the module as soon as possible by the
 *          client. After close module only client can go for monitoring
 *          the module (if required).
 */
#define MHC_API_EVENT_MODULE_OPENED \
            (MHC_API_EVENT_BASE + 0x00000301U)

/*!
 *  \brief  This event indicates that the module data could not be collected
 *          in the requested time.
 *          After this notification MHC will delete the module.
 *
 *          Note:
 *          After this notification, client cannot request for any operation
 *          on the module as it will be deleted by MHC.
 *          Upon this notification, client can request for the same module
 *          again through OpenModule() request (if required).
 */
#define MHC_API_EVENT_MODULE_TIMED_OUT \
            (MHC_API_EVENT_BASE + 0x00000302U)

/*!
 *  \brief  This event indicates the status of the module close request.
 *          Payload is value of type MHC_API_STATUS.Payload indicates the success
 *          or failure of the request. In success case payload will have
 *          "MHC_API_STATUS_OK' as status all other values indicate an error
 *          or a warning.
 */
#define MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS \
            (MHC_API_EVENT_BASE + 0x00000303U)

/*!
 *  \brief  This event is posted to the client dues to any of the following
 *          error
 *              -> Module size given in the open request does not match
 *                 with the actual size.This is parameter error.
 *              -> Module block size given in the open request does not
 *                 match the actual block size.This is parameter error.
 *              -> MHC was not able to schedule the module. This is internal
 *                 error.
 *              -> MHC is not able to open the file or get the requested memory.
 *                 This is internal error.
 *              -> MHC is not able to set the timer for the module.
 *                 This is internal error.
 *          Payload is value of type MHC_API_STATUS. Payload indicates the
 *          reason of the failure. Possible values are
 *          "MHC_API_STATUS_MODULE_SIZE_INVALID",
 *          "MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID", "MHC_API_STATUS_NOT_OK"
 *          etc. After this notification MHC will delete the module and a
 *          notification will be sent to the client.
 *
 *          Notes:
 *          After this notification, client cannot request for any operation
 *          on the module (with the given handle).
 *          Upon this event client can request to open the module with
 *          correct parameter.
 */
#define MHC_API_EVENT_MODULE_ACQUISITION_FAILED \
            (MHC_API_EVENT_BASE + 0x00000304U)

/*!
 *  \brief  This event indicates the status of the module delete request.
 *          Payload is value of type MHC_API_STATUS.
 *          In success case payload will have "MHC_API_STATUS_OK' as status
 *          all other values indicate an error or a warning.
 *
 *          Note:
 *          After this notification, client cannot request for any operation
 *              on the module (with the given handle).
 */
#define MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS \
            (MHC_API_EVENT_BASE + 0x00000305U)

/*!
 *  \brief  This event is posted once a new version data of the module
 *          under acquisition or monitoring is acquired by the MHC.
 *          Payload is pointer to MHC_API_MODULE_DATA.
 *          Payload contains information about module data like data length(size)
 *          and new version. Data pointer of the payload structure is set to
 *          'NULL' and must be ignored by client.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */
#define MHC_API_EVENT_MODULE_VERSION_CHANGED \
            (MHC_API_EVENT_BASE + 0x00000306U)
/*!
 *  \brief  this event is posted once the request for monitoring is successfull.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */

#define MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS \
            (MHC_API_EVENT_BASE + 0x00000307U)

/*!
 *  \brief  this event is posted once the request for monitoring once is successfull.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */

#define MHC_API_EVENT_MODULE_MONITOR_ONCE_STATUS \
                (MHC_API_EVENT_BASE + 0x00000308U)

/*!
 *  \brief  this event is posted once cancelation  for monitoring is successfull.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */

#define MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS \
            (MHC_API_EVENT_BASE + 0x00000309U)

/*!
 *  \brief  This event is posted when client memory for module storage is not enough
 *          or Module is more than 1MB (RAM Module should not be more than 1MB).
 *          After this notification MHC will delete the module and a notification
 *          will be sent to the client. Refer MHC_API_MODULE_CLIENT_MEMORY_INADEQUATE
 *          for the payload.
 *
 *          Note:
 *          After this notification, client cannot request for any operation
 *          on the module (with the given handle).
 *          Upon this event client can request to open the module with
 *          required memory allocated.
 */

#define MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS \
            (MHC_API_EVENT_BASE + 0x00000310U)

/*!
 *  \brief  this event is posted once the request for monitor notify is successfull.
 *          Payload will be pointer to the structure MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO
 *          Note:
 *          Payload of this event will be MHC_API_STATUS.
 *          After this notification, client shall wait until
 *          MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC event is received
 */

#define MHC_API_EVENT_MODULE_MONITOR_NOTIFY_STATUS \
            (MHC_API_EVENT_BASE + 0x00000311U)

/*!
 *  \brief  This event is posted once a new version identified for the module
 *          registerd under monitor notify.
 *          Payload is pointer to MHC_API_MODULE_MONITOR_NOTIFY_INFO.
 *          Payload contains information about module like module name
 *          and new version. Payload data shall be freed by MHC after the listener
 *          is returned hence client must copy module name string and version
 *          for further reference by the client.
 *          Note:
 *          After this notification, client can request to open/monitor acquire the
 *          module to acquire the data with the name given in this notification.
 */
#define MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC \
            (MHC_API_EVENT_BASE + 0x00000312U)

/*!
 *  \brief  This event is posted if the acquiring or monitoring module
 *          is not found in application container
 *          Payload is pointer to MHC_API_MODULE_MONITORED_NOT_FOUND_INFO.
 *          Payload contains information about module like module handle
 *          and module name. Payload data shall be freed by MHC after the listener
 *          is returned hence client must copy module name string and version
 *          for further reference by the client.
 *          Module handle and/or module name will be valid (based on the
 *          monitoring or aquisition mode)
 *          Note:
 *          After this notification, client shall disable monitoring/delete module
 */
#define MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND \
            (MHC_API_EVENT_BASE + 0x00000313U)

/*!
 *  \brief  this event is posted once the request for monitoring is successfull.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */

#define MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS \
            (MHC_API_EVENT_BASE + 0x00000307U)

/*!
 *  \brief  this event is posted once the request for monitoring once is successfull.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */

#define MHC_API_EVENT_MODULE_MONITOR_MODE_ONCE_ACQUIRE_STATUS \
                (MHC_API_EVENT_BASE + 0x00000308U)

/*!
 *  \brief  this event is posted once cancelation  for monitoring is successfull.
 *          Note:
 *          After this notification, client can request to open the module to
 *          read the new acquired data with the handle given in this notification.
 */

#define MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_STATUS \
            (MHC_API_EVENT_BASE + 0x00000309U)

/*!
 *  \brief  this event is posted once the request for monitoring is successfull.
 */

#define MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS \
            (MHC_API_EVENT_BASE + 0x00000314U)

/*!
 *  \brief  this event is posted once cancelation  for monitoring is successfull
 *          for monitor notify monitoring mode (MHC_API_MODULE_MONITOR_MODE_NOTIFY).
 *          Payload data MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO shall
 *          be freed by MHC after the listener is returned hence client must
 *          copy module name string for further reference by the client.
 */

#define MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS \
            (MHC_API_EVENT_BASE + 0x00000315U)

/*!
 *  \brief  this event indicates that MHC is received the module and in the process
 *          of acquisition, this event is posted when module acquisition is not
 *          completed and/or acquiring state is in updating or scheduled state
 *  NOTE:
 *          once after receiving this client has to wait for the
 *          MHC_API_EVENT_MODULE_OPENED/MHC_API_EVENT_MODULE_VERSION_CHANGED
 *          notification
*/

#define MHC_API_EVENT_MODULE_UPDATE_IN_PROGRESS\
            (MHC_API_EVENT_BASE + 0x00000316U)

/*!
 *  \brief  this event indicates that MHC is received the section
 *
 *  NOTE:
 *          once after receiving this client can process the section_data
 */

#define MHC_API_EVENT_SECTION_ACQUIRED  \
            (MHC_API_EVENT_BASE + 0x00000401U)


/*! @} */

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_enums
 * @{
 */

/*!
 *  \brief  This enumerates the run levels of MHC.
 */
typedef enum MHC_RUN_LEVEL
{
    MHC_RUN_LEVEL_START = 0,      /*!< Not to be used by client, It's only to
                                      validate the user input. */

    MHC_RUN_LEVEL_INITIALISE = 1, /*!< 1. This run level initializes the
                                      internal data structures of the MHC
                                      component. */

    MHC_RUN_LEVEL_PREPARE = 2,    /*!< 2. This run level will create the required
                                      resources for MHC like semaphores, queues
                                      and task. */

    MHC_RUN_LEVEL_ACTIVE = 3,     /*!< 3. In this run level, MHC will register the
                                      callback function to get appropriate
                                      events from middleware for PMT update and
                                      media connection update. This will make
                                      MHC ready for usage. */

    MHC_RUN_LEVEL_PVR = 4,        /*!< 4. To enable XTV File System */

    MHC_RUN_LEVEL_STANDBY = 5,    /*!< 5. Not in use. Reserved for future. */

    MHC_RUN_LEVEL_SHUTDOWN = 6,   /*!< 6. This will terminate the MHC engine it
                                      would freeing all the resources
                                      created/held by MHC. */

    MHC_RUN_LEVEL_END = 0xffff    /*!< Not be used by client, It's only to
                                      validate the user input. */
} MHC_RUN_LEVEL;

/*!
 *  \brief  This enumeration lists different types of handles. It will be used
 *          by the client for listener function to identify the type handle.
 */
typedef enum MHC_API_HANDLE_TYPE
{
    MHC_API_HANDLE_TYPE_START = 0,   /*!< Not be used by client, It's only to
                                         validate the user input. */

    MHC_API_HANDLE_TYPE_CLIENT = 1,  /*!< 1. Handle to Client. */
    MHC_API_HANDLE_TYPE_SESSION = 2, /*!< 2. Handle to session. */
    MHC_API_HANDLE_TYPE_MODULE = 3,  /*!< 3. Handle to module. */
    MHC_API_HANDLE_TYPE_SECTION = 4,  /*!< 4. Session Handle and the sections. Only applicable for open_filtering */

    MHC_API_HANDLE_TYPE_END = 0xffff /*!< Not be used by client, It's only to
                                         validate the user input. */
} MHC_API_HANDLE_TYPE;

/*!
 *  \brief  The module storage type is specified by this enumeration. The
 *          enumeration only indicated the capability of MH carousel to support
 *          storage type only if middleware and hardware (platform) support is
 *          available.
 */
typedef enum MHC_API_MODULE_STORAGE_TYPE
{
    MHC_API_MODULE_STORAGE_TYPE_START = 0, /*!< Not be used by client, It's only
                                               to validate the user input. */

    MHC_API_MODULE_STORAGE_TYPE_RAM = 1,   /*!< 1. Module stored in memory (RAM). */
    MHC_API_MODULE_STORAGE_TYPE_HDD = 2,   /*!< 2. Module stored in hard disk drive
                                               (in a HDD file format). */
    MHC_API_MODULE_STORAGE_TYPE_BFS = 3,   /*!< 3. Module stored in BFS
                                                (for CDB files). */
    MHC_API_MODULE_STORAGE_TYPE_POSIX = 4,   /*!< 4. Module stored in poxix File system. */
    MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY = 5,   /*!< 5. Module stored in RAM/
                                               byte array given by the client. */
    MHC_API_MODULE_STORAGE_TYPE_END  = 0xffff   /*!< Not be used by client, It's only
                                               to validate the user input. */
} MHC_API_MODULE_STORAGE_TYPE;

/*!
 *  \brief  This enumeration lists different types object stored in the
 *          binary repository sub-container.
 */
typedef enum MHC_API_BR_OBJECT_TYPE
{
    MHC_API_BR_OBJECT_TYPE_START = 0,   /*!< Not be used by client, It's only to
                                         validate the user input. */

    MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM = 1,  /*!< 1. This object is null
                                                    terminating ASCII string. */

    MHC_API_BR_OBJECT_TYPE_END = 0xffff     /*!< Not be used by client, It's only to
                                         validate the user input. */
} MHC_API_BR_OBJECT_TYPE;

/*!
 *  \brief  This enumeration lists different types object stored in the
 *          binary repository sub-container.
 */
typedef enum MHC_API_MODULE_COMPRESSION
{
    MHC_API_MODULE_COMPRESSION_START = 0, /*!< 0. Not be used by client, It's only
                                              to validate the user input. */

    MHC_API_MODULE_COMPRESSION_NO = 1,    /*!< 1. No compression used. */
    MHC_API_MODULE_COMPRESSION_ZLIB = 2,  /*!< 2. Zlib compression used. */

    MHC_API_MODULE_COMPRESSION_END = 0xffff  /*!< Not be used by client, It's only
                                              to validate the user input. */
} MHC_API_MODULE_COMPRESSION;


/*!
 *  \brief  This enumeration lists different type of data in session open request
 */
typedef enum MHC_API_SESSION_DATA_TYPE
{
    MHC_API_SESSION_DATA_TYPE_START = 0,      /*!< Not be used by client, It's
                                              only to validate the user input.*/
    MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT = 1, /*!< 1. It represents the application
                                              container timeout. */
    MHC_API_MODULE_DATA_TYPE_END = 0xffff     /*!< Not be used by client, It's
                                              only to validate the user input. */
} MHC_API_SESSION_DATA_TYPE;



/*!
 *  \brief  This enumeration lists different flags of session. It will be used
 *          by the client while creating a new session. This flags are bit wise
 *          values that can be ORed to set all the desired property of the session.
 */
typedef enum MHC_API_SESSION_FLAG
{
    MHC_API_SESSION_FLAG_START = 0x0,     /*!< Not be used by client, It's
                                              only to validate the user input.*/
    MHC_API_SESSION_FLAG_ACQUIRE_AC = 0x1,/*!< 1. This flag indicates that MHC
                                             shall acquire application container
                                             on session creation.Default behavior
                                             is not to acquire application
                                             container.
                                             Note: If this flag is set then
                                             application container timeout should
                                             be specified in the request*/
    MHC_API_SESSION_FLAG_TS_BASED = 0x2,  /*< 2.  This flag indicates that client
                                             wants to create a TS-dependent
                                             session.Default behavior is to
                                             create service-dependent session.*/

    MHC_API_SESSION_FLAG_APP_ID_INVALID = 0x4,
                                          /*< 4.  This flag indicates that client
                                             wants to create a session with invalid
                                             application ID.*/

    MHC_API_SESSION_FLAG_APP_PID_INVALID = 0x8,
                                          /*< 8.  This flag indicates that client
                                             wants to create a session with invalid
                                             application PID.*/

    MHC_API_SESSION_FLAG_OPEN_FILTER = 0x10,
                                          /*< 16  This flag indicates that client
                                            wants to acquire the limited modules 
                                            (defined as MHC_MAX_MODULE in mhc.cfg) with open
                                            filter for the given session */
    MHC_API_SESSION_FLAG_DISABLE_AC_CACHING  = 0x20,
                                          /*< 32  This can be used by client to disable the AC caching in MHC, this is recommended only for the STB with low memory"
                                                  By default AC will be cached / buffered by MHC for all sessions */

    MHC_API_SESSION_FLAG_OPEN_FILTER_ALL_AND_SECTIONS_PASS_THROUGH_TO_CLIENT = 0x40,
                                          /*< 64  This flag indicates that client
                                            requests all modules to be acquired for the given PID with open
                                            filter for the given session. MHC passes the sections to the client - without processing any of the sections acquired */

    MHC_API_SESSION_FLAG_END = 0xffff     /*!< Not be used by client, It's
                                              only to validate the user input. */
} MHC_API_SESSION_FLAG;


/*!
 *  \brief  This enumeration lists types of session properties.
            This will be enhanced in future based on the requirements..
 */
typedef enum MHC_API_SESSION_PROPERTY_TYPE
{
    MHC_API_SESSION_PROPERTY_TYPE_START = 0x0,            /*!< Not be used by client, It's
                                                          only to validate the user input.*/

    MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION = 0x01,     /*< 1.  This flag indicates that client
                                                            wants to set session property with MC.*/

    MHC_API_SESSION_PROPERTY_APP_PID = 0x02,              /*< 2.  This flag indicates that client
                                                            wants to set session property with
                                                            Application PID.*/

    MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG = 0x03,     /*< 3.  This flag indicates that client
                                                            wants to set session property with
                                                            Open filter flag.*/

    MHC_API_SESSION_PROPERTY_OPEN_MAX_FILES = 0x04,        /*< 4.  This flag indicates that client
                                                            wants to set session property with
                                                            open_max_file.*/

    MHC_API_SESSION_PROPERTY_TYPE_END = 0xffff            /*!< Not be used by client, It's
                                                          only to validate the user input.*/

}MHC_API_SESSION_PROPERTY_TYPE;



/*!
 *  \brief  This enumeration lists different types of sub-container of
 *          MH.Carousel.The type of SC is based on MHC specification reference[1].
 */
typedef enum MHC_API_SC_TYPE

{
    MHC_API_SC_TYPE_START = 0x0,               /*!< Not be used by client, It's
                                            only to validate the user input.  */
    MHC_API_SC_TYPE_APPLICATION_LIST = 0x1,  /*!< 1.Application list sub-container. */
    MHC_API_SC_TYPE_VERSION_DELTA_LIST = 0x2,/*!< 2.Version delta list sub-container.*/
    MHC_API_SC_TYPE_BD_ASSET_SET_LIST = 0x3, /*!< 3.BDL asset set list sub-container.*/
    MHC_API_SC_TYPE_NAMED_MODULES = 0x4,     /*!< 4.Named modules sub-container.  */
    MHC_API_SC_TYPE_MEDIA_LIST = 0x5,        /*!< 5.Media list sub-container.  */
    MHC_API_SC_TYPE_DELETED_MEDIA = 0x6,     /*!< 6.Deleted media sub-container. */
    MHC_API_SC_TYPE_ENTITY_REPOSITORY = 0x7, /*!< 7.Entity repository sub-container.*/
    MHC_API_SC_TYPE_DELETED_ENTITIES = 0x8,  /*!< 8.Deleted entities sub-container.*/
    MHC_API_SC_TYPE_SCHEMAS = 0x9,           /*!< 9.Schemas sub-container.*/
    MHC_API_SC_TYPE_DELETED_SCHEMAS = 0xA,   /*!< 10.Deleted schemas sub-container.*/
    MHC_API_SC_TYPE_BINARY_REPOSITORY = 0xB, /*!< 11.Binary repository sub-container.*/
    MHC_API_SC_TYPE_MODULES = 0xC,           /*!< 12.Modules sub-container.*/
    MHC_API_SC_TYPE_OFFERS = 0xD,            /*!< 13.Offers sub-container.*/
    MHC_API_SC_TYPE_COMPRESSED = 0xE,        /*!< 14.compressed sub-container.*/
    MHC_API_SC_TYPE_INVALID = 0xff,          /*!< 15.Invalid sub-container.
                                               This can be used to get the count
                                               or information about all
                                               sub-container.*/
    MHC_API_SC_TYPE_END = 0xffff             /*!<  Not be used by client, It's
                                              only to validate the user input.*/
}MHC_API_SC_TYPE;

/*!
 *  \brief  This enumeration lists different types monitoring
 *
 */

typedef enum MHC_API_MODULE_MONITOR_
{
    MHC_API_MODULE_MONITOR_START    = 0x0,  /*!< Not be used by client, It's
                                                                    only to  validate the user input. */
    MHC_API_MODULE_MONITOR_ENABLE   = 0x1,  /*!< 1. Enables monitoring until
                                                                               monitor disable is called. */
    MHC_API_MODULE_MONITOR_DISABLE  = 0x2,  /*!< 2. Disables monitoring */

    MHC_API_MODULE_MONITOR_ONCE     = 0x3,  /*!< 3. Enables monitoring  for one
                                                                    instance i.e  one version changes. */

    MHC_API_MODULE_MONITOR_END      = 0xffff /*!< Not be used by client, It's only to
                                                                                      validate the user input. */
} MHC_API_MODULE_MONITOR;

/*!
 *  \brief  This enumeration lists different types monitoring mode
 *
 */

typedef enum MHC_API_MODULE_MONITOR_MODE_
{
    MHC_API_MODULE_MONITOR_MODE_START           = 0x0,  /*!< Not be used by client, It's
                                                                    only to  validate the user input. */
    MHC_API_MODULE_MONITOR_MODE_ACQUIRE         = 0x1,  /*!< 1. Enables monitoring until
                                                                               monitor disable is called. */
    MHC_API_MODULE_MONITOR_MODE_DISABLE         = 0x2,  /*!< 2. Disables monitoring */

    MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE    = 0x3,  /*!< 3. Enables monitoring  for one
                                                                    instance i.e  one version changes. */

    MHC_API_MODULE_MONITOR_MODE_NOTIFY          = 0x4,  /*!< 3. Enables monitoring  for one
                                                                    instance i.e  one version changes. */

    MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY  = 0x5,  /*!< 2. Disables monitoring of notify monitoring mode */

    MHC_API_MODULE_MONITOR_MODE_END             = 0xffff /*!< Not be used by client, It's only to
                                                                                      validate the user input. */
} MHC_API_MODULE_MONITOR_MODE;

/*!
 *  \brief  This enumeration lists different types of extra module info
 *
 */

typedef enum MHC_API_EXTRA_MODULE_INFO_TYPE_
{
    MHC_API_EXTRA_MODULE_INFO_TYPE_START             = 0x0,      /*!< Not be used by client, It's
                                                                    only to  validate the user input. */
    MHC_API_EXTRA_MODULE_INFO_TYPE_UNCOMPRESSED_SIZE = 0x1,      /*!< 1. Enables monitoring until
                                                                               monitor disable is called. */
    MHC_API_EXTRA_MODULE_INFO_TYPE_END               = 0xffff    /*!< Not be used by client, It's only to
                                                                                      validate the user input. */
} MHC_API_EXTRA_MODULE_INFO_TYPE;

/*! @} */

/******************************************************************************
###############################################################################
#                                  MHC Typedefs.                              #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_typedefs
 * @{
 */

/*!
 *  \brief  Return status of the MHC requests. This is the value even posted
 *          as a payload data for client listener for few events.
 *          All the define starting from MHC_API_STATUS_XXX belongs to this
 *          category.
 */
typedef uint32_t MHC_API_STATUS;

/*!
 *  \brief  Event values posted by MHC to the client via listener. The payload
 *          data of the listener is depended on this event value.
 *          All the define starting from MHC_API_EVENT_XXX belongs to this
 *          category.
 */
typedef uint32_t MHC_API_EVENT;

/*!
 *  \brief  General tag used for all unknown data. This is one of the parameter
 *          of the listener (payload), where it has to be type caste to
 *          required pointer or value based on the event.
 */
typedef void * MHC_API_TAG;

/*!
 *  \brief  Unique handle to the client / session / module. This will be
 *          returned to the client on success. All the further interaction of
 *          client / session / module should be done using this handle.
 */
typedef uint32_t MHC_API_HANDLE;

/*!
 *  \brief  Media connection handle. This is the value stored by
 *          MHC for each session and will be used for scheduling section filter.
 *          Note:
 *          MHC does not alter / create / destroy media connections, it just
 *          stores the media connection values given for the session create
 *          request by the client and uses the same while requesting for the
 *          section data to the lower layer.
 *          It is the responsibility of client to provide the valid media
 *          connections to the MHC.
 */
typedef uint32_t MHC_API_MEDIA_CONNECTION;

/*!
 *  \brief  Function pointer to the client listener. This listener is registered
 *          with MHC while creating a new client. This listener would post
 *          events (MHC_API_EVENT_XXX) related to the client / session / module.
 *          Parameter description:
 *              user_context - Unique identification of client.
 *              handle_type - Type of the handle i.e., client/session/module.
 *              handle -  Unique handle to identify client/session/module
 *                        uniquely.
 *              event -   Event, possible value are all defines (above) that
 *                        starts with MHC_API_EVENT_XXX.
 *              payload - Extra parameter to carry the data associated with the
 *                        event. This has to type caste to the appropriate pointer
 *                        or value based on the event. Check each event
 *                        description for more details on payload values.
 */
typedef void (* MHC_API_CLIENT_LISTENER) (
                    uint32_t            user_context,
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload );

/*! @} */

/******************************************************************************
###############################################################################
#                               Union Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_union
 * @{
 */

    /*!
     *  \brief  This union lists session properties.
        This will be enhanced in future based on the requirements.
     */

typedef union MHC_API_SESSION_PROPERTY_INFO
{
    MHC_API_MEDIA_CONNECTION    media_connection;  /*!< MC value given by the client
                                                       to set session property */

    uint16_t                    app_pid;           /*!< Appl PID given by the client
                                                       to set session property */

    bool                        open_filter_flag;  /*!< Open filter flag given by the client
                                                       to set session property */
/* CQ: 975955 */
    uint16_t                    open_max_files;    /*!< max open files value given by the client
                                                       to set session property.*/

}MHC_API_SESSION_PROPERTY_INFO;


/*! @} */

/******************************************************************************
###############################################################################
#                                 Data Structures.                            #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_structs
  * @{
  */

/*!
 *  \brief  The structure to hold the client information. This information will
 *          be provided by the client during CreateClient() call.
 */
typedef struct MHC_API_CLIENT_INFO
{
    uint8_t app_name[MHC_API_MAX_APPLICATION_NAME_LENGTH]; /*!<
        Applicant name for which client is created. This is the same
        application name which is extracted from ROOT container. */

    MHC_API_CLIENT_LISTENER listener; /*!<
        This listener will be used for posting all the events related to the
        client/session/module. If it is NULL, there will be no notification
        from MHC to the client. This value can be change through
        AssignListener(). */

    uint32_t user_context; /*!<
    This context shall be unique for each client & the same shall be
    sent by MHC during its notifications to client. */
} MHC_API_CLIENT_INFO;

/*!
 *  \brief  Structure to hold the extra data pertaining to the session request.
 *          Client must specify all the extra data related to the request as a
 *          list of these structures
 */

typedef struct MHC_API_SESSION_EXTRA_DATA
{
    MHC_API_SESSION_DATA_TYPE data_type; /*!< Type of data. */
    MHC_API_TAG               data;      /*!<
        Actual data of given data type. This can be pointer to a structure or a
        value directly. The storage and retrieval of data dependent
        on the data_type.  */
} MHC_API_SESSION_EXTRA_DATA;

/*!
 *  \brief  The structure to hold the session information. The session
 *          information will be provided by the client during CreateSession()
 *          call.
 */
typedef struct MHC_API_SESSION_INFO
{
    MHC_API_MEDIA_CONNECTION     media_connection;   /*!<
        Media connection, it is used only for acquiring section. This value can
        be changed through AssignConnection() call later. */

    uint8_t                      app_id;             /*!<
        Application ID used for filtering MPEG sections. */

    uint16_t                     app_pid;            /*!<
        PID value on which the section data is available. */

    uint16_t                     max_open_files;     /*!<
        This is the maximum number of concurrent open files that MHC can
        have at any point. */

    uint32_t                     flags;              /*!<
       This field has bit mask flags to indicate special property of the session.
       The various flags of "MHC_API_SESSION_FLAG" can be ORed in this flag.*/

    uint8_t                      extra_data_count;   /*!<
       Parameter to specify the instances of "MHC_API_SESSION_EXTRA_DATA" pointed
       by extra_data parameter. */

    MHC_API_SESSION_EXTRA_DATA * extra_data;         /*!<
       This extra parameter will be used to provide any extra data based
       on the flags. */
} MHC_API_SESSION_INFO;

/*!
 *  \brief  Structure to hold module size which is 36 bits (to support maximum
 *          of 64 GBytes size) as per MHSI-ICD-002-Media Highway Carousel
            Specifications.doc revision 0.03.
 */
typedef struct MHC_API_MODULE_SIZE
{
    uint32_t lsb;  /*!< LSB value of the module size. */
    uint32_t msb;  /*!< MSB value of the module size. */
} MHC_API_MODULE_SIZE;

typedef struct MHC_API_CLIENT_MEMORY_TAG
{
    uint32_t  memory_size; /*!< Size of memory in Bytes. */

    uint8_t * memory;      /*!< pointer to byte array memory.
        it is expected to be a continuous memory starting from
        "memory" till "memory_size" bytes */

} MHC_API_CLIENT_MEMORY;

/*!
 *  \brief  Structure to hold module information. This information is provided
 *          by the client in the OpenModule() request. All this information
 *          can be extracted from application container.
 */
typedef struct MHC_API_MODULE_INFO
{
    uint16_t                    module_id;      /*!<
        Module ID used for filtering MPEG sections. */

    MHC_API_MODULE_SIZE         size;           /*!<
        Module size. If set to '0' (zero), then MHC assumes that the maximum
        sections of the given module is <= 255 (i.e., section_last_number_exnt
        is '0').
        Note: If this size does not match the actual module size then MHC would
        post and event "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" with status
        "MHC_API_STATUS_MODULE_SIZE_INVALID".  */

    uint16_t                      block_size;     /*!<
        Block size of this module data. If It a non-zero number then it shall
        match with the actual block size, otherwise block_size will be same as
        the section_length (excluding section header).
        Note: If this size does not match the actual module size then MHC would
        post and event "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" with status
        "MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID". */

    uint32_t                       total_timeout_in_ms;  /*!<
        Timeout for acquisition of the requested sections, shall be non-zero
        number. Timeout value in milliseconds. */

    uint32_t                       section_timeout_in_ms; /*!<
        Timeout for acquisition of the one section, shall be non-zero
        number. Timeout value in milliseconds. */

    MHC_API_MODULE_STORAGE_TYPE     storage_type;   /*!<
        This indicates the storage type i.e., module to memory or module to
        file. Based on this value following storage union shall be used. */

    union
    {
        uint8_t *                 file_path; /*!<
        Pointer to the string containing null terminating file path.
        It should not be more than "MHC_API_MAX_FILE_PATH_LENGTH"
        including 255 characters including NULL character. */

        MHC_API_CLIENT_MEMORY *   client_memory; /*!<
        Pointer to the structure containing the memory details provided
        by client. It is expected that the memory provided by client is a
        continuous memory block. */
    } storage;
} MHC_API_MODULE_INFO;

/*!
 *  \brief  This structure holds the information like media connection and
 *          the application details which is found on this connection. Pointer
 *          to this structure is returned as payload to the client in
 *          "MHC_API_EVENT_CLIENT_APPLICATION_FOUND" and
 *          "MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND" events */
typedef struct MHC_API_APPLICATION_INFO
{
    MHC_API_MEDIA_CONNECTION    media_connection;   /*!<
        Media connection for which this notification is given. */

    uint8_t app_name[MHC_API_MAX_APPLICATION_NAME_LENGTH];  /*!<
        Application name extracted from ROOT. It shall be a NULL terminating
        string. */

    uint8_t app_id; /*!< Application ID extracted from ROOT container. */

    uint16_t app_block_size; /*!< Application block size of the application. */

    uint16_t app_pid; /*!< Application PID value. This is value same as root pid
        or the value extracted from PMT based on component tag. */

    uint16_t root_pid; /*!< PID value on which the root container was acquired by
        the MHC. This can be same as app_pid. */

    uint32_t root_timeout_in_ms; /*!< Timeout for acquiring root in milliseconds. */

} MHC_API_APPLICATION_INFO;

/*!
 *  \brief  Structure to hold the data pointer and length of the data. The
 *          pointer to this structure is given as a payload of the event
 *          "MHC_API_EVENT_MODULE_OPENED".
 */
typedef struct MHC_API_MODULE_DATA
{
    MHC_API_MODULE_SIZE data_length;    /*!<
        Length of the data pointed by the *data pointer. */

    uint8_t *             data;           /*!<
        Pointer to the actual module data. */

    uint8_t               version;        /*!< Module version number. */

} MHC_API_MODULE_DATA;

/*!
 *  \brief  This structure stores various details about the sub-container like
 *          type, id, length etc.
 */
typedef struct MHC_API_SC_INFO
{
    uint8_t  type;     /*!< Sub-container type as per MHSI-ICD-002 v0.08. */

    uint16_t id;      /*!< Sub-container id. */

    uint16_t length;  /*!< Sub-container length. */

    uint16_t offset;  /*!< Sub-container offset. */
} MHC_API_SC_INFO;

/*!
 *  \brief  The structure to hold the module details of the named module
 *          list sub-container.
 */
typedef struct MHC_API_NM_MODULE_INFO
{
    uint16_t name_length;                         /*!< Length of the module name.
             */

    uint8_t name[MHC_API_MAX_STRING_LENGTH];      /*!< Module name. This will be
            filled only if the name length is less than
            MHC_API_MAX_STRING_LENGTH including null character. */

    uint16_t name_offset;                         /*!< Module name offset with in
            binary repository sub-container. */

    uint16_t mime_type_length;                    /*!< Length of the module mime
            type length. */

    uint8_t mime_type[MHC_API_MAX_STRING_LENGTH]; /*!< Mime type of the module,
            if mime length is less than MHC_API_MAX_STRING_LENGTH characters
            including null. */

    uint16_t mime_type_offset;                    /*!< Mime type offset with in
            binary repository sub-container. */

    uint16_t module_id;                           /*!< Module id. */

    uint8_t version;                              /*!< Module version number. */

    MHC_API_MODULE_SIZE size;                   /*!< Module size. */

    MHC_API_MODULE_COMPRESSION compression;     /*!< Module compression type. */

    uint32_t total_timeout_in_ms;                  /*!< Module total timeout in
        milliseconds. */

    uint32_t section_period_in_ms;                 /*!< Module section period in
        milliseconds. */

    uint8_t receiver_mask_length;                 /*!< Receiver mask length. */

    uint8_t receiver_bitmask_bytes[MHC_API_MAX_RECV_MASK_LENGTH]; /*!< Receiver
        mask values. */
} MHC_API_NM_MODULE_INFO;

/*!
 *  \brief  This structure holds the information like module handle, module size and
 *          client memory. Pointer to this structure is returned as payload to the
 *          client in "MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS"
 *          event
 */
typedef struct MHC_API_MODULE_CLIENT_MEMORY_INADEQUATE
{
    MHC_API_HANDLE         module_handle;  /*!< Module handle. */

    MHC_API_MODULE_SIZE    module_size;    /*!< Module size. */

    MHC_API_CLIENT_MEMORY  client_memory;  /*!< client memory details*/
} MHC_API_MODULE_CLIENT_MEMORY_INADEQUATE;

/*!
 *  \brief  This structure holds the information like module name and
 *          new version number. Pointer to this structure is returned as payload
 *          to the client in "MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC" event
 */
typedef struct MHC_API_MODULE_MONITOR_NOTIFY_INFO
{
    uint8_t *   module_name;    /*!< Module name. */

    uint8_t     module_version; /*!< Module version. */
} MHC_API_MODULE_MONITOR_NOTIFY_INFO;

/*!
 *  \brief  This structure holds the information like module name and
 *          new version number. Pointer to this structure is returned as payload
 *          to the client in "MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND" event
 */
typedef struct MHC_API_MODULE_MONITORED_NOT_FOUND_INFO
{
    MHC_API_HANDLE  module_handle;  /*!< Module handle. */

    uint8_t *       module_name;    /*!< Module name. */
} MHC_API_MODULE_MONITORED_NOT_FOUND_INFO;

/*!
 *  \brief  This structure holds the information as module name
 *          Pointer to this structure is returned as payload
 *          to the client in
 *          "MHC_API_EVENT_MODULE_MONITOR_NOTIFY_STATUS" event or
 *          "MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS" event
 */
typedef struct MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO
{
    MHC_API_STATUS  status;
    uint8_t *       module_name;    /*!< Module name. */
} MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO;

/*!
 *  \brief  This structure holds the information about
            total sections and  downloaded sections.
            This is required for calculting download perecent 
 */
typedef struct MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO
{
    uint32_t        total_sections;
    uint32_t        downloaded_sections;
} MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO;

/******************************************************************************
###############################################################################
#                                 Unions                                      #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_unions
  * @{
  */

/*!
 *  \brief  This union lists info of different types of extra module info type
 *
 */

typedef union MHC_API_EXTRA_MODULE_INFO_
{
    MHC_API_MODULE_SIZE uncompressed_size;
} MHC_API_EXTRA_MODULE_INFO;

/*! @} */

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/
/*! \ingroup apimhc_functions
 * @{
 */

/*****************************************************************************/
/*                     MH CAROUSEL GENERIC INTERFACES                        */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_GetVersionString
 *****************************************************************************/
 /*!
 *  \brief          This interface returns the current version of the MH
 *                  carousel in NULL terminated string pointed by
 *                  version_string parameter.
 *
 *                  Notes:
 *                  The string pointed by version_string shall be used
 *                      as READ only. Client should take care not to modify
 *                      this value directly or indirectly.
 *
 *  \param[out]     version_string - Pointer to the version string.
 *                  Shall be used has read only.
 *
 *  \return         MHC_API_STATUS_OK - Request executed successfully.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_GetVersionString ( uint8_t * version_string );

/******************************************************************************
 *  Function Name : MHC_RunLevelRequest
 *****************************************************************************/
 /*!
 *  \brief          Request the component to enter the specified run level.
 *                  The MHC takes action based on the run level.
 *
 *  \param[in]      new_run_level - New run level in which component should
 *                  enter.
 *  \param[in]      component_handle - Unique component handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *                      MHC_API_STATUS_RESOURCE_CREATION_FAILED - One of the
 *                          resource (semaphore or queue or task) creations
 *                          failed.
 *
 *  \pre            MH carousel can move the requested run level from
 *                  current run level.
 *
 *  \post           MH carousel will enter a new run level.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_RunLevelRequest (
                        MHC_RUN_LEVEL   new_run_level,
                        uint32_t        component_handle );


/*****************************************************************************/
/*                     MH CAROUSEL GENERAL INTERFACES                        */
/*****************************************************************************/

/*****************************************************************************
 *  Function Name : MHC_API_Init
 ****************************************************************************/
 /*!
 *  \brief          Once the MHC enters active state (run level active) it is
 *                  ready for usage. At this point client/caller has to
 *                  initialize the interface using this interface. This
 *                  interface will enable all other interface that can be
 *                  used by client/caller to access MHC functionality.
 *                  Data parameter is not used but can be used in future.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_ALREADY_INITIALIZED - MHC is already
 *                          initialized.
 *
 *  \pre            MH carousel was at active run level.
 *
 *  \post           MH carousel interface ready for use.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Init ( MHC_API_TAG data );

/******************************************************************************
 *  Function Name : MHC_API_Term
 *****************************************************************************/
 /*!
 *  \brief          This interface will terminate the MH carousel interface.
 *                  It would destroy all the clients, sessions and module data.
 *                  MHC would release all the dynamically requested memory to
 *                  store module data.
 *                  Data parameter is not used but can be used in future.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *
 *  \pre            MH carousel was initialized and ready.
 *
 *  \post           MH carousel interface will be terminated.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Term ( MHC_API_TAG data );


/*****************************************************************************/
/*                              CLIENT INTERFACES                            */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_API_CLIENT_CreateClient
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new client with MH carousel
 *                  that can create session and request for modules.
 *                  Application name shall be provided for every client.
 *                  This is NULL terminated string not more than
 *                  "MHC_API_APPLICATION_NAME_LENGTH" (including NULL
 *                  character).
 *
 *                  This call is a synchronous call.
 *
 *                  The application name is same as the name present in
 *                  application_list_sc of ROOT container. This name will
 *                  be used by MHC to notify the client if the application
 *                  data is found in the currently acquired root.
 *
 *                  Once the application registered by the client is found
 *                  in the ROOT container, MHC will post
 *                  "MHC_API_EVENT_CLIENT_APPLICATION_FOUND" event to the
 *                  client. Upon this event client can create session and
 *                  request for the module.
 *
 *                  If the registered application is not found in the current
 *                  ROOT container, MHC will post
 *                  "MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND" event to the
 *                  client via listener.
 *
 *                  Upon creation of new client, MHC will check for all existing
 *                  ROOT's (already acquired root data) and notifies the results
 *                  (application found or not found) to the client.
 *
 *                 Notes:
 *                  Application name shall be unique for each client.
 *                  Upon "MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND" event,
 *                  if client has created sessions then it will be suspended
 *                  by MHC and it is notified to the client. If client needs to
 *                  delete sessions on this event then client can explicitly
 *                  make request to delete sessions.
 *
 *  \param[in]      client_info - Structure with all the required data to
 *                      a client with MHC.
 *  \param[out]     client_handle - Returns a valid client handle to the
 *                      caller. This shall be used for all further
 *                      interaction with MHC.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_APPLICATION_NAME - Application
 *                          name does not end with null character or it is null.
 *                      MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED - Maximum number
 *                          of clients supported by the MHC are already created.
 *
 *  \pre            1. MHC is initialized.
 *                  2. No client is created with given application name.
 *                  3. Maximum number of clients supported by MHC is not
 *                      created.
 *
 *  \post           Client with the given information will be created/
 *                  registered.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_CreateClient (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle );

/******************************************************************************
 *  Function Name : MHC_API_CLIENT_AssignListener
 *****************************************************************************/
 /*!
 *  \brief          This interface will used to assign new listener for the
 *                  given client. It can be used to register and unregister
 *                  the listener for the client. If the listener is 'NULL'
 *                  then MHC would remove the listener and it would not
 *                  notify client about any state change or error status.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  If listener is set to NULL, MHC would stop all the event
 *                      notification. It is client responsibility to use this
 *                      value carefully.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      client_listener - New listener for the client. If NULL
 *                      then MHC would unregister the listener.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client listener will be updated.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_AssignListener (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_CLIENT_LISTENER   client_listener);

/******************************************************************************
 *  Function Name : MHC_API_CLIENT_DestroyClient
 *****************************************************************************/
 /*!
 *  \brief          This interface deletes the given client. All further
 *                  requests for this client will be ignored. MHC will
 *                  destroy all the sessions and modules associated with
 *                  the given client.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  There will be no notification from MHC about the client
 *                      / session / module destroy through this call.
 *                  MHC shall free all the memory allocated to the modules.
 *                  MHC would only close all the opened files associated with
 *                      the modules; it is the responsibility of the client
 *                      to delete them from HDD.
 *                  Client must delete the files associated with modules of the
 *                  client only after receiving
 *                  "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS" event.
 *
 *  \param[in]      client_handle - Valid client handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_DestroyClient (
                      MHC_API_HANDLE client_handle );


/******************************************************************************
 *  Function Name : MHC_API_CLIENT_GetApplicationInformation
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the total
 *                  number of application instances found in various active media
 *                  connections.This interface will provide the details of the
 *                  application like id, block_size, PID, root PID and root
 *                  timeout for each media connection.
 *
 *                  Caller shall provide enough memory (pointed by app_info)
 *                  to store app_info_count number of application details. The
 *                  total_app_info parameter will be updated by MHC to provide
 *                  the total number of application instances found by the MHC.
 *
 *                  If the caller does not provide sufficient buffer to hold the
 *                  requested number of application details then MHC would set
 *                  the total_app_info to the total number of application instance
 *                  (found by MHC) and it would return
 *                  "MHC_API_STATUS_BUFFER_INSUFFICIENT" as status.
 *
 *                  To get the total number of application instances, client can
 *                  set app_info to null and app_info_count to '0' (zero), MHC
 *                  will set total_app_info to the total number of application
 *                  instances (found by MHC) and it would return
 *                  "MHC_API_STATUS_OK" as status.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  Caller shall allocate the required memory to store the
 *                  application information.
 *
 *  \param[in]      client_handle - Valid client handle.
 *  \param[in]      index_offset - from index offset to the app_info_count the
 *                  application is scanned for each of the media connection.
 *  \param[in]      app_info_count - This parameter will specify the number of
 *                  application information structure memory assigned by the
 *                  caller to the app_info parameter. This is the number of
 *                  application information requested by the client.
 * \param[out]      app_info - Pointer to the list of application information
 *                  structure found for the given client application. There will
 *                  be one instance of this structure per media connection.
 *                  Caller needs to provide enough buffer to hold the application
 *                  information details per media connection.
 * \param[out]      total_app_info - MHC will update this parameter with the
 *                  total number of application information's found for the given
 *                  client.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid  handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - Once of the given
 *                          parameter is not valid.
 *                      MHC_API_STATUS_BUFFER_INSUFFICIENT - Buffer is not
 *                          sufficient to store the requested number of
 *                          application information's.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Given client was created successfully.
 *
 *  \post           Client will be removed along with all the associated data.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_GetApplicationInformation (
                        MHC_API_HANDLE                client_handle,
                        uint16_t                      index_offset,
                        uint8_t                       app_info_count,
                        MHC_API_APPLICATION_INFO *    app_info,
                        uint8_t *                     total_app_info );



/*****************************************************************************/
/*                              SESSION INTERFACES                           */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_API_SESSION_CreateSession
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a new session for the given
 *                  client handle. It would return session handle on
 *                  successful creation of the session. Once the session is
 *                  created it would be used to request required module.
 *                  Each session create request must provide session
 *                  information through session_info parameter.
 *
 *                  This is a synchronous call.
 *
 *                  To create TS-based session, "MHC_API_SESSION_FLAG_TS_BASED"
 *                  flag must be set. In this case media connection and
 *                  application PID provided by the client is ignored by MHC.
 *
 *                  Notes:
 *
 *                  If the "MHC_API_SESSION_FLAG_ACQUIRE_AC" flag is set to TRUE
 *                  in session_info parameter then MHC will start acquiring
 *                  application container after session creation. Once the
 *                  application container is acquired or timed out, MHC will post
 *                  MHC_API_EVENT_SESSION_AC_ACQUIRED or
 *                  MHC_API_EVENT_SESSION_AC_TIMED_OUT respective events to the
 *                  client via listener. Acquired application container will be
 *                  monitored for version change by MHC. If this flag is not set
 *                  then MHC does not acquired application container.
 *
 *                  If the "MHC_API_SESSION_FLAG_TS_BASED" flag is set to TRUE
 *                  in session_info, then MHC will assume this to be a TS-dependent
 *                  session. If this flag is not set then MHC assumes it to be
 *                  a service-based session.
 *
 *
 *  \param[in]      client_handle - Handle to a valid client on which the
 *                  session needs to be created.
 *  \param[out]     session_handle - MHC will return a valid session handle
 *                  on success. This shall be used for further interactions
 *                  related to the client.
 *  \param[in]      session_info - Pointer to a structure containing session
 *                  information.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MAX_SESSIONS_CREATED - Maximum number of
 *                          sessions supported by the MHC are already created.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given client is created successfully.
 *                  3. Maximum number of sessions supported by MHC is
 *                     not created.
 *
 *  \post           New session with given details will be created in MHC.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_CreateSession (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_HANDLE *          session_handle,
                      MHC_API_SESSION_INFO *    session_info );

/******************************************************************************
 *  Function Name : MHC_API_SESSION_AssignConnection
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to set a new
 *                  media connection for the given session. The session
 *                  should be in suspended state before calling this
 *                  interface.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  After the assignment of new media connection, session
 *                      should be resumed to start the acquisition of module
 *                      data on new media connection.
 *                  Session should be in SUSPENDED state.
 *
 *                  This interface should be used only for service-based sessions.
 *
 *  \param[in]      session_handle - Valid session handle.
 *  \param[in]      media_connection - New media connection to be assigned.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given client & session is created successfully.
 *                  3. The given session is in suspended state.
 *                  4. The given session is service-based.
 *
 *  \post           Media connection will be updated for given session and
 *                  session remains in the suspended state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_AssignConnection (
                      MHC_API_HANDLE            session_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection );

/******************************************************************************
 *  Function Name : MHC_API_SESSION_SetPid
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to set a new
 *                  PID for the given session. The session should be in
 *                  suspended state before calling this interface.
 *
 *                  This is a synchronous call.
 *
 *                  Notes:
 *                  After the assignment of new PID, session
 *                  should be resumed to start the acquisition of module
 *                  data on new PID.
 *                  Session should be in SUSPENDED state.
 *
 *                  This interface should be used only for service-based sessions.
 *
 *  \param[in]      session_handle  - Valid session handle.
 *  \param[in]      new_pid         - New media connection to be assigned.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given client & session is created successfully.
 *                  3. The given session is in suspended state.
 *                  4. The given session is service-based.
 *
 *  \post           PID will be updated for given session and session remains
 *                  in the suspended state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SetPid (
                      MHC_API_HANDLE    session_handle,
                      uint16_t          new_pid );

/******************************************************************************
 *  Function Name : MHC_API_SESSION_SetProperty
 *****************************************************************************/
 /*!
 *  \brief          This interface This interface will set one of the
 *                      properties of session.
 *                  This will set the session properties as per
 *                      MHC_API_SESSION_PROPERTY_TYPE. & related information
 *                      read it from MHC_API_SESSION_PROPERTY_INFO structure.
 *
 *                  Note:
 *                      If MHC_API_SESSION_PROPERTY_TYPE is,
 *                          1. MHC_API_SESSION_PROPERTY_MEDIA_CONNECTION -
 *                              Client wants to change/assign the media connection
 *                              to the given session_handle
 *                          2. MHC_API_SESSION_PROPERTY_APP_PID -
 *                              Client wants to change/assign the application PID
 *                              to the given session_handle
 *                          3. MHC_API_SESSION_PROPERTY_OPEN_FILTER_FLAG -
 *                              Client wants to Enable/Disable Open filter request
 *                              for the givne session_handle
 *
 *  \param[in]      session_handle - Valid session handle.
 *  \param[in]      property_type - Property type which client wants to change for
 *                                  given session_handle
 *  \param[in]      property_info - Property information given by the client to
 *                                  set/change session property related to
 *                                  given session_handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter is
 *                                                          invalid.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is created successfully.
 *                  3. The given session is in suspended state.
 *                  4. The given session is service-based.
 *
 *  \post           Session's property will be updated..
 *
 *****************************************************************************/

MHC_API_STATUS MHC_API_SESSION_SetProperty (
            MHC_API_HANDLE                      session_handle,
            MHC_API_SESSION_PROPERTY_TYPE       property_type,
            MHC_API_SESSION_PROPERTY_INFO *     property_info);

/******************************************************************************
 *  Function Name : MHC_API_SESSION_SuspendSession
 *****************************************************************************/
 /*!
 *  \brief          The interface to suspend an active/created session.
 *                  This call will remove all the section filter request and
 *                  suspend all its module acquisition in progress. It will
 *                  not delete any module associated with the session.
 *
 *                  This is an asynchronous call that would post
 *                  "MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS" event
 *                  along with the status via listener.
 *
 *                  Notes:
 *                  No module request is deleted through this call.
 *                  Upon this call all the module acquisitions are suspended.
 *                  This call will not delete the partially collected module
 *                      data. Upon resume, if there is change in the module
 *                      version data, then it would flush the old data
 *                      otherwise continues its previous acquisition.
 *                  It would close all the files associated with the modules.
 *                  Session should be in CREATED state.
 *                  Session must a service-based.
 *
 *                  For event MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS, the
 *                  below are status MHC will send.
 *                  1. MHC_API_STATUS_OK
 *                  2. MHC_API_STATUS_SESSION_IN_SUSPENDED_STATE
 *
 *                  MHC also suspend the session for some internal reason and
 *                  at that time, it will send the event MHC_API_EVENT_SESSION_SUSPENDED
 *                  with one of the following status to the particular client.
 *                  1. MHC_API_STATUS_MEDIA_CONNECTION_INVALID
 *                  2. MHC_API_STATUS_MEDIA_CONNECTION_LOST
 *                  3. MHC_API_STATUS_APPLICATION_NOT_FOUND
 *                  4. MHC_API_STATUS_APP_ID_OR_PID_INVALID
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in created state.
 *                  3. The given session is service-based.
 *
 *  \post           The session will be suspended.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SuspendSession (
                      MHC_API_HANDLE session_handle );

/******************************************************************************
 *  Function Name : MHC_API_SESSION_ResumeSession
 *****************************************************************************/
 /*!
 *  \brief          This interface is to resume a suspend session. This call
 *                  will resume all the module requested before. It would
 *                  schedule section filter request for all its module using
 *                  current media connection associated with the session.
 *
 *                  This is an asynchronous call that would post
 *                  "MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS" event
 *                  along with the status via listener.
 *
 *                  Notes:
 *                  If the current module version and partially collected
 *                      data version of the module does not match then it
 *                      would flush the old data and start the collection
 *                      a fresh, otherwise retains the old data.
 *                  Session should be in SUSPENDED state.
 *                  Session must a service-based.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *                  3. The given session is a service-based.
 *
 *  \post           The session will be resumed to active state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_ResumeSession (
                      MHC_API_HANDLE session_handle );

/******************************************************************************
 *  Function Name : MHC_API_SESSION_DestroySession
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete all the modules requested on the
 *                  session. Any further data request on the session will be
 *                  ignored.
 *                  This is asynchronous call that would post
 *                  "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS" event along
 *                  with the status via listener.
 *
 *                  Note:
 *                  This would delete all the modules associated with the session.
 *                  There will no notification about the module deletion to the
 *                      client.
 *                  Module data stored in a memory will be freed by the MHC.
 *                  Module data stored in the files will be closed; it is the
 *                      responsibility of client to delete the files from HDD if
 *                      required.
 *                  File associated with the modules of this session must be
 *                      deleted by the client only after
 *                      "MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS"
 *                      notification from MHC.
 *                  After this call client should not access any module data
 *                      pointer provided by MHC for the modules associated with
 *                      the session.
 *
 *  \param[in]      session_handle - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *
 *  \post           The given session will be deleted along with the
 *                  associated data.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_DestroySession (
                      MHC_API_HANDLE session_handle );


/*****************************************************************************/
/*                             MODULE INTERFACES                          */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_API_MODULE_OpenModule
 *****************************************************************************/
 /*!
 *  \brief          This interface shall be used to acquire a new module or
 *                  open an existing module.
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and all other information set as per
 *                  module details. Upon success, MHC shall set module handle to
 *                  a valid value and places a request to acquire module data
 *                  from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC would post an event
 *                  with current module data.
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  would post an event with current module data.
 *
 *                  This is asynchronous call.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to
 *                  client via listener.
 *
 *                  It will post
 *                  "MHC_API_EVENT_MODULE_OPENED" or
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT" or
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "MHC_API_EVENT_MODULE_OPENED" event from MHC,
 *                  it can open the module any number of time with the valid
 *                  handle. All the open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  If module to file was requested then client shall read the
 *                      file only after receiving
 *                      "MHC_API_EVENT_MODULE_OPENED" events.
 *                  If module to file was requested then upon
 *                      "MHC_API_EVENT_MODULE_TIMED_OUT" event client shall
 *                      delete the file, MHC will only close it.
 *                  Even on STB reset, it is the responsibility of client
 *                      to delete all the previously collected file (partially
 *                      /fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can
 *                      be null.
 *
 *  \param[in]      session_handle - Handle to a session on which
 *                  module is required.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it
 *                  is a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_info - Pointer to the module information.
 *                  This information will be used by the MHC to acquire
 *                  the section data belonging to the module.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is created successfully.
 *                  3. If the session is service-dependent then it must be in
 *                      created state.
 *                  4. If the session is TS-dependent then it must in created
 *                     or suspended state.
 *                  5. Maximum number of modules supported by MHC is not created.
 *
 *  \post           New / an existing module request will be added.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_OpenModule (
                      MHC_API_HANDLE        session_handle,
                      MHC_API_HANDLE *      module_handle,
                      MHC_API_MODULE_INFO * module_info );

/******************************************************************************
 *  Function Name : MHC_API_MODULE_CloseModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will close the opened module. The module
 *                  shall be closed by the client once the module data is
 *                  read by client as soon as possible.
 *
 *                  On close request, MHC will change the state of the module
 *                  to CLOSED.
 *
 *                  If the module was enabled for monitoring, then MHC will
 *                  schedule the module to get the new version data of the
 *                  module.
 *
 *                  This is an asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS" event along
 *                  with status.
 *
 *                  Notes:
 *                  Every open module request must be followed by close
 *                      request.
 *                  Module monitoring will be suspended till the module is
 *                      in opened state. On close request only module
 *                      monitoring will be enabled.
 *                  Close request will not delete module from MHC.
 *                  Modules which are opened successfully can only be closed.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The module was requested / opened successfully.
 *
 *  \post           Module moves to close state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_CloseModule (
                      MHC_API_HANDLE     module_handle );

/******************************************************************************
 *  Function Name : MHC_API_MODULE_MonitorModuleVersion
 *****************************************************************************/
 /*!
 *  \brief          MHC provides the option to monitor as specified in
 *                  MHC_API_MODULE_MONITOR_MODE enumeration.
 *
 *                  MHC_API_MODULE_MONITOR_MODE_ACQUIRE option is to be enabled
 *                  when monitoring and acquiring of version changes are required
 *                  for  more than once i.e on each version change MHC will notify
 *                  the client with MHC_API_EVENT_MODULE_VERSION_CHANGED  event
 *                  and MHC will continue to  monitor again for the next version
 *                  change. Monitoring is continued until monitor disable is performed.
 *
 *                  MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE option would monitor
 *                  and acquire only for one version change.
 *
 *                  MHC_API_MODULE_MONITOR_DISABLE is to disable the monitoring.
 *                  For any of the monitoring option, once monitoring is done
 *                  client should call disable explicitly.
 *
 *                  MHC_API_MODULE_MONITOR_MODE_NOTIFY option would monitor and
 *                  notify for version changes.
 *
 *                  To know if the monitor enable and disable request succeeded,
 *                  two different asynchronous events are posted to the client
 *                  via listener.
 *
 *                  On enabling monitoring MHC will process the request and return
 *                  the status of monitoring request. It would post an event based
 *                  on the request type, MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS
 *                  or MHC_API_EVENT_MODULE_MONITOR_MODE_ONCE_ACQUIRE_STATUS or
 *                  MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS to know whether the
 *                  request to monitor the module was successful or not.  The
 *                  payload of this event would give further information on the
 *                  exact status and for notify mode monitoring alone the payload
 *                  will be MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO. If monitoring
 *                  request is successful the return status in payload would contain
 *                  MHC_API_STATUS_OK and in unsuccessful case the return status
 *                  would be status other than MHC_API_STATUS_OK.
 *
 *                  On disabling non-notify mode monitoring MHC will process the
 *                  request and return the status of disable monitoring request.
 *                  It would post an event. MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_STATUS
 *                  or  which would state whether disable was successful or not.
 *                  The payload of this event would give further information on
 *                  the exact status. If disabling request is successful, the
 *                  return status in the payload would contain MHC_API_STATUS_OK
 *                  and if disable request fails, the return status in payload
 *                  will contain status other than MHC_API_STATUS_OK.
 *
 *                  On disabling notify mode monitoring MHC will process the request
 *                  and return the status of disable monitoring request. It would
 *                  post an event MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS
 *                  which would state whether disable was successful or not. The
 *                  payload of this event MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO
 *                  would give further information on the exact status and module
 *                  name for which monitoring was disabled. If disabling request
 *                  is successful, the return status in the payload would contain
 *                  MHC_API_STATUS_OK and if disable request fails, the return
 *                  status in payload will contain status other than MHC_API_STATUS_OK.
 *
 *                  Notes:
 *                  If module monitoring acquisition is enabled and MHC is
 *                      updating the new version data then client cannot open the
 *                      module during this period.
 *                  If Monitoring requested with option
 *                      MHC_API_MODULE_MONITOR_MODE_ACQUIRE, will continue till
 *                      client explicitly disables it.
 *                  For permanent (MHC_API_MODULE_MONITOR_MODE_ACQUIRE) monitoring
 *                      acquisition option, monitoring will be suspended once the
 *                      module is opened. It will resume on close module request
 *                      (automatically).  For (MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE)
 *                      one time monitoring, only if the next new version is yet
 *                      not acquired, monitoring will be suspended on open and
 *                      will resume on close module request automatically.
 *                  Client shall not open or read file (monitor_storage_location)
 *                      provided in monitoring call (in the case of module to
 *                      file request) until notified by MHC.
 *                  Upon event MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC client
 *                      can try acquiring the module through open module call if
 *                      that is an unopened module yet or through monitoring calls
 *                      if that is an opened module.
 *
 *  \param[in]      session_handle - Handle to a valid session.
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_mode - Monitor_mode as defined by
 *                      "MHC_API_MODULE_MONITOR_MODE" enumeration.
 *                      values are
 *                      MHC_API_MODULE_MONITOR_MODE_ACQUIRE - Enables monitoring
 *                              and acquire version changes until monitor disable
 *                              is called
 *                      MHC_API_MODULE_MONITOR_MODE_DISABLE -  This option is to
 *                              disable the monitoring
 *                      MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE -  Enables
 *                              monitoring and acquire only one version update.
 *                              The first version change alone will be acquired
 *                              and then monitoring will be disabled automatically
 *                      MHC_API_MODULE_MONITOR_MODE_NOTIFY - Enables monitoring
 *                              and notifies (acquisition will not be done here)
 *                              the version changes until monitor disable is called
 *                              but this will not acquire the version changes
 *
 *  \param[in]      using_AppContainer - To decide monitoring should happen using
 *                      application container or directly monitoring the module
 *                      itself by using a dedicated filter
 *
 *  \param[in]      monitor_storage_location - Pointer to the null-terminated
 *                      string pointing to the file path, if storage type of the
 *                      module is file (HDD / BFS / POSIX) or pointer to a client
 *                      memory (RAM memory). This storage location shall be used
 *                      to store the updated module data by MHC. This parameter
 *                      is valid only if the module is stored in the file
 *                      (HDD / BFS/ POSIX) or in client memory. Length of this
 *                      string (if it is file path) cannot be greater than
 *                      "MHC_API_MAX_FILE_PATH_LENGTH" including null character.
 *                      MHC will take a copy of this string hence client shall
 *                      free this memory after this function returns.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *                      MHC_API_STATUS_MODULE_ALREADY_MONITORED - If module is
 *                          already being monitored.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModuleVersion (
                    MHC_API_HANDLE              session_handle,
                    MHC_API_HANDLE              module_handle,
                    uint8_t *                   module_name,
                    MHC_API_MODULE_MONITOR_MODE monitor_mode,
                    bool                        using_app_container,
                    uint8_t *                   monitor_storage_location );

/******************************************************************************
 *  Function Name : MHC_API_MODULE_MonitorModuleEx
 *****************************************************************************/
 /*!
 *  \brief          An interface to start and stop module monitoring. This
 *                  call will monitor module for version change(if enabled).
 *
 *                  Once there is new version information found, MHC will
 *                  post "MHC_API_EVENT_MODULE_VERSION_CHANGED" event to the
 *                  client along with new version number via listener.
 *
 *                  Upon the receipt of this event client can open the
 *                  module to read the new version data from MHC.
 *
 *                  If the module is stored in RAM (memory) then the MHC will
 *                  allocate memory for new data and stores the new module
 *                  data. In this case update_file_path parameter is not used
 *                  by MHC.
 *
 *                  If the module is stored in file (HDD/BFS) then client shall
 *                  provide another file (specified by update_file_path) which
 *                  shall be used by the MHC to store the updated module data.
 *                  It is assumed that client shall not opened or read this
 *                  file data till MHC notifies the client about version change
 *                  through an event.

 *                  Notes:
 *                  If module monitoring is enabled and MHC is updating the
 *                      new version data then client cannot open the module
 *                      during this period.
 *                  Monitoring request once will continue till client
 *                      explicitly disables it.
 *                  Monitoring will be suspended once the module is opened.
 *                      It will resume on close module request.
 *                  Client shall not open or read file provided in monitoring
 *                      call (update_file_path) in the case of module to file
 *                      request.
 *
 *  \param[in]      module_handle - Handle to a valid module.

 *  \param[in]      monitor_type -  MHC provides the option to monitor as specified in
                                    MHC_API_MODULE_MONITOR enumeration. The possible
                                    values are
                        MHC_API_MODULE_MONITOR_ENABLE  - option is to be enabled when monitoring
                                    of version change is required for  more
                                    than once i.e on each version change
                                    MHC will notify the client with
                                    MHC_API_EVENT_MODULE_VERSION_CHANGED
                                    event and MHC will continue to  monitor again
                                    for the next version change.
                                    Monitoring is continued until monitor
                                    disable is performed.
                        MHC_API_MODULE_MONITOR_ONCE   -  option would monitor only for one version change.
                        MHC_API_MODULE_MONITOR_DISABLE -  THis option is to disable the monitoring

 *  \param[in]      update_file_path - Pointer to the null terminating string
 *                  pointing the file path. This file shall be used to store
 *                  the updated module data by MHC. This parameter is valid
 *                  only if the module is stored in the file (HDD / BFS).This
 *                  value cannot be greater than "MHC_API_MAX_FILE_PATH_LENGTH"
 *                  including null character.
 *
 *                  If monitoring goes on client memory, then this field should be
 *                  passed with client memory pointer of uint8_t type. Memory size
 *                  will be taken from the client memory structure given at the
 *                  time of MHC_API_MODULE_OpenModule.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModuleEx (
                      MHC_API_HANDLE            module_handle,
                      MHC_API_MODULE_MONITOR    monitor_type,
                      uint8_t *                 update_file_path  );

/******************************************************************************
 *  Function Name : MHC_API_MODULE_MonitorModule
 *****************************************************************************/
 /*!
 *  \brief          An interface to start and stop module monitoring. This
 *                  call will monitor module for version change(if enabled).
 *
 *                  Once there is new version information found, MHC will
 *                  post "MHC_API_EVENT_MODULE_VERSION_CHANGED" event to the
 *                  client along with new version number via listener.
 *
 *                  Upon the receipt of this event client can open the
 *                  module to read the new version data from MHC.
 *
 *                  If the module is stored in RAM (memory) then the MHC will
 *                  allocate memory for new data and stores the new module
 *                  data. In this case update_file_path parameter is not used
 *                  by MHC.
 *
 *                  If the module is stored in file (HDD/BFS) then client shall
 *                  provide another file (specified by update_file_path) which
 *                  shall be used by the MHC to store the updated module data.
 *                  It is assumed that client shall not opened or read this
 *                  file data till MHC notifies the client about version change
 *                  through an event.

 *                  Notes:
 *                  If module monitoring is enabled and MHC is updating the
 *                      new version data then client cannot open the module
 *                      during this period.
 *                  Monitoring request once will continue till client
 *                      explicitly disables it.
 *                  Monitoring will be suspended once the module is opened.
 *                      It will resume on close module request.
 *                  Client shall not open or read file provided in monitoring
 *                      call (update_file_path) in the case of module to file
 *                      request.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_module - TRUE/FALSE flag to enable and
 *                  disable module monitoring.
 *  \param[in]      update_file_path - Pointer to the null terminating string
 *                  pointing the file path. This file shall be used to store
 *                  the updated module data by MHC. This parameter is valid
 *                  only if the module is stored in the file (HDD / BFS).This
 *                  value cannot be greater than "MHC_API_MAX_FILE_PATH_LENGTH"
 *                  including null character.
 *
 *                  If monitoring goes on client memory, then this field should be
 *                  passed with client memory pointer of uint8_t type. Memory size
 *                  will be taken from the client memory structure given at the
 *                  time of MHC_API_MODULE_OpenModule.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModule (
                      MHC_API_HANDLE    module_handle,
                      bool              monitor_module,
                      uint8_t *         update_file_path );


/******************************************************************************
 *  Function Name : MHC_API_MODULE_DeleteModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete the module. This request will
 *                  free all the memory allocated to the module and close all
 *                  the opened files associated with the module.
 *
 *                  After this request module handle is no longer be valid
 *                  and should not be used by the client. The data pointer
 *                  given to the client for this module should not be
 *                  accessed after this call.
 *
 *                  This is an asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS" event along
 *                  with status.
 *
 *                  Notes:
 *                  Delete will only free the memory allocated by MHC for
 *                      the module and its data storage.
 *                  This call will only close the opened file for module; it
 *                      is the responsibility of client to delete the file
 *                      from HDD (if required).
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The module was requested successfully
 *
 *  \post           Module information will be deleted from MHC.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_DeleteModule (
                      MHC_API_HANDLE     module_handle );


/*****************************************************************************/
/*                            ADVANCE INTERFACES                             */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_API_SC_GetCount
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to enquire about the
 *                  number of sub-container present in the application
 *                  container. This interface will provide the result based
 *                  on the session as each session will have it own application
 *                  container.
 *
 *                  This interface will return the number of sub-containers
 *                  present in an application container of the given session
 *                  (application container) based on the sub-container type.
 *                  This can be used by the client to allocate appropriate
 *                  memory to get sub-container details.
 *
 *                  If client needs to get all the sub-container irrespective
 *                  of sub-container type, then client can specify the sc_type
 *                  as MHC_API_SC_TYPE_INVALID (0xFF).
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type as defined by "MHC_API_SC_TYPE "
 *                  enumeration.
 *  \param[out]     sc_count - Number of sub-container found as per user
 *                  request.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetCount (
                    MHC_API_HANDLE  session_handle,
                    MHC_API_SC_TYPE sc_type,
                    uint8_t *       sc_count );

/******************************************************************************
 *  Function Name : MHC_API_SC_GetInfo
 *****************************************************************************/
 /*!
 *  \brief          This interface will try to return the requested number of
 *                  sub-containers information to the client based on the
 *                  sub-container type. This would return details of the
 *                  sub-container like id, type, length for each sub-container.
 *
 *                  If client needs to get all the sub-container irrespective
 *                  of sub-container type, then client can specify the sc_type
 *                  as MHC_API_SC_TYPE_INVALID.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Memory pointed by sc_info parameter must be assigned by the
 *                      client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type as defined by "MHC_API_SC_TYPE"
 *                  enumeration.
 *  \param[in]      sc_info_count - This is the number of sub-containers
 *                  requested by the client. This is also tells MHC the number
 *                  of sc_info structures pointed by *sc_info parameter
 *                  (memory assigned to *sc_info).
 *  \param[out]     sc_info - This points to the memory allocated by caller
 *                  (client) to store sub-container info. It will have enough
 *                  memory to hold sc_info_count number sub-container info.
 *                  Each sub-container has details like id, type, length which
 *                  will be copied from MHC to memory pointed by this parameter.
 *                  The actual number of sc info copied onto this memory is equal
 *                  to the minimum of sc_info_count and total_sc_info.
 *  \param[out]     total_sc_info  - After parsing the application container,
 *                  MHC will update this parameter to specify the total number
 *                  of sub-containers found in the application container.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetInfo (
                   MHC_API_HANDLE      session_handle,
                   MHC_API_SC_TYPE     sc_type,
                   uint16_t            sc_info_count,
                   MHC_API_SC_INFO *   sc_info,
                   uint16_t *          total_sc_info );

/******************************************************************************
 *  Function Name : MHC_API_SC_GetDataById
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to get the raw
 *                  sub-container data by sub-container id. This can be used
 *                  by the client to parse application specific containers.
 *                  Client can get the required sub-container data based on
 *                  sub-container id.
 *
 *                  This interface will try to return the requested
 *                  sub-container data based on the given sub-container id.
 *                  Sub-container id is unique per container.
 *
 *                  The memory allocated to sc_buffer must a sufficient to hold
 *                  the complete sub-container data.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Memory to sc_buffer must be allocated by the client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_id - Sub-container id defined in the container.
 *  \param[in]      sc_buffer_length - This is the length of the buffer pointed
 *                  by the sc_buffer parameter. This length should be
 *                  sufficient to hold the complete sub-container data;
 *                  otherwise MHC would throw error status as
 *                  "MHC_API_STATUS_BUFFER_INSUFFICIENT".  Once MHC has copied
 *                  the sub-container data, it will update this parameter to
 *                  the actual number of bytes copied (actual sub-container
 *                  length).
 *  \param[out]     sc_buffer - This is a pointer to the memory allocated by
 *                  caller (client) to store sub-container data. MHC will
 *                  search for the sub-container data and copy it to the memory
 *                  pointed by this parameter. This parameter should have
 *                  enough memory to hold the sc_buffer_length of data and this
 *                  length should be sufficient to hold the complete
 *                  sub-container data; otherwise MHC would throw error status
 *                  as "MHC_API_STATUS_BUFFER_INSUFFICIENT".
 *
 *  \param[out]     actual_sc_length - This parameter is filled by MHC to the
 *                  actual sub-container length. This parameter shall be set
 *                  even if MHC returns "MHC_API_STATUS_BUFFER_INSUFFICIENT" error.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Requested sub- container
 *                          is not found in the application container.
 *                      MHC_API_STATUS_BUFFER_INSUFFICIENT - Given buffer is
 *                          not enough to hold the complete sub-container data.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetDataById (
                    MHC_API_HANDLE     session_handle,
                    uint16_t           sc_id,
                    uint16_t           sc_buffer_length,
                    uint8_t *          sc_buffer,
                    uint16_t *         actual_sc_length );


/******************************************************************************
 *  Function Name : MHC_API_SC_GetDataByType
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to get the raw
 *                  sub-container data by sub-container type. This can be used
 *                  by the client to parse application specific containers.
 *                  Client can get the required sub-container data based on
 *                  sub-container type.
 *
 *                  The memory pointed by sc_buffer shall be assigned by the
 *                  client.
 *
 *                  This interface will try to return the requested
 *                  sub-container data based on the given sub-container type.
 *                  Sub-container type cannot be MHC_API_SC_TYPE_INVALID for
 *                  this request.
 *
 *                  If there are multiple instances of sub-container of same
 *                  type then this interface would return the first occurrence
 *                  of it. Client must use MHC_API_SC_GetDataByID() interface
 *                  to get the required instance.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  If there are multiple instances of sub-container of same
 *                      type then MHC will return always first occurrence of
 *                      this instances. Client should use
 *                      MHC_API_SC_GetDataByID() interface to get the
 *                      particular instance of sub-container.
 *                  Memory pointed by sc_buffer shall be assigned by client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      sc_type - Sub-container type defined by MH Carousel
 *                  specification.
 *  \param[in]      sc_buffer_length - This is the length of the buffer pointed
 *                  by the sc_buffer parameter. This length should be
 *                  sufficient to hold the complete sub-container data;
 *                  otherwise MHC would throw error status as
 *                  "MHC_API_STATUS_BUFFER_INSUFFICIENT".
 *  \param[out]     sc_buffer - This is a pointer to the memory allocated by
 *                  caller (client) to store sub-container data. MHC will
 *                  search for the sub-container data and copy it to the memory
 *                  pointed by this parameter. This parameter should have
 *                  enough memory to hold the sc_buffer_length of data and this
 *                  length should be sufficient to hold the complete
 *                  sub-container data; otherwise MHC would throw error status
 *                  as "MHC_API_STATUS_BUFFER_INSUFFICIENT".
 * \param[out]      actual_sc_length - This parameter is filled by MHC to the
 *                  actual sub-container length. This parameter shall be set
 *                  even if MHC returns "MHC_API_STATUS_BUFFER_INSUFFICIENT" error.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Requested sub- container
 *                          is not found in the application container.
 *                      MHC_API_STATUS_BUFFER_INSUFFICIENT - Given buffer is
 *                          not enough to hold the complete sub-container data.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SC_GetDataByType (
                    MHC_API_HANDLE    session_handle,
                    MHC_API_SC_TYPE   sc_type,
                    uint16_t          sc_buffer_length,
                    uint8_t *         sc_buffer,
                    uint16_t *        actual_sc_length );

/******************************************************************************
 *  Function Name : MHC_API_ACBR_GetObjectLength
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the
 *                  length of the binary object present in the binary
 *                  repository sub-container. This can be used by client to
 *                  allocate appropriate memory to store binary objects.
 *
 *                  This interface will only search for a binary object in the
 *                  binary repository sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the length of binary object. The
 *                  terminating condition for the object depends on the type of
 *                  the object. Currently MHC supports only null terminating
 *                  ASCII string objects.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                  container only after the acquired or update notification is
 *                  received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      offset - Offset in bytes of the data from the start of the
 *                  binary repository sub-container data.
 *  \param[in]      object_type - Type of the binary object. The termination of
 *                  binary data will be depending on the object type.
 *  \param[out]     object_length - Length of the requested object type.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACBR_GetObjectLength (
                    MHC_API_HANDLE          session_handle,
                    uint16_t                offset,
                    MHC_API_BR_OBJECT_TYPE  object_type,
                    uint16_t *              object_length );

/******************************************************************************
 *  Function Name : MHC_API_ACBR_GetObjectData
 *****************************************************************************/
 /*!
 *  \brief          This interface will be used by the client to get the
 *                  binary object data present in the binary repository
 *                  sub-container.
 *
 *                  This interface will only search for a binary object in the
 *                  binary repository sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the binary data object. The
 *                  terminating condition for the object depends on the type
 *                  of the object. Currently MHC supports only null terminating
 *                  ASCII string objects.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  If the given buffer is not sufficient to hold the complete
 *                      object then MHC will return the partial binary data
 *                      without any error status. Client must check the actual
 *                      object length parameter to check if only partial object
 *                      data was copied.
 *                  Binary repository sub-container present in application
 *                      container can only be parsed by MHC.
 *                  Memory pointed by buffer parameter shall be allocated by the
 *                      client.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      offset - Offset in bytes of the data from the start of the
 *                  binary repository sub-container data.
 *  \param[in]      object_type - Type of the binary object. The termination of
 *                  binary data will be depending on the object type.
 *  \param[in]      buffer_length - Length of the buffer pointed by the buffer
 *                  parameter.
 *  \param[out]     buffer - Pointer to store the binary object data. MHC will
 *                  search and copy the requested binary object on to the
 *                  memory pointed by this parameter. MHC will copy till the
 *                  end of the object or buffer_length number of bytes which
 *                  ever comes first.
 *  \param[out]     actual_object_length - MHC will update this parameter to
 *                  return the actual length of the object. This value can be
 *                  different from buffer_length.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACBR_GetObjectData (
                    MHC_API_HANDLE              session_handle,
                    uint16_t                    offset,
                    MHC_API_BR_OBJECT_TYPE      object_type,
                    uint16_t                    buffer_length,
                    uint8_t *                   buffer,
                    uint16_t *                  actual_object_length );

/******************************************************************************
 *  Function Name : MHC_API_ACNM_GetModuleCount
 *****************************************************************************/
 /*!
 *  \brief          This interface will provide the number of named modules
 *                  present in the named module list sub-container of the
 *                  application container. This shall be used by client to
 *                  allocate appropriate memory to store module information.
 *
 *                  This interface will only search for the modules in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the number of modules found in
 *                  the named module list sub-container of the application
 *                  container.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[out]     module_count - This parameter will be filled by MHC to the
 *                  number of modules found in the named modules list
 *                  sub-container.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_GetModuleCount (
                    MHC_API_HANDLE  session_handle,
                    uint16_t *      module_count );

/******************************************************************************
 *  Function Name : MHC_API_ACNM_GetModuleInfoByIndex
 *****************************************************************************/
 /*!
 *  \brief          The client can get the required module information from
 *                  named module list sub-container based on the module index
 *                  and count. Module index is zero based value with in named
 *                  module list sub-container. Client shall allocate sufficient
 *                  memory to store the requested number of module information.
 *
 *                  This interface will only search for the modules in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  This interface will return the module information for the
 *                  given module index.  MHC will try to get module_count
 *                  number of modules starting from module_start_index. Module
 *                  index is the zero based value.
 *
 *                  This is synchronous call and if application container is
 *                  not found or is not acquired then MHC will return
 *                  appropriate return status.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Client shall allocate sufficient memory to store the
 *                      requested number of module information
 *
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      module_start_index - Start index of the module.
 *  \param[in]      module_info_count - This the maximum number of module
 *                  requested by the caller (client). Caller should make sure
 *                  that enough memory is allocated to store module_count number
 *                  of module information's.
 *  \param[out]     module_info - This should be the pointer to memory
 *                  allocated by client to store the module information. It
 *                  shall have enough memory to hold module_count number of
 *                  module information's.
 *  \param[out]     total_module_info - This will set to the total number of
 *                  module information's available in the named module
 *                  sub-container.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_GetModuleInfoByIndex (
                    MHC_API_HANDLE              session_handle,
                    uint16_t                    module_start_index,
                    uint16_t                    module_info_count,
                    MHC_API_NM_MODULE_INFO *    module_info,
                    uint16_t *                  total_module_info );


/******************************************************************************
 *  Function Name : MHC_API_ACNM_OpenModuleByName
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to acquire/open module
 *                  based on module name. This is asynchronous call that would
 *                  inform client about module data through client registered
 *                  callback function.
 *
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and other relevant details like
 *                  module name, storage type and storage data. Upon success,
 *                  MHC shall set module handle to a valid value and places a
 *                  request to acquire module data from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC would post an event
 *                  with current module data.
 *
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  would post an event with current module data.
 *
 *                  If the requested module data is already cached client will
 *                  get notification immediately upon the request. Otherwise
 *                  MHC will place request to acquire the module data from
 *                  stream.
 *
 *                  This interface will only search for the named module in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  If application container is not found or is not acquired
 *                  then MHC will return appropriate return status.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_OPENED" or
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT" or
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "MHC_API_EVENT_MODULE_OPENED" event from MHC, it
 *                  can open the module any number of time with the valid
 *                  handle. All open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Module name should be a null terminating ASCII string.
 *                  Module name should match with module name provided in the
 *                      named module list sub-container.
 *                  If module to file was requested then client shall read the
 *                      file only after receiving "MHC_API_EVENT_MODULE_OPENED"
 *                      events.
 *                  If module to file was requested then upon
 *                      "MHC_API_EVENT_MODULE_TIMED_OUT" event client shall
 *                      delete the file, if it was created. MHC may only close
 *                      the file, if it was opened.
 *                  Even on STB reset, it is the responsibility of client to
 *                      delete all the previously collected file (partially /
 *                      fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can be
 *                      null.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it is
 *                  a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_name - Name of the module in named module list
 *                  sub-container.
 *  \param[in]      storage_type - This enumeration defines the storage type
 *                  of the module.
 *  \param[in]      storage_data - This tag value will be used based on the
 *                  storage type. If module is stored in a file then this must
 *                  point to the file path and in case of module to memory it
 *                  must be set to null.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByName (
                    MHC_API_HANDLE                  session_handle,
                    MHC_API_HANDLE *                module_handle,
                    uint8_t *                       module_name,
                    MHC_API_MODULE_STORAGE_TYPE     storage_type,
                    MHC_API_TAG                     storage_data );

/******************************************************************************
 *  Function Name : MHC_API_ACNM_OpenModuleByIndex
 *****************************************************************************/
 /*!
 *  \brief          This new interface will allow client to acquire/open module
 *                  based on module index. This is asynchronous call that would
 *                  inform client about module data through client registered
 *                  callback function.
 *
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and other relevant details like
 *                  module index, storage type and storage data. Upon success,
 *                  MHC shall set module handle to a valid value and places a
 *                  request to acquire module data from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC would post an event
 *                  with current module data.
 *
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  would post an event with current module data.
 *
 *                  If the requested module data is already cached client will
 *                  get notification immediately upon the request. Otherwise
 *                  MHC will place request to acquire the module data from
 *                  stream.
 *
 *                  This interface will only search for the named module in the
 *                  named module list sub-container present in the application
 *                  container of the given session.
 *
 *                  If application container is not found or is not acquired
 *                  then MHC will return appropriate return status.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_OPENED" or
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT" or
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "MHC_API_EVENT_MODULE_OPENED" event from MHC, it
 *                  can open the module any number of time with the valid
 *                  handle. All the open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *                  Module index is zero based index of the module with in
 *                      named module list sub-container.
 *                  If module to file was requested then client shall read the
 *                      file only after receiving "MHC_API_EVENT_MODULE_OPENED"
 *                      events.
 *                  If module to file was requested then upon
 *                      "MHC_API_EVENT_MODULE_TIMED_OUT" event client shall
 *                      delete the file, if it was created. MHC may only close
 *                      the file, if it was opened.
 *                  Even on STB reset, it is the responsibility of client to
 *                      delete all the previously collected file (partially /
 *                      fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can be
 *                      null.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it is
 *                  a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_index - Module index of the module in named module
 *                  list sub-container. This is a zero based value.
 *  \param[in]      storage_type - This enumeration defines the storage type
 *                  of the module.
 *  \param[in]      storage_data - This tag value will be used based on the
 *                  storage type. If module is stored in a file then this must
 *                  point to the file path and in case of module to memory it
 *                  must be set to null.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByIndex (
                    MHC_API_HANDLE                  session_handle,
                    MHC_API_HANDLE *                module_handle,
                    uint16_t                        module_index,
                    MHC_API_MODULE_STORAGE_TYPE     storage_type,
                    MHC_API_TAG                     storage_data );

/******************************************************************************
 *  Function Name : MHC_API_ACNM_GetExtraModuleInfoByName
 *****************************************************************************/
 /*!
 *  \brief          This interface will allow client to enquire about the
 *                  extra module information (MHC_API_EXTRA_MODULE_INFO).
 *
 *                  Notes:
 *                  Client shall use this interface to query application
 *                      container only after the acquired or update
 *                      notification is received from MHC for this session.
 *
 *  \param[in]      session_handle - Handle to session. This identifies the
 *                  application container to be parsed.
 *  \param[in]      module_handle - This is reserved for future use. But client
 *                  should initialize this value with MHC_API_INVALID_HANDLE.
 *                  (To avoid problems happen for current clients when MHC uses this field in future)
 *  \param[in]      module_name - Pointer to the NULL terminated name of the
 *                  module in named module list sub-container.
 *  \param[in]      extra_module_info_type - Type of the extra module info which
 *                  is required.
 *  \param[out]     extra_module_info - This should be the pointer to memory
 *                  allocated by client to store the module information.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are:
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_AC_NOT_ACQUIRED - Application container
 *                          request is scheduled and not acquired yet.
 *                      MHC_API_STATUS_AC_NOT_FOUND - Application container is
 *                          not found for given session.
 *                      MHC_API_STATUS_SC_NOT_FOUND - Sub-container of given
 *                          type is not found in the application container.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Application container is acquired for the given session.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_GetExtraModuleInfoByName (
                    MHC_API_HANDLE                  session_handle,
                    MHC_API_HANDLE                  module_handle,
                    uint8_t *                       module_name,
                    MHC_API_EXTRA_MODULE_INFO_TYPE  extra_module_info_type,
                    MHC_API_EXTRA_MODULE_INFO *     extra_module_info );

/******************************************************************************
 *  Function Name : MHC_API_Free_Section_Memory
 *****************************************************************************/
 /*!
 *  \brief          This interface will free the section memory passed to the open_filter clients
 *
 *
 *  \param[in]      section_data - Valid session handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is in suspended state.
 *
 *  \post           The given memory will be freed 
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_FreeSectionMemory (
                      MHC_API_TAG section_data );

/******************************************************************************
 *  Function Name : MHC_API_MODULE_GetDownloadProgressInfo

 *****************************************************************************/
 /*!
 *  \brief          This interface will give the downloaded and total sections
 *                  This can be used to calculate percent download.
 *
 *  \param[in]      module_handle - Valid module handle 
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.

 *****************************************************************************/

MHC_API_STATUS MHC_API_MODULE_GetDownloadProgressInfo( 
                      MHC_API_HANDLE  module_handle,
                      MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO * module_progress_info);


/*! @} */

#endif /* __INC_API_MHC__ */

#ifdef __cplusplus

}

#endif


