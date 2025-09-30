/*****************************************************************************
*  Copyright (c) 2000 - 2004 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : HTML Engine
*  Task/Module Name : Graphic object header
*  File Name        : graphobj.h
*  Author           : Will Gibson
*  Creation Date    : 05/08/2004
*
*  Description      : Handles the display and removal of graphic objects for
*                     the purpose of supporting subtitles and overt
*                     fingerprinting.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   avinashp  $$Date:   Oct 26 2006 18:27:32  $
*
******************************************************************************/

#ifndef _GRAPHOBJ_H
#define _GRAPHOBJ_H

extern STATUS InitGraphicObjects(void);
extern STATUS CleanupGraphicObjects(void);
extern STATUS EnableGraphicObjects(GRAPHIC_OBJ_TYPE type, BOOLEAN bEnable);
extern STATUS DisplayGraphicObject(TAG tag, GRAPHIC_OBJ_TYPE type);
extern STATUS RemoveGraphicObject(TAG tag);
extern STATUS SetFingerPrintUserXY(USHORT u16UserSpecifiedX, USHORT u16UserSpecifiedY);

#endif /* _GRAPHOBJ_H */
