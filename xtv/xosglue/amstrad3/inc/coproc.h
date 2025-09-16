#ifndef _coproc_h_
#define _coproc_h_
/****************************************************************
*
* FILENAME 	
*	coproc.h
*
* PURPOSE 
*	Exports from coproc.mip
*
* AUTHOR 
*	James Dowdells
*
* DATE 
*	08 Nov 2000
*
* HISTORY 
*	08 Nov 2000 Initial Revision: Gerald Weatherup
*
*****************************************************************
*
* Copyright 2001 NEC Electronics (UK) Ltd. 
*
* This file is the property of NEC Electronics (UK) Ltd. The 
* unauthorised use, copy and transfer of all or any part of this file
* is forbidden.
*
****************************************************************/

/****************************************************************/
/*			EXPORTED TYPES				*/
/****************************************************************/
#if MMAC_RTOS_INTENT
	#include "mmac_vp.h"
#else
extern UI32 Get_SP(void);
extern UI32 Get_PIC(void);
extern UI32 Get_PID(void);
extern UI32 Get_C0_SR(void);
extern void Set_C0_SR(UI32);
extern UI32 Get_C0_Config(void);
extern void Set_C0_Config(UI32);
extern UI32 Get_C0_Cause(void);
extern void Set_C0_Cause(UI32);
extern UI32 Get_C0_BadVAddr(void);
extern UI32 Get_C0_ErrorEPC(void);
extern void Set_C0_ErrorEPC(UI32);
extern UI32 Get_C0_Except_PC(void);
extern void Set_C0_Except_PC(UI32);
extern UI32 Get_C0_Random(void);
extern UI32 Get_Count(void);
extern void Set_C0_Count(UI32);
extern void SetTimerCompare(UI32);
#ifdef AMSTRAD_FULL_COMPRESSED_EPG
extern void BranchToImageEntry(void *pData, void *pEntry);
#endif
#endif

#endif
