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
*  Project Name             :    Generic VG Session Support
*  Task/Module Name    :    VG session descriptor constructor
*  File Name                  :    vg_construct.h
*  Author                       :    Ramesh Arsam
*  Originated                  :
*
*  Description                 :    This file contains the VG Session configuration
*                                   :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef VG_CONSTRUCT_INCLUDED
#define VG_CONSTRUCT_INCLUDED

ULONG VGSS_ConstructOpenSessionDescriptors(VG_SESSION_TYPE sessionType,
                                                      SESSION_INFO *sessionInfo,
                                                      UBYTE *descBuff,
                                                      ULONG maxBuffLength);

ULONG VGSS_DRMLiveSessionDescpConstructor (SESSION_INFO *sessionIinfo,
                                          UBYTE *openSessionDesc,
                                          ULONG openSessionDescLen);
/* ULive01931550 */                                          
ULONG VGSS_OTTClearLiveSessionDescpConstructor (SESSION_INFO *session_info,
                                                       UBYTE *open_session_desc,
                                                       ULONG open_session_buff_len);                                          

ULONG VGSS_CALiveSessionDescpConstructor (SESSION_INFO *sessionIinfo,
                                          UBYTE *openSessionDesc,
                                          ULONG openSessionDescLen);

ULONG VGSS_RecordSessionDescpConstructor (SESSION_INFO *sessionIinfo,
                                            UBYTE *openSessionDesc,
                                            ULONG openSessionDescLen);

ULONG VGSS_DrmRecordSessionDescpConstructor (SESSION_INFO *sessionIinfo,
                                            UBYTE *openSessionDesc,
                                            ULONG openSessionDescLen);

ULONG VGSS_DrmPlaybacksessionDescpConstructor (SESSION_INFO * sessionInfo,
                                               UBYTE * openSessionDesc,
                                               ULONG openSessionBufflen);

ULONG VGSS_PlaybacksessionDescpConstructor (SESSION_INFO *sessionIinfo,
                                              UBYTE *openSessionDesc,
                                              ULONG openSessionDescLen);

ULONG VGSS_VODSessionDescpConstructor (SESSION_INFO *sessionIinfo,
                                          UBYTE *openSessionDesc,
                                          ULONG openSessionDescLen);

ULONG VGSS_DataCaptureSessionDescpConstructor (SESSION_INFO *sessionInfo,
                                                    UBYTE *openSessionDesc,
                                                    ULONG openSessionDescLen);

ULONG VGSS_PlaybackExportSessionDescpConstructor (SESSION_INFO * sessionInfo, 
                                                    UBYTE *openSessionDesc,
                                                    ULONG openSessionDescLen);

ULONG VGSS_TranscodeSessionDescpConstructor (SESSION_INFO * session_info, 
                                                   UBYTE * open_session_desc,
                                                   ULONG open_session_buff_len);   
ULONG VGSS_DRMTranscodeSessionDescpConstructor (SESSION_INFO * session_info, 
                                                   UBYTE * open_session_desc,
                                                   ULONG open_session_buff_len); 

ULONG VGSS_LiveStreamingSessionDescpConstructor (SESSION_INFO * session_info,
                                                       UBYTE * open_session_desc,
                                                       ULONG open_session_buff_len);

ULONG VGSS_TranscodeExportSessionDescpConstructor (SESSION_INFO * session_info, 
                                                               UBYTE * open_session_desc,
                                                               ULONG open_session_buff_len); 
/* ULive01931550 */ 
ULONG VGSS_ConstructContentTypeDescp(SESSION_INFO *session_info,
                                                UBYTE *open_session_desc);
                                                    
ULONG VGSS_ConstructSessionMandatoryDescp (SESSION_INFO *session_info,
                                                                      UBYTE *open_session_desc,
                                                                      ULONG open_session_buff_len);

ULONG VGSS_ConstructStreamDescp(UBYTE stream_action,
                                                         UBYTE stream_type,
                                                         USHORT es_pid,
                                                         UBYTE *stream_descp);

