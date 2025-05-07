#ifndef RMD_INTERFACE_H_
#define RMD_INTERFACE_H_

#include "svmrmd.h"

#define MAX_STORAGE_PATH_LENGTH         (256)
#define MAX_FILENAME_LENGTH (64)
#define MAX_RMD_FILE_EXTENTION_LENGTH    (8)

typedef enum _IBSI_RMD_STATUS_
{
    IBSI_RMD_STATUS_START,
    IBSI_RMD_STATUS_OK,
    IBSI_RMD_STATUS_NOT_OK,
    IBSI_RMD_STATUS_INVALID_PARAMETERS,
    IBSI_RMD_STATUS_ERROR,
    IBSI_RMD_STATUS_REQUEST_IN_PROGRESS,
    IBSI_RMD_STATUS_REQUEST_FAILED,
    IBSI_RMD_STATUS_CLIENT_CREATED,
    IBSI_RMD_STATUS_INIT_FAILED,
    IBSI_RMD_STATUS_END
} IBSI_RMD_STATUS;

typedef struct _MHSI_RMD_PL_SIGNAL_CHANGE_
{
    uint32_t xconn;
    SVM_RMD_SIGNAL_STATUS signal_status;
} MHSI_RMD_PL_SIGNAL_CHANGE;

typedef struct _MHSI_RMD_PL_CONNECTION_CHANGE_
{
    uint32_t xconn;
} MHSI_RMD_PL_CONNECTION_CHANGE;

typedef struct _MHSI_RMD_PL_MHC_CLIENT_EVENTS_
{
    uint32_t event;
    uint32_t handle;    
} MHSI_RMD_PL_MHC_CLIENT_EVENTS;

typedef struct _MHSI_RMD_PL_MHC_SESSION_EVENTS_
{
    uint32_t event;
    uint32_t handle;
    uint32_t pl;    
} MHSI_RMD_PL_MHC_SESSION_EVENTS;

typedef struct _MHSI_RMD_PL_MHC_MODULE_EVENTS_
{
    uint32_t event;
    uint32_t handle;    
} MHSI_RMD_PL_MHC_MODULE_EVENTS;

typedef struct _MHSI_RMD_CLIENT_ACKNOWLEDGEMENT_
{
    char filename[MAX_FILENAME_LENGTH];
} MHSI_RMD_CLIENT_ACKNOWLEDGEMENT;

typedef struct _MHSI_RMD_LANGUAGE_CHANGE_
{
    bool is_preferred;
    char lang[3];
} MHSI_RMD_LANGUAGE_CHANGE;

IBSI_RMD_STATUS Action_RMD_Initialise(void);
void Action_RMD_SignalStatusChange(int8_t* payload);
void Action_RMD_Connection_Change(int8_t* payload );
void Action_RMD_MHC_Client_Events(int8_t* payload );
void Action_RMD_MHC_Session_Events(int8_t* payload );
void Action_RMD_MHC_Module_Events(int8_t* payload );
void Action_RMD_ProcessCloseAcknowledgement(int8_t* payload );
void Action_RMD_ProcessLanguageChange(int8_t* payload );
#endif /* RMD_INTERFACE_H_ */
