/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : EMD
*  File Name            : db_client_api.h
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 10-Sep-2013
*
*  Description          : Handles Client registration,deregistration and notification

*******************************************************************************/
#ifndef _DB_CLIENT_API_H_
#define _DB_CLIENT_API_H_

/* General Includes */
#include "sqlite3.h"
#include "type.h"
/* Maximum nuber of clients supported by DP.  */
#define DBC_MAX_NUMBER_OF_CLIENT     (14)
#define DBC_MAX_NUMBER_OF_DB_HANDLES (5)
/* Maximum length of client name. */
#define DBC_MAX_CLIENT_NAME_LENGTH   (16)
#define DBC_PLANNER_FILE_NAME_LENGTH            (64)


/* Data provider client handle. */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t DBC_CLIENT_HANDLE;
#else
typedef uint32_t DBC_CLIENT_HANDLE;
#endif

/*
 *  Data provider client callback typedef.
 *      Parameter description:
 *          client_handle - Unique identification of the client.
 *          event -         Event, possible value are all defines (above)
 *                                  that starts with DP_API_EVENT_XXX.
 *          payload -       Extra parameter to carry the data associated
 *                                  with the event. This has to type caste
 *                                  to the appropriate pointer or value
 *                                  based on the event. Check each event
 *                                  description for more details on
 *                                  payload values.
 */
typedef void (*DBC_CallbackFunction)(
                    DBC_CLIENT_HANDLE   client_handle,
                    uint32_t            event,
                    void *              payload);

/* Enum to list database types */
typedef enum _DBC_SOURCE_DB_
{
    DBC_SOURCE_DB_UNDEF       = 0,

    DBC_SOURCE_DB_SERVICE     = 1,
    DBC_SOURCE_DB_EVENT       = 2,
    DBC_SOURCE_DB_PVR         = 3,

    DBC_SOURCE_DB_LAST        = 4
} DBC_SOURCE_DB;

/* Enum for db access type */
typedef enum _DBC_DB_ACCESS_TYPE_
{
    DBC_DB_ACCESS_TYPE_UNDEF                = 0,

    DBC_DB_ACCESS_TYPE_READ                 = 1,
    DBC_DB_ACCESS_TYPE_WRITE                = 2,
    DBC_DB_ACCESS_TYPE_UPDATE               = 3,
    DBC_DB_ACCESS_TYPE_DELETE               = 4,
    DBC_DB_ACCESS_TYPE_VACUUM               = 5,
    DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT     = 6,

    DBC_DB_ACCESS_TYPE_LAST                 = 7
} DBC_DB_ACCESS_TYPE;

/*############ Update Events notified to the EMD clients ############*/
/* DVB Table Notifications */
#define EVENT_DBS_BAT_UPDATED					(0x00000101UL)
#define EVENT_DBS_SDT_UPDATED					(0x00000102UL)
#define EVENT_DBS_NIT_SUB_TABLE_SIGN_FAILED		(0x00000103UL)
#define EVENT_DBS_NIT_UPDATED					(0x00000104UL)
#define EVENT_DBS_TOT_UPDATED					(0x00000105UL)

/* User service Notifications */
#define EVENT_DBS_FAV_UPDATED					(0x00000201UL)
#define EVENT_DBS_BLK_UPDATED					(0x00000202UL)
#define EVENT_DBS_SVC_LIST_STATUS				(0x00000203UL)
#define EVENT_DBS_EPG_LANG_UPDATED				(0x00000204UL)
#define EVENT_DBS_SERVICE_DB_UPDATED            (0x00000205UL)
/* Post this notification when serviceKey field is updated in Service db*/
#define EVENT_DBS_SERVICE_KEY_UPDATED           (0x00000206UL)
#define EVENT_DBS_SERVICE_LOGO_DB_UPDATED       (0x00000207UL)

/* DVB Event Reference notifications */
#define EVENT_DBS_EITREF_UPDATED				(0x00000301UL)
#define EVENT_DBS_EITSCH_UPDATED				(0x00000302UL)
#define EVENT_DBS_EITPF_UPDATED                                 (0x00000303UL)

