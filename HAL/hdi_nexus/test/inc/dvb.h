/***************************************************************************
*     Copyright (c) 2004-2011, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: dvb.h $
* $brcm_Revision: 97454_NDS_HDI4_Integration/sureshkn_97358_NDS_HDI4_M3.1/1 $
* $brcm_Date: 9/26/11 11:55a $
*
* Module Description: 
* DVB channel map
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/test/inc/dvb.h $ 
* 
* 97454_NDS_HDI4_Integration/sureshkn_97358_NDS_HDI4_M3.1/1   9/26/11 11:55a sureshkn
* CSP447275: Set the default tuning params.
* 
* 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/1   1/10/08 1:11p yonglu
* CSP148863:
* 
* cnovak_97454_NDS_HDI4/4   10/2/07 11:25a cnovak
* CSP115844: Change DVB-S params to 20Msym.
* 
* 97454_NDS_HDI4_Integration/minlin_97454_NDS_HDI4/1   9/21/07 11:31a minlin
* CSP112315: Add CA tests.
* $brcm_Log: /HDI/Hdi_4/test/inc/dvb.h $ 
* 
* 97454_NDS_HDI4_Integration/sureshkn_97358_NDS_HDI4_M3.1/1   9/26/11 11:55a sureshkn
* CSP447275: Set the default tuning params.
* 
* 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/1   1/10/08 1:11p yonglu
* CSP148863:
* 
* cnovak_97454_NDS_HDI4/4   10/2/07 11:25a cnovak
* CSP115844: Change DVB-S params to 20Msym.
* 
* cnovak_97454_NDS_HDI4/2   9/24/07 12:15p cnovak
* CSP114980: Check point. Initial HDI 4 development.
* 
***************************************************************************/

typedef enum amc_mode
{
	RESERVED 		= 0x00, 	// Reserved for future use
	QPSK_2_3_RS		= 0x01,		// Legacy QPSK 2/3 Reed-Solomon
	QPSK_6_7_RS		= 0x02, 	// Legacy QPSK 6/7 Reed-Solomon
	QPSK_1_2_LDPC	= 0x03,		// QPSK 1/2 LDPC + BCH
	QPSK_3_5_LDPC	= 0x04,		// QPSK 3/5 LDPC + BCH
	QPSK_2_3_LDPC	= 0x05,		// QPSK 2/3 LDPC + BCH
	QPSK_3_4_LDCP	= 0x06,		// QPSK 3/4 LDPC + BCH
	QPSK_4_5_LDPC	= 0x07,		// QPSK 4/5 LDPC + BCH
	QPSK_5_6_LDCP	= 0x08,		// QPSK 5/6 LDPC + BCH
	QPSK_8_9_LDCP	= 0x09,		// QPSK 8/9 LDPC + BCH
	QPSK_9_10_LDCP	= 0x0A,		// QPSK 9/10 LDPC + BCH
	PSK8_3_5_LDCP	= 0x0B,		// 8PSK 3/5 LDPC + BCH
	PSK8_2_3_LDCP	= 0x0C,		// 8PSK 2/3 LDPC + BCH
	PSK8_3_4_LDCP	= 0x0D,		// 8PSK 3/4 LDPC + BCH
	PSK8_5_6_LDCP	= 0x0E,		// 8PSK 5/6 LDPC + BCH
	PSK8_8_9_LDCP	= 0x0F,		// 8PSK 8/9 LDPC + BCH
	PSK8_9_10_LDCP	= 0x10,		// 8PSK 9/10 LDPC + BCH
	H8PSK_1_4_130	= 0x11,		// H8PSK: HP = Legacy QPSK 6/7, LP = BPSK 1/4 LDPC + BCH, HP stream only with 130-byte packets 
	H8PSK_1_4_188	= 0x12,		// H8PSK: HP = Legacy QPSK 6/7, LP = BPSK 1/4 LDPC + BCH, LP stream only with 188-byte packets  
	H8PSK_1_4_MERGE	= 0x13,		// H8PSK: HP = Legacy QPSK 6/7, LP = BPSK 1/4 LDPC + BCH, Merged LP stream with HP packets padded to 188 bytes (with sync byte) 
	H8PSK_1_3_130	= 0x14,		// H8PSK: HP = Legacy QPSK 6/7, LP = BPSK 1/3 LDPC + BCH, HP stream only with 130-byte packets  
	H8PSK_1_3_188	= 0x15, 	// H8PSK: HP = Legacy QPSK 6/7, LP = BPSK 1/3 LDPC + BCH, LP stream only with 188-byte packets 
	H8PSK_1_3_MERGE	= 0x16,		// H8PSK: HP = Legacy QPSK 6/7, LP = BPSK 1/3 LDPC + BCH, Merged LP stream with HP packets padded to 188 bytes (with sync byte) 
	DVBS_QPSK_1_2	= 0x17,		// DVBS QPSK 1/2 Reed-Solomon
	DVBS_QPSK_2_3	= 0x18,		// DVBS QPSK 2/3 Reed-Solomon
	DVBS_QPSK_3_4	= 0x19,		// DVBS QPSK 3/4 Reed-Solomon
	DVBS_QPSK_5_6	= 0x1A,		// DVBS QPSK 5/6 Reed-Solomon
	DVBS_QPSK_7_8	= 0x1B		// DVBS QPSK 7/8 Reed-Solomon
} AMC_MODE;

