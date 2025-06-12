/*
    Copyright (c) NDS Limited 2007-2012

    P R O P R I E T A R Y  &  C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#include "user_agent_local.h"
#include "userinput.h"

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

static uint16_t FSI_UA_ServerCommand_ClientRegister( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_ClientRegister_Client( FSI_UA_CommandContext *command, int clientId );
static uint16_t FSI_UA_ServerCommand_Shutdown( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_TestFifo( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_TestFifo_Client( FSI_UA_CommandContext *command, int clientId );
static uint16_t FSI_UA_ServerCommand_PoolsUsage( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_PoolsUsage_Client( FSI_UA_CommandContext *command, int clientId );
static uint16_t FSI_UA_ServerCommand_TagMemoryMarker( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_ThreadInfo( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_ThreadInfo_Client( FSI_UA_CommandContext *command, int clientId );
static uint16_t FSI_UA_ServerCommand_SwitchProfiling( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_Crash( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_Crash_Client( FSI_UA_CommandContext *command, int clientId );
static uint16_t FSI_UA_ServerCommand_TriggerFile( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_Plugin( FSI_UA_CommandContext *command );
#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
static uint16_t FSI_UA_ServerCommand_WebKitQtMemoryUsage( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_ServerCommand_WebKitQtMemoryUsage_Client( FSI_UA_CommandContext *command, int clientId );
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

typedef uint16_t (*FSI_UA_ClientCommandFunction)( FSI_UA_CommandContext *command, int clientId );

static uint16_t FSI_UA_SrvHelper_CommandFunctionToClientsTestSlot( FSI_UA_CommandContext *command, FSI_UA_ClientCommandFunction cmdFunction, bool testSlot );
#define FSI_UA_SrvHelper_CommandFunctionToClients(C, F) FSI_UA_SrvHelper_CommandFunctionToClientsTestSlot((C), (F), true)
static uint16_t FSI_UA_SrvHelper_SimpleCommandToClients( FSI_UA_CommandContext *command );
static uint16_t FSI_UA_SrvHelper_SendCmdAndIndexToClient( int clientId, uint16_t command, uint16_t cmdIndex );
static uint16_t FSI_UA_SrvHelper_GetCmdStatusFromClient( uint16_t *status );

static const char *FSI_UA_getPoolStatusStr( int status );

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

static bool clientsRegistered = false;

static FSI_UA_FifoInfo ServerFifoInfo;

static FSI_UA_Server_ClientInfo ClientsInfoList[FSI_UA_MAX_UA_CLIENTS] = {
    { 0, FSI_UA_SCD_PROCESS_SHORT, { FSI_UA_SCD_FIFO, { .fd = -1 } } },
    { 0, FSI_UA_MWS_PROCESS_SHORT, { FSI_UA_MWS_FIFO, { .fd = -1 } } },
    { 0, FSI_UA_APP_PROCESS_SHORT, { FSI_UA_APP_FIFO, { .fd = -1 } } },
    { 0, FSI_UA_CAK_PROCESS_SHORT, { FSI_UA_CAK_FIFO, { .fd = -1 } } },
    { 0, FSI_UA_FSP_PROCESS_SHORT, { FSI_UA_FSP_FIFO, { .fd = -1 } } },
    { 0, ""                      , { "",              { .fd = -1 } } },
    { 0, ""                      , { "",              { .fd = -1 } } },
    { 0, ""                      , { "",              { .fd = -1 } } }
};

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// Memory pool status strings
static const char *FSI_UA_POOL_STATUS_STR_OK             = "OK";
static const char *FSI_UA_POOL_STATUS_STR_Error          = "Error";
static const char *FSI_UA_POOL_STATUS_STR_Corrupted      = "Corrupted";
static const char *FSI_UA_POOL_STATUS_STR_NotFree        = "Not free";
static const char *FSI_UA_POOL_STATUS_STR_NotInitialized = "Not initialized";

// Commands indexes.
static int FSI_UA_CmdIndex_TestFifo        = 0;
static int FSI_UA_CmdIndex_PoolsUsage      = 0;
static int FSI_UA_CmdIndex_TagMemoryMarker = 0;
static int FSI_UA_CmdIndex_ThreadInfo      = 0;
static int FSI_UA_CmdIndex_SwitchProfiling = 0;
static int FSI_UA_CmdIndex_TriggerFile     = 0;
#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
static int FSI_UA_CmdIndex_WebKitQtMemoryUsage = 0;
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// FSI_UA_ServerInit()
//
//! \ingroup UAInitAPI
//!
//! \brief The main User Agent init function for the server part.
//!
//! This init function must be called once on middleware startup, generally in the
//! `main()` function of a process (currently APP, but this will move to SCD soon). This
//! is the first User Agent function to call, before FSI_UA_ClientInit() and others.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.
//!
//! \sa FSI_UA_ClientInit()

int FSI_UA_ServerInit( void )
{
    int result = FSI_TEST_OK;
    int clientId;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerInit" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    if ( FSI_TEST_OK == FSI_UA_CMN_DiagInit() )
    {
        // Initialize Server FIFO Info structure.
        strncpy( ServerFifoInfo.fifoName, FSI_UA_SVR_FIFO, FSI_UA_FIFO_NAME_MAX_LEN );
        ServerFifoInfo.fifoName[FSI_UA_FIFO_NAME_MAX_LEN-1] = 0;
        ServerFifoInfo.pollFD.fd = -1;

        // Create the FIFOs directory.
        mkdir( FSI_UA_ROOT_FIFO_DIR, 0770 );
        // NASC requirement: change the permissions due to restrictive umask.
        chmod( FSI_UA_ROOT_FIFO_DIR, 0770 );

        // Create server FIFO.
        if ( 0 != FSI_UA_CMN_CreateFifo( ServerFifoInfo.fifoName ) )
        {
            FSI_UA_PRINT_ERROR(( "Error creating server FIFO %s !", FSI_UA_SVR_FIFO ));
            result = FSI_TEST_ERROR;
        }
        else
        {
            FSI_UA_PRINT_DEBUG(( "Server FIFO %s created.", FSI_UA_SVR_FIFO ));
        }

        // Create all legacy client FIFOs.
        for ( clientId = 0 ; clientId < FSI_UA_LEGACY_MAX_CLIENT ; clientId++ )
        {
            FSI_UA_Server_ClientInfo *clientInfo = &(ClientsInfoList[clientId]);

            if ( 0 != FSI_UA_CMN_CreateFifo( clientInfo->fifoInfo.fifoName ) )
            {
                FSI_UA_PRINT_ERROR(( "Error creating client FIFO %s !",
                                     clientInfo->fifoInfo.fifoName ));
                result = FSI_TEST_ERROR;
                break;
            }
            else
            {
                FSI_UA_PRINT_DEBUG(( "Client FIFO %s created.", clientInfo->fifoInfo.fifoName ));
            }
        }

        FSI_UA_PRINT_DEBUG(( "All client FIFOs created." ));
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "Error while initializing DIAG segments !", FSI_UA_SVR_FIFO ));
        result = FSI_TEST_ERROR;
    }

    // Milestone trace for User Agent server init.
    if ( FSI_TEST_OK == result )
    {
        FSI_UA_PRINT_MIL(( "User Agent V%d.%d.%d server initialized.",
                FSI_UA_VERSION_MAJOR, FSI_UA_VERSION_MINOR, FSI_UA_VERSION_REVISON ));
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}


// FSI_UA_ServerSendCommand()
//
//! \ingroup UAPublicAPI
//! \deprecated Use FSI_UA_ServerProcessCommand() instead.
//!
//! \brief The old main function to send a command to User Agents server (deprecated).
//!
//! It is now deprecated on the benefit of the new API function of User Agent V2:
//! FSI_UA_ServerProcessCommand(). It remains supported for compatibility with existing
//! software but will be removed in the future.
//!
//! This function is synchronous and will return when the command is entirely executed.
//!
//! \param [in]     command   The command id as defined in \ref FSI_UA_CMD_LIST.
//! \param [in,out] context   The command context that contains the command arguments
//!                           and its return status. This is a pointer to an array of
//!                           32 bits integers. The content is no more documented to
//!                           discourage its usage and the use of the new API.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.
//!
//! \sa FSI_UA_ServerProcessCommand()

int FSI_UA_ServerSendCommand( int command, void *context )
{
    int result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerSendCommand" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    if ( !clientsRegistered )
    {
        FSI_UA_CommandContext cmdCtxt;

        cmdCtxt.command = FSI_UA_CMD_CLIENT_REGISTER;
        cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
        cmdCtxt.index   = 0;
        cmdCtxt.status  = FSI_TEST_OK;
        cmdCtxt.cmdData = NULL;
        
        FSI_UA_ServerProcessCommand( &cmdCtxt );

        clientsRegistered = true;
    }

    // Translate the command call to the new API, call the new API
    // and translate back the answer (if relevant).
    switch ( command )
    {
        case FSI_UA_CMD_SHUTDOWN:
        {
            FSI_UA_CommandContext cmdCtxt;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_SHUTDOWN;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
            cmdCtxt.index   = 0;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = NULL;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_TEST_FIFO:
        {
            FSI_UA_CommandContext cmdCtxt;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_TEST_FIFO;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
            cmdCtxt.index   = 0;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = NULL;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_TAG_MEMORY_MARKER:
        {
            FSI_UA_CommandContext cmdCtxt;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_TAG_MEMORY_MARKER;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
            cmdCtxt.index   = 0;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = NULL;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_THREAD_INFO:
        {
            uint32_t *globalIndex = &(((uint32_t *)context)[FSI_UA_SU_THREAD_INFO_CONTEXT_INDEX]);
            FSI_UA_CommandContext cmdCtxt;
            FSI_UA_CMD_DATA_PoolsUsage cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_THREAD_INFO;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
            cmdCtxt.index   = *globalIndex;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_THREAD_INFO_CSV:
        {
            uint32_t *globalIndex = &(((uint32_t *)context)[FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_INDEX]);
            char *logPathName     = (char *)&(((uint32_t *)context)[FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_FILENAME]);
            FSI_UA_CommandContext cmdCtxt;
            FSI_UA_CMD_DATA_PoolsUsage cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_THREAD_INFO;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV;
            cmdCtxt.index   = *globalIndex;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            cmdCtxt.outputParams.csv.pathName = logPathName;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_SWITCH_PROFILING:
        {
            FSI_UA_CommandContext cmdCtxt;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_SWITCH_PROFILING;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
            cmdCtxt.index   = 0;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = NULL;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_CRASH:
        {
            uint32_t *globalIndex = &(((uint32_t *)context)[FSI_UA_COMMON_CONTEXT_INDEX]);
            FSI_UA_CommandContext cmdCtxt;
            FSI_UA_CMD_DATA_Crash cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_CRASH;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
            cmdCtxt.index   = 0;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            cmdData.clientId = *globalIndex;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
        case FSI_UA_CMD_TRIGGER_FILE:
        {
            uint32_t *globalStatus = &(((uint32_t *)context)[FSI_UA_COMMON_CONTEXT_STATUS]);
            FSI_UA_CommandContext cmdCtxt;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_TRIGGER_FILE;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
            cmdCtxt.index   = 0;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = NULL;

            // Process the command with the new API.
            *globalStatus = cmdCtxt.status;

            break;
        }
        case FSI_UA_CMD_CHECK_MEMORY_USAGE:
        {
            uint32_t *globalIndex     = &(((uint32_t *)context)[FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_INDEX]);
            uint32_t *globalUsedSize  = &(((uint32_t *)context)[FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_USED]);
            uint32_t *globalMaxSize   = &(((uint32_t *)context)[FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_MAX]);
            uint32_t *globalTotalSize = &(((uint32_t *)context)[FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_TOTAL]);
            FSI_UA_CommandContext     cmdCtxt;
            FSI_UA_CMD_DATA_PoolsUsage cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_POOLS_USAGE;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
            cmdCtxt.index   = *globalIndex;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            // Convert data from the new API to the old one.
            *globalUsedSize  = cmdData.size - cmdData.free;
            *globalMaxSize   = cmdData.peak;
            *globalTotalSize = cmdData.size;

            break;
        }
        case FSI_UA_CMD_CHECK_POOL_USAGE_CSV:
        {
            uint32_t *globalIndex = &(((uint32_t *)context)[FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_INDEX]);
            char *logPathName     = (char *)&(((uint32_t *)context)[FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_FILENAME]);
            FSI_UA_CommandContext     cmdCtxt;
            FSI_UA_CMD_DATA_PoolsUsage cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_POOLS_USAGE;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV;
            cmdCtxt.index   = *globalIndex;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            cmdCtxt.outputParams.csv.pathName = logPathName;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
        case FSI_UA_CMD_WEBKITQT_CHECK_MEMORY_USAGE:
        {
            uint32_t *globalIndex            = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_INDEX]);
            uint32_t *globalMallocNb         = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_MALLOC_NB]);
            uint32_t *globalMallocSize       = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_MALLOC_SIZE]);
            uint32_t *globalOSAllocSize      = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_OSALLOC_SIZE]);
            uint32_t *globalGfxAllocNb       = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_GFX_ALLOC_NB]);
            uint32_t *globalGfxAllocSize     = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_GFX_ALLOC_SIZE]);
            uint32_t *globalGcThreshold      = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_GC_THRESHOLD]);
            uint32_t *globalRestartThreshold = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_RESTART_THRESHOLD]);
            FSI_UA_CommandContext cmdCtxt;
            FSI_UA_CMD_DATA_WebKitQtMemoryUsage cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_WEBKITQT_MEMORY_USAGE;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
            cmdCtxt.index   = *globalIndex;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            // Convert data from the new API to the old one.
            *globalMallocNb         = cmdData.mallocNb;
            *globalMallocSize       = cmdData.mallocSize;
            *globalOSAllocSize      = cmdData.osAllocSize;
            *globalGfxAllocNb       = cmdData.gfxAllocNb;
            *globalGfxAllocSize     = cmdData.gfxAllocSize;
            *globalGcThreshold      = cmdData.gcThreshold;
            *globalRestartThreshold = cmdData.restartThreshold;

            break;
        }
        case FSI_UA_CMD_WEBKITQT_CHECK_MEMORY_USAGE_CSV:
        {
            uint32_t *globalIndex = &(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_INDEX]);
            char *logPathName     = (char *)&(((uint32_t *)context)[FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_FILENAME]);
            FSI_UA_CommandContext cmdCtxt;
            FSI_UA_CMD_DATA_WebKitQtMemoryUsage cmdData;

            // Create a new API Command structure.
            cmdCtxt.command = FSI_UA_CMD_WEBKITQT_MEMORY_USAGE;
            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV;
            cmdCtxt.index   = *globalIndex;
            cmdCtxt.status  = FSI_TEST_OK;
            cmdCtxt.cmdData = &cmdData;

            cmdCtxt.outputParams.csv.pathName = logPathName;

            // Process the command with the new API.
            FSI_UA_ServerProcessCommand( &cmdCtxt );

            break;
        }
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */
        default:
            break;
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}


