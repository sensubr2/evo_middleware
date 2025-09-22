/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

\*****************************************************************************/
#ifndef _LLT_PDL_H_
#define _LLT_PDL_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#include "xtvtypes.h"
#include "harm_pdl.h"

void LLT_PDL_DELAY_45_SEC_1(void);
void LLT_PDL_DELAY_25_SEC_2(void);
void LLT_PDL_DELAY_45_SEC_3(void);
void LLT_PDL_DELAY_45_SEC_4(void);
void LLT_PDL_DELAY_70_SEC(void);

void LLT_PDL_STR_ASSET4_DL_START(void);
void LLT_PDL_ASSET4_APPEND(void);
void  LLT_PDL_TRAILOR_APPEND(void);
void	LLT_PDL_START_PB_Test13_2(void);
void LLT_PDL_STR_TRAILOR_START(void);

void LLT_PDL_TRAILOR_START_T14(void);
void LLT_PDL_TRAILOR_START_T15(void);
void LLT_PDL_TRAILOR_START_T16(void);

XSTATUS	LLT_PDL_START_PB_ASSET4(void);
void	LLT_PDL_START_PB_ASSET4_Test12(void);
void	LLT_PDL_START_PB_TRAILOR_Test13(void);
void LLT_PDL_STOP_PB(void);
void LLT_PDL_STOP_PB_Test12(void);
void LLT_PDL_TOC_TRAILOR(void);
void LLT_PDL_TOC_ASSET4(void);
void LLT_PDL_INDEX_TRAILOR(void);
void LLT_PDL_STR_TRAILOR(void);
void LLT_PDL_INDEX_ASSET4(void);
void LLT_PDL_STR_ASSET4(void);
void LLT_PDL_STR_ASSET4_60_SEC_DL(void);
void LLT_PDL_ASSET4_after_45_sec_RBT(void);
void	LLT_STR_PB_PDL_ASSET4(void);
void	LLT_STR_PB_PDL_TRAILOR(void);
XSTATUS LLT_PDL_STR_ASSET4_Part(void);
void LLT_PDL_LOOP_ASSET4_Part(void);

void LLT_PDL_LOOP3_ASSET4(void);
void    LLT_PDL_LOOP10_ASSET4(void);
void	LLT_PDL_PB_ASSET4_1000_1(void);
void	LLT_PDL_Rbt_Drg_PB_ASSET4_1(void);
void LLT_PDL_LOOP2_ASSET4(void);
void	LLT_PDL_PB_ASSET4_1000_2(void);

void LLT_PDL_STR_ASSET4_PB(void);
void LLT_PDL_START_PB_Test12_2(void);

void LLT_PDL_STOP_PB_Test12_2(void);
void LLT_PDL_STOP_PB_Test13(void);
void LLT_PDL_STOP_PB_Test13_2(void);
void	PB_FF_6_BW_2_FF_4(void);
void	PB_FF_6_BW_2_FF_4_TEST13(void);

void LLT_Reboot_Test12(void);
void LLT_Reboot_Test13(void);
XSTATUS	LLT_PDL_SRT_PB_TRAILOR(void);
XSTATUS LLT_PDL_TRAILOR_APPEND_NOT_TEST(void);
#ifdef __cplusplus
extern }
#endif /* __cplusplus */

#endif /* _LLT_PDL_H_ */

