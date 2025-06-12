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

#include "systemutil_thread_info.h"

#if (defined(MEMMAN_MONITOR_SIZE) || defined(MEMMAN_MONITOR_SIZE_FILTER) || defined(MEMMAN_MONITOR_SIZE_FILTER_OUT))
extern SYSTEM_STATUS MEMMAN_API_PutMarkerP( MEMMAN_API_MemoryPoolHandle *pool, const char *message );
#endif // MEMMAN_MONITOR_SIZE || MEMMAN_MONITOR_SIZE_FILTER || MEMMAN_MONITOR_SIZE_FILTER_OUT

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

static void FSI_UA_CMD_PoolsUsage_Callback( MEMMAN_API_MemoryPoolHandle *poolHandle, void *context );
static void FSI_UA_CMD_ThreadInfo_Callback(SYSTEMUTIL_THR_INFO_ThreadInfoHandle thread , void *context );
static void FSI_UA_CMD_TagMemoryMarker_Callback( MEMMAN_API_MemoryPoolHandle *poolHandle, void *context );

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

/**** Memman Check Memory Usage ****/

/* Memory pool status strings */
const char c_str_OK[] = "OK";
const char c_str_Error[] = "Error";
const char c_str_Corrupted[] = "Corrupted";
const char c_str_NotFree[] = "Not free";
const char c_str_NotInitialised[] = "Not initialised";

int FSI_UA_CMD_ClientRegister( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMD_ClientRegister" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Read the FIFO name sent by the server for test.
    fifoMsgLength = FSI_UA_CMN_ReadFifoString( clientCtxt->clientFifo, (char *)msgBuffer, 32 );

    // Check FIFO name and print diagnostic traces.
    if ( 0 == strncmp( (char *)msgBuffer, clientCtxt->clientFifo->fifoName, 32 ) )
    {
        FSI_UA_PRINT_DEBUG(( "[%d] Good message received from server: \"%s\"",
                             clientCtxt->index, (char *)msgBuffer ));
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "[%d] Bad message received from server ! Receive \"%s\" instead of \"%s\".",
                             clientCtxt->index, (char *)msgBuffer, clientCtxt->clientFifo->fifoName ));
    }

    // Send back the FIFO name to the server.
    fifoMsgLength = FSI_UA_CMN_WriteFifoString( clientCtxt->srvFifo, (char *)msgBuffer );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

int FSI_UA_CMD_TestFifo( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMD_TestFifo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Read the FIFO name sent by the server for test.
    fifoMsgLength = FSI_UA_CMN_ReadFifoString( clientCtxt->clientFifo, (char *)msgBuffer, 32 );

    // Check FIFO name and print diagnostic traces.
    if ( 0 == strncmp( (char *)msgBuffer, clientCtxt->clientFifo->fifoName, 32 ) )
    {
        FSI_UA_PRINT_METRIC(( "[%d] Good message received from server: \"%s\"",
                clientCtxt->index, (char *)msgBuffer ));
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "[%d] Bad message received from server ! Receive \"%s\" instead of \"%s\".",
                clientCtxt->index, (char *)msgBuffer, clientCtxt->clientFifo->fifoName ));
    }

    // Send back the FIFO name to the server.
    fifoMsgLength = FSI_UA_CMN_WriteFifoString( clientCtxt->srvFifo, (char *)msgBuffer );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

int FSI_UA_CMD_PoolsUsage( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("FSI_UA_CMD_PoolUsage");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Call MEMMAN Pool Usage API, that calls a callback
    // for each pool of the process.
    status = MEMMAN_API_MemoryPoolListProcess(
            (MEMMAN_API_PoolListProcessFunc_t)FSI_UA_CMD_PoolsUsage_Callback, clientCtxt );
    if ( status != MEMMAN_API_STATUS_OK )
    {
        result = FSI_TEST_ERROR;
    }

    // Now send the message marker for End of Message to the server.
    {
        uint8_t msgBuffer[1] = { 1 };
        ssize_t fifoMsgLength;

        fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt->srvFifo, msgBuffer, 1 );
    }

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}

