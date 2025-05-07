/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Xdebug interface for application
*  File Name           :    apixdbg.h
*  Author              :
*  Creation Date       :    17/10/08
*
*  Description         :    This header file contains severity levels and
*                           functions prototypes
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>

#include "type.h"
#include "stdbool.h"

#include "ucos.h"

#include "apitype.h"
#include "apixdbg.h"
#include "sm_trace.h"

#define CORE_LOG_BUFFER_LENGTH  ( 456 )
#define CORE_LOG_HEADER_LENGTH  (180)	/*CQ 01284480*/

/*****************************************************************************
*
*  Function Name : APIRegisterCompXDebug
*
*****************************************************************************/
/*!
* \brief              This is an interface API to register the components with
*                     XDEBUG module for logging the debugs into HDD.
*
* \param[in]          comp_name         Name of the component to be registered
* \param[out]         comp_id           Component ID(returned by XDEBUG module
*                                       after registration)
* \param[in]          enabled           The XDEBUG status of the  component
* \param[in]          default_levels    The default severity level
* \param[in]          version_string    Reserved for future use
* \param[in]          unit_test_cb      Reserved for future use
* \todo               version_string and unit_test_cb
*
* \return             STATUS            OK - if component_id and component_name
*                                                                  are not NULL
*                                       INVALID_PARAMETER - if component_id and
*                                                           component_name NULL
* \sa                   xdbg_if_severity_levels
*
******************************************************************************/

STATUS APIRegisterCompXDebug(const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
    return ( OK );
}

/*****************************************************************************
*
*  Function Name : APISnPrintf
*
*****************************************************************************/
/*!
* \brief           This API is used to copy a formatted string to an allocated
*                  buffer of specified length. It takes the input format string
*                  and argument list, converts them into a single string and
*                  then copies it into the input buffer.The API returns the
*                  length of the formatted string actually copied to the buffer.
*                  If the converted string size is greater than the buffer size
*                  then the return value is the length that would have been
*                  copied if the buffer was sufficiently large.
*
* \param[in]       buffer           text to be copied
* \param[in]       max_len          max length of the buffer
* \param[in]       format, ...      variable number of arguments
*
* \return          number of characters copied to the buffer
*
******************************************************************************/

LONG APISnPrintf(char *buffer, size_t max_len, const char *format, ...)
{
    return ( OK );
}

/*****************************************************************************
*
*  Function Name : APIVsnPrintf
*
*****************************************************************************/
/*!
* \brief           This API is used to copy a formatted string to an allocated
*                  buffer of specified length. It takes the input format string
*                  and argument list, converts them into a single string and
*                  then copies it into the input buffer.The API returns the
*                  length of the formatted string actually copied to the buffer.
*                  If the converted string size is greater than the buffer size
*                  then the return value is the length that would have been
*                  copied if the buffer was sufficiently large.
*
* \param[in]          buffer           text to be copied
* \param[in]          max_len          max length of the buffer
* \param[in]          format           format string and specifiers
*                     args             address of va_list of arguments
*
* \return             number of characters copied to the buffer
*
******************************************************************************/

LONG APIVsnPrintf(char *buffer, size_t max_len, const char *format, var_list args)
{
    return ( OK );
}

/*****************************************************************************
*
*  Function Name : APIDebug
*
*****************************************************************************/
/*!
* \brief              This API takes the debug information from application
*                     and logs the same onto RS232 or HDD.
*
* \param[in]          comp_id           The ID of the component which gives
*                                       the log
* \param[in]          file_name         Name of the file from where log is
*                                       captured
* \param[in]          func_name         Name of the function from where log
*                                       is captured
* \param[in]          line              Line number of the debug statement
* \param[in]          flags             Flag specifies the severity level and
*                                       the format info. Refer the Action
*                                       below for more info.
* \param[in]          format, …         Debug information.
*
* \return             STATUS            OK - if component_id valid
*                                       INVALID_PARAMETER - If comp_id is INVALID_COMP_ID
* \sa                   xdbg_if_severity_levels and xdbg_if_defines
*
******************************************************************************/

STATUS APIDebug(UBYTE comp_id, char * file_name, char * func_name, ULONG line, ULONG flags, const char *msg, ...)
{
    STATUS status = OK;
    va_list argptr;
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = { 0 };
    UBYTE err;
    char * fname;
    USHORT header_length = 0;

    /* If require protect this API */

    fname = file_name;

    if ( NULL != file_name )
    {
        fname = strrchr(file_name,'/');
        if( NULL == fname )
        {
            fname = file_name;
        }
    }

    header_length = Coresnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, "NDS:^ <M: %s L: %ld>", fname, line );

    /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH,
    * truncate it. Add a SPACE at the end */

    if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
    {
        header_length = CORE_LOG_HEADER_LENGTH - 1;
    }

    log_buffer[header_length] = ' ';

    header_length += 1;

    va_start(argptr, msg);

    (void)Corevsnprintf(log_buffer + header_length, (CORE_LOG_BUFFER_LENGTH - header_length) , msg, argptr );

    va_end(argptr);
#if BUILD_TEST_APPLICATION
    printf( "\n%s", log_buffer );
#else
        SM_TRACE_NOTIFY( TRMOD_USR15,"\n%s", log_buffer );
#endif
    return status;
}


void MHC_DumpDB( unsigned char *filename )
{
    FILE *fp;
    int ch='\n',count = 0,size;

    fp = fopen(filename,"rb");

#if BUILD_TEST_APPLICATION
    printf("\nfile_open_file:%s",filename);
#else
   SM_TRACE_ERROR( TRMOD_USR15,"\nfile_open_file:%s",filename);
#endif

    if ( NULL == fp )
    {
#if BUILD_TEST_APPLICATION
        printf("\nfile_open_fail:%s",filename);
#else
        SM_TRACE_ERROR( TRMOD_USR15,"\nfile_open_fail:%s",filename);
#endif
    }

    fseek(fp,0x00,SEEK_END);
    size = ftell(fp);
    fseek(fp,0x00,SEEK_SET);

#if BUILD_TEST_APPLICATION
    printf("\nfile_size:%d",size);
    printf("{");
#else
    SM_TRACE_ERROR( TRMOD_USR15,"\nfile_size:%d",size);
    SM_TRACE_ERROR( TRMOD_USR15,"{");
#endif
    while ( size > 0 )
    {
        ch = fgetc(fp);
        if (!( count % 50 ))
        {

#if BUILD_TEST_APPLICATION
            printf("\n");
#else
            SM_TRACE_ERROR( TRMOD_USR15,"\n");
#endif
            count = 0;
        }

#if BUILD_TEST_APPLICATION
        printf("0x%0X,",ch);
#else
        SM_TRACE_ERROR( TRMOD_USR15,"0x%0X,",ch);
#endif
        count++;
        size--;
    }
#if BUILD_TEST_APPLICATION
    printf("}");
#else
    SM_TRACE_ERROR( TRMOD_USR15,"}");
#endif
    fclose(fp);
}

