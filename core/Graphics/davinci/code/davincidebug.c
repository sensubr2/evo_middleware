/* *****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Task/Module Name     :  Davinci
*  File Name                   :  davincidebug.c
*  Description                 :  It contains function to support XDebug in Graphics 
*  Author                        :  Shailesh Alva
*  Originated                   :  
*
********************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
*******************************************************************************/
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "davinciapi.h"
#include "davinci_debugconfig.h"
#include "davincidebug.h"
#include "ucos.h"

#ifdef DAVINCI_DEBUG_RUNTIME_SUPPORT
#include <sys/types.h>
#include <sys/stat.h>
#include "shim_debug.h"
#endif
#ifdef GRAPHICS_APP_PERFORMANCE_SYS_LOGS
#include <syslog.h>
#endif
/****************************MACROS*******************************************/
#define MAX_FILE_NAME_SIZE (256)
#define MAX_FUNC_NAME_SIZE (256)
#define MAX_DEBUG_MSG_SIZE (1024)
#define MAX_MOD_NAME_SIZE  (8)
#define DAVINCI_DEFAULT_DEBUG (XDBG_BIT_ID(CORE_SEVERITY_CRITICAL) | XDBG_BIT_ID(CORE_SEVERITY_WARNING) | XDBG_BIT_ID(CORE_SEVERITY_CAUTION) | XDBG_BIT_ID(CORE_SEVERITY_MILESTONE) | XDBG_BIT_ID(CORE_SEVERITY_HIGH_REPORT) | XDBG_BIT_ID(CORE_SEVERITY_LEVEL_API))
#define DAVINCI_DEBUG_CFG_FILE_PATH "/NDS/config/gfx.cfg"
#define DEFAULT_BUFFER_LENGTH 100
#define isNumeric(x) ((x >= '0' && x <= '9') ? TRUE : FALSE)
#define GFX_SPACE  ' '
#define GFX_COMMA ','
#define GFX_LOG_SEPERATOR  '-'


/*********************************STATIC  VARIABLES****************************/
static char f_fileName[MAX_FILE_NAME_SIZE] = {0};
static char f_functionName[MAX_FUNC_NAME_SIZE] = {0};
static ULONG f_lineNo = 0;
static char f_printBuffer[MAX_DEBUG_MSG_SIZE];
static LONG f_xDebugRegisterStatus = ERR_DAVINCI_FAILED;
static UBYTE f_davinciCompId = 0;
static UBYTE f_debugComponentSeverity[MOD_MAX][CVR_MAX] = DAVINCI_DEBUG_MATRIX; /* CHANGE THIS MATRIX TO FURTHER CONTROL THE LOGS */

static char * trimFileName(const char* fileName);
extern const char *GetMHCoreGraphicsInfrRcsId(void);
extern void InteractiveSendRs232Info(UBYTE *debug_str); /* Function in CORE low_spd.c */
extern void CoreDebug(const char *msg_str, ...);


/* trim the path of the file name */
static char* trimFileName(const char* fileName)
{
    USHORT length = 0;
    char *dest = NULL;

    for (length = strlen(fileName); length > 0 ; length--)
    {
        if((fileName[length] == '\\')||(fileName[length] == '/'))
            break;
    }
    dest = (char *)(fileName + length + 1) ;
    return dest;
}


#ifdef DAVINCI_DEBUG_RUNTIME_SUPPORT
/*******************************************************************************
 * Function:       getLogLevel()
 * Inputs:          str
 * Ouputs:         NONE
 * Returns:        TRUE or FALSE
 * Description:   Parse the buffer and calculate one loglevel
 ******************************************************************************/
static int getLogLevel (char **str)
{
    int number = 0;

    while (**str == GFX_SPACE)
    {   
        (*str)++;
    }

    while (isNumeric(**str))
    {
        number = number * 10 + (**str - '0');
        (*str)++;
    }
    
    while (**str == GFX_SPACE)
    {
        (*str)++;
    }

    return number;
}


/*******************************************************************************
 * Function:       parseDebugState()
 * Inputs:          buffer
 * Outputs:        NONE
 * Returns:        TRUE or FALSE
 * Description:   Parse the buffer to calculate the applicable log level
 ******************************************************************************/
