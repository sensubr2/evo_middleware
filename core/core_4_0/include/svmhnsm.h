/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  VG Session Support
*  File Name           :  svmdrm.h
*  Author              :  Ramesh Arsam
*  Originated          :  3-4-13
*
*  Description         :  DRM related stuff.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
******************************************************************************/

#ifndef SVMHNSM_H
#define SVMHNSM_H

STATUS SVM_SetPMTData(ULONG xconnection, MEMORY_TAG pmt_mem_tag);

STATUS SVM_CopyIntoCMMMemory(UBYTE* data, ULONG data_size, MEMORY_TAG* mem_tag);

void SVM_FreeCMMMemory(MEMORY_TAG* mem_tag);

STATUS SVM_SetLicenseData(ULONG xconnection,
                            MEMORY_TAG license_id_tag,
                            MEMORY_TAG license_blob_tag,
                            ULONG license_id_size,
                            ULONG license_blob_size);

STATUS SVM_SetCADRMStatus(ULONG xconnection, HNSM_CADRM_STATUS *ca_drm_status);

STATUS ActionStreamFromVerticalDeviceDRMLicenseData(void *payload);
STATUS ActionCADRMFingerPrintFromMGW(void *payload);

BOOLEAN SVMHNSM_IsLicenseAvailableFromGateway(XCONNECTION xconnection);
USHORT SVMHNSM_GetStreamFromVerticalDeviceLicenseInfo(
                                                    ULONG xconnection,
                                                    CA_DRM_LICENSE_INFO *p_license_info);

STATUS SVMHNSM_NotifyVGSessionOpen(XCONNECTION xconnection);

void SVMHNSM_InitializeLicenseDataObject(void);
void SVMHNSM_DestroyLicenseDataSlot(ULONG xconnection);

STATUS SendEITPFToClientVerticalDevice( XCONNECTION xconnection,
                                        UBYTE *eitpf_section0,
                                        USHORT eitpf_section0_length,
                                        UBYTE *eitpf_section1,
                                        USHORT eitpf_section1_length);

STATUS EITPFFromVerticalDevice(ULONG xconnection,
                               void *eit_pf_section,
                               ULONG eit_pf_section_size);

STATUS SVM_SetEitPfData(ULONG xconnection,
                            void * eit_pf_section_zero,
                            void * eit_pf_section_one,
                            ULONG  eit_pf_section_zero_size,
                            ULONG  eit_pf_section_one_size);

#if defined (ENABLE_MEDIA_GATEWAY)
STATUS SendSignalStatusToClientVerticalDevice(XCONNECTION xconnection, HNSM_MGW_STATUS signal_status);

STATUS SendCADRMStatusToClientVerticalDevice(XCONNECTION xconnection,
                                             ULONG ca_viewing_problem,
                                             ULONG drm_viewing_problem,
                                             ULONG ca_card_status);

STATUS SendSystemStatusInfoUpdate(HNSM_SI_TABLE_ID_MASK table_mask);

STATUS SVMHNSM_GetStreamingPreferredLang( XCONNECTION xconnection,
                                      LANG_PREF preference,
                                      ISO639 *langauge,
                                      UBYTE comp_type);

#endif
STATUS SVM_SetMGWSignalStatus(ULONG xconnection, HNSM_MGW_STATUS signal_status);
STATUS SVM_SetMGWFingerPrint(ULONG xconnection, HNSM_CADRM_FINGER_PRINT *ca_drm_finger_print);
HNSM_XCONN_STATE SVMHNSM_GetXconnState(ULONG xconnection);
void SetXconnStateToHNSM(XCONNECTION xconnection, HNSM_XCONN_STATE hnsm_xconn_state);

STATUS RegisterForServiceListUpdate(const UBYTE* device_udn, FP_GATEWAY_STATUS_HANDLER_CB notify_cb);

STATUS SVM_SetParentalRating(ULONG xconnection, HNSM_PR_STATUS parental_rating);

#endif /*SVMHNSM_H*/

