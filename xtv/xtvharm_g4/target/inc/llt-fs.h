/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

\*****************************************************************************/
#ifndef _LLT_FS_H_
#define _LLT_FS_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#include "xtvtypes.h"
void LLT_FS_XTVFS_Format(void);
void LLT_FS_XTVFS_SetPartLbl(void);
void LLT_FS_XTVFS_CheckFileSystem(void);
void LLT_FS_API42_OpWrRe(void);
void LLT_FS_API42_OpnWrSkRdRe(void);
void LLT_FS_API42_GetMax(void);
void LLT_FS_API42_SetSize(void);
void LLT_FS_API42_GetSize(void);
void LLT_FS_API42_Truncate(void);
void LLT_FS_API42_stat(void);
void LLT_FS_API42_MkDirRmDir(void);
void LLT_FS_API42_GFirstGDone(void);
void LLT_FS_API42_Enumerate(void);
void LLT_FS_Save_ROOT_DIR(void);
void LLT_FS_Read_ROOT_DIR(void);
void LLT_FS_Fill_5_MB(void);
void LLT_FS_XTVFS_GetPartLbl(void);
void LLT_FS_Fill_1000(void);
void LLT_FS_Remove_1000(void);
void LLT_Fill_1000_Files(void);
void LLT_Remove_1000_Files(void);
void LLT_FS_Read_ROOT_DIR1(void);
void LLT_SetResu_Rd_Rt_D(void);
void LLT_Read_5_MB(void);
void LLT_Write_5MB_Read_2KB(void);
void LLT_Write_5MB_Read_05KB(void);
void LLT_Write_5MB_Read_4KB(void);
XTVFSSTATUS writeToDevice_X_Times(char *filenameTemp,int times,int delay,int size);
void InvestigateFileName(char *filenameTemp,int *delay,int *size,int *times);

#ifdef __cplusplus
extern }
#endif /* __cplusplus */

#endif /* _LLT_FS_H_ */

