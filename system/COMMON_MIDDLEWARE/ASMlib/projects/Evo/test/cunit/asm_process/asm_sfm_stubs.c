/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "sfm_api_mpeg.h"
#include "asm_common.h"
#include "asm_test_debug.h"
#include "asm_test_utils.h"
#include "asm_test_itc.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define SFM_STUBS_ILLEGAL_SESSION_INDEX (-1)
#define SFM_STUBS_MAX_SFM_SESSIONS 5
#define SFM_STUBS_RULES_PID 1003U
#define SFM_STUBS_SPLICE_PID 1004U
#define SFM_STUBS_RULES1_SECTION_HANDLE 1
#define SFM_STUBS_RULES2_SECTION_HANDLE 2
#define SFM_STUBS_RULES3_SECTION_HANDLE 3
#define SFM_STUBS_RULES4_SECTION_HANDLE 4
#define SFM_STUBS_RULES5_SECTION_HANDLE 5
#define SFM_STUBS_RULES6_SECTION_HANDLE 6
#define SFM_STUBS_RULES7_SECTION_HANDLE 7
#define SFM_STUBS_RULES8_SECTION_HANDLE 8
#define SFM_STUBS_RULES9_SECTION_HANDLE 9

#define SFM_STUBS_RULES201_SECTION_HANDLE 201
#define SFM_STUBS_RULES202_SECTION_HANDLE 202
#define SFM_STUBS_RULES203_SECTION_HANDLE 203
#define SFM_STUBS_RULES204_SECTION_HANDLE 204
#define SFM_STUBS_RULES205_SECTION_HANDLE 205

#define SFM_STUBS_RULES210_SECTION_HANDLE 210

#define SFM_STUBS_SPLICE1_SECTION_HANDLE 1001
#define SFM_STUBS_SPLICE2_SECTION_HANDLE 1002
#define SFM_STUBS_SPLICE3_SECTION_HANDLE 1003
#define SFM_STUBS_SPLICE4_SECTION_HANDLE 1004
#define SFM_STUBS_SPLICE5_SECTION_HANDLE 1005
#define SFM_STUBS_SPLICE6_SECTION_HANDLE 1006
#define SFM_STUBS_SPLICE7_SECTION_HANDLE 1007
#define SFM_STUBS_SPLICE8_SECTION_HANDLE 1008
#define SFM_STUBS_SPLICE9_SECTION_HANDLE 1009

#define SFM_STUBS_SPLICE52_SECTION_HANDLE 1052
#define SFM_STUBS_SPLICE53_SECTION_HANDLE 1053

#define SFM_STUBS_SPLICE_NULL_60_SECTION_HANDLE 1060
#define SFM_STUBS_SPLICE_NULL_61_SECTION_HANDLE 1061

#define SFM_STUBS_SPLICE201_SECTION_HANDLE 1201
#define SFM_STUBS_SPLICE202_SECTION_HANDLE 1202
#define SFM_STUBS_SPLICE203_SECTION_HANDLE 1203
#define SFM_STUBS_SPLICE204_SECTION_HANDLE 1204

#define SFM_STUBS_SPLICE210_SECTION_HANDLE 1210

typedef struct _SFM_STUBS_SESSION
{
  SFM_API_SESSION_HANDLE sfm_session_handle;
  SFM_API_REQUEST_HANDLE sfm_rules_request_handle;
  SFM_API_REQUEST_HANDLE sfm_splice_request_handle;
  SFM_API_SESSION_SECTION_LISTENER sfm_session_listener;
  SFM_API_SESSION_STATE_LISTENER sfm_state_listener;
  bool m_bSessionSuspended;
  uint32_t sfm_user_tag;
  
} SFM_STUBS_SESSION;


ASM_TEST_DEFINE_LOGGING_ID


static SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignalNumInternal(uint32_t nTestRulesNumber);

static SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNumInternal(uint32_t nTestSpliceNumber);

static void SFM_API_SESSION_DestroySessionInternal(SFM_API_SESSION_HANDLE session_handle);

static void SFM_API_SESSION_CancelAllRequestsInternal(SFM_API_SESSION_HANDLE session_handle);

static void SFM_API_SESSION_SuspendInternal(SFM_API_SESSION_HANDLE session_handle);

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool AsmTestTriggerWithError = false;
static SFM_API_SESSION_HANDLE sfm_session_counter=0u;
static SFM_API_REQUEST_HANDLE sfm_request_handle_counter=0u;