static void FSI_UA_CMD_PoolsUsage_Callback( MEMMAN_API_MemoryPoolHandle *poolHandle, void *context )
{
    FSI_UA_ClientCommandContext *clientCtxt = (FSI_UA_ClientCommandContext *)(context);
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    FSI_UA_CMD_Priv_PoolsUsageClientAnswer clientAnswer;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;
    int apiError = 0;

    DIAG_DECLARE_FUNCTION("FSI_UA_CMD_PoolUsage_Callback");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the pool name.
    status = MEMMAN_API_MemoryPoolGetNameP( poolHandle, clientAnswer.poolName );

    // Check validity of the pool.
    status = MEMMAN_API_CheckMemoryP( poolHandle, MEMMAN_API_MEMSTATUS_ALL );
    switch ( status )
    {
        case MEMMAN_API_STATUS_OK:
            clientAnswer.status = FSI_UA_POOL_STATUS_OK;
            break;

        case MEMMAN_API_STATUS_CORRUPTED:
            clientAnswer.status = FSI_UA_POOL_STATUS_CORRUPTED;
            break;

        case MEMMAN_API_STATUS_NOT_FREE:
            clientAnswer.status = FSI_UA_POOL_STATUS_NOT_FREE;
            break;

        case MEMMAN_API_STATUS_UNINITIALIZED:
            clientAnswer.status = FSI_UA_POOL_STATUS_UNINITIALIZED;
            break;

        default:
            clientAnswer.status = FSI_UA_POOL_STATUS_UNKNOWN;
            break;
    }

    // Get the pool size.
    if ( 0 == (clientAnswer.size = MEMMAN_API_GetMemorySizeP( poolHandle, MEMMAN_API_MemInfoPoolTotalSize )) )
        apiError = 1;

    // Get the pool free size.
    clientAnswer.free = MEMMAN_API_GetMemorySizeP( poolHandle, MEMMAN_API_MemInfoPoolFreeSize );
    if ( clientAnswer.free > clientAnswer.size )
        apiError = 1;

    // Get the pool peak size.
    clientAnswer.peak = MEMMAN_API_GetMemorySizeP( poolHandle, MEMMAN_API_MemInfoMaxAllocatedSize );
    if ( clientAnswer.peak < (clientAnswer.size - clientAnswer.free) )
        apiError = 1;

    // Get the pool high watermark.
    clientAnswer.highWatermark = MEMMAN_API_GetMemorySizeP( poolHandle, MEMMAN_API_MemInfoHighWaterMark );
    if ( clientAnswer.highWatermark > clientAnswer.size )
        apiError = 1;

    // Get the pool fragments number and biggest free block.
    {
        uint32_t biggestBlock, fragments;

        MEMMAN_API_GetFreeBlockInfoP( poolHandle, &biggestBlock, &fragments );
        clientAnswer.fragments    = fragments;
        clientAnswer.biggestBlock = biggestBlock;
    }

    // Get the pool block header size.
    clientAnswer.blockHeaderSize = (uint16_t)MEMMAN_API_GetMemorySizeP( poolHandle, MEMMAN_API_MemInfoBlockHeaderSize );

    // Send the message marker to the server.
    msgBuffer[0] = 0;
    fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt->srvFifo, msgBuffer, 1 );

    // Send the pool name.
    fifoMsgLength = FSI_UA_CMN_WriteFifoString( clientCtxt->srvFifo, clientAnswer.poolName );

    // Build the payload for the remaining of the message
    // (no more strings, only fixed size values).
    // And send it as a whole to the server.
    FSI_UA_BufferWrite16( msgBuffer,    clientAnswer.status );
    FSI_UA_BufferWrite32( msgBuffer+2,  clientAnswer.size );
    FSI_UA_BufferWrite32( msgBuffer+6,  clientAnswer.free );
    FSI_UA_BufferWrite32( msgBuffer+10, clientAnswer.peak );
    FSI_UA_BufferWrite32( msgBuffer+14, clientAnswer.highWatermark );
    FSI_UA_BufferWrite32( msgBuffer+18, clientAnswer.fragments );
    FSI_UA_BufferWrite32( msgBuffer+22, clientAnswer.biggestBlock );
    FSI_UA_BufferWrite16( msgBuffer+26, clientAnswer.blockHeaderSize );
    fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt->srvFifo, msgBuffer, 28 );

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), NULL);
}