typedef struct {
    SAT_MODULATION_SYSTEM modSystem;  
    AMC_MODE mode; 
    ULONG symbolRate;          // In mega-symbols / second
    FEC_RATES codeRate;
	BOOLEAN bPilotIndicator;  // Does frequency carry a pilot?
	unsigned int    freq;     // kHz
	BOOLEAN b22KhzTone;       // Send 22kHz tone or not
	POLARISATION polarization;
	ULONG goldSeqInit;        // Initial state for gold sequence scrambler
	UBYTE excessBandwidth;
} DVB_CHANNEL_T;

DVB_CHANNEL_T DvbChannelList[] = {
	{SAT_DVB_S,  DVBS_QPSK_3_4, 10850000, FEC_3_4,  FALSE,  960000, FALSE, LHCP, 0, 0}, // 0: DVBS streamer in lab headend room
	{SAT_DVB_S,  PSK8_2_3_LDCP, 20000000, FEC_5_6,  TRUE,  1390000,  TRUE, LHCP, 1, 0}, // 1: Live A3 transmissions
	{SAT_DVB_S,  DVBS_QPSK_3_4, 18675174, FEC_3_4,  FALSE,  960000, FALSE, LHCP, 0, 0}, // 2: DVBS streamer 4
	{SAT_DVB_S,  DVBS_QPSK_3_4, 10850000, FEC_3_4,  FALSE,  988000, FALSE, LHCP, 0, 0}, // 3: DVBS streamer 3
	{SAT_DVB_S,  DVBS_QPSK_7_8, 24000000, FEC_7_8,  FALSE, 1170000, FALSE, LHCP, 0, 0}, // 4: DVBS streamer 4
	{SAT_DVB_S2, QPSK_2_3_LDPC, 30000000, FEC_2_3,  TRUE,  1691000, FALSE, LHCP, 1, 0}, // 5: DVBS-2 streamer userdata
	{SAT_DVB_S2, PSK8_2_3_LDCP, 20000000, FEC_2_3,  TRUE,  1691000, FALSE, LHCP, 1, 0}, // 6: DVBS-2 streamer for CRC streams (8PSK)
	{SAT_DVB_S2, QPSK_9_10_LDCP,30000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 7: DVB-S2 streamer for SYNC streams
	{SAT_DVB_S2, QPSK_2_3_LDPC, 20000000, FEC_2_3,  TRUE,  1691000, FALSE, LHCP, 1, 0}, // 8: DVB-S2 streamer for OSD streams
	{SAT_DVB_S2, QPSK_1_2_LDPC, 20000000, FEC_NONE, FALSE, 1691000, FALSE, LHCP, 1, 0}, // 9:  DVBS-2 QPSK 1/2, no pilots
	{SAT_DVB_S2, QPSK_1_2_LDPC, 20000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 10: DVBS-2 QPSK 1/2, with pilots
	{SAT_DVB_S2, QPSK_3_5_LDPC, 20000000, FEC_NONE, FALSE, 1691000, FALSE, LHCP, 1, 0}, // 11: DVBS-2 QPSK 3/5, no pilots
	{SAT_DVB_S2, QPSK_3_5_LDPC, 20000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 12: DVBS-2 QPSK 3/5, with pilots
	{SAT_DVB_S2, PSK8_5_6_LDCP, 20000000, FEC_NONE, FALSE, 1691000, FALSE, LHCP, 1, 0}, // 13: DVBS-2 8PSK 5/6, no pilots
	{SAT_DVB_S2, PSK8_5_6_LDCP, 20000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 14: DVBS-2 8PSK 5/6, with pilots
	{SAT_DVB_S2, PSK8_8_9_LDCP, 20000000, FEC_NONE, FALSE, 1691000, FALSE, LHCP, 1, 0}, // 15: DVBS-2 8PSK 8/9, no pilots
	{SAT_DVB_S2, PSK8_8_9_LDCP, 20000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 16: DVBS-2 8PSK 8/9, with pilots  
	{SAT_DVB_S2, QPSK_2_3_LDPC, 30000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 17: DVBS-2 QPSK 2/3, with pilots  
	{SAT_DVB_S2, QPSK_9_10_LDCP,30000000, FEC_NONE, TRUE,  1691000, FALSE, LHCP, 1, 0}, // 18: DVBS-2 QPSK 9/10, with pilots  
	{SAT_DVB_S,  DVBS_QPSK_2_3, 20000000, FEC_2_3,  FALSE, 1370000, FALSE, LHCP, 0, 0}, // 19: 
	{SAT_DVB_S2, PSK8_3_5_LDCP, 30000000, FEC_3_5,  TRUE,  1691700, FALSE, LHCP, 1, 0}, // 20: DVBS-2 8PSK 6/7, with pilots 
	{SAT_DVB_S,  DVBS_QPSK_2_3, 20000000, FEC_2_3,  FALSE, 1691000, FALSE, LHCP, 1, 0}, // 21:DVB-S QPSK 2/3, 2170, No Pilots
	{SAT_DVB_S2, QPSK_4_5_LDPC, 30000000, FEC_NONE, TRUE,  1691670, TRUE,  RHCP, 1, 0}, // 22: DVBS-2 streamer, modified for foxla.ats
};
