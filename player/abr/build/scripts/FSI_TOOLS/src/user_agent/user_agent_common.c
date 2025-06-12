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
#include "diag.h"

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

static DIAG_LOG_uiSegmentId_t g_ua_diag_segment = 0;
static DIAG_LOG_uiSegmentId_t g_ua_diag_metric_segment = 0;

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

int FSI_UA_CMN_DiagInit( void )
{
    int result = FSI_TEST_OK;
    SYSTEM_STATUS status = DIAG_LOG_STATUS_INTERN_FAILURE;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_DiagInit" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Initialize DIAG segment
    if ( g_ua_diag_segment == 0 )
    {
        status = DIAG_LOG_RegisterTraceSegment(FSI_UA_SEGMENT_NAME,
                                               strlen(FSI_UA_SEGMENT_NAME),
                                               NULL, &g_ua_diag_segment );

        if ( !(SYSTEM_STATUS_IS_OK(status)) )
        {
            result = FSI_TEST_ERROR;
        }
        else
        {
            status = DIAG_LOG_SetTraceSettings( FSI_UA_GetDiagSegment(), 0xFFFFFFFF );
            if ( !(SYSTEM_STATUS_IS_OK(status)) )
            {
                FSI_UA_PRINT_ERROR(( "Cannot Set Trace Settings for %s segment", FSI_UA_SEGMENT_NAME ));
                result = FSI_TEST_ERROR;
            }
        }
    }

    // Initialize DIAG metrics segment 
    if ( g_ua_diag_metric_segment == 0 )
    {
        status = DIAG_LOG_RegisterTraceSegment(FSI_UA_METRIC_SEGMENT_NAME,
                                               strlen(FSI_UA_METRIC_SEGMENT_NAME),
                                               NULL, &g_ua_diag_metric_segment );

        if ( !(SYSTEM_STATUS_IS_OK(status)) )
        {
            result = FSI_TEST_ERROR;
        }
        else
        {
            status = DIAG_LOG_SetTraceSettings( FSI_UA_GetDiagMetricSegment(), 0xFFFFFFFF );
            if ( !(SYSTEM_STATUS_IS_OK(status)) )
            {
                FSI_UA_PRINT_ERROR(( "Cannot Set Trace Settings for %s segment", FSI_UA_METRIC_SEGMENT_NAME ));
                result |= FSI_TEST_ERROR;
            }
        }
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

DIAG_LOG_uiSegmentId_t FSI_UA_GetDiagSegment( void )
{
    return g_ua_diag_segment;
}

DIAG_LOG_uiSegmentId_t FSI_UA_GetDiagMetricSegment( void )
{
    return g_ua_diag_metric_segment;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

int FSI_UA_CMN_CreateFifo( const char *fifoName )
{
    int result = 0;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_CreateFifo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    if ( 0 == mkfifo( fifoName, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH ) )
    {
        // NASC requirement: change the file permissions due to restrictive umask.
        // Note: Do not return an error to the caller if failed, only print a trace.
        if ( 0 != chmod( fifoName, S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH ) )
        {
            FSI_UA_PRINT_ERROR(("Can't change the trigger file permissions (cause: %d \"%s\") !\n",
                    errno, strerror(errno)));
        }
    }
    else
    {
        FSI_UA_PRINT_ERROR(( "Error creating FIFO %s (cause: %d \"%s\") !\n",
                FSI_UA_SVR_FIFO, errno, strerror(errno) ));
        result = -1;
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

int FSI_UA_CMN_OpenFifo( const char *callerStr, int way, int tempo, FSI_UA_FifoInfo *fifoInfo )
{
    int result = 0;
    int fifoFD = -1;
    char wayStr[4];
    int flags;
    int events;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_OpenFifo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    if ( OPEN_IN == way )
    {
        strcpy( wayStr, "in" );
        flags  = O_RDWR | O_NONBLOCK;
        events = POLLIN;
    }
    else if ( OPEN_OUT == way )
    {
        strcpy( wayStr, "out" );
        flags  = O_RDWR | O_NONBLOCK;
        events = POLLOUT;
    }
    else
    {
        return fifoFD;
    }

    if ( -1 == fifoInfo->pollFD.fd )
    {
        FSI_UA_PRINT_DEBUG(( "%s(%s): Opening %s FIFO...\n", callerStr, fifoInfo->fifoName, wayStr ));
        do
        {
            fifoFD = open( fifoInfo->fifoName, flags );
            if ( fifoFD == -1 )
            {
                if ( tempo >= 0 )
                {
                    FSI_UA_PRINT_DEBUG(( "%s(%s): Cannot open %s FIFO -> sleeping...\n", callerStr, fifoInfo->fifoName, wayStr ));
                    sleep( tempo );
                }
                else
                {
                    FSI_UA_PRINT_ERROR(( "%s(%s): Cannot open %s FIFO !\n", callerStr, fifoInfo->fifoName, wayStr ));
                    return fifoFD;
                }
            }
        } while ( -1 == fifoFD );
        FSI_UA_PRINT_DEBUG(( "%s(%s): %s FIFO opened [%d].\n", callerStr, fifoInfo->fifoName, wayStr, fifoFD ));

        fifoInfo->pollFD.fd      = fifoFD;
        fifoInfo->pollFD.events  = events;
        fifoInfo->pollFD.revents = 0;
    }
    else
    {
        FSI_UA_PRINT_DEBUG(( "%s(%s): %s FIFO already opened (%d) !\n", callerStr, fifoInfo->fifoName, wayStr, fifoInfo->pollFD.fd ));
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

int FSI_UA_CMN_CloseFifo( const char *callerStr, FSI_UA_FifoInfo *fifoInfo )
{
    int result = 0;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_CloseFifo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    FSI_UA_PRINT_DEBUG(( "%s: close %s [%d].\n", callerStr, fifoInfo->fifoName, fifoInfo->pollFD.fd ));
    close( fifoInfo->pollFD.fd );
    FSI_UA_PRINT_DEBUG(( "%s: %s closed [%d].\n", callerStr, fifoInfo->fifoName, fifoInfo->pollFD.fd ));
    fifoInfo->pollFD.fd = -1;

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), result );
    return result;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

ssize_t FSI_UA_CMN_WriteFifo( FSI_UA_FifoInfo *fifoInfo, const uint8_t *buffer, ssize_t length )
{
    ssize_t remainingLength = length;
    int poll_result; 
    ssize_t writtenLength;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_WriteFifo" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): writing %d on FIFO.\n", fifoInfo->fifoName, length ));

    while ( remainingLength > 0 )
    {
        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): length = %d.\n", fifoInfo->fifoName, length ));

        fifoInfo->pollFD.revents = 0;
        switch ( poll_result = poll( &(fifoInfo->pollFD), 1, -1 ) )
        {
            case -1:
                FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): Error in poll call\n", fifoInfo->fifoName ));
                return -1;

            case 1:
                FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): poll OK\n", fifoInfo->fifoName ));
                if ( fifoInfo->pollFD.revents & POLLOUT )
                {
                    FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): POLLOUT\n", fifoInfo->fifoName ));

                    writtenLength = write( fifoInfo->pollFD.fd, buffer, remainingLength );
                    if ( writtenLength > 0 )
                    {
                        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): wrote %d\n", fifoInfo->fifoName, writtenLength ));
                        buffer += writtenLength;
                        remainingLength -= writtenLength;
                    }
                    else if ( writtenLength == 0 )
                    {
                        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): wrote 0\n", fifoInfo->fifoName ));
                        return 0;
                    }
                    else if ( writtenLength == -1 )
                    {
                        if ( abs( errno ) != EAGAIN )
                        {
                            FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): not EAGAIN !\n", fifoInfo->fifoName ));
                            return -1;
                        }
                    }
                }
                else
                {
                    FSI_UA_PRINT_ERROR(( "FSI_UA_CMN_WriteFifo(%s): revents = %#08x\n", fifoInfo->fifoName, fifoInfo->pollFD.revents ));
                }
                break;

            default:
                FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifo(%s): poll returned %d\n", fifoInfo->fifoName, poll_result ));
                break;
        }
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), length );
    return length;
}

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

