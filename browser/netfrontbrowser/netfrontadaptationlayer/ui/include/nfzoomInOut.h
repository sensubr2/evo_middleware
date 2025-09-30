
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
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Zoom -In/Out
*  File Name           :  nfzoomInOut.h
*  Author              :  vinodm
*
*  Description         :
*
******************************************************************************
*
*
*
******************************************************************************/



#ifndef _NETFRONT_ZOOM_IN_OUT_H_
#define _NETFRONT_ZOOM_IN_OUT_H_

#ifdef ENABLE_CONTEXTUAL_ZOOM

BOOLEAN GetBrowserZoomEnable(void);
STATUS  ShowZoomInOutImage(ZOOM_TYPE zType);
STATUS  ZoomInOutKeyHandler(ULONG event, void *payload);

/*******************************************************************************
* Function Name :   NFZOOMINOUT_Finalize
* Description   :   finalise the zoom mode
*
* Parameters    :   None
*
* Returns       :   STATUS
*                    OK : finalise successfully
*                    STATUS_DEFER_DEFAULT: otherwise.
*******************************************************************************/
STATUS	NFZOOMINOUT_Finalize(void);

void    ContextualZoomScrollPane(void);
void    PanelZoomLoadSetPercentage(slim_int percentage);
void    PanelZoomSetShowIcon(BOOLEAN showIcon);

#endif /*end of ENABLE_CONTEXTUAL_ZOOM*/

#endif /*end of _NETFRONT_ZOOM_IN_OUT_H_*/