// FSI_UA_ServerProcessCommand()
//
//! \ingroup UAPublicAPI
//!
//! \brief The main function to send a command to User Agent server.
//!
//! This function is synchronous and will return when the command is entirely executed.
//!
//! \param [in,out] command   The command context that contains the command arguments
//!                           and its return status.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.

int FSI_UA_ServerProcessCommand( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerProcessCommand" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    FSI_UA_PRINT_DEBUG(( "FSI_UA_ServerProcessCommand: command %d...",  command->command));

    // Open the server FIFO, where we get the client answers.
    FSI_UA_PRINT_DEBUG(( "Open server FIFO..." ));
    if ( -1 == FSI_UA_CMN_OpenFifo( "FSI_UA_ServerProcessCommand", OPEN_IN, -1, &ServerFifoInfo ) )
    {
        result = FSI_TEST_ERROR;
    }

    // Call the command dedicated function.
    switch ( command->command )
    {
        case FSI_UA_CMD_CLIENT_REGISTER:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_ClientRegister()..." ));
            result = FSI_UA_ServerCommand_ClientRegister( command );
            break;

        case FSI_UA_CMD_SHUTDOWN:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_Shutdown()..." ));
            result = FSI_UA_ServerCommand_Shutdown( command );
            break;

        case FSI_UA_CMD_TAG_MEMORY_MARKER:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_MemoryMarker()..." ));
            result = FSI_UA_ServerCommand_TagMemoryMarker( command );
            break;

        case FSI_UA_CMD_TEST_FIFO:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_TestFifo()..." ));
            result = FSI_UA_ServerCommand_TestFifo( command );
            break;

        case FSI_UA_CMD_THREAD_INFO:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_ThreadInfo()..." ));
            result = FSI_UA_ServerCommand_ThreadInfo( command );
            break;

        case FSI_UA_CMD_SWITCH_PROFILING:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_SwitchProfiling()..." ));
            result = FSI_UA_ServerCommand_SwitchProfiling( command );
            break;

        case FSI_UA_CMD_CRASH:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_Crash()..." ));
            result = FSI_UA_ServerCommand_Crash( command );
            break;

        case FSI_UA_CMD_TRIGGER_FILE:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_TriggerFile()..." ));
            result = FSI_UA_ServerCommand_TriggerFile( command );
            break;

        case FSI_UA_CMD_POOLS_USAGE:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_PoolUsage()..." ));
            result = FSI_UA_ServerCommand_PoolsUsage( command );
            break;

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
        case FSI_UA_CMD_WEBKITQT_MEMORY_USAGE:
            FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_WebKitQtMemoryUsage()..." ));
            result = FSI_UA_ServerCommand_WebKitQtMemoryUsage( command );
            break;
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

        default:
            if ( (FSI_UA_CMD_HELP <= command->command) && (command->command < FSI_UA_CMD_LAST) )
            {
                FSI_UA_PRINT_DEBUG(( "Calling FSI_UA_ServerCommand_Plugin()..." ));
                FSI_UA_ServerCommand_Plugin( command );
            }
            break;
    }

    // Close the server FIFO.
    FSI_UA_CMN_CloseFifo( "FSI_UA_ServerProcessCommand", &ServerFifoInfo );

    // Set the command return status to the value returned by the command function.
    command->status = result;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return (int)result;
}