ssize_t FSI_UA_CMN_ReadFifoWithTimeout( FSI_UA_FifoInfo *fifoInfo, uint8_t *buffer, ssize_t length, int32_t timeout )
{
    ssize_t readLength = -1;
    int poll_result; 

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_ReadFifoWithTimeout" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    fifoInfo->pollFD.revents = 0;
    FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): Reading on FIFO (fd = %d events = %#08x revent = %#08x) with timeout %d...\n",
                         fifoInfo->fifoName, fifoInfo->pollFD.fd, fifoInfo->pollFD.events, fifoInfo->pollFD.revents, timeout ));

    switch ( poll_result = poll( &(fifoInfo->pollFD), 1, timeout ) )
    {
        case -1:
            FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): Error on poll call.\n", fifoInfo->fifoName ));
            return -1;

        case 1:
            FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): poll OK.\n", fifoInfo->fifoName ));
            if ( fifoInfo->pollFD.revents & POLLIN )
            {
                FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): POLLIN.\n", fifoInfo->fifoName ));

                readLength = read( fifoInfo->pollFD.fd, buffer, length );
                if ( readLength > 0 )
                {
                    FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): read %d.\n", fifoInfo->fifoName, readLength ));
                }
                else if ( readLength == 0 )
                {
                    FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): read 0.\n", fifoInfo->fifoName ));
                }
                else
                {
                    if ( abs( errno ) != EAGAIN )
                        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): not EAGAIN !\n", fifoInfo->fifoName ));
                }
            }
            else
            {
                // Check for error
                FSI_UA_PRINT_ERROR(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): revents = %#08x.\n", fifoInfo->fifoName, fifoInfo->pollFD.revents ));
            }

            break;

        default:
            FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoWithTimeout(%s): poll returned %d\n", fifoInfo->fifoName, poll_result ));
            break;
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), readLength );
    return readLength;
}