/* Other network service notifications */
#define EVENT_DBS_ONS_NEW_TS_FOUND				(0x00000401UL)
#define EVENT_DBS_ONS_NEW_TS_FOUND_EX			(0x00000402UL)
#define EVENT_DBS_ONS_NEW_CHANNEL_FOUND			(0x00000403UL)
#define EVENT_DBS_ONS_SEARCH_STOP				(0x00000404UL)


/*############### DB Event notifications ############### */
/*DBE - Broadcast/Schedule Event notifications*/
#define EVENT_DBE_DB_OPENED						(0x00000501UL)
#define EVENT_DBE_DB_CLOSED						(0x00000502UL)

/*############### DB Planner notifications ############### */
/* DBP  PVR notifications */
#define EVENT_DBP_BASE                          (0x00000600UL)
#define EVENT_DBP_DB_CREATED                    (0x00000601UL)
#define EVENT_DBP_DB_CLOSED                     (0x00000602UL)

#define EVENT_DBP_DB_UPDATED                    (EVENT_DBP_BASE + 0x00000008UL)
#define EVENT_DBP_REMAINDER_UPDATED             (EVENT_DBP_BASE + 0x00000009UL)
#define EVENT_DBP_REC_UPDATED                   (EVENT_DBP_BASE + 0x0000000AUL)
#define EVENT_DBP_REGISTERED_PROPERTY_UPDATED   (EVENT_DBP_BASE + 0x0000000BUL)
/* DBB  BOOKMARK notifications */
#define EVENT_DBB_DB_CREATED                    (0x00000701UL)
#define EVENT_DBB_DB_CLOSED                     (0x00000702UL)

#if defined(ENABLE_IBSI_SUPPORT)
#define EVENT_IBSI_DB_OPENED                    (0x00000801UL)
#define EVENT_IBSI_DB_CLOSED                    (0x00000802UL)
#define EVENT_IBSI_DB_SCHEDULE_COMPLETED        (0x00000803UL)
#define EVENT_IBSI_DB_SCHEDULE_FAILED           (0x00000804UL)
#define EVENT_IBSI_DB_LANG_CHANGE               (0x00000805UL)

#define IBSI_MAX_FILE_NAME_LENGTH               128U
#define IBSI_MAX_FILE_PATH_LENGTH               64U

#define DB_IBSI_SERVICE_DB_NAME                "db_service.db"
#define DB_IBSI_SERVICE_DB_ALIAS               "SER"
#define DB_IBSI_SERVICE_SEQ_DB_ALIAS           "SER_SEQ"
#define DB_IBSI_EVENT_DB_ALIAS                 "EVE_SEG_%d"
#define DB_IBSI_EVENT_STR_DB_ALIAS             "EVE_STR_SEG_%d"
#define DB_IBSI_RMD_DB_ALIAS                   "RMD_SEG_%d"
#define DB_IBSI_RMD_STR_DB_ALIAS               "RMD_STR_SEG_%d"
#define DB_IBSI_ENC_DB_ALIAS                   "ENC_SEG_%d"

typedef enum _DBC_IBSI_SOURCE_DB_MASK_
{
    DBC_IBSI_SOURCE_DB_UNDEFINED                = 0x00,
    DBC_IBSI_SOURCE_DB_SERVICE                  = 0x01, /* DBC_IBSI_SOURCE_DB_SERVICE should be always 0x01 */
    DBC_IBSI_SOURCE_DB_SERVICE_SEQ              = 0x02,
    DBC_IBSI_SOURCE_DB_EVENT                    = 0x04,
    DBC_IBSI_SOURCE_DB_EVENT_STRING             = 0x08,
    DBC_IBSI_SOURCE_DB_RICH_METADATA            = 0x10,
    DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING     = 0x20,
    DBC_IBSI_SOURCE_DB_ENC                      = 0x40,
    DBC_IBSI_SOURCE_DB_SERVICE_LOGO             = 0x80,

    DBC_IBSI_SOURCE_DB_LAST
} DBC_IBSI_SOURCE_DB_MASK;
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
#define EVENT_MHSI_DB_OPENED                    (0x00000801UL)
#define EVENT_MHSI_DB_CLOSED                    (0x00000802UL)
#define MHSI_MAX_FILE_NAME_LENGTH               128U
#define MHSI_MAX_FILE_PATH_LENGTH               64U
#define EVENT_MHSI_DB_SCHEDULE_COMPLETED        (0x00000803UL)
#define EVENT_MHSI_DB_SCHEDULE_FAILED           (0x00000804UL)
#endif