static uint16_t FSI_UA_ServerCommand_ClientRegister( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_ClientRegister" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = 0;

    // Manage the command to each client using the generic helper function.
    result = FSI_UA_SrvHelper_CommandFunctionToClientsTestSlot( command, FSI_UA_ServerCommand_ClientRegister_Client, false );

    FSI_UA_PRINT_MIL(( "" ));

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_ClientRegister_Client( FSI_UA_CommandContext *command, int clientId )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_Server_ClientInfo *clientInfo;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_ClientRegister_Client" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Get the client Info structure.
    clientInfo = &(ClientsInfoList[clientId]);

    // Send the command and index to the client.
    FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

    // Send the FIFO name to the client.
    fifoMsgLength = FSI_UA_CMN_WriteFifoString( &(clientInfo->fifoInfo), clientInfo->fifoInfo.fifoName );

    // Retrieve the FIFO name sent back by the client.
    if ( 0 < FSI_UA_CMN_ReadFifoStringWithTimeout( &ServerFifoInfo, (char *)msgBuffer, 32, 500 ))
    {
        // Check FIFO name and print diagnostic traces.
        if ( 0 == strncmp( (char *)msgBuffer, clientInfo->fifoInfo.fifoName, 32 ) )
        {
            clientInfo->slotUsed = 1;
            FSI_UA_PRINT_MIL(( "User Agent V%d.%d.%d client %d registered.",
                               FSI_UA_VERSION_MAJOR, FSI_UA_VERSION_MINOR, FSI_UA_VERSION_REVISON,
                               clientId ));
        }
        else
        {
            FSI_UA_PRINT_ERROR(( "[%d] Bad message received from client %d! Receive \"%s\" instead of \"%s\".",
                                 command->index, clientId, (char *)msgBuffer, clientInfo->fifoInfo.fifoName ));
        }

        // Get the command status from the client.
        FSI_UA_SrvHelper_GetCmdStatusFromClient( &result );
    }
    else
    {
        FSI_UA_PRINT_MIL(( "User Agent V%d.%d.%d client %d NOT registered.",
                           FSI_UA_VERSION_MAJOR, FSI_UA_VERSION_MINOR, FSI_UA_VERSION_REVISON,
                           clientId ));
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_Shutdown( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_Shutdown" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Use the simple command generic helper function to send
    // this command to each client.
    result = FSI_UA_SrvHelper_SimpleCommandToClients( command );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_TestFifo( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_TestFifo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_TestFifo;

    // Manage the command to each client using the generic helper function.
    result = FSI_UA_SrvHelper_CommandFunctionToClients( command, FSI_UA_ServerCommand_TestFifo_Client );

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_TestFifo++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_TestFifo_Client( FSI_UA_CommandContext *command, int clientId )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_Server_ClientInfo *clientInfo;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_TestFifo_Client" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Get the client Info structure.
    clientInfo = &(ClientsInfoList[clientId]);

    // Send the command and index to the client.
    FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

    // Send the FIFO name to the client (this is just for test the FIFO msg exchange).
    fifoMsgLength = FSI_UA_CMN_WriteFifoString( &(clientInfo->fifoInfo), clientInfo->fifoInfo.fifoName );

    // Retrieve the FIFO name sent back by the client.
    FSI_UA_CMN_ReadFifoString( &ServerFifoInfo, (char *)msgBuffer, 32 );

    // Check FIFO name and print diagnostic traces.
    if ( 0 == strncmp( (char *)msgBuffer, clientInfo->fifoInfo.fifoName, 32 ) )
    {
        FSI_UA_PRINT_METRIC(( "[%d] Good message received from client %d: \"%s\"",
                command->index, clientId, (char *)msgBuffer ));
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "[%d] Bad message received from client %d ! Receive \"%s\" instead of \"%s\".",
                command->index, clientId, (char *)msgBuffer, clientInfo->fifoInfo.fifoName ));
    }

    // Get the command status from the client.
    FSI_UA_SrvHelper_GetCmdStatusFromClient( &result );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_PoolsUsage( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_CMD_DATA_PoolsUsage *poolCmdData = (FSI_UA_CMD_DATA_PoolsUsage *)(command->cmdData);

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_PoolsUsage" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_PoolsUsage;

    // Cleanup the command specific part of the command context.
    if ( poolCmdData )
    {
        poolCmdData->size = 0;
        poolCmdData->free = 0;
        poolCmdData->peak = 0;
    }

    // Manage the command to each client using the generic helper function.
    result = FSI_UA_SrvHelper_CommandFunctionToClients( command, FSI_UA_ServerCommand_PoolsUsage_Client );

    // End of command for all clients: action depend of the requested output.
    switch ( command->output )
    {
        case FSI_UA_CMD_OUTPUT_TRACES:
        case FSI_UA_CMD_OUTPUT_TRACES_V2:
            break;

        case FSI_UA_CMD_OUTPUT_CSV:
        case FSI_UA_CMD_OUTPUT_CSV_V2:
            break;

        case FSI_UA_CMD_OUTPUT_RPROF:
        {
            FSI_UA_PRINT_DEBUG(( "Call RProf callback for end of command..." ));
            // TODO: Make a typedef with this function pointer to simplify readability.
            void (* rprofCb)(FSI_UA_CMD_Priv_PoolsUsageClientAnswer *, void *) = command->outputParams.rprof.callback;
            void *rprofCtxt = command->outputParams.rprof.ctxt;

            /* Call the callback if it exists */
            if ( rprofCb != 0 )
            {
                rprofCb( 0, rprofCtxt );
            }
            break;
        }

        default:
            break;
    }

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_PoolsUsage++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

// Client answer chunk (one chunk per pool):
//   String   Pool name.
//   UINT16   Pool Status.
//   UINT32   Pool size.
//   UINT32   Free mem in pool.
//   UINT32   Maximum ever allocated (peak).
//   UINT32   High Watermark.
//   UINT32   Number of fragments.
//   UINT32   Size of biggest block.
//   UINT16   Block header size.
// Total: String + 28 bytes. Each chunk is separated by a
//        one byte End of Message marker.

static uint16_t FSI_UA_ServerCommand_PoolsUsage_Client( FSI_UA_CommandContext *command, int clientId )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_CMD_DATA_PoolsUsage *poolCmdData = (FSI_UA_CMD_DATA_PoolsUsage *)(command->cmdData);
    FSI_UA_CMD_Priv_PoolsUsageClientAnswer clientAnswer;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;
    FSI_UA_Server_ClientInfo *clientInfo;
    int endOfMessage = 0;
    uint16_t clientResult;
    size_t clientPoolsSize         = 0;
    size_t clientPoolsFree         = 0;
    size_t clientPoolsMaxAllocated = 0;
    int    clientPoolsStatus       = FSI_UA_POOL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("FSI_UA_ServerCommand_PoolsUsage_Client");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the client Info structure.
    clientInfo = &(ClientsInfoList[clientId]);

    // Fill the process name to the client answer (which is not
    // returned by the client, because its useless).
    strncpy( clientAnswer.processName, clientInfo->clientName, FSI_UA_CLIENT_NAME_MAX_LEN );
    clientAnswer.processName[FSI_UA_CLIENT_NAME_MAX_LEN-1] = 0;

    // If CSV output requested, create/open the CSV file
    // and write the CSV header. If a file already existed,
    // it will be erased.
    if ( command->output == FSI_UA_CMD_OUTPUT_CSV ||
         command->output == FSI_UA_CMD_OUTPUT_CSV_V2 )
    {
        char csvFileName[128];
        int fd;

        // Build the CSV path+file name.
        snprintf( csvFileName, 128, "%s/memlog_%s.csv",
            command->outputParams.csv.pathName, clientInfo->clientName );
        csvFileName[127] = 0;

        // Open the file for writing.
        FSI_UA_PRINT_MIL(( "Creating CSV file \"%s\"...", csvFileName ));
        if ( -1 != (fd = open( csvFileName, O_CREAT|O_TRUNC|O_WRONLY,
                S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH )) )
        {
            size_t headerLength;

            // NASC requirement: change the write permissions.
            if ( 0 != fchmod( fd, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH ) )
            {
                FSI_UA_PRINT_ERROR(("Failed to change the CSV log file permissions (errno: %d \"%s\")!",
                        errno, strerror(errno)));
            }

            // Set the file descriptor of the CSV in the command context.
            command->outputParams.csv.fd = fd;

            // Write the CSV header to the file.
            if ( command->output == FSI_UA_CMD_OUTPUT_CSV )
            {
                headerLength = strlen(FSI_UA_POOLSUSAGE_CSVFILE_HEADER);
                if ( headerLength != write( fd, FSI_UA_POOLSUSAGE_CSVFILE_HEADER, headerLength ) )
                {
                    FSI_UA_PRINT_ERROR(( "Failed to write the CSV log file header !" ));
                    result = FSI_TEST_ERROR;
                }
            }
            else
            {
                headerLength = strlen(FSI_UA_POOLSUSAGE_CSVFILE_HEADER_V2);
                if ( headerLength != write( fd, FSI_UA_POOLSUSAGE_CSVFILE_HEADER_V2, headerLength ) )
                {
                    FSI_UA_PRINT_ERROR(( "Failed to write the CSV log file header !" ));
                    result = FSI_TEST_ERROR;
                }
            }
        }
        else
        {
            FSI_UA_PRINT_ERROR(( "Failed to open the CSV log file (errno=%d \"%s\") !",
                    errno, strerror(errno) ));
            command->outputParams.csv.fd = -1;
            result = FSI_TEST_ERROR;
        }
    }

    // Send the command and index to the client.
    FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

    // Gather answers from the client (one answer per pool,
    // ended with a FSI_UA_RESPONSE_LAST marker).
    while ( ! endOfMessage )
    {
        // Retrieve the message marker.
        // If true (not 0), the message if finished (end of message),
        // otherwise it remains data to read.
        fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 1 );
        endOfMessage = (int)(msgBuffer[0]);

        if ( ! endOfMessage )
        {
            FSI_UA_PRINT_DEBUG(( "Read message from client FIFO..." ));

            // Retrieve the Pool Name string.
            fifoMsgLength = FSI_UA_CMN_ReadFifoString( &ServerFifoInfo, clientAnswer.poolName, MEMMAN_API_MAX_POOL_NAME_LEN );

            // Retrieve the remaining whole payload at once,
            // then decode each value from the buffer.
            fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 28 );

            clientAnswer.status          = FSI_UA_BufferRead16( msgBuffer );
            clientAnswer.size            = FSI_UA_BufferRead32( msgBuffer+2 );
            clientAnswer.free            = FSI_UA_BufferRead32( msgBuffer+6 );
            clientAnswer.peak            = FSI_UA_BufferRead32( msgBuffer+10 );
            clientAnswer.highWatermark   = FSI_UA_BufferRead32( msgBuffer+14 );
            clientAnswer.fragments       = FSI_UA_BufferRead32( msgBuffer+18 );
            clientAnswer.biggestBlock    = FSI_UA_BufferRead32( msgBuffer+22 );
            clientAnswer.blockHeaderSize = FSI_UA_BufferRead16( msgBuffer+26 );

            // Update the command data (sum some values for global command stats).
            clientPoolsSize         += clientAnswer.size;
            clientPoolsFree         += clientAnswer.free;
            clientPoolsMaxAllocated += clientAnswer.peak;

            if ( FSI_UA_POOL_STATUS_OK != clientAnswer.status )
                clientPoolsStatus = FSI_UA_POOL_STATUS_UNKNOWN;

            // Output the current result to the requested output.
            switch ( command->output )
            {
                case FSI_UA_CMD_OUTPUT_TRACES:
                    FSI_UA_PRINT_METRIC(( "Memory size\t%u\t%s Process\t%s\t%s\t%u\t%u\t%u",
                         command->index, clientInfo->clientName,
                         clientAnswer.poolName, FSI_UA_getPoolStatusStr(clientAnswer.status),
                         clientAnswer.size-clientAnswer.free, clientAnswer.peak, clientAnswer.size ));
                    FSI_UA_PRINT_METRIC(( "Memory free blocks\t%u\t%s Process\t%s\t%u\t%u",
                         command->index, clientInfo->clientName,
                         clientAnswer.poolName, clientAnswer.biggestBlock, clientAnswer.fragments ));
                    break;

                case FSI_UA_CMD_OUTPUT_TRACES_V2:
                    FSI_UA_PRINT_METRIC(( "[%u] Pool %s/%s: status=%s, size=%u, current_use=%u, peak=%u, high_watermark=%u, fragments=%u, biggest_block=%u, block_header_size=%u",
                            command->index, clientInfo->clientName, clientAnswer.poolName,
                            FSI_UA_getPoolStatusStr(clientAnswer.status), clientAnswer.size,
                            clientAnswer.size-clientAnswer.free, clientAnswer.peak,
                            clientAnswer.highWatermark, clientAnswer.fragments, clientAnswer.biggestBlock,
                            clientAnswer.blockHeaderSize ));
                    break;

                case FSI_UA_CMD_OUTPUT_CSV:
                case FSI_UA_CMD_OUTPUT_CSV_V2:
                    if ( -1 != command->outputParams.csv.fd )
                    {
                        char csvStr[128];
                        int  csvStrLen;

                        // Create the CSV entry string.
                        if ( command->output ==  FSI_UA_CMD_OUTPUT_CSV )
                        {
                            csvStrLen = snprintf( csvStr, 128, "%s,%u,%u,%u,%u\n",
                                    clientAnswer.poolName, clientAnswer.free, clientAnswer.size,
                                    clientAnswer.blockHeaderSize, clientAnswer.peak );
                        }
                        else
                        {
                            csvStrLen = snprintf( csvStr, 128, "%s,%s,%u,%u,%u,%u,%u,%u,%u\n",
                                    clientAnswer.poolName, FSI_UA_getPoolStatusStr(clientAnswer.status),
                                    clientAnswer.size, clientAnswer.peak,
                                    clientAnswer.size-clientAnswer.free,
                                    clientAnswer.highWatermark, clientAnswer.biggestBlock,
                                    clientAnswer.fragments, clientAnswer.blockHeaderSize );
                        }

                        // Manage string truncation if the buffer is too small.
                        // (see snprintf() man page).
                        if ( csvStrLen >= 128 )
                        {
                            csvStrLen = 128;
                            csvStr[csvStrLen-1] = '\n';
                        }

                        // Write the CSV string to the CSV file.
                        if ( csvStrLen != write( command->outputParams.csv.fd, csvStr, csvStrLen ) )
                        {
                            FSI_UA_PRINT_ERROR(( "Failed to write data to the CSV log file !" ));
                        }
                    }
                    break;

                case FSI_UA_CMD_OUTPUT_RPROF:
                {
                    FSI_UA_PRINT_DEBUG(( "Call RProf callback..." ));
                    // TODO: Make a typedef with this function pointer to simplify readability.
                    void (* rprofCb)(FSI_UA_CMD_Priv_PoolsUsageClientAnswer *, void *) = command->outputParams.rprof.callback;
                    void *rprofCtxt = command->outputParams.rprof.ctxt;

                    /* Call the callback if it exists */
                    if ( rprofCb != 0 )
                    {
                        rprofCb( &clientAnswer, rprofCtxt );
                    }
                    break;
                }

                default:
                    break;
            }
        }
    }

    // Get the command status from the client.
    FSI_UA_SrvHelper_GetCmdStatusFromClient( &clientResult );
    if ( FSI_TEST_OK != clientResult )
        result = FSI_TEST_ERROR;

    // Update the command specific part of the command context.
    if ( poolCmdData )
    {
        poolCmdData->size += clientPoolsSize;
        poolCmdData->free += clientPoolsFree;
        poolCmdData->peak += clientPoolsMaxAllocated;
    }

    // End of command for this client: action depend of the requested output.
    switch ( command->output )
    {
        case FSI_UA_CMD_OUTPUT_TRACES:
            FSI_UA_PRINT_METRIC(( "Memory size\t%u\t%s Process\tTotal\t%s\t%u\t%u\t%u",
                 command->index, clientInfo->clientName, FSI_UA_getPoolStatusStr(clientPoolsStatus),
                 clientPoolsSize-clientPoolsFree, clientPoolsMaxAllocated, clientPoolsSize ));
            break;

        case FSI_UA_CMD_OUTPUT_TRACES_V2:
            FSI_UA_PRINT_METRIC(( "[%u] Process %s total: status=%s, size=%u, current_use=%u, peak=%u",
                 command->index, clientInfo->clientName, FSI_UA_getPoolStatusStr(clientPoolsStatus),
                 clientPoolsSize, clientPoolsSize-clientPoolsFree, clientPoolsMaxAllocated ));
            break;

        case FSI_UA_CMD_OUTPUT_CSV:
        case FSI_UA_CMD_OUTPUT_CSV_V2:
            break;

        case FSI_UA_CMD_OUTPUT_RPROF:
            break;

        default:
            break;
    }

    // If CSV output, close the CSV file.
    if ( ( (command->output == FSI_UA_CMD_OUTPUT_CSV) || (command->output == FSI_UA_CMD_OUTPUT_CSV_V2) ) && 
         (-1 != command->outputParams.csv.fd) )
    {
        close( command->outputParams.csv.fd );
        command->outputParams.csv.fd = -1;
    }

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}

