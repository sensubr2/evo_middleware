/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :     Core 3.0
*  Task/Module Name    :     GUI
*  File Name           :
*  Author              :     R Barnes
*  Originated          :
*
*  Description         :     Heap function prototypes used by GUI functions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   BARNESR  $$Date:   Apr 25 2003 10:37:10  $
*
******************************************************************************/

#ifndef GUIHEAP_H_INCLUDED
#define GUIHEAP_H_INCLUDED

void *GUIMalloc(size_t size);
void *GUIRealloc(void *ptr, size_t size);
void GUIFree(void *ptr);
size_t GUIMemsize(void *ptr);


#endif