static unsigned int parseDebugState(char *buf)
{
    char *indexOfEqualTo = NULL;
    char *ch_ptr = NULL;
    int idx = 0;
    unsigned short loglevel = 0;
    int start_no = -1;
    int end_no = -1;

    indexOfEqualTo = strchr(buf, '=');
    if (indexOfEqualTo)
    {
        ch_ptr = indexOfEqualTo + 1;
        while (*ch_ptr!= '\0' && *ch_ptr != '\n' && *ch_ptr != '\r' )
        {
            start_no = end_no = -1;

            start_no = getLogLevel(&ch_ptr);

            if (*ch_ptr == GFX_LOG_SEPERATOR)
            {
                ch_ptr++;
                end_no = getLogLevel(&ch_ptr);
            }
            else
            {
                end_no = start_no;
            }

            if (start_no >= 0 && start_no < CVR_MAX)
            {
                idx = start_no;
                do
                {
                    loglevel |= (1<< (idx));
                    idx++;
                }while (idx <=end_no);
                
            }

            /* check if more loglevels are clubbed i.e a comma is present */
            if (*ch_ptr == GFX_COMMA)
            {
                ch_ptr++;
            }
            else /* Check if the string is terminated or an invalid character is present */
            {
                break;
            }
        }
        if (*ch_ptr!= '\0' && *ch_ptr != '\n' && *ch_ptr != '\r' )
        {
            CoreDebug ("Invalid loglevel present in buffer %s, calculated loglevel : 0x%x\n",buf,loglevel);
        }
    }

    return loglevel;
}

/*******************************************************************************
 * Function:       readDebugConfig()
 * Inputs:         NONE
 * Outputs:       NONE
 * Returns:        SUCCESS/FAILURE
 * Description:   Read the debug.cfg file and set the debug variables  accordingly.
 ******************************************************************************/
static int readDebugConfig(void)
{
    FILE *fp = NULL;
    char buf[DEFAULT_BUFFER_LENGTH]="";
    int modIndex = -1;
    unsigned int loglevel = 0;
    short i = 0;
    unsigned int num = 0;
    char *indexOfEqualTo = NULL;
    char *ch_ptr = NULL;

   /* Open the debug configuration file */
    fp = fopen(DAVINCI_DEBUG_CFG_FILE_PATH, "r");
    if (!fp)
    {
        CoreDebug("Failed to open the file (%s). errno = %d \r\n",DAVINCI_DEBUG_CFG_FILE_PATH,errno);
        return NOT_OK;
    }

    memset(&f_debugComponentSeverity[0][0], 0, sizeof(f_debugComponentSeverity[0][0]) * MOD_MAX * CVR_MAX);
    
    while (fgets(buf, DEFAULT_BUFFER_LENGTH, fp))
    {
        /* Check if the line is a comment. If it is a comment simply return */
        if((*buf == '/') || (*buf == '#') || (*buf == '-')) 
        {
            CoreDebug("readDebugConfig: Line is a comment, do nothing. \n");
            continue;
        }
        
        else if( strstr(buf, "MOD") != NULL)
        {
            indexOfEqualTo = strchr(buf, '=');
            if (indexOfEqualTo)
            {
                ch_ptr = indexOfEqualTo + 1;
                modIndex = getLogLevel(&ch_ptr);
            }
            continue;
        }
        
        if( strstr(buf, "LOGLEVEL") != NULL)
        {
            loglevel = parseDebugState(buf);
            num = loglevel;      
        }
        
        if(modIndex >= 0 && modIndex < MOD_MAX)
        {
            loglevel = parseDebugState(buf);
            if(loglevel != 0)
            {
                loglevel = parseDebugState(buf);
                num = loglevel;          
                for(i = 0; num > 0; i++) 
                { 
                    if((num%2) == 1)
                    {
                        f_debugComponentSeverity[modIndex][i] = TRUE;
                    }    
                
                    num=num/2; 
                }
            }                     
        }
    }
  
    /* Close the file */
    fclose(fp);
    return OK;
}
#endif

/*******************************************************************************
* Function:     davinciDebug_RegisterWithXDebug                                
*                                                                   
* Description: Registers the Davinci component with XDebug module   and component id will be 
*                   assigned to f_davinciCompId variable. Other debug mechanism is used till the
*                   component is registered  with XDebug
*******************************************************************************/
void davinciDebug_RegisterWithXDebug(void)
{   
    BOOLEAN debugEnable = TRUE;
    USHORT defaultSeverity = DAVINCI_DEFAULT_DEBUG;
    void *unitTest = NULL;

    f_xDebugRegisterStatus = APIRegisterCompXDebug("DV3", &f_davinciCompId, 
          debugEnable, defaultSeverity, GetMHCoreGraphicsInfrRcsId(), unitTest);
}


