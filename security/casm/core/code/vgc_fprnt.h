/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic DRM Interface
*  Task/Module Name    :    VG-Session support module
*  File Name                  :    vg_request.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the CASM configuration
*                                  :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VGC_FPRNT_H
#define VGC_FPRNT_H

void VGCFPRNT_Init(void);
void VGCFPRNT_Term(void);
void VGCFPRNT_DestroySession(ULONG xconn);
void VGCFPRNT_HandleOFPFromVGC(void *payload);
void VGCFPRNT_HandleOFPFromCore(void *payload);
STATUS VGCFPRNT_CreateOvetFingerPrint(UBYTE ofp_source, VG_SESSION_TYPE sessionType, ULONG vg_session_handle, ULONG* vgc_overt_fp_obj_handle);
STATUS VGCFPRNT_DestroyOvetFingerPrint(ULONG vg_session_handle, ULONG vgc_overt_fp_obj_handle);
#if defined(CIVOL_WATER_MARKING_DYNAMIC_USED)
STATUS VGSS_SetNGWatermarkingID (TAG xconnection, UBYTE ng_watermark_id);
#endif /* CIVOL_WATER_MARKING_DYNAMIC_USED */
int ActionEnableOvertFP(void *payload);

#endif /*VGC_FPRNT_H*/

