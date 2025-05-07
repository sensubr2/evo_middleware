/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX Task
*  File Name           : gfx_sp.h
*  Author              : B. Ross
*  Originated          :
*
*  Description         : Contains prototypes for gfx_sp.c
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   MOOREI  $$Date:   Dec 03 2002 12:16:34  $
*
******************************************************************************/

#ifndef _GFX_SP_H_INCLUDED
#define _GFX_SP_H_INCLUDED

extern STATUS GFXSPConvertHDItoAPIStatus(HDI_STATUS hdi_state, BOOLEAN param_error);
extern BOOLEAN stillPlaneEnabled(void);
extern void CheckHDIStillPlaneSupport(void);

#endif /* _GFX_SP_H_INCLUDED */