#define DB_IBSI_SERVICE_LOGO_DB_ALIAS          "SER_LOGO"
#define DIRECTORY_DB_FILE_NAME_PREFIX          "directory"
#define DIRECTORY_DB_FILE_NAME_PREFIX_LENGTH   10

typedef enum _DBC_DB_MASK_
{
    DBC_DB_UNDEFINED_MASK                = 0x00,
    DBC_DB_IBSI_MASK                     = 0x01,
    DBC_DB_SERVICE_MASK                  = 0x02,
    DBC_DB_PLANNER_MASK                  = 0x04,

    DBC_DB_LAST
} DBC_DB_MASK;


/* Structure to hold client information. */
typedef struct _DBC_CLIENT_INFO_
{
    uint8_t                 name[DBC_MAX_CLIENT_NAME_LENGTH]; /* Client
        name in ASCII string with NULL termination. */

    DBC_CallbackFunction    callback;   /* Callback to notify about clients events. */
    ULONG             ack_db_opened;   /*flag to indicate db opened*/
    ULONG             ack_basic_db_closed;   /*flag to indicate basic db closed*/
    ULONG             ack_rmd_db_closed; /*flag to indicate rmd db closed*/
    ULONG             db_mask;    /* Mask to indicate which kind of DB/DBs this client is interested in */
} DBC_CLIENT_INFO;

/* notification payload */
typedef struct _DBC_NOTIFY_PL_
{
    ULONG           size_of_payload;        /* size of void* */
    ULONG           event_id;               /* event id */
    DBC_SOURCE_DB   source_db;              /* Module Name */
    void            *pl;                    /* Payload :
                                             *  DBP_NOTIFY_PL - Planner
                                             */
} DBC_NOTIFY_PL;

#if defined(ENABLE_IBSI_SUPPORT)
/* Structure to hold IBSI information to notify*/
typedef struct _DBC_IBSI_INFO_
{
    char file_name[IBSI_MAX_FILE_NAME_LENGTH];       /* ibsi db file name*/
    char path[IBSI_MAX_FILE_PATH_LENGTH];           /* file storage path*/
    USHORT dir_db_type;
} DBC_IBSI_INFO;

typedef struct _DBC_IBSI_DB_INFO_
{
    BOOLEAN                 in_use;
    DBC_IBSI_SOURCE_DB_MASK db_mask;
    DBC_DB_ACCESS_TYPE      access_type;
    sqlite3                 *db_handle;
} DBC_IBSI_DB_INFO;


typedef struct _DBC_PLANNER_INFO_
{
    char    file_name[DBC_PLANNER_FILE_NAME_LENGTH];
} DBC_PLANNER_INFO;

/* Structure to hold information to notify*/
typedef struct _DBC_INFO_
{
    DBC_SOURCE_DB source_db;
    union
    {
        DBC_IBSI_INFO ibsi_info;
        DBC_PLANNER_INFO planner_info;
    }data;
} DBC_INFO;
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
typedef struct _DBC_MHSI_INFO_
{
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];       /* mhsi db file name*/
    char path[MHSI_MAX_FILE_PATH_LENGTH];           /* file storage path*/
    USHORT dir_db_type;
} DBC_MHSI_INFO;
#endif

