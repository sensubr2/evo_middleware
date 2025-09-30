/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  History handler header file
*  File Name           :  history.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   michaelp  $$Date:   Jan 14 2005 09:42:58  $
*
******************************************************************************/

#ifndef _HISTORY_H
#define _HISTORY_H

/* functions in HISTORY.C */
extern void History_SaveCurrentPage(UBYTE *page, UBYTE *target);
extern BOOLEAN History_GoBack(void);
extern void History_ClearBuffer(void);
extern BOOLEAN History_FirstChange(UBYTE *target);
extern void History_Replace(void);

#endif /* _HISTORY_H */


