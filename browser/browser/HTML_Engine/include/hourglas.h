/*****************************************************************************
*  Copyright (c) 1997-2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Browser hour glass header file
*  File Name           :  hourglas.h
*  Author              :  James Wilson
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   wilsonj  $$Date:   Apr 17 2003 14:59:00  $
*
******************************************************************************/

#ifndef _HOURGLAS_H
#define _HOURGLAS_H

extern STATUS LoadHourGlass(FRAME *frame, UBYTE *src);
extern STATUS SetDownloadedHourGlass(FRAME *frame, CONTENT_OBJ *hourglass_obj);

#endif /* _HOURGLAS_H */