int FSI_UA_CMD_TagMemoryMarker( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMD_TagMemoryMarker" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // METRICS!
    FSI_UA_PRINT_METRIC(( "Memory marker %04X tagging for process %s.", clientCtxt->index, clientCtxt->clientName ));

    // Call MEMMAN Pool Usage API, that calls a callback
    // for each pool of the process.
    status = MEMMAN_API_MemoryPoolListProcess(
            (MEMMAN_API_PoolListProcessFunc_t)FSI_UA_CMD_TagMemoryMarker_Callback, clientCtxt );
    if ( status != MEMMAN_API_STATUS_OK )
    {
        result = FSI_TEST_ERROR;
    }

    // Test Global Status here, affect 'result' accordingly.
    if ( clientCtxt->status != FSI_TEST_OK )
    {
        result = FSI_TEST_ERROR;
    }

    // METRICS!
    FSI_UA_PRINT_METRIC(( "Memory marker %04X tagged for process %s.", clientCtxt->index, clientCtxt->clientName ));

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

static void FSI_UA_CMD_TagMemoryMarker_Callback( MEMMAN_API_MemoryPoolHandle *poolHandle, void *context )
{
#if (defined(MEMMAN_MONITOR_SIZE) || defined(MEMMAN_MONITOR_SIZE_FILTER) || defined(MEMMAN_MONITOR_SIZE_FILTER_OUT))
    FSI_UA_ClientCommandContext *clientCtxt = (FSI_UA_ClientCommandContext *)(context);
    char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
#endif /* MEMMAN_MONITOR_SIZE || MEMMAN_MONITOR_SIZE_FILTER || MEMMAN_MONITOR_SIZE_FILTER_OUT */

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMD_TagMemoryMarker_Callback" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Call MEMMAN marker API
#if (defined(MEMMAN_MONITOR_SIZE) || defined(MEMMAN_MONITOR_SIZE_FILTER) || defined(MEMMAN_MONITOR_SIZE_FILTER_OUT))

    // Get the pool name.
    if ( MEMMAN_API_STATUS_OK == MEMMAN_API_MemoryPoolGetNameP( poolHandle, poolName ) )
    {
        uint8_t markerMsg[6];

        // Build the marker message in a buffer.
        snprintf( markerMsg, 6, "%04X", clientCtxt->index );

        // Set the marker to MEMMAN.
        if ( MEMMAN_API_STATUS_OK == MEMMAN_API_PutMarkerP( poolHandle, markerMsg ) )
        {
            // METRICS!
            FSI_UA_PRINT_METRIC(( "Memory marker %04X tagged for pool %s.", clientCtxt->index, poolName ));
        }
        else
        {
            FSI_UA_PRINT_ERROR(( "Memory marker %04X failed for pool %s !", clientCtxt->index, poolName ));
            clientCtxt->status = FSI_TEST_ERROR;
        }
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "Memory marker %04X failed, impossible to get pool name !", clientCtxt->index ));
        clientCtxt->status = FSI_TEST_ERROR;
    }
#else
    FSI_UA_PRINT_METRIC(( "WARNING: FSI_UA_CMD_TAG_MEMORY_MARKER command accessible only if you compile with MEMMAN_MONITOR_SIZE, MEMMAN_MONITOR_SIZE_FILTER or MEMMAN_MONITOR_SIZE_FILTER_OUT defined !" ));
#endif /* MEMMAN_MONITOR_SIZE || MEMMAN_MONITOR_SIZE_FILTER || MEMMAN_MONITOR_SIZE_FILTER_OUT */

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), NULL );
}

int FSI_UA_CMD_ThreadInfo( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("FSI_UA_CMD_ThreadInfo");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Call SYSTEMUTIL Thread Info API, that calls a callback
    // for each thread of the process.
    status = SYSTEMUTIL_THR_INFO_ThreadListProcess( (SYSTEMUTIL_THR_INFO_ThreadListProcessFunc)FSI_UA_CMD_ThreadInfo_Callback, clientCtxt );
    if ( SYSTEMUTIL_STATUS_OK != status )
    {
        result = FSI_TEST_ERROR;
    }

    // Now send the message marker for End of Message to the server.
    {
        uint8_t msgBuffer[1] = { 1 };
        ssize_t fifoMsgLength;

        fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt->srvFifo, msgBuffer, 1 );
    }

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), result);
    return result;
}

