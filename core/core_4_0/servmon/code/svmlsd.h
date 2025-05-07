/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 1.5
*  Task/Module Name    : SERVICE MONITOR 
*  File Name           : svmlsd.h
*  Author              : John Wood 
*  Originated          : 19/11/96 16:49:58
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   DUPLOCKP  $$Date:   13 Apr 1999 13:22:30  $
*
******************************************************************************/

#ifndef SVMLSD_HEADER
#define SVMLSD_HEADER

STATUS ActionNewLspDataStatus(void *payload);
void InitSVMLowSpdModule(void);
MODULE* GetSVMLowSpdModule (UBYTE module_indx);

#endif


