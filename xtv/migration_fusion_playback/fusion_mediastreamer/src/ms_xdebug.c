#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "ms_xdebug.h"
#include "ms_port_posix.h"
#include "config_mgr.h"
#include "ms.h" /* for MS_STATUS */
#include "ms_utils.hpp"

#define MAX_LOG_LINE_LENGTH     512

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_XDEBUG_FILE_ID, "MS_XDEBUG");

static XBOOL IsAbortEnabled = XTRUE;
static XBOOL ShouldAssertOnOverflow = XTRUE;

PUBFUNC MS_STATUS MS_XDEBUG_Init()
{
    XDEBUG_DEFINE_FUNC_INFO("MS_XDEBUG_Init");
    MS_STATUS ms_status;
    ms_status = CONFIG_MGR_GetValueBool(
	"IsAbortEnabled",
	&IsAbortEnabled);
    MS_ASSERT(ms_status == MS_STATUS_OK);


    XDEBUG_TRACE1_1("IsAbortEnabled=%s", XBOOL_TO_STRING(IsAbortEnabled));

    ms_status = CONFIG_MGR_GetValueBool(
	"ShouldAssertOnOverflow",
	&ShouldAssertOnOverflow);

    MS_ASSERT(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("ShouldAssertOnOverflow=%s", XBOOL_TO_STRING(ShouldAssertOnOverflow));

    return MS_STATUS_OK;
}

PUBFUNC XBOOL MS_XDEBUG_IsAbortEnabled(void)
{
    return IsAbortEnabled;
}

PUBFUNC const char *StaticGetAssociationString(void)
{
    return "< no-ctx >";
}

PUBFUNC const char *GetAssociationString(void)
{
    return "< no-ctx >";
}

PUBFUNC XBOOL MS_XDEBUG_IsAbortStatus(_in_ MS_STATUS ms_status)
{
    XBOOL return_val = XTRUE ;
    switch(ms_status)
    {
	case MS_STATUS_DEMUX_OUTPUT_OVERFLOW:	
	    return_val = ShouldAssertOnOverflow ;
	    break;
	case MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
	case MS_STATUS_NETWORK_IP_USER_ABORT:
	case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
	case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
	case MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
	case MS_STATUS_NETWORK_IP_ERR_NO_DATA:
	case MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
	case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
	case MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
	case MS_STATUS_NETWORK_IP_ERR_INTERNAL:
	case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
	case MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
	case MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
	case MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
	case MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
	case MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
	case MS_STATUS_REMUX_RESET:
	case MS_STATUS_AVCU_IO_ERROR:
	case MS_STATUS_MDI_ERROR:
	case MS_STATUS_RASP_OVERFLOW:
	case MS_STATUS_STREAM_BUFFER_THRESHOLD_CROSSED:
	    return_val= XFALSE;
	    break;
	default:
	    return_val = XTRUE;
	    break;
    }
    return return_val ;
}

#ifdef PC_COMPILATION
/*****************************************************************************/
void MS_PC_LOG_PRINT_FUNC(char *a_LogLevel, uint32_t a_Line, char *a_File, char *a_Function, char *a_LogFormat, ...)
{
	va_list vaList;
        struct timeval l_Tv; 
        unsigned int l_ThreadId;
        char l_LogBuffer[MAX_LOG_LINE_LENGTH];
        
        memset(l_LogBuffer,0,MAX_LOG_LINE_LENGTH);
        l_Tv.tv_sec = 0;
        l_Tv.tv_usec = 0;
        
        l_ThreadId = MS_PORT_GetThreadID();
        gettimeofday(&l_Tv,NULL); 
        
        (void)snprintf(l_LogBuffer, MAX_LOG_LINE_LENGTH, "%d.%d thread ID = %u  %s Line:%u File:%s Function:%s ", (int)l_Tv.tv_sec, (int)l_Tv.tv_usec, l_ThreadId, a_LogLevel,a_Line,a_File ,a_Function );         
	/* get format string */
	va_start(vaList, a_LogFormat);
	/* p_UiFmtBuffer = (char*)va_arg(vaList, uint32_t); */
        /* (void)vsnprintf(&l_LogBuffer[strlen(l_LogBuffer)], MAX_LOG_LINE_LENGTH-strlen(l_LogBuffer), p_UiFmtBuffer, vaList); */
        (void)vsnprintf(&l_LogBuffer[strlen(l_LogBuffer)], MAX_LOG_LINE_LENGTH-strlen(l_LogBuffer), a_LogFormat, vaList);        
	va_end(vaList);
        
        (void)snprintf(&l_LogBuffer[strlen(l_LogBuffer)], MAX_LOG_LINE_LENGTH-strlen(l_LogBuffer),"\n");
        
	/* and print log */
	printf(l_LogBuffer);
} 
#endif