ULONG VGSS_ConstructMPEGCADescriptor(CA_DESCRIPTOR * CA_descriptor,
                                                          UBYTE * mpeg_ca_descp, 
                                                          ULONG mpeg_ca_descp_length);

ULONG VGSS_StreamFromVerticalDeviceSessionDescpConstructor (SESSION_INFO * session_info, 
                                                               UBYTE * open_session_desc,
                                                               ULONG open_session_buff_len);



ULONG VGSS_GenerateRequestIdentifierForPMTRequest(void);
ULONG VGSS_ConstructHFECMDescriptor (void *hfecm,
                                     ULONG hfecm_len,
                                     UBYTE *ca_descriptor,
                                     ULONG ca_descp_len);

ULONG VGSS_ConstructDRMTokenDescriptor (void *drmtoken,
                                     ULONG drmtoken_len,
                                     UBYTE *ca_descriptor,
                                     ULONG ca_descp_len);



ULONG VGSS_ConstructRecordDescriptor (UBYTE flag,
                                        UBYTE *openSessionDesc);
ULONG VGSS_ConstructPlaybackDescriptor (UBYTE flag, 
                                        UBYTE *openSessionDesc);
ULONG VGSS_ConstructOperationDescp ( OPERATION_INFO *oper_info,
                                                                UBYTE* openSessionDesc);
ULONG VGSS_ConstructMediaConnectionDescp (ULONG xconnection,
                                                                UBYTE* open_session_desc);

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
ULONG VGSS_ConstructSharingSessionDescp (ULONG sharing_xconnection, UBYTE* open_session_desc);
#endif

ULONG VGSS_ConstructAssetDescp (void *asset_id,
                                USHORT assetId_len,
                                UBYTE* open_session_desc,
                                ULONG open_session_desc_len);
                                                        
ULONG VGSS_ConstructSecureSessionIdentifierDescp (CA_SECURE_SESSION_ID *p_secureSessionId, 
                                                            UBYTE* open_session_desc);

ULONG VGSS_ConstructLicenseIdentifierDescriptor (UBYTE *p_licese_id_hex,
                                                            ULONG licese_id_hex_len, 
                                                            UBYTE *openSessionDesc);                                                                                                                     

ULONG VGSS_ConstructServiceInfoDescp (SERVICE_REF *service_info,
                                                UBYTE *service_info_desc);

ULONG VGSS_ConstructRequestIdentifierDescpriptor (UBYTE *pmt_req_descp, ULONG request_identifier);
ULONG VGSS_GetLicenseIdentifierAndConstructDesc(SESSION_INFO * session_info,UBYTE * open_session_desc);

void VGSS_GetOperationDetails (SESSION_INFO *session_info, OPERATION_INFO *oper_info);
void VGSS_GetVODOperationInfo(OPERATION_INFO *oper_info);
void VGSS_GetDRMLiveOperationInfo(OPERATION_INFO *oper_info);
/* ULive01931550 */
void VGSS_GetOTTClearLiveOperationInfo(OPERATION_INFO *oper_info);
void VGSS_GetCALiveOperationInfo(OPERATION_INFO *oper_info);
void VGSS_GetNullConsumerOperationInfo(OPERATION_INFO *oper_info);
void VGSS_GetScheduleRecOperationInfo(OPERATION_INFO *oper_info);
void VGSS_GetPlaybackOperationInfo(OPERATION_INFO *oper_info);
void VGSS_GetDRMVODOperationInfo(OPERATION_INFO *oper_info,DRM_PROTECTION_TYPE drm_protection_type);
void VGSS_GetPlaybackExportOperationInfo(OPERATION_INFO *p_oper_info);
void VGSS_GetTranscodeOperationInfo(OPERATION_INFO *p_oper_info);
void VGSS_GetDrmTranscodeOperationInfo(OPERATION_INFO *p_oper_info);
void VGSS_GetTranscodeExportOperationInfo(OPERATION_INFO *p_oper_info);
void VGSS_GetScheduleDrmRecOperationInfo(OPERATION_INFO *p_oper_info);
void VGSS_GetDrmPlaybackOperationInfo(OPERATION_INFO *p_oper_info);
#endif