/* As part of refactoring, DBC_IBSI_INFO and DBC_MHSI_INFO will be merged*/
#ifdef ENABLE_IBSI_SUPPORT
typedef DBC_IBSI_INFO DBC_SI_INFO;

#define EVENT_DB_OPENED EVENT_IBSI_DB_OPENED
#define EVENT_DB_CLOSED EVENT_IBSI_DB_CLOSED
#define EVENT_DB_SCHEDULE_COMPLETED EVENT_IBSI_DB_SCHEDULE_COMPLETED
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
typedef DBC_MHSI_INFO DBC_SI_INFO;

#define EVENT_DB_OPENED EVENT_MHSI_DB_OPENED
#define EVENT_DB_CLOSED EVENT_MHSI_DB_CLOSED
#define EVENT_DB_SCHEDULE_COMPLETED EVENT_MHSI_DB_SCHEDULE_COMPLETED
#endif /*!ENABLE_IBSI_SUPPORT*/

/******************************************************************************
 *  Function Name : DBC_Init
 *****************************************************************************/
 /*!
 *  \brief            Initializes the client module of DB.
 *
 *  \param[in]        None.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_Init(void);

/******************************************************************************
 *  Function Name : DBC_RegisterClient
 *****************************************************************************/
 /*!
 *  \brief            Registers new client and sets given client info.
 *
 *  \param[in]        client_params - Client config params.
 *  \param[out]       handle - Client handle returned to caller.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *IMPORTANT USAGE RULE : The client registering with DBC with db mask type as IBSI should acknowledge open and close update
 *                       using specified api's with ENABLE_IBSI_SUPPORT (call back function registered should have following code)
 *#ifdef ENABLE_IBSI_SUPPORT
 *     DBC_IBSI_INFO *ibsi_info  = {0};
 *     DBC_NOTIFY_PL *l_payload = NULL;
 *  switch(event)
 *  {
 *     case EVENT_IBSI_DB_OPENED:
 *             l_payload = (DBC_NOTIFY_PL *)payload;
 *             ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
 *             DBC_IBSI_DB_OpenAcknowledgement(client_handle, (UBYTE *)ibsi_info->file_name);
 *     break;
 *     case EVENT_IBSI_DB_CLOSED:
 *             l_payload = (DBC_NOTIFY_PL *)payload;
 *             ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
 *             DBC_CleanUpDBHandles(client_handle, (UBYTE *)ibsi_info->file_name);
 *     break;
 *  default:
 *  break;
 *  }
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_RegisterClient(
                        DBC_CLIENT_INFO *   client_info,
                        DBC_CLIENT_HANDLE * client_handle);

/******************************************************************************
 *  Function Name : DBC_DeRegisterClient
 *****************************************************************************/
 /*!
 *  \brief            De-Registers a given client.
 *
 *  \param[in]        client_handle - Client handle.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_DeRegisterClient(
                        DBC_CLIENT_HANDLE client_handle);

/******************************************************************************
 *  Function Name : DBC_AcquireDBAccess
 *****************************************************************************/
 /*!
 *  \brief            De-Registers a given client.
 *
 *  \param[in]        client_handle - Client handle.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_AcquireDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle);

/******************************************************************************
 *  Function Name : DBC_ReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief            De-Registers a given client.
 *
 *  \param[in]        client_handle - Client handle.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type);



/******************************************************************************
 *  Function Name : DBP_RegisterClientHandle
 *****************************************************************************/
 /*!
 *  \brief            Registers a given client with PVR.
 *
 *  \param[in]        client_handle - Client handle.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle);


/******************************************************************************
 *  Function Name : DBC_PLANNER_RegisterClientInterest
 *****************************************************************************/
 /*!
 *  \brief            Registers the set of properties the client is interested in receiving the updates for.
 *
 *  \param[in]        client_handle - Client config params.
 *                    num_props - number of properties
 *                    interested_props - array of properties a client wishes to receive an update for.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *****************************************************************************/
