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
#include "systemutil_thread.h"

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#ifdef  FSI_UA_REGISTERED_COMMAND
#define NB_REGISTERED_CALLBACK 5
FSI_UA_PluginRegisteredCommand f_ua_client_registered_command[NB_REGISTERED_CALLBACK];
#endif  // FSI_UA_REGISTERED_COMMAND

// FSI_UA_ClientInit()
//
//! \ingroup UAInitAPI
//!
//! \brief The main User Agent init function for each client part.
//!
//! This init function must be called once for each User Agent client (process) during
//! startup, generally in the `main()` function of the process. On the process that also
//! contains the server, this is the second User Agent function to call, after
//! FSI_UA_ServerInit(). For other processes, this is the first to call.
//!
//! \param [in] clientIndex  The client index of this client. Will disappear in the
//!                          future, replaced by dynamic registration.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.
//!
//! \sa FSI_UA_ServerInit()

int FSI_UA_ClientInit( int clientIndex )
{
    int result;

    DIAG_DECLARE_FUNCTION( "FSI_UA_ClientInit" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    if ( FSI_TEST_OK == (result = FSI_UA_CMN_DiagInit()) )
    {
        FSI_UA_PRINT_INFO(("DIAG init") );
    }

#ifdef  FSI_UA_REGISTERED_COMMAND
    {
        int ii;

        for ( ii = 0; ii < NB_REGISTERED_CALLBACK; ii++)
        {
          f_ua_client_registered_command[ii].command = 0;
          f_ua_client_registered_command[ii].callback = NULL;
        }
    }

    if ( FSI_TEST_OK != FSI_UA_ClientPluginRegisterCommand( &f_ua_client_registered_command[0], NB_REGISTERED_CALLBACK ) )
    {
        FSI_UA_PRINT_ERROR(( "Could not register Plugin commands ") );
    }
#endif  // FSI_UA_REGISTERED_COMMAND

    // Milestone trace for User Agent client init.
    if ( FSI_TEST_OK == result )
    {
        FSI_UA_PRINT_MIL(( "User Agent V%d.%d.%d client %d initialized.",
                FSI_UA_VERSION_MAJOR, FSI_UA_VERSION_MINOR, FSI_UA_VERSION_REVISON,
                clientIndex ));
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// FSI_UA_ClientLoop()
//
//! \ingroup UAInitAPI
//!
//! \brief The client main loop entry.
//!
//! This function must be called once for each User Agent client (process) during
//! startup, generally in the `main()` function of the process, just after the
//! FSI_UA_ClientInit() call.
//!
//! It will realize the client main loop, waiting for server commands, and will not
//! return except if a FSI_UA_CMD_SHUTDOWN command is received. Because it does not
//! return, this is the last User Agent function to call in the main of each client.
//!
//! \param [in] clientName  The client name. This will be reported in the client Diag
//!                         traces, in the T field.
//!
//! \return `FSI_TEST_OK` if all is ok or `FSI_TEST_ERROR` otherwise.
//!
//! \sa FSI_UA_ClientInit()

int FSI_UA_ClientLoop( const char *clientName )
{
    FSI_UA_FifoInfo srvFifo, clientFifo;
    FSI_UA_ClientCommandContext clientCtxt;
    bool clientExit = false;
    uint16_t result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION("FSI_UA_ClientLoop");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Set this thread name.
    SYSTEMUTIL_THR_SetProcessName( clientName, strlen(clientName) );

    // Initialize the client context.
    clientCtxt.clientName = clientName;
    clientCtxt.index      = 0;
    clientCtxt.status     = FSI_TEST_OK;
    clientCtxt.srvFifo    = &srvFifo;
    clientCtxt.clientFifo = &clientFifo;

    // Initialize Server FIFO structure for future openings.
    strncpy( srvFifo.fifoName, FSI_UA_SVR_FIFO, FSI_UA_FIFO_NAME_MAX_LEN );
    srvFifo.fifoName[FSI_UA_FIFO_NAME_MAX_LEN-1] = 0;
    srvFifo.pollFD.fd = -1;

    // Open this client FIFO.
    snprintf( clientFifo.fifoName, FSI_UA_FIFO_NAME_MAX_LEN, "%s%s", FSI_UA_ROOT_FIFO_NAME, clientName );
    clientFifo.fifoName[FSI_UA_FIFO_NAME_MAX_LEN-1] = 0;
    clientFifo.pollFD.fd = -1;
    if ( FSI_TEST_OK != FSI_UA_CMN_OpenFifo( "FSI_UA_ClientLoop", OPEN_IN, 1, &clientFifo ) )
    {
        return FSI_TEST_ERROR;
    }

    // Main client loop: wait commands on the client FIFO.
    while ( ! clientExit )
    {
        uint8_t  msgBuffer[4];
        ssize_t  fifoMsgLength;
        uint16_t command;

        // Get the command + index.
        // This is the main "blocking" point of any User Agent client.
        fifoMsgLength = FSI_UA_CMN_ReadFifo( &clientFifo, msgBuffer, 4 );
        if ( -1 == fifoMsgLength )
        {
            FSI_UA_PRINT_ERROR(( "FSI_UA_CMN_ReadFifo() failed when trying to read command !\n" ));
            continue;
        }
        command          = FSI_UA_BufferRead16( msgBuffer );
        clientCtxt.index = FSI_UA_BufferRead16( msgBuffer+2 );

        // Cleanup the client context status before processing the command.
        clientCtxt.status = FSI_TEST_OK;

        // Open the server FIFO before processing the command.
        // This factorize the FIFO management for all commands.
        if ( FSI_TEST_OK != FSI_UA_CMN_OpenFifo( "FSI_UA_ClientLoop", OPEN_OUT, 1, &srvFifo ) )
        {
            return FSI_TEST_ERROR;
        }

        // Call the command processing function.
        switch ( command )
        {
            case FSI_UA_CMD_CLIENT_REGISTER:
                FSI_UA_CMD_ClientRegister( &clientCtxt );
                break;

            case FSI_UA_CMD_SHUTDOWN:
                // Just make the client to exit its loop and acknowledge the server.
                clientExit = true;
                break;

            case FSI_UA_CMD_TAG_MEMORY_MARKER:
                FSI_UA_CMD_TagMemoryMarker( &clientCtxt );
                break;

            case FSI_UA_CMD_TEST_FIFO:
                FSI_UA_CMD_TestFifo( &clientCtxt );
                break;

            case FSI_UA_CMD_THREAD_INFO:
                FSI_UA_CMD_ThreadInfo( &clientCtxt );
                break;

            case FSI_UA_CMD_SWITCH_PROFILING:
                FSI_UA_CMD_SwitchProfiling( &clientCtxt );
                break;

            case FSI_UA_CMD_CRASH:
                FSI_UA_CMD_Crash( &clientCtxt );
                break;

            case FSI_UA_CMD_POOLS_USAGE:
                FSI_UA_CMD_PoolsUsage( &clientCtxt );
                break;

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
            case FSI_UA_CMD_WEBKITQT_MEMORY_USAGE:
            {
                int ii;

                for ( ii = 0; ii < NB_REGISTERED_CALLBACK; ii++)
                {
                    if (f_ua_client_registered_command[ii].command == command)
                    {
                        f_ua_client_registered_command[ii].callback( &clientCtxt );
                    }
                }
                // Now send the message marker for End of Message to the server.
                {
                    msgBuffer[0] = 1;
                    fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt.srvFifo, msgBuffer, 1 );
                }
                break;
            }
#endif  // WEBKITQT
#endif  // FSI_UA_REGISTERED_COMMAND

            default:
                if ( (FSI_UA_CMD_HELP <= command) && (command < FSI_UA_CMD_LAST) )
                {
                    FSI_UA_CMD_Plugin( &clientCtxt, command );
                }
                break;
        }

        // Return the command status to the server.
        FSI_UA_BufferWrite16( msgBuffer, clientCtxt.status );
        fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt.srvFifo, msgBuffer, 2 );
        if ( -1 == fifoMsgLength )
        {
            FSI_UA_PRINT_ERROR(( "FSI_UA_CMN_WriteFifo() failed when trying to send command status to the server !\n" ));
        }

        // Close the server FIFO.
        FSI_UA_CMN_CloseFifo( "FSI_UA_ClientLoop", &srvFifo );
    }

    // Close client FIFO.
    FSI_UA_CMN_CloseFifo( "FSI_UA_ClientLoop", &clientFifo );

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return (int)result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

SYSTEM_STATUS MemCheckMemory(MEMMAN_API_MemoryPoolHandle *pool, uint32_t aMcmFlags);
#define MEMSTATUS_LOGLEVEL_SHIFT 30
#define MEMSTATUS_LOGLEVEL_WARN  (uint32_t)((uint32_t)1U << MEMSTATUS_LOGLEVEL_SHIFT)
#define MEMSTATUS_LOGLEVEL_MASK  (uint32_t)((uint32_t)3U << MEMSTATUS_LOGLEVEL_SHIFT)
#define MEMSTATUS_LOGLEVEL_RESET (uint32_t)(~MEMSTATUS_LOGLEVEL_MASK)
#define MEMSTATUS_GET_LOGLEVEL(MASK) ((uint32_t)(MASK) & MEMSTATUS_LOGLEVEL_MASK)
#define MEMSTATUS_LOGLEVEL(MASK, LEVEL) (((MASK) & MEMSTATUS_LOGLEVEL_RESET) | ((LEVEL) & MEMSTATUS_LOGLEVEL_MASK))
#define DUMP_USED_BLOCKS(POOL) (void) MemCheckMemory(POOL, MEMSTATUS_LOGLEVEL(MEMMAN_API_MEMSTATUS_ALL, MEMSTATUS_LOGLEVEL_WARN))

int FSI_UA_ClientDumpMemoryPool(MEMMAN_API_MemoryPoolHandle *px_pool_handle)
{
  int z_result = 0;

  DIAG_DECLARE_FUNCTION("FSI_UA_ClientDumpMemoryPool");
  DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

  DUMP_USED_BLOCKS(px_pool_handle);

  DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), z_result);
  return (z_result);
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */
