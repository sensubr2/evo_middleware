/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
==============================================================================
=
=  Project Name 		:	NSK2 
=  Task/Module Name		:	NSK2 Harmonizer API
=  File Name			:	harm_api.h
=  Author				:	Zvika Naparstek
=  Creation Date		:	August 2010
=
=  Description			:	This is the header file for harmonizer api
=
============================================================================*/

#if !defined(H_HARM_API)
#define H_HARM_API

#include "nsk2hdi.h"


typedef struct ECM_MESSAGE {
	
	unsigned char	*ecm_buf;
	unsigned short	ecm_pid;
	unsigned char	polarity;

} ECM_MESSAGE;

typedef struct _CONTROL_DATA {

	unsigned char	Buffer[256];
	unsigned long	Length;

} CONTROL_DATA;

unsigned int NSK2HARM_HwTestEnvInit(unsigned char *pub_otp/*RPC SIZECONST(16)*/, unsigned char *otp_key/*RPC SIZECONST(256)*/, unsigned char *otp_key_valid/*RPC SIZECONST(16)*/, unsigned char * otp_key_mode/*RPC SIZECONST(16)*/, int otp_tab_enrties);

unsigned int NSK2HARM_NskmInit(unsigned long nsk_id);

unsigned int NSK2HARM_ReadNSKData (unsigned char *data_out/*RPC IN OUT SIZEPARAM(length)*/, unsigned int	register_offset, unsigned int length);

unsigned int NSK2HARM_WriteNSKData (const unsigned char *data/*RPC SIZEPARAM(length)*/, unsigned int register_offset, unsigned int length);

unsigned int NSK2HARM_ReadNSKReg (unsigned long *data/*RPC IN OUT SIZEPARAM(length)*/, unsigned int register_offset,	unsigned int length);

unsigned int NSK2HARM_WriteNSKReg (const unsigned long *data/*RPC SIZEPARAM(length)*/,	unsigned int register_offset, unsigned int length);

void NSK2HARM_UpdateGSKData_1(unsigned long BuildTime, unsigned short Otp_PubVID, unsigned char Otp_PubRsaIndex);

void NSK2HARM_UpdateGSKData_2(unsigned long VenVersion, unsigned short PackVersion, unsigned char  const VenMemorySize);

void NSK2HARM_UpdateGSKData_3(unsigned long conf_except_mask, unsigned long conf_bound);
 
void NSK2HARM_UpdateGSKData_4(unsigned long conf_param1, unsigned long conf_param2, int default_overlay);

void NSK2HARM_UpdateGSKData_RSASignature(unsigned char *RSA_signatures/*RPC SIZECONST(256)*/, int sig_num);

void NSK2HARM_UpdateGSKData_ConfGenPurp(unsigned char *conf_gen_purp/*RPC SIZECONST(112)*/);

void NSK2HARM_UpdateGSKData_ConfAuthParams(unsigned long askm_ctrl, unsigned long auth_ctrl, unsigned int sig_index);

void NSK2HARM_UpdateGSKData_resident(unsigned char *resident/*RPC SIZECONST(256)*/);

void NSK2HARM_UpdateGSKData_ResAuthParams(unsigned long askm_ctrl, unsigned long auth_ctrl, unsigned int sig_index);

void NSK2HARM_UpdateGSKData_overlay(unsigned char *overlay/*RPC SIZECONST(3456)*/);

void NSK2HARM_UpdateGSKData_Ovl_Params1(unsigned long askm_ctrl, unsigned long auth_ctrl, unsigned int sig_index);

void NSK2HARM_UpdateGSKData_Ovl_Params2(unsigned int ovl_offset, unsigned int ovl_len);

void NSK2HARM_UpdateGSKData_cmds(int *cmds/*RPC SIZECONST(256)*/);

unsigned long NSK2HARM_SystemInit(unsigned long xconn);

unsigned long NSK2HARM_SystemShut(void);
void Dummy_1(void);
void Dummy_2(void);
void Dummy_3(void);
void Dummy_4(void);
void Dummy_5(void);
void Dummy_6(void);
void Dummy_7(void);
void Dummy_8(void);

/* VERN3-API-121 -> Harmonizer callbacks */

typedef void (SET_SCR_HW_INF_CB_FN)/*RPC_CB ASYNC*/(unsigned long *screader_ids/*RPC SIZEPARAM(number_of_screaders)*/, unsigned long number_of_screaders); 

void RegisterSetSCReaderCB(SET_SCR_HW_INF_CB_FN * set_scr_hw_info_cb /*RPC CALLBACK(6)*/);

typedef void (SET_EMM_HW_INF_CB_FN)/*RPC_CB ASYNC*/(unsigned long num_emm_buffers); 

void RegisterSetEmmCB(SET_EMM_HW_INF_CB_FN * set_emm_hw_info_cb /*RPC CALLBACK(6)*/);

typedef void (SET_ECM_HW_INF_CB_FN)/*RPC_CB ASYNC*/(unsigned long num_ecm_buffers);

void RegisterSetEcmCB(SET_ECM_HW_INF_CB_FN * set_ecm_hw_info_cb /*RPC CALLBACK(6)*/);

typedef void (CARD_INSERTED_CB_FN)/*RPC_CB ASYNC*/(unsigned long screader_id); 

void RegisterCardInsertedCB(CARD_INSERTED_CB_FN * card_inserted_cb /*RPC CALLBACK(6)*/);

typedef void (CARD_REMOVED_CB_FN)/*RPC_CB ASYNC*/(unsigned long screader_id); 

void RegisterCardRemovedCB(CARD_REMOVED_CB_FN * card_removed_cb /*RPC CALLBACK(6)*/);

typedef void (CARD_ERROR_CB_FN)/*RPC_CB ASYNC*/(unsigned long screader_id); 

void RegisterCardErrorCB(CARD_ERROR_CB_FN * card_error_cb /*RPC CALLBACK(6)*/);

typedef void (EMM_ARRIVED_CB_FN)/*RPC_CB ASYNC*/(unsigned long x_connection, unsigned char *emm_buf/* RPC SIZECONST(256) */); 

void RegisterEmmArrivedCB(EMM_ARRIVED_CB_FN * emm_arrived_cb /*RPC CALLBACK(6)*/);

typedef void (EMM_BUFF_OVERFLOW_CB_FN)/*RPC_CB ASYNC*/(unsigned long x_connection);  

void RegisterEmmBuffOverflowCB(EMM_BUFF_OVERFLOW_CB_FN * emm_buf_overflow_cb /*RPC CALLBACK(6)*/);

typedef void (ECM_ARRIVED_CB_FN)/*RPC_CB ASYNC*/(unsigned long x_connection, unsigned short ecm_pid, unsigned char *ecm_buf/* RPC SIZECONST(256) */, unsigned char polarity);  

void RegisterEcmArrivedCB(ECM_ARRIVED_CB_FN * ecm_arrived_cb /*RPC CALLBACK(6)*/);

void NSK2HARM_StopReleaseEMM(void);

void NSK2HARM_ResumeReleaseEMM(void);

void NSK2HARM_StopReleaseECM(void);

void NSK2HARM_ResumeReleaseECM(void);

void NSK2HARM_SetCATestNumber(unsigned int _ecm_test_num, unsigned int _emm_test_num, unsigned int _des_test_num);

void NSK2HARM_EmmProcessingFinished(unsigned char index);

void NSK2HARM_EcmProcessingFinished(unsigned char index);

void NSK2HARM_UpdateDescramblerTestData(int cw1_length, int cw2_length, int cw3_length, int cw4_length, unsigned char *CW1/*RPC SIZECONST(128)*/, unsigned char *CW2/*RPC SIZECONST(128)*/, unsigned char *CW3/*RPC SIZECONST(128)*/, unsigned char *CW4/*RPC SIZECONST(128)*/); 

void NSK2HARM_UpdateDescramblerTestData2(int cw5_length, int cw6_length, int cw7_length, int cw8_length, unsigned char *CW5/*RPC SIZECONST(128)*/, unsigned char *CW6/*RPC SIZECONST(128)*/, unsigned char *CW7/*RPC SIZECONST(128)*/, unsigned char *CW8/*RPC SIZECONST(128)*/); 

typedef struct _XCON_SETTINGS {
	
	unsigned short vidoe_pid;
	unsigned short audio_pid;
	unsigned short pcr_pid;
	unsigned short parser_band;
	unsigned int ecm_conn;
} XCON_SETTINGS;

unsigned long NSK2HARM_OpenXConnection(unsigned long *x_connection/*RPC IN OUT*/, XCON_SETTINGS settings);

unsigned long NSK2HARM_CloseXConnection(unsigned long x_connection);

unsigned long NSK2HARM_InitVerifier(void);

unsigned long NSK2HARM_GetResetCounter(void);

typedef void (VER_MASSAGE_CB_FN)/*RPC_CB ASYNC*/(unsigned char *msg/*RPC SIZECONST(256)*/); 

void CBRcvVerMsgFunc(VER_MASSAGE_CB_FN * pFunc /*RPC CALLBACK(6)*/);

unsigned long NSK2HARM_InitVerifierX(int verifier); 

void NSK2HARM_GetAllGroupInfo(unsigned long *group_num/*RPC IN OUT*/, unsigned char *desc_group/*RPC IN OUT SIZECONST(512)*/, unsigned long *desc_size/*RPC IN OUT*/, unsigned long *device_id/*RPC IN OUT*/, unsigned long *device_type/*RPC IN OUT*/);

void NSK2HARM_OtpDevice_GetProperties(unsigned long *desc_size/*RPC IN OUT*/, unsigned char *desc/*RPC IN OUT SIZECONST(256)*/);

unsigned short NSK2HARM_SetSecondaryPid(unsigned long x_connection, unsigned short stream_pid, unsigned short secondary_pid, int descrambling_key_length, unsigned char *descrambling_key_descrip/*RPC SIZEPARAM(descrambling_key_length)*/, int key);

unsigned short NSK2HARM_RemoveSecondaryPid(void);

unsigned short NSK2HARM_SetSecondaryCMChannel(unsigned long x_connection, unsigned short stream_pid, int *First_CmChannel_handle/*RPC IN OUT*/);

unsigned short NSK2HARM_SetPidSameChannel(unsigned long x_connection, unsigned short stream_pid, unsigned short stream_pid_2, int descrambling_key_length, unsigned char *descrambling_key_descrip/*RPC SIZEPARAM(descrambling_key_length)*/, int key);

void NSK2HARM_ReadMailbox(unsigned char *buf/*RPC IN OUT SIZECONST(128)*/);

unsigned long HARM2HDI_CmChannelDevice_Open(unsigned long CmChannelGroup_ID, int *CmChannel_handle/*RPC IN OUT*/);

unsigned long HARM2HDI_CmChannelDevice_Close(int CmChannel_handle);

unsigned long HARM2HDI_CmChannelDevice_Configure(int CmChannel_handle, unsigned long lda_desc_size, const unsigned char *lda_desc/*RPC SIZEPARAM(lda_desc_size)*/, unsigned long esa_desc_size, const unsigned char *esa_desc/*RPC SIZEPARAM(esa_desc_size)*/, unsigned long lsa_desc_size, const unsigned char *lsa_desc/*RPC SIZEPARAM(lsa_desc_size)*/);

unsigned long HARM2HDI_CmChannelDevice_WriteTransportKey(int CmChannel_handle, unsigned long scb_in_out_size, unsigned char *scb_in/*RPC SIZEPARAM(scb_in_out_size)*/, unsigned char *scb_out/*RPC SIZEPARAM(scb_in_out_size)*/, unsigned long lda_desc_size, const unsigned char *lda_desc/*RPC SIZEPARAM(lda_desc_size)*/, unsigned long  esa_desc_size, const unsigned char *esa_desc/*RPC SIZEPARAM(esa_desc_size)*/, unsigned long lsa_desc_size, const unsigned char *lsa_desc/*RPC SIZEPARAM(lsa_desc_size)*/);

unsigned long HARM2HDI_CmChannelDevice_InvalidateKeys(int CmChannel_handle);

unsigned long HARM2HDI_CmChannelDevice_GetCookie(int CmChannel_handle, int *cookie/*RPC IN OUT*/);

unsigned long HARM2HDI_CaPIDProxy_Open(unsigned long xconn, int *CaPIDProxy_handle/*RPC IN OUT*/);

unsigned long HARM2HDI_CaPIDProxy_Close(int CaPIDProxy_handle);

unsigned long HARM2HDI_CaPIDProxy_SetPrimaryStreamPID(int CaPIDProxy_handle, unsigned short es_pid);

unsigned long HARM2HDI_CaPIDProxy_SetPrimaryStreamCmChannel(int CaPIDProxy_handle, int CmChannel_cookie); 

unsigned long HARM2HDI_CaPIDProxy_RemovePrimaryStreamCmChannel(int CaPIDProxy_handle);

unsigned long HARM2HDI_CaPIDProxy_SetSecondaryStream(int CaPIDProxy_handle, int CmChannel_cookie, unsigned short es_pid, unsigned long merge_mode);

unsigned long HARM2HDI_CaPIDProxy_RemoveSecondaryStream(int CaPIDProxy_handle);

unsigned long HARM2HDI_NskDevice_AcknowledgeKte(int Nsk_handle);

unsigned long HARM2HDI_OtpDevice_Open(unsigned long Otp_ID, int *Otp_handle/*RPC IN OUT*/);

unsigned long HARM2HDI_OtpDevice_Close(int Otp_handle);

unsigned long HARM2HDI_OtpDevice_GetProperties(unsigned long Otp_handle, unsigned long request_id, unsigned long *desc_size/*RPC IN OUT*/, unsigned char *desc/*RPC IN OUT SIZECONST(256)*/);

unsigned long HARM2HDI_AllocateXConnection(int CmChannelTable_handle, unsigned long desc_size, unsigned char *desc/*RPC SIZEPARAM(desc_size)*/, unsigned long *xconn/*RPC IN OUT*/);

unsigned long HARM2HDI_DeallocateXConnection(unsigned long xconn);

unsigned long HARM2HDI_AddStreamToXConnection(unsigned long xconn, unsigned short es_pid, unsigned char es_type);

unsigned long HARM2HDI_RemoveStreamFromXConnection(unsigned long xconn, unsigned short es_pid);

unsigned long HARM2HDI_ProcessSinglePacket(unsigned long xconn, const unsigned char *input_paket/*RPC SIZECONST(188)*/, unsigned char *output_lower_packet/*RPC SIZECONST(188)*/, unsigned char *output_upper_packet/*RPC IN OUT SIZECONST(188)*/, unsigned long *output_packets_validity/*RPC IN OUT*/);

unsigned long HARM2HDI_CmChannelTable_SetProfile(int CmChannelTable_handle, unsigned long group_num, unsigned char *group/*RPC IN OUT SIZECONST(256)*/);

#endif /* #if !defined(H_HARM_API) */
