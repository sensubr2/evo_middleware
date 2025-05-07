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
*  File Name           :  sctesub_int.h
*  Author              :  Akash R
*  Originated          :  30/04/12
*  Description         :  

******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/

#ifndef SCTESUB_INT_INCLUDED
#define SCTESUB_INT_INCLUDED


STATUS SCTE_DISP_CreateRegion( USHORT x, USHORT y, 
                               USHORT width, USHORT height, 
                               OSDYUVCOLOUR* palette, AREA_TAG *area_tag );
void SCTE_BUFF_Reset_Init( void );
UBYTE* SCTE_BUFF_GetWritePointer( ULONG reqd_size );
void SCTE_BUFF_UpdateAfterAllocate( ULONG allocated_size );
void SCTE_MSG_ParseMessage( void );
void SCTE_GFX_DisplayMessage( void );
void SCTE_GFX_RemoveMessage( void );
void SCTE_SUB_ServiceChange( void* payload );
void SCTE_SEC_SecArrived(void* payload );
void SCTE_BUFF_ResetWritePtr( ULONG size );
UBYTE* SCTE_MSG_GetReadPtr( void );
void SCTE_BUFF_UpdateReadPtr( ULONG size );
BOOLEAN SCTE_BUFF_IsDataAvailable( void );
void SCTE_BUFF_PurgeAll( UBYTE* curr_msg_ptr, ULONG curr_msg_size );
void SCTE_GFX_GetCurrWidthHeight(USHORT *width, USHORT *height );
void SCTE_BUFF_UpdateWritePtr( ULONG allocated_size );

void dump_scte_size_pointer_stats( int line_no, char* file_name );

#endif