static void FSI_UA_CMD_ThreadInfo_Callback( SYSTEMUTIL_THR_INFO_ThreadInfoHandle thread , void *context )
{
    FSI_UA_ClientCommandContext *clientCtxt = (FSI_UA_ClientCommandContext *)(context);
    FSI_UA_CMD_Priv_ThreadInfoClientAnswer clientAnswer;
    uint8_t msgBuffer[32];
    ssize_t fifoMsgLength;
    int apiError = 0;

    DIAG_DECLARE_FUNCTION("FSI_UA_CMD_PoolUsage_Callback");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Get the thread name.
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_INFO_GetName( thread, SYSTEMUTIL_THR_MAX_NAME_SIZE - 1, 
                                                              (uint8_t *)clientAnswer.threadName ) )
    {
        clientAnswer.threadName[0] = 0;
        apiError = 1;
    }

    // Get the process id.
    clientAnswer.pid = (uint32_t) getpid();

    // Get the thread id.
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_INFO_GetTid( thread, &clientAnswer.tid ) )
    {
        clientAnswer.tid = 0;
        apiError = 1;
    }

    // Get the thread priority.
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_INFO_GetPriority( thread, &clientAnswer.priority ) )
    {
        clientAnswer.priority = 0;
        apiError = 1;
    }

    // Get the thread stack base.
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_INFO_GetStackBase( thread, (void**)&clientAnswer.stackBase ) )
    {
        clientAnswer.stackBase = 0;
        apiError = 1;
    }

    // Get the thread stack size.
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_INFO_GetStackSize( thread, &clientAnswer.stackSize ) )
    {
        clientAnswer.stackSize = 0;
        apiError = 1;
    }

    // Get the thread stack peak size.
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_INFO_GetStackPeakUsage( thread, &clientAnswer.stackPeakUsage ) )
    {
        clientAnswer.stackPeakUsage = 0;
        apiError = 1;
    }

    if ( 1 == apiError )
    {
      clientAnswer.status = FSI_TEST_ERROR;
    }

    // Send the message marker to the server.
    msgBuffer[0] = 0;
    fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt->srvFifo, msgBuffer, 1 );

    // Send the thread name.
    fifoMsgLength = FSI_UA_CMN_WriteFifoString( clientCtxt->srvFifo, clientAnswer.threadName );

    // Build the payload for the remaining of the message
    // (no more strings, only fixed size values).
    // And send it as a whole to the server.
    FSI_UA_BufferWrite16( msgBuffer,    clientAnswer.status );
    FSI_UA_BufferWrite32( msgBuffer+2,  clientAnswer.pid );
    FSI_UA_BufferWrite32( msgBuffer+6,  clientAnswer.tid );
    FSI_UA_BufferWrite32( msgBuffer+10, clientAnswer.priority );
    FSI_UA_BufferWrite32( msgBuffer+14, clientAnswer.stackBase );
    FSI_UA_BufferWrite32( msgBuffer+18, clientAnswer.stackSize );
    FSI_UA_BufferWrite32( msgBuffer+22, clientAnswer.stackPeakUsage );

    fifoMsgLength = FSI_UA_CMN_WriteFifo( clientCtxt->srvFifo, msgBuffer, 26 );

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), NULL);
}

int FSI_UA_CMD_SwitchProfiling( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;
    uint32_t mask;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMD_SwitchProfiling" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Get the current MEMMAN debug mask.
    MEMMAN_API_GetDbgLevel( &mask );

    // Toggle the MEMMAN_API_DBGFLAG_MONITOR_SIZE flag in the mask.
    if ( (mask & MEMMAN_API_DBGFLAG_MONITOR_SIZE) )
    {
        FSI_UA_PRINT_METRIC( ( "[%d] Disable MEMMAN Memory profiling.", clientCtxt->index ) );
        mask &= ~((uint32_t)MEMMAN_API_DBGFLAG_MONITOR_SIZE);
    }
    else
    {
        FSI_UA_PRINT_METRIC( ( "[%d] Enable MEMMAN Memory profiling.", clientCtxt->index ) );
        mask |= (uint32_t)MEMMAN_API_DBGFLAG_MONITOR_SIZE;
    }

    // Set the new MEMMAN debug mask.
    MEMMAN_API_SetDbgLevel( mask );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

int FSI_UA_CMD_Crash( FSI_UA_ClientCommandContext *clientCtxt )
{
    int result = FSI_TEST_OK;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMD_Crash" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Crash this process.
    FSI_UA_PRINT_METRIC(( "Let's crash !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" ));
    {
        uint8_t *dummyPtr = 0;

        dummyPtr[0] = 0;  // Voluntary write access to 0 will crash on most platforms.
    }
    FSI_UA_PRINT_METRIC(( "Have crashed !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" ));

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

int FSI_UA_CMD_Plugin( FSI_UA_ClientCommandContext *clientCtxt, int command )
{
    int result;

    DIAG_DECLARE_FUNCTION("FSI_UA_CMD_Plugin");
    DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

    // Call the plugin function.
    result = FSI_UA_ClientPluginProcess( clientCtxt->clientName, command );

    DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), NULL);
    return result;
}