/*******************************************************************************
* Function:     davinciDebug_logLocation                                
*                                                                   
* Description: Updates Filename,function name,line number of debug log. 
*******************************************************************************/
void davinciDebug_logLocation(const char* fileName, const char* funcName, ULONG lineNo)
{
    const char * tempFileName = NULL;
    tempFileName = trimFileName(fileName);
    
    strncpy(f_fileName, tempFileName, MAX_FILE_NAME_SIZE);
    strncpy(f_functionName, funcName, MAX_FUNC_NAME_SIZE);
    f_fileName[MAX_FILE_NAME_SIZE - 1] = 0; /* Null termination */
    f_functionName[MAX_FUNC_NAME_SIZE - 1] = 0; /* Null termination */
    f_lineNo = lineNo;      
}


/*******************************************************************************
* Function:      davinciDebug_output                                
* Description:  Sends the log to XDebug or RS232 through core. 
*******************************************************************************/
void davinciDebug_output(UBYTE severity, UBYTE subComponent, const char *msg, ...)
{
    va_list argptr;

    if (f_debugComponentSeverity[subComponent][severity] == FALSE)
    {
        return; 
    }

    va_start(argptr, msg);
    f_printBuffer[0] = '\0';
    vsprintf(f_printBuffer, msg, argptr);
    va_end(argptr);
    
#ifdef GRAPHICS_DEBUG_USE_PRINTF
    if(subComponent == MOD_PRF)
    {
        printf("DV3 ^%ld %26s %s L:%4ld T:%3d %s\n", OSTimeGet(), f_fileName, f_functionName, f_lineNo, OSGetTaskID(), f_printBuffer);
    }
    else
    {
        printf("DV3 %-16s#%4ld %-30s()%s\n", f_fileName, f_lineNo, f_functionName, f_printBuffer);
    }
#elif defined(GRAPHICS_APP_PERFORMANCE_SYS_LOGS)
    {
        syslog(LOG_DEBUG, "DV3 %-16s#%4ld %-30s()%s\n", f_fileName, f_lineNo, f_functionName, f_printBuffer);
    }
#else
    if (f_xDebugRegisterStatus == ERR_DAVINCI_OK)
    {
        APIDebug(f_davinciCompId ,f_fileName ,f_functionName ,f_lineNo ,severity ,(const char *)f_printBuffer);
    }
    else 
    {
#ifdef _WIN32
        CoreDebug("DV3 %s %s #%lu: %s\n", f_fileName, f_functionName, f_lineNo, f_printBuffer);
#else
        printf("DV3 %s %s #%lu: %s\n", f_fileName, f_functionName, f_lineNo, f_printBuffer);
#endif
    }
#endif
}

#ifdef DAVINCI_DEBUG_RUNTIME_SUPPORT
void davinciDebug_init(void)   
{
   SHIM_DBG_FILE_Monitor dbg_file_monitor = {NULL, NULL};
   
   dbg_file_monitor.callback = (SHIM_DBG_MonitorCB*)&davinciDebug_UpdateDebugConfigStatus;
   
   SHIM_RegisterDebugMonitor(&dbg_file_monitor);
}

/*******************************************************************************
 * Function:       davinciDebug_UpdateDebugConfigStatus()
 * Inputs:          NONE
 * Outputs:        NONE
 * Returns:        NONE
 * Description:   This API will read the gfx.cfg file and update the debug  variables.
 ******************************************************************************/
void davinciDebug_UpdateDebugConfigStatus(void)
{
    int    result;
    static time_t prevTime=0;
    struct stat fileStatus;

    result = stat(DAVINCI_DEBUG_CFG_FILE_PATH, &fileStatus);
    if (result == -1)
    {
        DBG((CVR_ERR, MOD_DAL, "Error reading the status of the file (%s). errno = %d ",DAVINCI_DEBUG_CFG_FILE_PATH,errno)); 
        return;  
    }
    
    if (fileStatus.st_mtime != prevTime)
    {
        DBG((CVR_WRN, MOD_DAL,"%s().Reading the updated graphics configuration from %s file ",__FUNCTION__,DAVINCI_DEBUG_CFG_FILE_PATH));
        readDebugConfig();
        prevTime = fileStatus.st_mtime;
    }
    return; 
}
#endif

#ifdef DAVINCI_ENABLE_CANVAS_VALIDATION
void davinciDebug_enableCanvasValidation(void)
{    
    f_debugComponentSeverity[MOD_DAL][CVR_ERR] = TRUE; 
}    
#endif

#if 0
void davinciDebug_lock(void) /* TODO: Implement this function if you see mixed logs, from RefreshTask as well as AppTask */
{
    /* you can probably use a debug semaphore */
}

void davinciDebug_unlock(void)
{
}
#endif

void davinciDebug_printUnicodeString(USHORT *string)
{
    USHORT *tempString = string;
    int i = 0;
    for(i = 0 ; tempString[i] != '\0' ; i++)
    {
        DBG((CVR_FRQ, MOD_FON,"%c 0x%0X", tempString[i], tempString[i]));
    }
}

