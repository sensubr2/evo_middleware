/* ************************************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************************************
*
*  Task/Module Name    :  Animagik
*  File Name           :  axlogger.cpp
*  Description         :  It contains function to support XDebug and hyperterminal debug support in Animagik
*  Author              :  Isha Dave
*
***************************************************************************************************************/

#include "stdio.h"
#include "axtype.h"
#include <stdarg.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
//#include "apixdbg.h"
#include "axlogger.hpp"
#include "axdebugconfig.h"

extern "C"
{
	const char *GetAnimagikRcsId(void);
	STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
	void InteractiveSendRs232Info(UBYTE *debug_str);
    void PDdbg_msg(const char *msg, ...);
	STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb);
	STATUS APIDebug(UBYTE comp_id, char * file_name, char * func_name, ULONG line, ULONG flags, const char *format, ...);
}

AX_UINT8 AXLogger::animagicCompId;
AX_UINT8 AXLogger::debugModuleSeverity[MOD_MAX][CVR_MAX] = AX_DEBUG_MATRIX;
AX_UINT8 AXLogger::fileName[MAX_FILE_NAME_SIZE];
AX_UINT8 AXLogger::functionName[MAX_FUNC_NAME_SIZE];
AX_UINT8 AXLogger::printBuffer[MAX_DEBUG_MSG_SIZE];
AX_UINT32 AXLogger::lineNo;
AX_INT32 AXLogger::xDebugRegisterStatus;

/* Static function Declaration */

static UBYTE * trimFileName(const char* fileName);

/* Static function Defination */

/* Fuction to trim the path of the file name */
static UBYTE* trimFileName(const char* fileName)
{
    USHORT length = 0;
    UBYTE *dest = (UBYTE *)NULL;

    for (length = strlen(fileName); length > 0 ; length--)
    {
        if((fileName[length] == '\\')||(fileName[length] == '/'))
            break;
    }
    dest = (UBYTE *)(fileName + length + 1) ;
    return dest;
}

/* AXLogger - method defination */

/* Enable logs for different severities and module based on the configuration set */
void AXLogger::init()
{
    
    /*debugModuleSeverity is filled using the matrix*/

}

void AXLogger::registerWithXDebug()
{

/*********************************************************************
* Function: davinciDebug_RegisterWithXDebug
*
* Description:  Registers the Davinci component with XDebug module
*                   and component id will be assigned to f_animagicCompId variable.
*                   Other debug mechanism is used till the component is registered with XDebug
**********************************************************************/

    BOOLEAN debugEnable = TRUE;
    USHORT defaultSeverity = AX_DEFAULT_DEBUG;
    void *unitTest = NULL;

    this->xDebugRegisterStatus = APIRegisterCompXDebug("AX", &this->animagicCompId, 
                                                                debugEnable, defaultSeverity, 
                                                                GetAnimagikRcsId(), unitTest);

}

/* Updates filename,function name,line number of debug log */
void AXLogger::updateLogLocation(const char* filName, const char* funcName, AX_UINT32 linNo)
{
    UBYTE * tempFileName = (UBYTE *)NULL;
    tempFileName = trimFileName(filName);

    APIStrnCpy((UBYTE *)fileName, (const  UBYTE *)tempFileName, (USHORT)MAX_FILE_NAME_SIZE);
    APIStrnCpy((UBYTE *)functionName, (const UBYTE *)funcName, (USHORT)MAX_FUNC_NAME_SIZE);

    fileName[MAX_FILE_NAME_SIZE - 1] = 0; /* Null termination */
    functionName[MAX_FUNC_NAME_SIZE - 1] = 0; /* Null termination */

    lineNo = linNo;
}

/* Sends the log to XDebug or RS232 through core */
void AXLogger::sendOutput(AX_UINT8 severity, AX_UINT8 subComponent, const char *msg, ...)
{
    va_list argptr;

    if (debugModuleSeverity[subComponent][severity] == FALSE)
    {
        return;
    }
    va_start(argptr, msg);
    printBuffer[0] = '\0';
    vsprintf((char *)printBuffer, msg, argptr);
    va_end(argptr);

#ifdef ANIMAGIK_DEBUG_USE_PRINTF
    printf("AX3 %s %s #%d: %s\n", fileName, functionName, lineNo, printBuffer);
#else /*!ANIMAGIK_DEBUG_USE_PRINTF*/
    if (xDebugRegisterStatus != AX_OK)
    {
        APIDebug(animagicCompId, (char *)fileName, (char *)functionName, lineNo, severity, (const char *)printBuffer);
    }
    else
    {
#ifdef WIN32
        PDdbg_msg("AX3 %s %s #%d: %s\n", fileName, functionName, lineNo, printBuffer);
#else /*!WIN32*/
        printf("AX3 %s %s #%d: %s\n", fileName, functionName, lineNo, printBuffer);
#endif /*WIN32*/
    }
#endif /*ANIMAGIK_DEBUG_USE_PRINTF*/
}
