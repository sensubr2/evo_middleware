/*****************************************************************************
*  Copyright (c) 2000 - 2006 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : iEngine
*  Task/Module Name : GFX header
*  File Name        : gfx.h
*  Author           : Will Gibson
*  Creation Date    : 31/07/2006
*
*  Description      : Internal (non-API) GFX interfaces for use by legacy Core
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   rguru  $$Date:   Nov 22 2006 14:09:16  $
*
******************************************************************************/

#ifndef GFX_H
#define GFX_H

/*****************************************************************************
*
* Function Name : GFX_SetPillarLetterBoxBars
* Description   : Sets whether the pillar/letter box bars should be shown
*
* Arguments     : IN: b_set - Flag that indicates whether the bars should be
*                             shown. Set to TRUE to show or FALSE to hide.
* Modifies      : 
* Returns       : OK always
*
*****************************************************************************/
STATUS GFX_SetPillarLetterBoxBars(BOOLEAN b_set);
BOOLEAN GFX_IsVideoOutputWindowEnabled(void);

#endif /* GFX_H */