static uint16_t FSI_UA_ServerCommand_TagMemoryMarker( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_TagMemoryMarker" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_TagMemoryMarker;

    // Use the simple command generic helper function to send
    // this command to each client.
    result = FSI_UA_SrvHelper_SimpleCommandToClients( command );

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_TagMemoryMarker++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_ThreadInfo( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_ThreadInfo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_ThreadInfo;

    // Manage the command to each client using the generic helper function.
    result = FSI_UA_SrvHelper_CommandFunctionToClients( command, FSI_UA_ServerCommand_ThreadInfo_Client );

    // End of command for all clients: action depend of the requested output.
    switch ( command->output )
    {
        case FSI_UA_CMD_OUTPUT_TRACES:
            FSI_UA_PRINT_METRIC(( "[%u] End of all threads.", command->index ));
            break;

        case FSI_UA_CMD_OUTPUT_CSV:
            break;

        case FSI_UA_CMD_OUTPUT_RPROF:
        {
            FSI_UA_PRINT_DEBUG(( "Call RProf callback for end of command... TBD" ));
            break;
        }

        default:
            break;
    }

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_ThreadInfo++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

// Client answer chunk (one chunk per thread):
//   String   Thread name.
//   UINT16   Thread Status.
//   UINT32   Process id.
//   UINT32   Thread id.
//   UINT32   Thread priority.
//   UINT32   Thread stack base
//   UINT32   Thread stack size
//   UINT32   Thread stack peak usage
// Total: String + 26 bytes. Each chunk is separated by a
//        one byte End of Message marker.

static uint16_t FSI_UA_ServerCommand_ThreadInfo_Client( FSI_UA_CommandContext *command, int clientId )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_CMD_Priv_ThreadInfoClientAnswer clientAnswer;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;
    FSI_UA_Server_ClientInfo *clientInfo;
    int endOfMessage = 0;
    uint16_t clientResult;
    int threadCount;

    DIAG_DECLARE_FUNCTION("FSI_UA_ServerCommand_ThreadInfo_Client");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the client Info structure.
    clientInfo = &(ClientsInfoList[clientId]);

    // Fill the process name to the client answer (which is not
    // returned by the client, because its useless).
    strncpy( clientAnswer.processName, clientInfo->clientName, FSI_UA_CLIENT_NAME_MAX_LEN );
    clientAnswer.processName[FSI_UA_CLIENT_NAME_MAX_LEN-1] = 0;

    // If CSV output requested, create/open the CSV file
    // and write the CSV header. If a file already existed,
    // it will be erased.
    if ( command->output == FSI_UA_CMD_OUTPUT_CSV )
    {
        char csvFileName[128];
        int fd;

        // Build the CSV path+file name.
        snprintf( csvFileName, 128, "%s/threadlog_%s.csv",
            command->outputParams.csv.pathName, clientInfo->clientName );
        csvFileName[127] = 0;

        // Open the file for writing.
        FSI_UA_PRINT_MIL(( "Creating CSV file \"%s\"...", csvFileName ));
        if ( -1 != (fd = open( csvFileName, O_CREAT|O_TRUNC|O_WRONLY,
                S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH )) )
        {
            size_t headerLength;

            // NASC requirement: change the write permissions.
            if ( 0 != fchmod( fd, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH ) )
            {
                FSI_UA_PRINT_ERROR(("Can't change the CSV file permissions (errno: %d \"%s\")!",
                        errno, strerror(errno)));
            }

            // Set the file descriptor of the CSV in the command context.
            command->outputParams.csv.fd = fd;

            // Write the CSV header to the file.
            headerLength = strlen(FSI_UA_THREADINFO_CSVFILE_HEADER);
            if ( headerLength != write( fd, FSI_UA_THREADINFO_CSVFILE_HEADER, headerLength ) )
            {
                FSI_UA_PRINT_ERROR(( "Failed to write the CSV log file header !" ));
                result = FSI_TEST_ERROR;
            }
        }
        else
        {
            FSI_UA_PRINT_ERROR(( "Failed to open the CSV log file \"%s\" (errno=%d \"%s\") !",
                    csvFileName, errno, strerror(errno) ));
            command->outputParams.csv.fd = -1;
            result = FSI_TEST_ERROR;
        }
    }

    // Send the command and index to the client.
    FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

    threadCount = 1;

    // Gather answers from the client (one answer per pool,
    // ended with a FSI_UA_RESPONSE_LAST marker).
    while ( ! endOfMessage )
    {
        // Retrieve the message marker.
        // If true (not 0), the message if finished (end of message),
        // otherwise it remains data to read.
        fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 1 );
        endOfMessage = (int)(msgBuffer[0]);

        if ( ! endOfMessage )
        {
            FSI_UA_PRINT_DEBUG(( "Read message from client FIFO..." ));

            // Retrieve the Thread Name.
            fifoMsgLength = FSI_UA_CMN_ReadFifoString( &ServerFifoInfo, clientAnswer.threadName, SYSTEMUTIL_THR_MAX_NAME_SIZE );

            // Retrieve the whole payload at once,
            // then decode each value from the buffer.
            fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 26 );

            clientAnswer.status         = FSI_UA_BufferRead16( msgBuffer );
            clientAnswer.pid            = FSI_UA_BufferRead32( msgBuffer+2 );
            clientAnswer.tid            = FSI_UA_BufferRead32( msgBuffer+6 );
            clientAnswer.priority       = FSI_UA_BufferRead32( msgBuffer+10 );
            clientAnswer.stackBase      = FSI_UA_BufferRead32( msgBuffer+14 );
            clientAnswer.stackSize      = FSI_UA_BufferRead32( msgBuffer+18 );
            clientAnswer.stackPeakUsage = FSI_UA_BufferRead32( msgBuffer+22 );

            // Output the current result to the requested output.
            switch ( command->output )
            {
                case FSI_UA_CMD_OUTPUT_TRACES:
                    FSI_UA_PRINT_METRIC(( "[%u] %03d process=%s, thread_name=%s, pid=0x%08x, tid=0x%08x, priority=%u, stack_base=0x%x, stack_size=%u, stack_peak_usage=%u",
                                          command->index, threadCount, clientInfo->clientName, clientAnswer.threadName, clientAnswer.pid, clientAnswer.tid,
                                          clientAnswer.priority, clientAnswer.stackBase, clientAnswer.stackSize, clientAnswer.stackPeakUsage ));
                    break;

                case FSI_UA_CMD_OUTPUT_CSV:
                    if ( -1 != command->outputParams.csv.fd )
                    {
                        char csvStr[128];
                        int  csvStrLen;

                        csvStrLen = snprintf( csvStr, 128, "%s,0x%08x,%u,0x%08x,%u,%u\n",
                                              clientAnswer.threadName, clientAnswer.tid,
                                              clientAnswer.priority, clientAnswer.stackBase, clientAnswer.stackSize, clientAnswer.stackPeakUsage );

                        // Manage string truncation if the buffer is too small.
                        // (see snprintf() man page).
                        if ( csvStrLen >= 128 )
                        {
                            csvStrLen = 128;
                            csvStr[csvStrLen-1] = '\n';
                        }

                        // Write the CSV string to the CSV file.
                        if ( csvStrLen != write( command->outputParams.csv.fd, csvStr, csvStrLen ) )
                        {
                            FSI_UA_PRINT_ERROR(( "Failed to write data to the CSV log file !" ));
                        }
                    }
                    break;

                case FSI_UA_CMD_OUTPUT_RPROF:
                {
                    FSI_UA_PRINT_DEBUG(( "Call RProf callback... TBD" ));
                    break;
                }

                default:
                    break;
            }
        }

        threadCount++;
    }

    // Get the command status from the client.
    FSI_UA_SrvHelper_GetCmdStatusFromClient( &clientResult );
    if ( FSI_TEST_OK != clientResult )
        result = FSI_TEST_ERROR;

    // End of command for this client: action depend of the requested output.
    switch ( command->output )
    {
        case FSI_UA_CMD_OUTPUT_TRACES:
            FSI_UA_PRINT_METRIC(( "[%u] End of threads for process %s", command->index, clientInfo->clientName ));
            break;

        case FSI_UA_CMD_OUTPUT_CSV:
            break;

        case FSI_UA_CMD_OUTPUT_RPROF:
            break;

        default:
            break;
    }

    // If CSV output, close the CSV file.
    if ( (command->output == FSI_UA_CMD_OUTPUT_CSV) && (-1 != command->outputParams.csv.fd) )
    {
        close( command->outputParams.csv.fd );
        command->outputParams.csv.fd = -1;
    }

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}

