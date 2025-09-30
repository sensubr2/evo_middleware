/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  Quickset
*  File Name           :  qs_debug.c
*  Author              :  Uvaraja Pandian
*
*  Description         :  Quickset debug related functionalities.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

/*Standard header files*/
#include <stdio.h>
#include <stdarg.h>

/*global includes*/
#include "qs_type.h"
#include "qs.h"

/*module internal includes*/
#include "qs_debug.h"

/*Local defines*/
#define QS_DEBUG_BUFFER_SIZE 256
#define QS_MODULE_PREFIX_INFO "QS:"

/*Static global variables*/
static QS_INT8 * f_logLevelStr[] = {"VERBOSE", "INFO", "MILE", "ERR" };

/*private methods declaration*/
static void printLog(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ QS_LOG_LEVEL severity, _in_ const QS_INT8 *msg);

/*private methods definition*/
static void printLog(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ QS_LOG_LEVEL severity, _in_ const QS_INT8 *msg)
{
    printf("%s %s %d> <%s> [%s] %s\n", QS_MODULE_PREFIX_INFO, fileName, lineNo, funcName, f_logLevelStr[severity], msg);
}

/*public methods declaration*/
void QS_PrintInfoDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *msg, ...)
{
    QS_INT8 printBuffer[QS_DEBUG_BUFFER_SIZE];
    va_list argptr;

    /* Time stamp */
    /*TODO: Need to add the timestamp*/

    /* Error message */
    va_start(argptr, msg);
    printBuffer[0] = '\0';
    vsprintf(printBuffer, msg, argptr);
    va_end(argptr);

    /* Print data */
    printLog(fileName, funcName, lineNo, QS_LOG_LEVEL_INFO, printBuffer);
}

void QS_PrintMilestoneDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *msg, ...)
{
    QS_INT8 printBuffer[QS_DEBUG_BUFFER_SIZE];
    va_list argptr;

    /* Time stamp */
    /*TODO: Need to add the timestamp*/

    /* Error message */
    va_start(argptr, msg);
    printBuffer[0] = '\0';
    vsprintf(printBuffer, msg, argptr);
    va_end(argptr);

    /* Print data */
    printLog(fileName, funcName, lineNo, QS_LOG_LEVEL_MILESTONE, printBuffer);
}

void QS_PrintVerboseDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *message)
{
    printLog(fileName, funcName, lineNo, QS_LOG_LEVEL_VERBOSE, message);
}

void QS_PrintErrorDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *message, _in_ QS_INT32 error)
{
    QS_INT8 printBuffer[QS_DEBUG_BUFFER_SIZE];
    QS_LOG_LEVEL severity = QS_LOG_LEVEL_ERROR;

    if(message != NULL)
    {
        snprintf(printBuffer, QS_DEBUG_BUFFER_SIZE, "%s <%d>",
                                message, (int)error);
        if (error == 0)
        {
            severity = QS_LOG_LEVEL_INFO;
        }
        printLog(fileName, funcName, lineNo, severity, printBuffer);
    }
}