SYSTEM_STATUS DBC_PLANNER_RegisterClientInterest(
                        DBC_CLIENT_HANDLE client_handle,
                        uint8_t num_props,
                        uint32_t*  interested_props);

/*********************************************************************************
 *  *  Function Name : DBC_GetNumPvrClients
 *********************************************************************************/
 /*!
 *  \brief            Gets the number of PVR clients registered.
 *
 *  \return           Returns the number of pvr clients registered.
 *
 *********************************************************************************/
USHORT DBC_GetNumPvrClients();

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
/******************************************************************************
 *  Function Name : DBC_IBSI_AcquireDBAccess
 *****************************************************************************/
 /*!
 *  \brief            Aquires DB handle.
 *
 *  \param[in]        client_handle - Client handle.
 *  \param[in]        src_db_mask - mask of dbs to be attached.
 *  \param[in]        access_type - type of db handle.
 *  \param[out]        db_handle - opened db handle.
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_IBSI_AcquireDBAccess(
                            DBC_CLIENT_HANDLE client_handle,
                            DBC_IBSI_SOURCE_DB_MASK src_db_mask,
                            DBC_DB_ACCESS_TYPE access_type,
                            sqlite3 **db_handle);

/******************************************************************************
 *  Function Name : DBC_IBSI_ReleaseDBAccess
 *****************************************************************************/
 /*!
 *  \brief            Releases aquired DB handle.
 *
 *  \param[in]        client_handle - Client handle.
 *  \param[in]        access_type - type of db handle.
 *  \param[in]        db_handle - opened db handle.
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_IBSI_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **db_handle);

/******************************************************************************
 *  Function Name : DBC_IBSI_AttachAvailableDBs
 *****************************************************************************/
 /*!
 *  \brief             Attach available DB's (Includes recently downloaded DB's) for requested source db
 *                       mask with the given db handle.
 *
 *  \param[in]     client_handle - Client handle.
 *  \param[in]     db_handle - db handle.
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                       Possible values are
 *                       DP_API_STATUS_OK - Request executed successfully.
 *                       DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_IBSI_AttachAvailableDBs(
                                        DBC_CLIENT_HANDLE client_handle,
                                        sqlite3 **db_handle);

/******************************************************************************
 *  Function Name : DBC_IBSI_DB_OpenAcknowledgement
 *****************************************************************************/
 /*!
 *  \brief            update the ack_dir_db_opened flag for the input client handle
 *                    verify all registered clients are ready to ack open, notify mhsi of opened db
 *
 *  \param            DBC_CLIENT_HANDLE - handle of the client
 *                    ibsi_info         - ibsi info payload
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_IBSI_DB_OpenAcknowledgement(DBC_CLIENT_HANDLE client_handle, DBC_IBSI_INFO *ibsi_info);

/******************************************************************************
 *  Function Name : DBC_CleanUpDBHandles
 *****************************************************************************/
 /*!
 *  \brief            For IBSI clients - Upon acknowledgement from all registered IBSI clients
*                        cleanup the DB handles AND notify mhsi to close db
 *                      For PVR clients - Upon acknowledgement from all registered PVR clients
 *                      shutdown Planner DB and Sign up DB
 *  \param            DBC_CLIENT_HANDLE - handle of the client
 *                    dbc_info         - dbc info payload
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_CleanUpDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info);

/******************************************************************************
 *  Function Name : DBC_CleanUpLangDBHandles
 *****************************************************************************/
 /*!
 *  \brief            For IBSI clients - Upon acknowledgement from all registered IBSI clients
*                        cleanup the DB handles AND notify mhsi to close db
 *                      For PVR clients - Upon acknowledgement from all registered PVR clients
 *                      shutdown Planner DB and Sign up DB
 *  \param            DBC_CLIENT_HANDLE - handle of the client
 *                    dbc_info         - dbc info payload
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_CleanUpLangDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info);

#endif /* ENABLE_IBSI_SUPPORT */
#endif /* _DB_CLIENT_API_H_ */