static uint16_t FSI_UA_ServerCommand_SwitchProfiling( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_SwitchProfiling" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_SwitchProfiling;

    // Use the simple command generic helper function to send
    // this command to each client.
    result = FSI_UA_SrvHelper_SimpleCommandToClients( command );

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_SwitchProfiling++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_Crash( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_Crash" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Manage the command to each client using the generic helper function.
    result = FSI_UA_SrvHelper_CommandFunctionToClients( command, FSI_UA_ServerCommand_Crash_Client );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_Crash_Client( FSI_UA_CommandContext *command, int clientId )
{
    FSI_UA_CMD_DATA_Crash *crashCmdData = (FSI_UA_CMD_DATA_Crash *)(command->cmdData);
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_Crash_Client" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Completely ignore clients others than the one crash command is for.
    // Don't even send them the command.
    if ( crashCmdData->clientId == clientId )
    {
        // Send the command and index to the client.
        FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

        // Get the command status from the client.
        FSI_UA_SrvHelper_GetCmdStatusFromClient( &result );
    }
    else
    {
        FSI_UA_PRINT_INFO(( "Crash is for client %d, ignore client %d !", crashCmdData->clientId, clientId ));
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
static uint16_t FSI_UA_ServerCommand_WebKitQtMemoryUsage( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_CMD_DATA_WebKitQtMemoryUsage *cmdData = (FSI_UA_CMD_DATA_WebKitQtMemoryUsage *)(command->cmdData);

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_WebKitQtMemoryUsage" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_WebKitQtMemoryUsage;

    // Cleanup the command specific part of the command context.
    if ( cmdData )
    {
        cmdData->mallocNb = 0;
        cmdData->mallocSize = 0;
        cmdData->osAllocSize = 0;
        cmdData->gfxAllocNb = 0;
        cmdData->gfxAllocSize = 0;
    }

    // Manage the command to each client using the generic helper function.
    result = FSI_UA_SrvHelper_CommandFunctionToClients( command, FSI_UA_ServerCommand_WebKitQtMemoryUsage_Client );

    // End of command for all clients: action depend of the requested output.
    switch ( command->output )
    {
        case FSI_UA_CMD_OUTPUT_TRACES:
        {
            break;
        }

        case FSI_UA_CMD_OUTPUT_CSV:
        {
            break;
        }

        case FSI_UA_CMD_OUTPUT_RPROF:
        {
            break;
        }

        default:
            break;
    }

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_WebKitQtMemoryUsage++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

// Client answer chunk :
//   UINT32   Number of allocations through default allocator.
//   UINT32   Size of allocations through default allocator.
//   UINT32   Size of allocations through os allocator.
//   UINT32   Number of allocations through gfx allocator.
//   UINT32   Size of allocations through gfx allocator.
//   UINT32   GC threshold in MB.
//   UINT32   restart threshold in MB.
// Total: 28 bytes.

static uint16_t FSI_UA_ServerCommand_WebKitQtMemoryUsage_Client( FSI_UA_CommandContext *command, int clientId )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_CMD_DATA_WebKitQtMemoryUsage *cmdData = (FSI_UA_CMD_DATA_WebKitQtMemoryUsage *)(command->cmdData);
    FSI_UA_CMD_Priv_WebKitQtMemoryUsageClientAnswer clientAnswer;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;
    FSI_UA_Server_ClientInfo *clientInfo;
    int endOfMessage = 0;
    uint16_t clientResult;
    int clientPoolsStatus = FSI_UA_POOL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("FSI_UA_ServerCommand_WebKitQtMemoryUsage_Client");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the client Info structure.
    clientInfo = &(ClientsInfoList[clientId]);

    // Fill the process name to the client answer (which is not
    // returned by the client, because its useless).
    strncpy( clientAnswer.processName, clientInfo->clientName, FSI_UA_CLIENT_NAME_MAX_LEN );
    clientAnswer.processName[FSI_UA_CLIENT_NAME_MAX_LEN-1] = 0;

    // If CSV output requested, create/open the CSV file
    // and write the CSV header. If a file already existed,
    // it will be erased.
    if ( command->output == FSI_UA_CMD_OUTPUT_CSV )
    {
        char csvFileName[128];
        int fd;

        // Build the CSV path+file name.
        snprintf( csvFileName, 128, "%s/webkitqtlog_%s.csv",
                  command->outputParams.csv.pathName, clientInfo->clientName );
        csvFileName[127] = 0;

        // Open the file for writing.
        FSI_UA_PRINT_MIL(( "Creating CSV file \"%s\"...", csvFileName ));
        if ( -1 != (fd = open( csvFileName, O_CREAT|O_TRUNC|O_WRONLY,
                               S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH )) )
        {
            size_t headerLength;

            // NASC requirement: change the write permissions.
            if ( 0 != fchmod( fd, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH ) )
            {
                FSI_UA_PRINT_ERROR(("Failed to change the CSV log file permissions (errno: %d \"%s\") !",
                                    errno, strerror(errno)));
            }

            // Set the file descriptor of the CSV in the command context.
            command->outputParams.csv.fd = fd;

            // Write the CSV header to the file.
            headerLength = strlen(FSI_UA_WEBKITQT_MEMORY_USAGE_CSVFILE_HEADER);
            if ( headerLength != write( fd, FSI_UA_WEBKITQT_MEMORY_USAGE_CSVFILE_HEADER, headerLength ) )
            {
                FSI_UA_PRINT_ERROR(( "Failed to write the CSV log file header !" ));
                result = FSI_TEST_ERROR;
            }
        }
        else
        {
            FSI_UA_PRINT_ERROR(( "Failed to open the CSV log file (errno=%d \"%s\") !",
                                 errno, strerror(errno) ));
            command->outputParams.csv.fd = -1;
            result = FSI_TEST_ERROR;
        }
    }

    // Send the command and index to the client.
    FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

    // Gather answers from the client (ended with a 1 marker).
    while ( ! endOfMessage )
    {
        // Retrieve the message marker.
        // If true (not 0), the message if finished (end of message),
        // otherwise it remains data to read.
        fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 1 );
        endOfMessage = (int)(msgBuffer[0]);

        if ( ! endOfMessage )
        {
            FSI_UA_PRINT_DEBUG(( "Read message from client FIFO..." ));

            // Retrieve the whole payload at once,
            // then decode each value from the buffer.
            fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 30 );
            clientAnswer.status           = FSI_UA_BufferRead16( msgBuffer+0 );
            clientAnswer.mallocNb         = FSI_UA_BufferRead32( msgBuffer+2 );
            clientAnswer.mallocSize       = FSI_UA_BufferRead32( msgBuffer+6 );
            clientAnswer.osAllocSize      = FSI_UA_BufferRead32( msgBuffer+10 );
            clientAnswer.gfxAllocNb       = FSI_UA_BufferRead32( msgBuffer+14 );
            clientAnswer.gfxAllocSize     = FSI_UA_BufferRead32( msgBuffer+18 );
            clientAnswer.gcThreshold      = FSI_UA_BufferRead32( msgBuffer+22 );
            clientAnswer.restartThreshold = FSI_UA_BufferRead32( msgBuffer+26 );

            // Change value from MB to bytes
            clientAnswer.gcThreshold *= (1024 *1024);
            clientAnswer.restartThreshold *= (1024 *1024);

            if ( FSI_UA_POOL_STATUS_OK != clientAnswer.status )
                clientPoolsStatus = FSI_UA_POOL_STATUS_UNKNOWN;

            // Output the current result to the requested output.
            switch ( command->output )
            {
                case FSI_UA_CMD_OUTPUT_TRACES:
                    FSI_UA_PRINT_METRIC(( "[%u] malloc_nb=%u, malloc_size=%u, os_alloc_size=%u, gfx_alloc_nb=%u, gfx_alloc_size=%u, gc_threshold=%u, restart_threshold=%u",
                                          command->index,
                                          clientAnswer.mallocNb, clientAnswer.mallocSize, clientAnswer.osAllocSize,
                                          clientAnswer.gfxAllocNb, clientAnswer.gfxAllocSize,
                                          clientAnswer.gcThreshold, clientAnswer.restartThreshold ));
                    break;

                case FSI_UA_CMD_OUTPUT_CSV:
                    if ( -1 != command->outputParams.csv.fd )
                    {
                        char csvStr[128];
                        int  csvStrLen;

                        // Create the CSV entry string.
                        csvStrLen = snprintf( csvStr, 128, "%u,%u,%u,%u,%u,%u,%u\n",
                                              clientAnswer.mallocNb, clientAnswer.mallocSize, clientAnswer.osAllocSize,
                                              clientAnswer.gfxAllocNb, clientAnswer.gfxAllocSize,
                                              clientAnswer.gcThreshold, clientAnswer.restartThreshold );

                        // Manage string truncation if the buffer is too small.
                        // (see snprintf() man page).
                        if ( csvStrLen >= 128 )
                        {
                            csvStrLen = 128;
                            csvStr[csvStrLen-1] = '\n';
                        }

                        // Write the CSV string to the CSV file.
                        if ( csvStrLen != write( command->outputParams.csv.fd, csvStr, csvStrLen ) )
                        {
                            FSI_UA_PRINT_ERROR(( "Failed to write data to the CSV log file !" ));
                        }
                    }
                    break;

                case FSI_UA_CMD_OUTPUT_RPROF:
                {
                    break;
                }

                default:
                    break;
            }
        }
    }

    // Get the command status from the client.
    FSI_UA_SrvHelper_GetCmdStatusFromClient( &clientResult );
    if ( FSI_TEST_OK != clientResult )
        result = FSI_TEST_ERROR;

    // Update the command specific part of the command context.
    if ( cmdData )
    {
        cmdData->mallocNb         = clientAnswer.mallocNb;
        cmdData->mallocSize       = clientAnswer.mallocSize;
        cmdData->osAllocSize      = clientAnswer.osAllocSize;
        cmdData->gfxAllocNb       = clientAnswer.gfxAllocNb;
        cmdData->gfxAllocSize     = clientAnswer.gfxAllocSize;
        cmdData->gcThreshold      = clientAnswer.gcThreshold;
        cmdData->restartThreshold = clientAnswer.restartThreshold;
   }

    // End of command for this client: action depend of the requested output.
    switch ( command->output )
    {
        case FSI_UA_CMD_OUTPUT_TRACES:
            break;

        case FSI_UA_CMD_OUTPUT_CSV:
            break;

        case FSI_UA_CMD_OUTPUT_RPROF:
            break;

        default:
            break;
    }

    // If CSV output, close the CSV file.
    if ( (command->output == FSI_UA_CMD_OUTPUT_CSV) && (-1 != command->outputParams.csv.fd) )
    {
        close( command->outputParams.csv.fd );
        command->outputParams.csv.fd = -1;
    }

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

static uint16_t FSI_UA_ServerCommand_TriggerFile( FSI_UA_CommandContext *command )
{
    int fd;
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_TriggerFile" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Set the current command index in the command context.
    command->index = FSI_UA_CmdIndex_TriggerFile;

    FSI_UA_PRINT_METRIC(( "[%d] Create a generic trigger file...", command->index ));

    // Open the trigger file for writing and truncate.
    if ( -1 != (fd = open( "/tmp/UATriggerFile", O_CREAT|O_TRUNC|O_WRONLY,
            S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH )) )
    {
        // NASC requirement: change the file permissions due to restrictive umask.
        if ( 0 != fchmod( fd, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH ) )
        {
            FSI_UA_PRINT_ERROR(( "Can't change the trigger file permissions (errno: %d \"%s\") !",
                    errno, strerror(errno) ));
        }

        // Close the trigger file
        close( fd );
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "[%d] Can't create the generic trigger file (errno: %d \"%s\") !",
                command->index, errno, strerror(errno) ));
        result = FSI_TEST_ERROR;
    }

    // Increment the command index for next round
    // except if RProf initiated the command.
    if ( command->output !=  FSI_UA_CMD_OUTPUT_RPROF )
        FSI_UA_CmdIndex_TriggerFile++;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_ServerCommand_Plugin( FSI_UA_CommandContext *command )
{
    uint16_t result = 0;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ServerCommand_Plugin" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Use the simple command generic helper function to send
    // this command to each client.
    result = FSI_UA_SrvHelper_SimpleCommandToClients( command );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// FSI_UA_ServerSendEvent()
//
//! \ingroup UAInitAPI
//!
//! \brief Receive events from AEM/GFX.
//!
//! This is the function that manage the interactive menu, when in User Agent mode.
//!
//! This function will become obsolete in its current form soon. Its interface will change.
//! By the way, this function is needed only when registering User Agent to AEM.
//!
//! \param [in]     px_event    The GFX_INPUT_Event corresponding to an RCU key pressed/released.
//! \param [in]     px_context  A Common Context array (an array of 3 32bits integers),
//!                             set to whole zeros.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.

int FSI_UA_ServerSendEvent( GFX_INPUT_Event * px_event, void *px_context )
{
  int     z_return = 0;
  uint32_t *pz_global_index = &(((uint32_t *) px_context)[FSI_UA_COMMON_CONTEXT_INDEX]);
  static uint8_t z_crash_sequence = 0;
  bool z_crash = false;
  static uint8_t z_plugin_sequence = 0;
  static uint8_t z_plugin_value = 0;
  static uint8_t z_command_sequence = 0;
  static uint8_t z_command_value = 0;

  DIAG_DECLARE_FUNCTION("FSI_UA_ServerSendEvent");
  DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

  FSI_UA_PRINT_DEBUG(("FSI_UA_ServerSendEvent: Enter"));

  if ( !clientsRegistered )
  {
      FSI_UA_CommandContext cmdCtxt;

      cmdCtxt.command = FSI_UA_CMD_CLIENT_REGISTER;
      cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
      cmdCtxt.index   = 0;
      cmdCtxt.status  = FSI_TEST_OK;
      cmdCtxt.cmdData = NULL;

      FSI_UA_ServerProcessCommand( &cmdCtxt );

      clientsRegistered = true;
  }

  if (px_event->type == GFX_INPUT_KEYRELEASE)
  {
    /* track sequence RED n */
    *pz_global_index = 0;
    switch (z_crash_sequence)
    {
        case 0:
        {
            if (USER_INPUT_KEY_RED == px_event->key_code)
            {
                int i;
                z_crash_sequence++;

                // Print the list of active client to help the
                // user to crash the good client.
                FSI_UA_PRINT_MIL(( "List of client with their index:" ));
                for ( i = 0 ; i < FSI_UA_MAX_UA_CLIENTS ; i++ )
                {
                    FSI_UA_Server_ClientInfo *currentClient = &(ClientsInfoList[i]);

                    if ( currentClient->slotUsed )
                    {
                        FSI_UA_PRINT_MIL(( "  %d: %s", i, currentClient->clientName ));
                    }
                }
            }
            else
            {
                z_crash_sequence = 0;
            }

            break;
        }
        case 1:
        {
            switch (px_event->key_code)
            {
                case USER_INPUT_KEY_NUMERIC_NINE:  (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_EIGHT: (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_SEVEN: (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_SIX:   (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_FIVE:  (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_FOUR:  (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_THREE: (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_TWO:   (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_ONE:   (*pz_global_index)++;
                case USER_INPUT_KEY_NUMERIC_ZERO:  z_crash = true; break;
                default:
                {
                    FSI_UA_PRINT_WARN(("key 0x%08x not interpreted for Crash", px_event->key_code));

                    /* no break: deliberate fallthrough */
                }
            }

            /* no break: deliberate fallthrough */
        }
        default:
        {
            z_crash_sequence = 0;
            break;
        }
    }
    FSI_UA_PRINT_INFO(("-=- CR %d / %d > %d", z_crash_sequence, *pz_global_index, z_crash));

    if (z_crash_sequence != 0)
    {
      goto end;
    }

    if (true == z_crash)
    {
        FSI_UA_CommandContext cmdCtxt;
        FSI_UA_CMD_DATA_Crash cmdData;

        cmdCtxt.command = FSI_UA_CMD_CRASH;
        cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
        cmdCtxt.index   = 0;
        cmdCtxt.status  = FSI_TEST_OK;
        cmdCtxt.cmdData = &cmdData;

        cmdData.clientId = *pz_global_index;

        FSI_UA_ServerProcessCommand( &cmdCtxt );
        if ( FSI_TEST_OK != cmdCtxt.status )
        {
            z_return = FSI_TEST_ERROR;
        }

        goto end;
    }

    /* track sequence GREEN + nn + OK */
    switch (z_plugin_sequence)
    {
      case 0:
      {
          if (USER_INPUT_KEY_GREEN == px_event->key_code) 
          {
              z_plugin_sequence++; 
          }
          else 
          {
              z_plugin_sequence = 0;
          }
          z_plugin_value = 0;

          break;
      }
      case 1:
      {
          switch (px_event->key_code)
          {
              case USER_INPUT_KEY_NUMERIC_ZERO:
              case USER_INPUT_KEY_NUMERIC_ONE: 
              case USER_INPUT_KEY_NUMERIC_TWO:
              case USER_INPUT_KEY_NUMERIC_THREE:
              case USER_INPUT_KEY_NUMERIC_FOUR:
              case USER_INPUT_KEY_NUMERIC_FIVE:
              case USER_INPUT_KEY_NUMERIC_SIX:
              case USER_INPUT_KEY_NUMERIC_SEVEN:
              case USER_INPUT_KEY_NUMERIC_EIGHT:
              case USER_INPUT_KEY_NUMERIC_NINE:
              {
                  z_plugin_value *= 10;
                  z_plugin_value += (px_event->key_code - USER_INPUT_KEY_NUMERIC_ZERO);
                  FSI_UA_PRINT_DEBUG(("FSI_UA_ServerSendEvent:  > %d", z_plugin_value));

                  goto end;
              }
              case USER_INPUT_KEY_SELECT:
              {
                  FSI_UA_CommandContext cmdCtxt;

                  FSI_UA_PRINT_DEBUG(( "Process plugin command %d.", z_plugin_value ));

                  cmdCtxt.command = FSI_UA_CMD_PLUGIN_ACTION00 + z_plugin_value;
                  cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
                  cmdCtxt.index   = 0;
                  cmdCtxt.status  = FSI_TEST_OK;
                  cmdCtxt.cmdData = NULL;

                  FSI_UA_ServerProcessCommand( &cmdCtxt );
                  if ( FSI_TEST_OK != cmdCtxt.status )
                  {
                      z_return = FSI_TEST_ERROR;
                  }

                  z_plugin_sequence = 0;
                  z_plugin_value = 0;

                  goto end;
              }
              default:
              {
                  FSI_UA_PRINT_WARN(("key 0x%08x not interpreted for PlugIn", px_event->key_code));

                  /* no break: deliberate fallthrough */
              }
          }

          /* no break: deliberate fallthrough */
      }
      default:
      {
          z_plugin_sequence = 0;
          z_plugin_value = 0;
          break;
      }
    }
    FSI_UA_PRINT_INFO(("-=- PI %d", z_plugin_sequence));

    if (z_plugin_sequence != 0)
    {
        goto end;
    }

    /* track command nn + OK */
    switch (z_command_sequence)
    {
        case 0:
        {
            switch (px_event->key_code)
            {
                case USER_INPUT_KEY_NUMERIC_ZERO:
                case USER_INPUT_KEY_NUMERIC_ONE: 
                case USER_INPUT_KEY_NUMERIC_TWO:
                case USER_INPUT_KEY_NUMERIC_THREE:
                case USER_INPUT_KEY_NUMERIC_FOUR:
                case USER_INPUT_KEY_NUMERIC_FIVE:
                case USER_INPUT_KEY_NUMERIC_SIX:
                case USER_INPUT_KEY_NUMERIC_SEVEN:
                case USER_INPUT_KEY_NUMERIC_EIGHT:
                case USER_INPUT_KEY_NUMERIC_NINE:
                {
                    z_command_sequence++; 

                    z_command_value = (px_event->key_code - USER_INPUT_KEY_NUMERIC_ZERO);
                    FSI_UA_PRINT_DEBUG(("FSI_UA_ServerSendEvent:  > %d", z_command_value));

                    goto end;
                }
                default:
                {
                    FSI_UA_PRINT_INFO(("key 0x%08x not interpreted for Command", px_event->key_code));

                    z_command_sequence = 0;
                    z_command_value = 0;

                    /* no break: deliberate fallthrough */
                }
            }

            break;
        }
        case 1:
        {
            switch (px_event->key_code)
            {
                case USER_INPUT_KEY_NUMERIC_ZERO:
                case USER_INPUT_KEY_NUMERIC_ONE: 
                case USER_INPUT_KEY_NUMERIC_TWO:
                case USER_INPUT_KEY_NUMERIC_THREE:
                case USER_INPUT_KEY_NUMERIC_FOUR:
                case USER_INPUT_KEY_NUMERIC_FIVE:
                case USER_INPUT_KEY_NUMERIC_SIX:
                case USER_INPUT_KEY_NUMERIC_SEVEN:
                case USER_INPUT_KEY_NUMERIC_EIGHT:
                case USER_INPUT_KEY_NUMERIC_NINE:
                {
                    z_command_value *= 10;
                    z_command_value += (px_event->key_code - USER_INPUT_KEY_NUMERIC_ZERO);
                    FSI_UA_PRINT_DEBUG(("FSI_UA_ServerSendEvent:  > %d", z_command_value));

                    goto end;
                }
                case USER_INPUT_KEY_SELECT:
                {
                    FSI_UA_PRINT_DEBUG(( "Process command %d.", z_command_value ));

                    switch (z_command_value)
                    {
                        case 0:
                        {
                            FSI_UA_CommandContext cmdCtxt;

                            cmdCtxt.command = FSI_UA_CMD_TRIGGER_FILE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = NULL;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 1:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_PoolsUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_POOLS_USAGE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );
                            if ( FSI_TEST_OK != cmdCtxt.status )
                            {
                                z_return = FSI_TEST_ERROR;
                            }

                            // METRICS!
                            FSI_UA_PRINT_METRIC(( "Memory size\t%u\tall processes\tTotal\t%s\t%u\t%u\t%u",
                                                  cmdCtxt.index, (z_return == FSI_TEST_OK ? "OK" : "KO"),
                                                  cmdData.size-cmdData.free, cmdData.peak, cmdData.size ));

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 2:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_PoolsUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_POOLS_USAGE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            cmdCtxt.outputParams.csv.pathName = "/tmp";

                            FSI_UA_ServerProcessCommand( &cmdCtxt );
                            if ( FSI_TEST_OK != cmdCtxt.status )
                            {
                                z_return = FSI_TEST_ERROR;
                            }

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 3:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_PoolsUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_POOLS_USAGE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES_V2;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );
                            if ( FSI_TEST_OK != cmdCtxt.status )
                            {
                                z_return = FSI_TEST_ERROR;
                            }

                            // METRICS!
                            FSI_UA_PRINT_METRIC(( "[%u] All processes total: status=%s, size=%u, current_use=%u, peak=%u",
                                                  cmdCtxt.index, (z_return == FSI_TEST_OK ? "OK" : "KO"),
                                                  cmdData.size, cmdData.size-cmdData.free, cmdData.peak ));

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 4:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_PoolsUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_POOLS_USAGE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV_V2;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            cmdCtxt.outputParams.csv.pathName = "/tmp";

                            FSI_UA_ServerProcessCommand( &cmdCtxt );
                            if ( FSI_TEST_OK != cmdCtxt.status )
                            {
                                z_return = FSI_TEST_ERROR;
                            }

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 5:
                        {
                            FSI_UA_CommandContext cmdCtxt;

                            cmdCtxt.command = FSI_UA_CMD_TAG_MEMORY_MARKER;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = NULL;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 6:
                        {
                            FSI_UA_CommandContext cmdCtxt;

                            cmdCtxt.command = FSI_UA_CMD_SWITCH_PROFILING;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = NULL;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 11:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_PoolsUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_THREAD_INFO;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 12:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_PoolsUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_THREAD_INFO;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            cmdCtxt.outputParams.csv.pathName = "/tmp";

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
                        case 21:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_WebKitQtMemoryUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_WEBKITQT_MEMORY_USAGE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            if ( FSI_TEST_OK != cmdCtxt.status )
                            {
                              z_return = 1;
                            }

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
                        case 22:
                        {
                            FSI_UA_CommandContext cmdCtxt;
                            FSI_UA_CMD_DATA_WebKitQtMemoryUsage cmdData;

                            cmdCtxt.command = FSI_UA_CMD_WEBKITQT_MEMORY_USAGE;
                            cmdCtxt.output  = FSI_UA_CMD_OUTPUT_CSV;
                            cmdCtxt.index   = 0;
                            cmdCtxt.status  = FSI_TEST_OK;
                            cmdCtxt.cmdData = &cmdData;

                            cmdCtxt.outputParams.csv.pathName = "/tmp";

                            FSI_UA_ServerProcessCommand( &cmdCtxt );

                            if ( FSI_TEST_OK != cmdCtxt.status )
                            {
                              z_return = 1;
                            }

                            z_command_sequence = 0;
                            z_command_value = 0;

                            goto end;
                        }
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */
                        default:
                        {
                            FSI_UA_PRINT_WARN(("key 0x%08x not interpreted for Command", px_event->key_code));

                            /* no break: deliberate fallthrough */
                        }
                    }

                    z_command_sequence = 0;
                    z_command_value = 0;
                    break;
                }
                default:
                {
                    FSI_UA_PRINT_INFO(("key 0x%08x not interpreted for Command", px_event->key_code));

                    /* no break: deliberate fallthrough */
                }
            }
        }
        default:
        {
            z_command_sequence = 0;
            z_command_value = 0;
            break;
        }
    }
    FSI_UA_PRINT_INFO(("-=- C %d", z_command_sequence));

    if (z_command_sequence != 0)
    {
      goto end;
    }

    /* track non-specific sequence */
    switch (px_event->key_code)
    {
      case USER_INPUT_KEY_HELP:
      {
          FSI_UA_CommandContext cmdCtxt;

          FSI_UA_PRINT_MIL(( "User Agents V%d.%d.%d Help",
                             FSI_UA_VERSION_MAJOR, FSI_UA_VERSION_MINOR, FSI_UA_VERSION_REVISON ));
          FSI_UA_PRINT_MIL(( "==================================" ));
          FSI_UA_PRINT_MIL(( "" ));
          FSI_UA_PRINT_MIL(( "Single commands" ));
          FSI_UA_PRINT_MIL(( "---------------" ));
          FSI_UA_PRINT_MIL(( "00 + OK - Create a generic trigger file in /tmp" ));
          FSI_UA_PRINT_MIL(( "" ));
          FSI_UA_PRINT_MIL(( "Multi-processes commands" ));
          FSI_UA_PRINT_MIL(( "------------------------" ));
          FSI_UA_PRINT_MIL(( "01 + OK - MEMMAN Check Pools Usage - V1 Diag traces" ));
          FSI_UA_PRINT_MIL(( "02 + OK - MEMMAN Check Pools Usage - V1 CSV file" ));
          FSI_UA_PRINT_MIL(( "03 + OK - MEMMAN Check Pools Usage - V2 Diag traces" ));
          FSI_UA_PRINT_MIL(( "04 + OK - MEMMAN Check Pools Usage - V2 CSV file" ));
          FSI_UA_PRINT_MIL(( "05 + OK - MEMMAN Tag Memory Marker (profiling)" ));
          FSI_UA_PRINT_MIL(( "06 + OK - MEMMAN switch profiling" ));
          FSI_UA_PRINT_MIL(( "11 + OK - SYSTEMUTIL Thread Info - Diag traces" ));
          FSI_UA_PRINT_MIL(( "12 + OK - SYSTEMUTIL Thread Info - CSV file" ));
          FSI_UA_PRINT_MIL(( "" ));
#ifdef  FSI_UA_REGISTERED_COMMAND
          FSI_UA_PRINT_MIL(( "Process-registered commands" ));
          FSI_UA_PRINT_MIL(( "---------------------------" ));
#ifdef  WEBKITQT
          FSI_UA_PRINT_MIL(( "21 + OK - WebKit/Qt memory usage - Diag traces"));
          FSI_UA_PRINT_MIL(( "22 + OK - WebKit/Qt memory usage - CSV file"));
#endif  /* WEBKITQT */
          FSI_UA_PRINT_MIL(( "" ));
#endif  /* FSI_UA_REGISTERED_COMMAND */
          FSI_UA_PRINT_MIL(( "Mono-process commands" ));
          FSI_UA_PRINT_MIL(( "---------------------" ));
          FSI_UA_PRINT_MIL(( "RED   + number - crash a specific process" ));
          FSI_UA_PRINT_MIL(( "GREEN + number + OK - activate specific process plugin mechanisms" ));
          FSI_UA_PRINT_MIL(( "" ));
          FSI_UA_PRINT_MIL(( "HELP - this help" ));
          FSI_UA_PRINT_MIL(( "" ));
          FSI_UA_PRINT_MIL(( "MUTE - User Agents internal test mechanism" ));
          FSI_UA_PRINT_MIL(( "" ));

          cmdCtxt.command = FSI_UA_CMD_HELP;
          cmdCtxt.output  = FSI_UA_CMD_OUTPUT_TRACES;
          cmdCtxt.index   = 0;
          cmdCtxt.status  = FSI_TEST_OK;
          cmdCtxt.cmdData = NULL;

          FSI_UA_ServerProcessCommand( &cmdCtxt );

          FSI_UA_PRINT_MIL(( "" ));
          FSI_UA_PRINT_MIL(( "Please Type a command:" ));
          FSI_UA_PRINT_MIL(( "" ));

          break;
      }
      case USER_INPUT_KEY_MUTE:
      {
          FSI_UA_CommandContext cmdCtxt;

          cmdCtxt.command = FSI_UA_CMD_TEST_FIFO;
          cmdCtxt.output  = FSI_UA_CMD_OUTPUT_NONE;
          cmdCtxt.index   = 0;
          cmdCtxt.status  = FSI_TEST_OK;
          cmdCtxt.cmdData = NULL;

          FSI_UA_ServerProcessCommand( &cmdCtxt );

          break;
      }
      default:
      {
          FSI_UA_PRINT_WARN(("key 0x%08x not interpreted", px_event->key_code));

          break;
      }
    }
  }
  else
  {
    FSI_UA_PRINT_INFO(("key type %d not interpreted", px_event->type));
  }

end:

  FSI_UA_PRINT_DEBUG(("FSI_UA_ServerSendEvent: Leave"));
  DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), z_return);

  return z_return;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

//! \private Internal structure to pass arguments to the periodic thread.
struct FSI_UA_PeriodicArgs
{
    //! \brief The time in second between each command.
    int   periodicTime;
    //! \brief The number of execution of the command.
    int   nbLoops;
    //! \brief The command id.
    int   command;
    //! \brief The command context.
    void *context;
    //! \brief Optional callback that will be called after each command
    //! execution. Set it to `NULL` if not desired.
    void (*callback)( void *context, int lastIter );
};


static void *FSI_UA_ServerSendPeriodicCommandThread( void *threadArgs )
{
    struct FSI_UA_PeriodicArgs *args = threadArgs;
    uint32_t threadLocalCtxt[FSI_UA_MAX_CONTEXT_NUMBER];
    int i;

    /* Loop as many times as requested. */
    /* If -1 requested, means infinite loop. */
    for ( i = 0 ; args->nbLoops == -1 || i < args->nbLoops ; i++ )
    {
        /* Wait for the requested periodic time. */
        sleep( args->periodicTime );

        /* Copy the given context to a local context used only for this iteration. */
        memcpy( threadLocalCtxt, args->context, FSI_UA_MAX_CONTEXT_NUMBER*sizeof(uint32_t));

        /* Call the UA command with the local context. */
        FSI_UA_ServerSendCommand( args->command, threadLocalCtxt );

        /* If a callback has been given, call it with the local context. */
        if ( args->callback )
            (args->callback)( threadLocalCtxt, (args->nbLoops == -1 || i < args->nbLoops-1) ? 0 : 1 );
    }

    /* Free the memory of the given context and the thread arguments */
    free( args->context );
    args->context = NULL;
    free( threadArgs );

    return 0;
}

// FSI_UA_ServerSendPeriodicCommand()
//
//! \ingroup UAPublicAPI
//!
//! \brief Send several time the same command to User Agent on a periodic time basis.
//!
//! This function is asynchronous: it will returns immediately. A separate thread will
//! send the commands.
//!
//! This function works like a periodic timer. Choose the command to send, the time
//! between each occurrence and the number of loops, it will send the command the
//! requested number of times, separated by the requested amount of time.
//!
//! The first occurrence of the command occurs after the requested time, not immediately.
//! This means that it could be used also to send one command, but after some delay. In
//! this case, set the number of loop to 1.
//!
//! For an infinite number of loops, set it to -1.
//!
//! Optionally, a callback can be given as argument. If given, this callback will be
//! called immediately after the command as been processed by User Agent, and for each
//! occurrence. The callback will receive the command context (containing the results
//! of the command) and an integer flag (0 or 1) indicating if it was the last occurrence
//! or not.
//!
//! \param [in]  x_command     The command id from \ref FSI_UA_CMD_LIST of the command to send.
//! \param [in]  periodicTime  The number of seconds between each command. The first one
//!                            will be send **after** this delay.
//! \param [in]  nbLoops       The number of command occurrences to send.
//! \param [in]  px_context    The command context (array of 32bits integer) of the command.
//! \param [in]  callback      An optional callback that will be called each time a command
//!                            has been processed by User Agent. Set to `NULL` if you don't
//!                            want this. The callback will receive a pointer to the command
//!                            context after execution (containing the command results), and
//!                            an integer for which the value will be 1 if it was the last
//!                            command occurrence or 0 otherwise.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.

int FSI_UA_ServerSendPeriodicCommand(int x_command, int periodicTime, int nbLoops, void *px_context,
                                     void (*callback)( void *context, int lastIter ))
{
    int result = FSI_TEST_OK;
    pthread_t thread;
    void *copiedContext;
    struct FSI_UA_PeriodicArgs *threadArgs;

    /* Because this function is asynchronous, we have to copy the given command
     * context to an ourself buffer for which we can manage the life cycle.
     * This way the caller can dispose its context buffer without problem. */
    if ( NULL != (copiedContext = malloc( sizeof(uint32_t) * FSI_UA_MAX_CONTEXT_NUMBER )) )
    {
        memcpy( copiedContext, px_context, sizeof(uint32_t) * FSI_UA_MAX_CONTEXT_NUMBER );

        /* Allocate the thread arguments, fill these arguments and launch the thread. */
        if ( NULL != (threadArgs = malloc( sizeof(struct FSI_UA_PeriodicArgs))) )
        {
            threadArgs->periodicTime = periodicTime;
            threadArgs->nbLoops      = nbLoops;
            threadArgs->command      = x_command;
            threadArgs->context      = copiedContext;
            threadArgs->callback     = callback;

            /* Note: all the memory allocated before will be released by the thread itself. */
            if ( 0 != pthread_create( &thread, NULL, FSI_UA_ServerSendPeriodicCommandThread, (void *)threadArgs ) )
            {
                result = FSI_TEST_ERROR;
            }
        }
        else
        {
            free( copiedContext );
            result = FSI_TEST_ERROR;
        }
    }
    else
    {
        result = FSI_TEST_ERROR;
    }

    return result;
}

static const char *FSI_UA_getPoolStatusStr( int status )
{
    const char *str;

    switch ( status )
    {
        case FSI_UA_POOL_STATUS_OK:
            str = FSI_UA_POOL_STATUS_STR_OK;
            break;

        case FSI_UA_POOL_STATUS_CORRUPTED:
            str = FSI_UA_POOL_STATUS_STR_Corrupted;
            break;

        case FSI_UA_POOL_STATUS_NOT_FREE:
            str = FSI_UA_POOL_STATUS_STR_NotFree;
            break;

        case FSI_UA_POOL_STATUS_UNINITIALIZED:
            str = FSI_UA_POOL_STATUS_STR_NotInitialized;
            break;

        case FSI_UA_POOL_STATUS_UNKNOWN:
            str = FSI_UA_POOL_STATUS_STR_Error;
            break;

        default:
            str = "Unknown";
            break;
    }

    return str;
}

static uint16_t FSI_UA_SrvHelper_CommandFunctionToClientsTestSlot( FSI_UA_CommandContext *command, 
                                                                   FSI_UA_ClientCommandFunction cmdFunction,
                                                                   bool testSlot)
{
    uint16_t result = FSI_TEST_OK;
    int clientId;

    DIAG_DECLARE_FUNCTION( "FSI_UA_SrvHelper_CommandFunctionToClientsTestSlot" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Call the command function for each client.
    for ( clientId = 0 ; (clientId < FSI_UA_MAX_UA_CLIENTS) && (result == FSI_TEST_OK) ; clientId++ )
    {
        FSI_UA_Server_ClientInfo *clientInfo = &(ClientsInfoList[clientId]);

        if ( ( !testSlot && ( 0 != strlen( clientInfo->clientName ) ) ) ||
             (  testSlot && clientInfo->slotUsed ) )
        {
            // Open the current client FIFO, where we send the command to the current client.
            FSI_UA_PRINT_DEBUG(( "Open client %d FIFO...", clientId ));
            if ( -1 == FSI_UA_CMN_OpenFifo( "FSI_UA_Server_CommandFunctionToClients", OPEN_OUT, -1,
                                            &(clientInfo->fifoInfo) ) )
            {
                result = FSI_TEST_ERROR;
            }

            // Process the command (call the given command callback).
            if ( FSI_TEST_OK == result )
            {
                FSI_UA_PRINT_DEBUG(( "Calling command callback for client %d...", clientId ));
                result = cmdFunction( command, clientId );

                // Close the current client FIFO.
                FSI_UA_PRINT_DEBUG(( "Close client %d FIFO...", clientId ));
                FSI_UA_CMN_CloseFifo( "FSI_UA_Server_CommandFunctionToClients", &(clientInfo->fifoInfo) );
            }
        }
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_SrvHelper_SimpleCommandToClients( FSI_UA_CommandContext *command )
{
    uint16_t result = FSI_TEST_OK;
    int clientId;

    DIAG_DECLARE_FUNCTION( "FSI_UA_Server_SimpleCommandToClients" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Send the command to each client and retrieve their answers.
    for ( clientId = 0 ; (clientId < FSI_UA_MAX_UA_CLIENTS) && (result == FSI_TEST_OK) ; clientId++ )
    {
        FSI_UA_Server_ClientInfo *clientInfo = &(ClientsInfoList[clientId]);

        if ( clientInfo->slotUsed )
        {
            // Open the current client FIFO, where we send the command to the current client.
            FSI_UA_PRINT_DEBUG(( "Open client %d FIFO...", clientId ));
            if ( -1 == FSI_UA_CMN_OpenFifo( "FSI_UA_Server_SimpleCommandToClients", OPEN_OUT, -1,
                                            &(clientInfo->fifoInfo) ) )
            {
                result = FSI_TEST_ERROR;
            }

            // Process the command (send the command to the current client).
            if ( FSI_TEST_OK == result )
            {
                // Send the command and index to the client.
                FSI_UA_SrvHelper_SendCmdAndIndexToClient( clientId, command->command, command->index );

                // Get the command status from the client.
                FSI_UA_SrvHelper_GetCmdStatusFromClient( &result );

                // Close the current client FIFO.
                FSI_UA_PRINT_DEBUG(( "Close client %d FIFO...", clientId ));
                FSI_UA_CMN_CloseFifo( "FSI_UA_ServerCommand_Plugin", &(clientInfo->fifoInfo) );
            }
        }
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static uint16_t FSI_UA_SrvHelper_SendCmdAndIndexToClient( int clientId, uint16_t command, uint16_t cmdIndex )
{
    uint16_t result = FSI_TEST_OK;
    FSI_UA_Server_ClientInfo *clientInfo;
    uint8_t msgBuffer[4];
    ssize_t fifoMsgLength;

    DIAG_DECLARE_FUNCTION("FSI_UA_SrvHelper_SendCmdAndIndexToClient");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the client Info structure.
    clientInfo = &(ClientsInfoList[clientId]);

    // Build the payload with command + index,
    // and send it to the client.
    FSI_UA_BufferWrite16( msgBuffer,   command );
    FSI_UA_BufferWrite16( msgBuffer+2, cmdIndex );
    fifoMsgLength = FSI_UA_CMN_WriteFifo( &(clientInfo->fifoInfo), msgBuffer, 4 );
    if ( fifoMsgLength < 0 )
    {
        FSI_UA_PRINT_ERROR(( "Error while sending command and index to client %d !", clientId ));
        result = FSI_TEST_ERROR;
    }
    else if ( fifoMsgLength == 0 )
    {
        FSI_UA_PRINT_ERROR(( "Sending command and index to client %d resulted in 0 bytes!", clientId ));
        result = FSI_TEST_ERROR;      
    }

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}


static uint16_t FSI_UA_SrvHelper_GetCmdStatusFromClient( uint16_t *status )
{
    uint16_t result = FSI_TEST_OK;
    uint8_t msgBuffer[2];
    int     msgBufferSize;
    ssize_t fifoMsgLength;

    DIAG_DECLARE_FUNCTION("FSI_UA_SrvHelper_GetCmdStatusFromClient");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the status from the client on the server FIFO.
    fifoMsgLength = FSI_UA_CMN_ReadFifo( &ServerFifoInfo, msgBuffer, 2 );
    msgBufferSize = 2;
    if ( fifoMsgLength < 0 )
    {
        FSI_UA_PRINT_ERROR(( "Error while receiving command status !" ));
        result = FSI_TEST_ERROR;
    }
    else if ( fifoMsgLength != msgBufferSize )
    {
        FSI_UA_PRINT_ERROR(( "Read only %d bytes from the FIFO instead of %d !", fifoMsgLength, msgBufferSize ));
        result = FSI_TEST_ERROR;
    }
    *status = FSI_UA_BufferRead16( msgBuffer );

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}
