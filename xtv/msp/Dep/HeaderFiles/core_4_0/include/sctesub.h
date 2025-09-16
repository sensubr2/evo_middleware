/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  Subtitle
*  File Name           :  sctesub.h
*  Author              :  Akash R
*  Originated          :  30/04/12
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:   $$Date:     $
*
******************************************************************************/

#ifndef SCTESUB_INCLUDED
#define SCTESUB_INCLUDED

UBYTE* SCTE_GetData( void* msg );
void SCTE_FreeBuffer( void* msg );
STATUS CheckSCTESection(void* msg );

#endif