ssize_t FSI_UA_CMN_WriteFifoString( FSI_UA_FifoInfo *fifoInfo, const char *string )
{
    size_t strLength = strlen(string);
    ssize_t writtenLength = 0;
    uint8_t sizeStr[2];

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_WriteFifoString" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_WriteFifoString: Writing '%s'...", string ));

    // Send to the FIFO the 16 bits string length and the string itself
    // (without the terminating '\0').
    FSI_UA_BufferWrite16( sizeStr, (uint16_t)strLength );
    writtenLength += FSI_UA_CMN_WriteFifo( fifoInfo, sizeStr, 2 );
    writtenLength += FSI_UA_CMN_WriteFifo( fifoInfo, (const uint8_t *)string, strLength );

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), writtenLength );
    return writtenLength;
}

ssize_t FSI_UA_CMN_ReadFifoStringWithTimeout( FSI_UA_FifoInfo *fifoInfo, char *buffer, ssize_t bufferSize, int32_t timeout )
{
    ssize_t readLength = -1;
    uint8_t sizeStr[2];
    int strLength;

    DIAG_DECLARE_FUNCTION( "FSI_UA_CMN_ReadFifoStringWithTimeout" );
    DIAG_LOG_FN_ENTRY( FSI_UA_GetDiagSegment() );

    // Read the string size.
    readLength += FSI_UA_CMN_ReadFifoWithTimeout( fifoInfo, sizeStr, 2, timeout );
    if (0 < readLength)
    {
        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoStringWithTimeout(): Read %d...", readLength));
        strLength = FSI_UA_BufferRead16( sizeStr );
        // Note: the following piece of code takes into account the terminating '\0',
        //       not transmitted through FIFO, but added before returning to the caller.
        if ( strLength+1 > bufferSize )
        {
            FSI_UA_PRINT_ERROR(( "FSI_UA_CMN_ReadFifoStringWithTimeout(): Error, read a string from FIFO %s longer than max authorized ! (Received: %d, max authorized: %d)\n", fifoInfo->fifoName, strLength+1, bufferSize ));
            strLength = bufferSize-1;
        }

        // Read the string itself and add the terminating '\0'.
        readLength += FSI_UA_CMN_ReadFifo( fifoInfo, (uint8_t *)buffer, strLength );
        buffer[strLength] = 0;

        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoStringWithTimeout: Read '%s'...", buffer ));
    }
    else
    {
        FSI_UA_PRINT_DEBUG(( "FSI_UA_CMN_ReadFifoStringWithTimeout(): No return..." ));
    }

    DIAG_LOG_FN_EXIT( FSI_UA_GetDiagSegment(), readLength );
    return readLength;
}