static SFM_STUBS_SESSION sfm_stubs_sessions[SFM_STUBS_MAX_SFM_SESSIONS];

/*
   SCTE35
   ======

   Format of splice info section
   -----------------------------

													Bits	Mnemonic	Encrypted
	splice_info_section()
	{
		table_id 									8 		uimsbf
		section_syntax_indicator 					1 		bslbf
		private_indicator 							1 		bslbf
		reserved 									2 		bslbf
		section_length 								12 		uimsbf
		protocol_version 							8 		uimsbf
		encrypted_packet 							1 		bslbf
		encryption_algorithm 						6 		uimsbf
		pts_adjustment 								33 		uimsbf
		cw_index 									8 		uimsbf
		reserved 									12 		bslbf
		splice_command_length 						12 		uimsbf
		splice_command_type 						8 		uimsbf 		E
		if(splice_command_type == 0x00)
			splice_null() 									E
		if(splice_command_type == 0x04)
			splice_schedule() 								E
		if(splice_command_type == 0x05)
			splice_insert() 								E
		if(splice_command_type == 0x06)
			time_signal() 									E
		if(splice_command_type == 0x07)
			bandwidth_reservation() 						E
		if(splice_command_type == 0xff)
			private_command() 								E
		descriptor_loop_length 						16 		uimsbf 		E
		for(i=0; i<N1; i++)
			splice_descriptor() 							E
		for(i=0; i<N2; i++)
			alignment_stuffing 						8 		bslbf 		E
		if(encrypted_packet)
			E_CRC_32 								32 		rpchof 		E
		CRC_32 										32 		rpchof
	}


  Format of splice insert
  -----------------------

													Bits	Mnemonic	Encrypted
	splice_insert()
	{
		splice_event_id 							32 		uimsbf
		splice_event_cancel_indicator 				1 		bslbf
		reserved 									7 		bslbf
		if(splice_event_cancel_indicator == ‘0’)
		{
			out_of_network_indicator 				1 		bslbf
			program_splice_flag	 					1 		bslbf
			duration_flag 							1 		bslbf
			splice_immediate_flag 					1 		bslbf
			reserved 								4 		bslbf
			If((program_splice_flag == ‘1’) && (splice_immediate_flag == ‘0’))
				splice_time()
			if(program_splice_flag == ‘0’)
			{
				component_count 					8 		uimsbf
				for(i=0;i<component_count;i++)
				{
					component_tag 					8 		uimsbf
					if(splice_immediate_flag == ‘0’)
						splice_time()
				}
			}
			if(duration_flag == ‘1’)
				break_duration()
			unique_program_id 						16 		uimsbf
			avail_num 								8 		uimsbf
			avails_expected 						8 		uimsbf
		}
	}


  Format of splice time
  ---------------------
													Bits	Mnemonic	Encrypted
	splice_time()
	{
		time_specified_flag 						1 		bslbf
		if(time_specified_flag == 1)
		{
			reserved 								6 		bslbf
			pts_time 								33 		uimsbf
		}
		else
			reserved 								7 		bslbf
	}

  Format of break duration
  ------------------------
													Bits	Mnemonic	Encrypted
	break_duration()
	{
		auto_return 								1 		bslbf
		reserved 									6 		bslbf
		duration 									33 		uimsbf
	}
*/

static uint8_t splice1[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x01,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x00,0x3e,0xc2,0xe4,
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x0D,0xBB,0xA0,					/* 10 seconds, end PTS 0x004C7E84 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x01,
					/* crc */0x9d,0x61,0x57,0x3f
				};
static uint32_t splice_length=50;
static uint8_t rules1[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x01,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};
static uint32_t rules_length=80;

