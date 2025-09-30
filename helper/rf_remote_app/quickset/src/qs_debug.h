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
*  File Name           :  qs_debug.h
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

#ifndef QS_DEBUG_H_
#define QS_DEBUG_H_
#ifdef __cplusplus
extern "C"{
#endif

#ifdef ENABLE_QS_DEBUG
#define QS_DBG_INFO(param, ...) QS_PrintInfoDebug(__FILE__, __FUNCTION__, __LINE__, param, ##__VA_ARGS__)
#define QS_DBG_MILESTONE(param, ...) QS_PrintMilestoneDebug(__FILE__, __FUNCTION__, __LINE__, param, ##__VA_ARGS__)
#define QS_DBG_ENTRY_EXIT(param) QS_PrintVerboseDebug(__FILE__, __FUNCTION__, __LINE__, param)
#define QS_DBG_ERROR(msg, error) QS_PrintErrorDebug(__FILE__, __FUNCTION__, __LINE__, msg, error)
#else
#define QS_DBG_INFO(param, ...)
#define QS_DBG_MILESTONE(param, ...)
#define QS_DBG_ENTRY_EXIT(param)
#define QS_DBG_ERROR(msg, error)
#endif /* ENABLE_QS_DEBUG */

typedef enum _QS_LOG_LEVEL{
    QS_LOG_LEVEL_VERBOSE = 0,
    QS_LOG_LEVEL_INFO = 1,
    QS_LOG_LEVEL_MILESTONE = 2,
    QS_LOG_LEVEL_ERROR = 3
}QS_LOG_LEVEL;

/*****************************************************************************
* Function Name :   QS_PrintInfoDebug
* Description   :   Function to print the debug info
* Parameters    :   QS_INT8 *fileName - Name of the file
*                   QS_INT8 *funcName - Name of the function
*                   QS_INT32 lineNo - Line no
*                   QS_INT8 *msg - Variable argument
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QS_PrintInfoDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *msg, ...);

/*****************************************************************************
* Function Name :   QS_PrintMilestoneDebug
* Description   :   Function to print the milestone info
* Parameters    :   QS_INT8 *fileName - Name of the file
*                   QS_INT8 *funcName - Name of the function
*                   QS_INT32 lineNo - Line no
*                   QS_INT8 *msg - Variable argument
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QS_PrintMilestoneDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *msg, ...);

/*****************************************************************************
* Function Name :   QS_PrintVerboseDebug
* Description   :   Function to print the verbose info, such as entry and exit logs
* Parameters    :   QS_INT8 *fileName - Name of the file
*                   QS_INT8 *funcName - Name of the function
*                   QS_INT32 lineNo - Line no
*                   QS_INT8 *msg - msg
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QS_PrintVerboseDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *message);

/*****************************************************************************
* Function Name :   QS_PrintErrorDebug
* Description   :   Function to print the error info
* Parameters    :   QS_INT8 *fileName - Name of the file
*                   QS_INT8 *funcName - Name of the function
*                   QS_INT32 lineNo - Line no
*                   QS_INT8 *msg - msg
*                   QS_INT32 error - Error no
* Changes       :
* Returns       :   Nothing
*****************************************************************************/
void QS_PrintErrorDebug(_in_ const QS_INT8 *fileName, _in_ const QS_INT8 *funcName, _in_ QS_INT32 lineNo, _in_ const QS_INT8 *message, _in_ QS_INT32 error);

#ifdef __cplusplus
}
#endif

#endif /* !QS_DEBUG_H_ */

