/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  QT Browser
*  File Name           :  qtbrowser.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef __QTBROWSER_H__
    #define __QTBROWSER_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _QTBROWSER_CREATE_PARAM
{
    ULONG priority;
    ULONG stack_size;
} QTBROWSER_CREATE_PARAM;

STATUS QTBrowser_Create(QTBROWSER_CREATE_PARAM *param);

STATUS QTBrowser_Start(UBYTE *lauchURL, ULONG appHandle);

STATUS QTBrowser_Stop(ULONG appHandle);

STATUS QTBrowser_Terminate(void);

STATUS QTBrowser_ShowApp(ULONG appHandle);

STATUS QTBrowser_HideApp(ULONG appHandle);

#ifdef __cplusplus
}
#endif

#endif /*!_QTBROWSER_H_*/