static uint8_t splice2[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x02,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x12,0xB9,0x24,
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x053BEC04 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x02,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules2[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

/* splice 2 information with wrong PTS equal to the pts of 1 */
static uint8_t splice52[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x02,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x00,0x3e,0xc2,0xe4,					/* Same start time as splice1 */
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x0067F5C4 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x02,
					0x9d,0x61,0x57,0x3f
				};
/* splice 2 information with wrong encrypted packet and protocol version */
static uint8_t splice53[50] = {
					0xfc,0x30,0x2f,0x01/*non-zero protocol version*/,0x80/*non-zero encrypted packet*/,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x02,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x12,0xB9,0x24,					/* Same start time as splice2 */
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x053BEC04, same end time as splice2, B2B with splice201 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x02,
					0x9d,0x61,0x57,0x3f
				};

/* splice NULL */
static uint8_t splice_null60[20] = {
	                0xfc,0x30,0x11,0x00,0x1,0x77,0xfa,0xb7,0x7d,0x0,0xff,0xf0,0x1,
					/* splice_commnad_type */0x0,
					/* splice_event_id */0x0,0x0,0x13,0x3b,
					0x5c,0xe2 
				};
static uint32_t splice_null_length=20;

/* splice NULL - wrong command type */
static uint8_t splice_null61[20] = {
	                0xfc,0x30,0x11,0x00,0x1,0x77,0xfa,0xb7,0x7d,0x0,0xff,0xf0,0x1,
					/* splice_commnad_type */0x56,
					/* splice_event_id */0x0,0x0,0x13,0x3b,
					0x5c,0xe2 
				};

static uint8_t splice3[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x03,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x0B,0x82,0xAC,0x24,
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x0BABDF04 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x03,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules3[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x03,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

static uint8_t splice4[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x04,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x10,0x56,0xA2,0x64,
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x107FD544 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x04,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules4[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x04,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

static uint8_t splice5[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x05,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x13,0x8E,0x9B,0xE4,
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x13B7CEC4 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x05,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules5[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x05,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

static uint8_t splice6[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x06,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x15,0x2A,0x98,0xA4, 
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x1553CB84 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x06,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules6[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x06,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

/* back to back spots after the second one */
static uint8_t splice201[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x21,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x3B,0xEC,0x04, 
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x05651EE4, B2B with splice202 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x21,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules201[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

/* back to back spots after the second one */
static uint8_t splice202[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x22,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x65,0x1E,0xE4, 					/* B2B with splice201 */
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x058E51C4, B2B with splice203 & splice204 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x22,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules202[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x22,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

static uint8_t splice203[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x23,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x8E,0x51,0xC4, 					/* Same start time as splice 204, B2B with splice 202 */
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x05B784A4, same end time as splice204 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x23,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules203[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x23,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

/* campaign rules */
static uint8_t rules204[86] = {
		0xFC,0x30,0x53/*data length from here till the end*/,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x43/* splice command length */, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x02,
		/* data length */ 0xF0,0x32/*until the end of payload*/,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x24,
		/* payload */ 0x00,0x00,0x00,0x00,0x01,0x01,0xf0,0x01,0x00,0x1e,0x00,0x00,0x00,0x80,0xe0,0x01,
		0x01,0x02,0x00,0x00,0x00,0x01,0x00,0xfe,0xf0,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0xfe,
		0xf0,0x00,0x00,0xf0,0x00,0x00,0xf0,0x00,0x00,0xf0,0x00,0x00,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};
static uint32_t campaign_rules_length=86;

/* rules with unknown data format */
static uint8_t rules205[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format - unknown */ 0x11,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x25,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

/* splice with wrong avail-id*/
static uint8_t splice204[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x23,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x8E,0x51,0xC4,  				/* Same start time as splice 203, B2B with splice202 */
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x05B784A4, same end time as splice203 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x00,0x00,0x00,0x00,
					/* provider_avail_id */0x00,0x00,0x00,0x24,
					0x9d,0x61,0x57,0x3f
				};

/* For testing shortened spots, 30 second avail which ends 10 seconds after start of spot 201 */
static uint8_t splice210[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x30,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x05,0x20,0x74,0xC4,
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x0549A7A4 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x30,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules210[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D,
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x30,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F
	};


static uint8_t splice7[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x07,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xff,
					/* 32 bits of pts_time */ 0x10,0x34,0x00,0x00, 
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x1105D32E0 (uses all 33-bits) */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x07,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules7[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x07,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

static uint8_t splice8[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x08,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xff,
					/* 32 bits of pts_time */ 0xFF,0xE9,0x1C,0xA0, 
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x29,0x32,0xE0,					/* 30 seconds, end PTS 0x00124F80 (overflow) */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x08,
					0x9d,0x61,0x57,0x3f
				};
static uint8_t rules8[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D, 
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x08,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F 
	};

/* Defines a subst which is 'too close' to splice1 */
static uint8_t splice9[50] = {
					0xfc,0x30,0x2f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xf0,0x15,
					/* splice_commnad_type */ 0x05,
					/* splice_event_id */ 0x00,0x00,0x00,0x09,
					0x7f,0xef,
					/* 33rd bit of pts_time is the least segnificate bit */ 0xfe,
					/* 32 bits of pts_time */ 0x00,0x53,0x5c,0x54,					/* 5 seconds from end of splice1 */
					/* 33rd bit of duration is the least segnificate bit */0xfe,
					/* 32 bits of duration */ 0x00,0x0D,0xBB,0xA0,					/* 10 seconds, end PTS 0x006117F4 */
					0x00,0x00,0x00,0x00,0x00,0x0a,0x00,0x08,0x43,0x55,0x45,0x49,
					/* provider_avail_id */0x00,0x00,0x00,0x09,
					/* crc */0x9d,0x61,0x57,0x3f
				};
static uint8_t rules9[80] = {
		0xFC,0x30,0x4D,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0xF0,0x3D,
		/* splice_commnad_type */0xff,
		/* identifier */ 0x00,0x00,0x00,0x01,
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x09,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
		/* descriptor loop length*/ 0x00,0x00,
		/* crc */ 0x8D,0x06,0xEF,0x0F
	};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int SFM_STUBS_FindFreeEntry(void);
static int SFM_STUBS_FindEntryBySFMSession(SFM_API_SESSION_HANDLE sfm_handle);
SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignal(void);
SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignal(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SFM_API_Init(void)
{
	int i;
	DIAG_DECLARE_FUNCTION("SFM_API_Init");
	ASM_TEST_LOG_FN_ENTRY();
    memset(sfm_stubs_sessions,0,sizeof(SFM_STUBS_SESSION)*SFM_STUBS_MAX_SFM_SESSIONS);
	for(i=0; i<SFM_STUBS_MAX_SFM_SESSIONS; i++)
	{
		sfm_stubs_sessions[i].sfm_session_handle=SFM_API_SESSION_HANDLE_INVALID;
	}
	return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS SFM_API_Term(void)
{	
	DIAG_DECLARE_FUNCTION("SFM_API_Term");
	ASM_TEST_LOG_FN_ENTRY();

	return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS SFM_API_SESSION_CreateSession(uint32_t max_buffer_size,
                                        SFM_API_SESSION_HANDLE *session_handle,
                                        SFM_API_SESSION_SECTION_LISTENER session_listener,
                                        SFM_API_SESSION_STATE_LISTENER state_listener)
{ 
    int index=SFM_STUBS_ILLEGAL_SESSION_INDEX;
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_CreateSession");
	
	index=SFM_STUBS_FindFreeEntry();
	if(index==SFM_STUBS_ILLEGAL_SESSION_INDEX)
	{
		ASM_TEST_LOG_ERROR_0("Overflow of open SFM sessions! Return ASM_COMMON_STATUS_FAILURE.");
		*session_handle=SFM_API_SESSION_HANDLE_INVALID;
		status=ASM_COMMON_STATUS_FAILURE;
	}
	else
	{
		sfm_session_counter++;
		*session_handle = sfm_session_counter;
		sfm_stubs_sessions[index].sfm_session_handle=sfm_session_counter;
		sfm_stubs_sessions[index].sfm_session_listener = session_listener;
		sfm_stubs_sessions[index].sfm_state_listener = state_listener;
		sfm_stubs_sessions[index].m_bSessionSuspended = true;
	}
	
	return status;
}

SYSTEM_STATUS SFM_API_SESSION_AssignConnection(SFM_API_SESSION_HANDLE session_handle,
                                           MCM_MEDIACONN_HANDLE media_connection_handle,
                                           SFM_API_SESSION_Flow flow_rate)
{
	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;

	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_AssignConnection");

	ASM_TEST_LOG_FN_ENTRY();
	
	ASM_TEST_Time_DelayMilli(100);

    index=SFM_STUBS_FindEntryBySFMSession(session_handle);

	sfm_stubs_sessions[index].m_bSessionSuspended = false;
	return ASM_COMMON_STATUS_OK;
}

SYSTEM_STATUS SFM_API_SESSION_Suspend(SFM_API_SESSION_HANDLE session_handle)
{
	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;
	
	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_Suspend");
	ASM_TEST_LOG_LOW_REPORT_1("session_handle =%d", session_handle);	

	ASM_TEST_ITC_PostMessage(E_EXTERNAL_TEST_THREAD_SFM_SUSPEND_REQUEST, &session_handle, sizeof(session_handle));

	return ASM_COMMON_STATUS_OK;
}

static void SFM_API_SESSION_SuspendInternal(SFM_API_SESSION_HANDLE session_handle)
{
	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;
	
	ASM_TEST_Time_DelayMilli(200);

    index=SFM_STUBS_FindEntryBySFMSession(session_handle);

	sfm_stubs_sessions[index].m_bSessionSuspended = true;
	sfm_stubs_sessions[index].sfm_state_listener(session_handle,SFM_API_STATUS_SESSION_SUSPENDED);
}


SYSTEM_STATUS SFM_API_SESSION_CancelAllRequests(SFM_API_SESSION_HANDLE session_handle)
{

	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;
	
	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_CancelAllRequests");
    ASM_TEST_LOG_LOW_REPORT_1("session_handle =%d", session_handle);
	
	ASM_TEST_ITC_PostMessage(E_EXTERNAL_TEST_THREAD_SFM_CANCEL_REQUESTS, &session_handle, sizeof(session_handle));

	return ASM_COMMON_STATUS_OK;
}

static void SFM_API_SESSION_CancelAllRequestsInternal(SFM_API_SESSION_HANDLE session_handle)
{

	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;

	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_CancelAllRequestsInternal");

	ASM_TEST_Time_DelayMilli(200);

	index=SFM_STUBS_FindEntryBySFMSession(session_handle);
	if(index!=SFM_STUBS_ILLEGAL_SESSION_INDEX)
	{
		sfm_stubs_sessions[index].sfm_rules_request_handle=SFM_API_REQUEST_HANDLE_INVALID;
		sfm_stubs_sessions[index].sfm_splice_request_handle=SFM_API_REQUEST_HANDLE_INVALID;
	}
	else
	{
		ASM_TEST_LOG_ERROR_1("SFM_API_SESSION_HANDLE=%d not found!",session_handle);
	}

	sfm_stubs_sessions[index].sfm_state_listener(session_handle,SFM_API_STATUS_CANCEL_ALL);
}

SYSTEM_STATUS SFM_API_SESSION_DestroySession(SFM_API_SESSION_HANDLE session_handle)
{
	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_DestroySession");
	ASM_TEST_LOG_LOW_REPORT_1("session_handle =%d", session_handle);

	ASM_TEST_ITC_PostMessage(E_EXTERNAL_TEST_THREAD_SFM_DESTROY_REQUEST, &session_handle, sizeof(session_handle));

	return ASM_COMMON_STATUS_OK;
	
}

static void SFM_API_SESSION_DestroySessionInternal(SFM_API_SESSION_HANDLE session_handle)
{
	int index=SFM_STUBS_ILLEGAL_SESSION_INDEX;
	
	DIAG_DECLARE_FUNCTION("SFM_API_SESSION_DestroySessionInternal");

	ASM_TEST_Time_DelayMilli(200);

	index=SFM_STUBS_FindEntryBySFMSession(session_handle);
	if(index==SFM_STUBS_ILLEGAL_SESSION_INDEX)
	{
		ASM_TEST_LOG_ERROR_1("SFM_API_SESSION_HANDLE=%d not found!",session_handle);
	}
	else
	{
		sfm_stubs_sessions[index].sfm_session_handle=SFM_API_SESSION_HANDLE_INVALID;
	}

	sfm_stubs_sessions[index].sfm_state_listener(session_handle,SFM_API_STATUS_SESSION_DESTROYED);
}

SYSTEM_STATUS SFM_API_MPEG_PrivateSectionRequest(SFM_API_SESSION_HANDLE session_handle,
                                                 SFM_API_MPEG_PrivateSectionFilter *filter_params,
                                                 SFM_API_REQUEST_HANDLE *request_handle)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;
	DIAG_DECLARE_FUNCTION("SFM_API_MPEG_PrivateSectionRequest");
	
	ASM_TEST_LOG_LOW_REPORT_1("session_handle =%d", session_handle);
    index=SFM_STUBS_FindEntryBySFMSession(session_handle);
	if(index!=SFM_STUBS_ILLEGAL_SESSION_INDEX)
	{
		sfm_request_handle_counter++;
		*request_handle = sfm_request_handle_counter;
		if(filter_params->tpid==SFM_STUBS_RULES_PID)
		{
			sfm_stubs_sessions[index].sfm_rules_request_handle=sfm_request_handle_counter;
		}
		else
		{
			sfm_stubs_sessions[index].sfm_splice_request_handle=sfm_request_handle_counter;
		}
		sfm_stubs_sessions[index].sfm_user_tag = filter_params->usertag;
	}
	else
	{
		ASM_TEST_LOG_ERROR_1("SFM_API_SESSION_HANDLE=%d not found!",session_handle);
		status = ASM_COMMON_STATUS_FAILURE;
	}
	
	return status;
	
}


SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestEx(SFM_API_SESSION_HANDLE session_handle,
                                                       SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                       bool persistent_request,
                                                       SFM_API_REQUEST_HANDLE *request_handle)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK; 
	int index = SFM_STUBS_ILLEGAL_SESSION_INDEX;
	DIAG_DECLARE_FUNCTION("SFM_API_MPEG_UserDefinedSectionRequestEx");
	
    index=SFM_STUBS_FindEntryBySFMSession(session_handle);
	if(index!=SFM_STUBS_ILLEGAL_SESSION_INDEX)
	{
		sfm_request_handle_counter++;
		*request_handle = sfm_request_handle_counter;
		if(filter_params->tpid==SFM_STUBS_RULES_PID)
		{
			sfm_stubs_sessions[index].sfm_rules_request_handle=sfm_request_handle_counter;
		}
		else
		{
			sfm_stubs_sessions[index].sfm_splice_request_handle=sfm_request_handle_counter;
		}
		sfm_stubs_sessions[index].sfm_user_tag = filter_params->usertag;
	}
	else
	{
		ASM_TEST_LOG_ERROR_1("SFM_API_SESSION_HANDLE=%d not found!",session_handle);
		status = ASM_COMMON_STATUS_FAILURE;
	}
	
	return status;
	
}




SYSTEM_STATUS SFM_API_MPEG_GetSection(SFM_API_SECTION_HANDLE section_handle,
                                      uint32_t *section_length,
                                      uint8_t **section_data)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	DIAG_DECLARE_FUNCTION("SFM_API_MPEG_GetSection");
	
	switch(section_handle)
	{
	case SFM_STUBS_RULES1_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules1;
	break;
	case SFM_STUBS_RULES2_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules2;
	break;
	case SFM_STUBS_RULES3_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules3;
	break;
	case SFM_STUBS_RULES4_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules4;
	break;
	case SFM_STUBS_RULES5_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules5;
	break;
	case SFM_STUBS_RULES6_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules6;
	break;
	case SFM_STUBS_RULES7_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules7;
	break;
	case SFM_STUBS_RULES8_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules8;
	break;
	case SFM_STUBS_RULES9_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules9;
	break;

	case SFM_STUBS_RULES201_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules201;
	break;
	case SFM_STUBS_RULES202_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules202;
	break;
	case SFM_STUBS_RULES203_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules203;
	break;
	case SFM_STUBS_RULES204_SECTION_HANDLE:
		*section_length = campaign_rules_length;
		*section_data = rules204;
		break;
	case SFM_STUBS_RULES205_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules205;
		break;
	case SFM_STUBS_RULES210_SECTION_HANDLE:
		*section_length = rules_length;
		*section_data = rules210;
		break;
	case SFM_STUBS_SPLICE1_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice1;
	break;
	case SFM_STUBS_SPLICE2_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice2;
	break;
	case SFM_STUBS_SPLICE3_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice3;
	break;
	case SFM_STUBS_SPLICE4_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice4;
	break;
	case SFM_STUBS_SPLICE5_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice5;
	break;
	case SFM_STUBS_SPLICE6_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice6;
	break;
	case SFM_STUBS_SPLICE7_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice7;
	break;
	case SFM_STUBS_SPLICE8_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice8;
	break;
	case SFM_STUBS_SPLICE9_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice9;
	break;
	case SFM_STUBS_SPLICE52_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice52;
	break;
	case SFM_STUBS_SPLICE53_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice53;
	break;
	case SFM_STUBS_SPLICE_NULL_60_SECTION_HANDLE:
		*section_length = splice_null_length;
		*section_data = splice_null60;
		break;
	case SFM_STUBS_SPLICE_NULL_61_SECTION_HANDLE:
		*section_length = splice_null_length;
		*section_data = splice_null61;
		break;
	case SFM_STUBS_SPLICE201_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice201;
	break;
	case SFM_STUBS_SPLICE202_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice202;
	break;
	case SFM_STUBS_SPLICE203_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice203;
	break;
	case SFM_STUBS_SPLICE204_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice204;
	break;
	case SFM_STUBS_SPLICE210_SECTION_HANDLE:
		*section_length = splice_length;
		*section_data = splice210;
	break;


	default:
	ASM_TEST_LOG_ERROR_1("Unknown section_handle=%d",section_handle);
	status = ASM_COMMON_STATUS_FAILURE;
	break;
	}
	
	return status;
	
}


SYSTEM_STATUS SFM_API_MPEG_DeleteSection(SFM_API_SECTION_HANDLE section_handle)
{
	return ASM_COMMON_STATUS_OK;
}
/* For tests purpose, to trigger sending of signal */
SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignal(void)
{
	int i=0;
	for(i=0;i<SFM_STUBS_MAX_SFM_SESSIONS;i++)
	{
	if(sfm_stubs_sessions[i].sfm_session_handle!=SFM_API_SESSION_HANDLE_INVALID && 
		sfm_stubs_sessions[i].sfm_session_listener!=NULL &&
		sfm_stubs_sessions[i].m_bSessionSuspended == false)
	{
		sfm_stubs_sessions[i].sfm_session_listener(sfm_stubs_sessions[i].sfm_rules_request_handle,
							ASM_COMMON_STATUS_OK,
							(AsmTestTriggerWithError==false?sfm_stubs_sessions[i].sfm_user_tag:1723729U),
							SFM_STUBS_RULES1_SECTION_HANDLE);
							}
	}
	return ASM_COMMON_STATUS_OK;
	
}

SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignal(void)
{
		int i=0;
	for(i=0;i<SFM_STUBS_MAX_SFM_SESSIONS;i++)
	{
	if(sfm_stubs_sessions[i].sfm_session_handle!=SFM_API_SESSION_HANDLE_INVALID && 
		sfm_stubs_sessions[i].sfm_session_listener!=NULL &&
		sfm_stubs_sessions[i].m_bSessionSuspended == false)
	{
		sfm_stubs_sessions[i].sfm_session_listener(sfm_stubs_sessions[i].sfm_splice_request_handle,
							ASM_COMMON_STATUS_OK,
							(AsmTestTriggerWithError==false?sfm_stubs_sessions[i].sfm_user_tag:1723729U),
							SFM_STUBS_SPLICE1_SECTION_HANDLE);
							}
	}
	return ASM_COMMON_STATUS_OK;
}

static int SFM_STUBS_FindFreeEntry(void)
{
	int i;
	int index=SFM_STUBS_ILLEGAL_SESSION_INDEX;
	for(i=0; i<SFM_STUBS_MAX_SFM_SESSIONS; i++)
	{
	  if(sfm_stubs_sessions[i].sfm_session_handle==SFM_API_SESSION_HANDLE_INVALID)
	  {
		index = i;
		break;
	  }
	}
	return index;
}
static int SFM_STUBS_FindEntryBySFMSession(SFM_API_SESSION_HANDLE sfm_handle)
{
int i;
int index=SFM_STUBS_ILLEGAL_SESSION_INDEX;
for(i=0; i<SFM_STUBS_MAX_SFM_SESSIONS; i++)
{
  if(sfm_stubs_sessions[i].sfm_session_handle==sfm_handle)
  {
	index = i;
	break;
  }
}
	return index;
}

SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(uint32_t nTestRulesNumber)
{
	SYSTEM_STATUS res = ASM_TEST_ITC_PostMessage(E_EXTERNAL_TEST_THREAD_SFM_RULES_SIGNALLING, &nTestRulesNumber, sizeof(nTestRulesNumber));
	
	if (SYSTEM_STATUS_IS_OK(res))
	{
		/* Add small delay here instead of in the multitude of callers of this function */
		ASM_TEST_Time_DelayMilli(200);
	}
	
	return res;
}

SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(uint32_t nTestSpliceNumber)
{
	return ASM_TEST_ITC_PostMessage(E_EXTERNAL_TEST_THREAD_SFM_SPLICE_SIGNALLING, &nTestSpliceNumber, sizeof(nTestSpliceNumber));
}
 
/* For tests purpose, to check no active session, for example when synamic status is disabled */
SYSTEM_STATUS SFM_TEST_API_MPEG_CheckNoSignaling(bool *pNoSignaling)
{
	int i = 0;
	DIAG_DECLARE_FUNCTION("SFM_TEST_API_MPEG_CheckNoSignaling");

	*pNoSignaling = true;

	for(i = 0; i < SFM_STUBS_MAX_SFM_SESSIONS; i++)
	{
		if( (sfm_stubs_sessions[i].sfm_session_handle != SFM_API_SESSION_HANDLE_INVALID) && 
			(sfm_stubs_sessions[i].sfm_session_listener != NULL) &&
			(sfm_stubs_sessions[i].m_bSessionSuspended == false))
		{
			ASM_TEST_LOG_LOW_REPORT_0("found active session to send signal!");
			*pNoSignaling = false;
			break;
		}
	}
	ASM_TEST_LOG_LOW_REPORT_1("*pNoSignaling %d", *pNoSignaling);
	return ASM_COMMON_STATUS_OK;
}

/* For tests purpose, to trigger sending of signal */
static SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignalNumInternal(uint32_t nTestRulesNumber)
{
	int i=0;

	for(i=0;i<SFM_STUBS_MAX_SFM_SESSIONS;i++)
	{
	if(sfm_stubs_sessions[i].sfm_session_handle!=SFM_API_SESSION_HANDLE_INVALID && 
		sfm_stubs_sessions[i].sfm_session_listener!=NULL &&
		sfm_stubs_sessions[i].m_bSessionSuspended == false)
	{
		printf("SFM_TEST_API_MPEG_TriggerSendingRulesSignalNumInternal: found active session to send signal!");
		sfm_stubs_sessions[i].sfm_session_listener(sfm_stubs_sessions[i].sfm_rules_request_handle,
							ASM_COMMON_STATUS_OK,
							(AsmTestTriggerWithError==false?sfm_stubs_sessions[i].sfm_user_tag:1723729U),
							nTestRulesNumber); /* it is equal to a correponding rules handle define */
							}
	}
	return ASM_COMMON_STATUS_OK;
	
}

static SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNumInternal(uint32_t nTestSpliceNumber)
{
		int i=0;

	ASM_TEST_Time_DelayMilli(200);

	for(i=0;i<SFM_STUBS_MAX_SFM_SESSIONS;i++)
	{
	if(sfm_stubs_sessions[i].sfm_session_handle!=SFM_API_SESSION_HANDLE_INVALID && 
		sfm_stubs_sessions[i].sfm_session_listener!=NULL &&
		sfm_stubs_sessions[i].m_bSessionSuspended == false)
	{
		sfm_stubs_sessions[i].sfm_session_listener(sfm_stubs_sessions[i].sfm_splice_request_handle,
							ASM_COMMON_STATUS_OK,
							(AsmTestTriggerWithError==false?sfm_stubs_sessions[i].sfm_user_tag:1723729U),
							nTestSpliceNumber+1000U);/* it is equal to a correponding rules handle define +1000*/
							}
	}
	return ASM_COMMON_STATUS_OK;
}


/*---------------------------------------------------------------------------*/
void SFM_TEST_ReceiveMessage (uint32_t event, 
							  const void *payload, 
							  uint32_t payloadsize)
{
	switch(event)
	{
	case E_EXTERNAL_TEST_THREAD_SFM_RULES_SIGNALLING:
		SFM_TEST_API_MPEG_TriggerSendingRulesSignalNumInternal(*((uint32_t*)(payload)));
		break;
	case E_EXTERNAL_TEST_THREAD_SFM_SPLICE_SIGNALLING:
		SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNumInternal(*((uint32_t*)(payload)));
		break;
	case E_EXTERNAL_TEST_THREAD_SFM_SUSPEND_REQUEST:
		SFM_API_SESSION_SuspendInternal(*((SFM_API_SESSION_HANDLE*)(payload)));
		break;
	case E_EXTERNAL_TEST_THREAD_SFM_CANCEL_REQUESTS:
		SFM_API_SESSION_CancelAllRequestsInternal(*((SFM_API_SESSION_HANDLE*)(payload)));
		break;
	case E_EXTERNAL_TEST_THREAD_SFM_DESTROY_REQUEST:
		SFM_API_SESSION_DestroySessionInternal(*((SFM_API_SESSION_HANDLE*)(payload)));
		break;
	default: 
		break;
	}
}

void ASM_TEST_SFM_SetTriggerWithErrorTag(bool bError)
{
	AsmTestTriggerWithError = bError;
}

