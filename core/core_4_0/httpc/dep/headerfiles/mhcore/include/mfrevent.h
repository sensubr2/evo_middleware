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
*  Project Name        :
*  Task/Module Name    :  MEMFREE EVENTS
*  File Name           :  memfree.h
*  Author              :  M D Collyer
*  Originated          :  09/01/96 16:54:43
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   collyerm  $$Date:   17 Dec 1997 17:42:26  $
*
******************************************************************************/

#ifndef MFREVENT_INCLUDED
#define MFREVENT_INCLUDED

#define MFR_EV_OFFSET                       0x49000000UL

#define MFR_EV_FREE_BUFFER     		        (MFR_EV_OFFSET + 0x01)
typedef struct
{
    MEMORY_POOL *pool;
	TAG			buffer_tag;
} MFR_PL_FREE_BUFFER;

#endif
