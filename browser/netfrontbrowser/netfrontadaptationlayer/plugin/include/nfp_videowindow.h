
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
*  Task/Module Name    :  videoWindow
*  File Name           :  nfp_videowindow.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFP_VIDEOWINDOW_H_
#define NFP_VIDEOWINDOW_H_

void VideoWindow_RestoreState(void);

/*****************************************************************************
*
* Function Name :   VideoWindow_IsUsed
* Description   :   In overlay scenario both EPG & HTML Application is using video plane, to maintain the state we need to
*                   know if HTML Application has used VOD application.
* Parameters    :   void
* Changes       :
* Returns       :   BOOLEAN
*                    TRUE : if application has used video window
*                    FALSE: otherwise
*
*****************************************************************************/
 BOOLEAN VideoWindow_IsUsed(void);

/*****************************************************************************
*
* Function Name :   VideoWindow_ClearAllState
* Description   :   clear state machine of video window
* Parameters    :   void
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void VideoWindow_ClearAllState(void);

#endif /*!NFP_VIDEOWINDOW_H_*/
