/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: xdebug.c $    $Revision: 13 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/27/04 6:22p $    $Modtime: 7/27/04 6:22p $

  \*****************************************************************************/

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* project include files */
#include "xdebug_ng.h"
#if !defined(XDEBUG_STANDALONE)
#include "xtvser_common.h"
#else												 /* XDEBUG_STANDALONE */
#include "xdebug.h"
#endif											 /* XDEBUG_STANDALONE */

#include "xtvtypes.h"
#include "xporting.h"
#if !defined(XDEBUG_STANDALONE)
#include "xt_t048.h"
#include "tdate.h"
#endif											 /* !XDEBUG_STANDALONE */

#include "xsnprintf.h"
#include "general.h"
#include "serialprint.h"

#if !defined(XDEBUG_STANDALONE)
#include "mil_debug_api.h"
#include "mil_xtv_xdebug_milestones.h"
#endif											 /* !XDEBUG_STANDALONE */

/* The rest of this file is only relevant if this is a D2S (or D2A) build */
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) &&  defined(XDEBUG_LEVEL_FATAL_ENABLED)

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("serialprint.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif

#define XDEBUG_SERIAL_BUFFER_15_16_FULL_SIZE	(XDEBUG_SERIAL_BUFFER_SIZE - (XDEBUG_SERIAL_BUFFER_SIZE >> 4))
#define XDEBUG_SERIAL_BUFFER_14_16_FULL_SIZE	(XDEBUG_SERIAL_BUFFER_SIZE - (XDEBUG_SERIAL_BUFFER_SIZE >> 3))
#define XDEBUG_SERIAL_BUFFER_12_16_FULL_SIZE	(XDEBUG_SERIAL_BUFFER_SIZE - (XDEBUG_SERIAL_BUFFER_SIZE >> 2))
#define XDEBUG_SERIAL_BUFFER_1_2_FULL_SIZE	    (XDEBUG_SERIAL_BUFFER_SIZE >> 1)
#define XDEBUG_SERIAL_BUFFER_1_16_FULL_SIZE	    (XDEBUG_SERIAL_BUFFER_SIZE >> 4)
typedef struct _Time_Stamp {
	XTIME           time;
	XUSHORT         block_no;
	XULONG          lost_msgs;
	XUCHAR          fullness;
} XDEBUG_TIME_STAMP;

/*****************************************************************************\
  \Variables
  \*****************************************************************************/

/*Start by having the pointer point to a real variable; when that value is updated, copy it. We can't initialize at compile time (since it could wind up pointing to something in the PM area as defined by an address, but it needs to be PM'ed so it's shared between the Master and Slave in Dual */
static XULONG   Temp_Lost_D2S_Msg;
static XULONG  *Xdebug_Lost_D2s_Msg = &Temp_Lost_D2S_Msg;

static XUCHAR   Print_Time_Stamp = 0u;

#ifdef XDEBUG_CONFIG_UART_BAUDRATE
/* The real algorithm is XDEBUG_CONFIG_UART_BAUDRATE * 125 / (10 * 1000). In order to prevent overflows, we'll do it this way (note that the baud rate is always a multiple of 100, so we don't lose any precision */
static XULONG   Bytes_Per_125ms = ((((XULONG) XDEBUG_CONFIG_UART_BAUDRATE / 100u) * 125u) / (100u));
#endif											 /* XDEBUG_CONFIG_UART_BAUDRATE */

static XULONG   Send_Out_Count = 0u;

#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
static XBOOL    Flush_in_Progress = XFALSE;
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

/*****************************************************************************\
  \Functions Prototypes
  \*****************************************************************************/
PRVFUNC XSTATUS Write_Binary_to_Serial(void *data, int len);
PRVFUNC void    Write_Post_Mortem(void);
PRVFUNC XSTATUS Write_To_Serial(XBOOL is_pm);

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/

/*===========================================================================*/
void            SERIALPRINT_XDEBUG_Ck_Ready(void)
{
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {

		Xdebug_Is_Ready = XFALSE;

		if ((XDEBUG_Init_Was_Called != XDEBUG_INITIALIZED) || (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_WARM_REBOOT_STATE) || (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_ABNORMAL_REBOOT_STATE)) {
			return;																		 /* No msgs are allowed after reboot in case of POST MORTEM (Abnoraml) */
		}

		if ((XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E)) && !XDEBUG_uart_ready) {
			return;																		 /* UART is not ready for messages yet */
		}
		Xdebug_Is_Ready = XTRUE;
	}
}

/*===========================================================================*/
XUCHAR         *SERIALPRINT_XDEBUG_get_buf(XUSHORT msg_len, XULONG level_flags, XULONG * msg_no)
{
	XUCHAR         *start_msg_p=NULL;
	XUCHAR         *stamp_p = NULL;
	long            bytes_in_buffer;
	XDEBUG_TIME_STAMP time_stamp;
	XDEBUG_DEFINE_FUNC(SERIALPRINT_XDEBUG_get_buf)
		;

	/* If we're planning on halting, don't allocate any new messages */
	if (LatestAssert.halt == XTRUE) {
		return NULL;
	}

	if (!Xdebug_Is_Ready) {
		(*Xdebug_Lost_D2s_Msg)++;
#ifdef XDEBUG_DEBUG
		if (!(*Xdebug_Lost_D2s_Msg & 0xFFu)) {
			if (XDEBUG_Init_Was_Called != XDEBUG_INITIALIZED) {
				XDEBUG_SERIAL_OUT("9999 ^00000000 !WRN -XDBG >**** XDEBUG Internal error: XDEBUG_Start() was not called!!\r\n");

				XDEBUG_Start();
			}
			XDEBUG_SERIAL_OUT1("9999 ^00000000 !WRN -XDBG >Xdebug is not ready, check XDEBUG_Int() and XDEBUG_Start() lost=%lu\r\n", *Xdebug_Lost_D2s_Msg);
		}
#endif
		return NULL;
	}
#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
	if (Flush_in_Progress == XTRUE) {
		return NULL;
	}
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

	bytes_in_buffer = (long) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (long) XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];

	if (bytes_in_buffer < 0) {
		bytes_in_buffer += (long) XDEBUG_SERIAL_BUFFER_SIZE;
	}
#if !defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) || defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL)
	/* In Debug on Demand, we always accept new messages, no matter what */
	if ((XULONG) bytes_in_buffer > (XDEBUG_SERIAL_BUFFER_SIZE - (3u * XDEBUG_MAX_MSG_LEN))) {	/* Make sure the buffer is not full */
		(*Xdebug_Lost_D2s_Msg)++;
		if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) SHOW_LOST_MSGS_GAP_E)) {
			XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS]++;
		}
		return NULL;
	}
	if (((XULONG) bytes_in_buffer > XDEBUG_SERIAL_BUFFER_15_16_FULL_SIZE) && !(level_flags & (XDEBUG_LEVEL_ERROR_GROUP | XDEBUG_LEVEL_MILESTONE))) {
		if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) SHOW_LOST_MSGS_GAP_E)) {
			XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS]++;
		}
		(*Xdebug_Lost_D2s_Msg)++;
#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_AUTOMATIC_FLUSH)
		/* Trigger a flush */
		Flush_in_Progress = XTRUE;
		Unit_Test_Code = DUMP_BUFFER_SMART;
		XDEBUG_Check_Unit_Test = XTRUE;
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_AUTOMATIC_FLUSH */
		return NULL;
	}
#endif											 /* !defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) || defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) */

	if (!(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
		START_CRITICAL;
	}

	/* We have to check now, not after we set the start_msg_p !!! */
	if (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] >= XDEBUG_SERIAL_BUFFER_END) {
		XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = XDEBUG_SERIAL_BUFFER_START;
		XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = REVERSE;
		XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS] = SERIAL_BUF_SIG_MAGIC;
	}

	if (!Print_Time_Stamp++) {

		stamp_p = (XUCHAR *) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];

		time_stamp.block_no = (XUSHORT) XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER]++;

		if (!(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E))) {

			XDEBUG_Memory_Flags[CUR_MSGS_IN_POS]++;

			bytes_in_buffer = (long) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (long) XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];

			if (bytes_in_buffer < 0) {
				bytes_in_buffer += (long) XDEBUG_SERIAL_BUFFER_SIZE;
			}

			/* Prepare the timestamp details */
			time_stamp.fullness = (XUCHAR) (((XULONG) bytes_in_buffer * 100u) / XDEBUG_SERIAL_BUFFER_SIZE);
			time_stamp.lost_msgs = *Xdebug_Lost_D2s_Msg;
			*Xdebug_Lost_D2s_Msg = 0u;

			/* Save space for the timestamp, including the minimal CQ 14806 header */
			stamp_p[XDEBUG_MSG_SOM_POS] = XDEBUG_SOM;
			stamp_p[XDEBUG_MSG_LEN_POS] = 0u;
			XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] += sizeof (XDEBUG_TIME_STAMP) + XDEBUG_MSG_OVERHEAD_LEN;

			if (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] >= XDEBUG_SERIAL_BUFFER_END) {
				XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = XDEBUG_SERIAL_BUFFER_START;
				XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = REVERSE;
				XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS] = SERIAL_BUF_SIG_MAGIC;	/* One full buffer stamp */
			}
		}
	}

	start_msg_p = (XUCHAR *) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];

	if (!msg_len || (msg_len > XDEBUG_MAX_MSG_LEN)) {
		msg_len = XDEBUG_MAX_MSG_LEN;
	}

	XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] += (XULONG) msg_len + XDEBUG_MSG_OVERHEAD_LEN;

	if (level_flags & XDEBUG_RAW_MSG_FLAG) {
		*msg_no = XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS];	/* Just to know if it was taken */
	} else {
		*msg_no = XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS]++;
	}

	XDEBUG_Memory_Flags[CUR_MSGS_IN_POS]++;

	/* CQ14806 - the full explanation!
	 * We add a basic header here (with an illegal length of 0), so that we can handle the following cases. Note that this is only relevant where we receive prints from a lower priority task; otherwise, this can't happen!
	 * Flush                  Print(lower priority!)
	 *                        get_buf
	 *                        printf
	 * reaches the message
	 * sees no header; skips
	 * <lost sync>
	 * <print old msg>
	 *                        print header (possibly damaging a new message
	 *
	 * If the print task is in a higher priority, this will never happen, since there will be no context switch. This also doesn't happen in normal D2S or D2D, since there are many sleeps. It only happens in non-throttled IP which is not _too_ fast, since then, it's possible for the flush task to catch up.
	 */
	start_msg_p[XDEBUG_MSG_SOM_POS] = XDEBUG_SOM;
	start_msg_p[XDEBUG_MSG_LEN_POS] = 0u;

	if (!(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
		END_CRITICAL;
	}

	if (stamp_p != NULL) {

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && !defined(XDEBUG_STANDALONE)
		if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] >= (XULONG) XDEBUG_DISK_INIT_STATE) {
			if (XSTATUS_OK != TDATE_GetCurrent(&time_stamp.time)) {
				time_stamp.time.time = 0u;
			}
		} else {
			time_stamp.time.time = 0u;
		}
#else												 /* on XTVSER_CONFIG_MW_MI_SLAVE or in a standalone mode (either) */
		time_stamp.time.time = 0u;
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE or in a standalone mode */

		if (!(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E))) {
			if (stamp_p[XDEBUG_MSG_SOM_POS] == XDEBUG_SOM) {
				memcpy(stamp_p + XDEBUG_MSG_HEADER_LEN, &time_stamp, sizeof (XDEBUG_TIME_STAMP));
				stamp_p[XDEBUG_MSG_OFC_LEVELS_POS] = XDEBUG_GET_OFC_LEVELS_VALUE(XDEBUG_LEVEL_MILESTONE);
				stamp_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_NO_ENCRYPT_FLAG) | XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_TIME_STAMP_FLAG);
				stamp_p[XDEBUG_MSG_USR_LEVELS_POS] = 0u;
				stamp_p[XDEBUG_MSG_USR_FLAGS_POS] = 0u;
				stamp_p[XDEBUG_MSG_LEN_POS] = (XUCHAR) sizeof (XDEBUG_TIME_STAMP);	/* set the message len */
			}
		} else {
#ifdef XDEBUG_CONFIG_READ_D2D
			if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
			{
				XDEBUG_SERIAL_OUT2("9999 ^00000000 !MIL -XDBG >#### XDEBUG START block=%d, stamp %s\r\n", (int) time_stamp.block_no, XDEBUG_Get_Current_Time(&time_stamp.time, XFALSE));
			}
		}
	}

	return start_msg_p;
}

/*---------------------------------------------------------------------------*/
/** @brief Write a binary message to the serial port (translate to ASCII) 
  @param[in] data The data
  @param[in] len  Length of the data
  @return #XSTATUS_OK             Upon successful completion.
  */
PRVFUNC XSTATUS Write_Binary_to_Serial(void *data, int len)
	/*---------------------------------------------------------------------------*/
{
	char            ascii[XDEBUG_MAX_MSG_LEN];
	int             cur_pos = 0;
	XUCHAR          cur_byte;
	char           *cur_msg_p = (char *) data;
	XDEBUG_DEFINE_FUNC(Write_Binary_to_Serial)
		;
#ifdef XDEBUG_CONFIG_READ_D2D
	if (!Exclusive_UART) {
#endif											 /* XDEBUG_CONFIG_READ_D2D */
		for (cur_pos = 0; (cur_pos < len) && (((2 * cur_pos) + 1) < ((int) sizeof (ascii) - 3)); cur_pos++) {
			cur_byte = ((XUCHAR) cur_msg_p[cur_pos] & 0xF0u) >> 4u;
			ascii[2 * cur_pos] = (cur_byte < 10u) ? ((char) cur_byte + (char) '0') : (((char) cur_byte - (char) 10)
					+ (char) 'A');
			cur_byte = ((XUCHAR) cur_msg_p[cur_pos] & 0x0Fu);
			ascii[(2 * cur_pos) + 1] = (cur_byte < 10u) ? ((char) cur_byte + (char) '0') : (((char) cur_byte - (char) 10) + (char) 'A');
		}
		ascii[2 * cur_pos] = '\r';
		ascii[(2 * cur_pos) + 1] = '\n';
		ascii[(2 * cur_pos) + 2] = '\0';
		XDEBUG_SERIAL_OUT(ascii);
#ifdef XDEBUG_CONFIG_READ_D2D
	}
#endif											 /* XDEBUG_CONFIG_READ_D2D */
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
/** @brief Write a message to the serial port
  @return #XSTATUS_OK             Upon successful completion.
  */
PRVFUNC XSTATUS Write_To_Serial(XBOOL is_pm)
	/*---------------------------------------------------------------------------*/
{
	XUCHAR         *cur_msg_p;
	XUCHAR         *p;
	XUCHAR          msg_size;
	XUSHORT         real_size;
	XDEBUG_TIME_STAMP time_stamp;
	XUSHORT         offset;
#ifdef XDEBUG_CONFIG_UART_BAUDRATE
	XULONG          start_delay_ms;
	XULONG          end_delay_ms;
#endif											 /* XDEBUG_CONFIG_UART_BAUDRATE */
	XDEBUG_DEFINE_FUNC(Write_To_Serial)
		;

	cur_msg_p = (XUCHAR *) XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];

	if (*cur_msg_p != XDEBUG_SOM) {
		p = cur_msg_p;
		for (msg_size = 0u; msg_size < XDEBUG_MAX_MSG_LEN; msg_size++) {
			if (*p == XDEBUG_SOM) {
				break;
			}
			if ((XULONG) p == XDEBUG_Memory_Flags[CUR_BUFFER_P_POS]) {
				XDEBUG_SERIAL_OUT1("9999 ^00000000 !WRN -XDBG >**** Hit IN pointer (0x%lX) while looking for SOM\r\n", (XULONG) p);
				break;
			}
			p++;
		}
		{
			if (!(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E))) {
				*(p - 1) = (XUCHAR) '\0';								 /* So we can print what we lost; for debugging */
				XDEBUG_SERIAL_OUT1("9999 ^00000000 !WRN -XDBG >**** XDEBUG buffer out of sync1 lost=%d\r\n", msg_size);
#if defined(XDEBUG_MILESTONES)
				{
					MIL_LOG_1(1, LOST_SYNC__BYTES_LOST_d, msg_size);
				}
#endif											 /* XDEBUG_MILESTONES */
			}
		}
		XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] += msg_size;
		return XSTATUS_ERROR;
	}

	while (cur_msg_p[XDEBUG_MSG_LEN_POS] == 0u) {
		if (is_pm == XTRUE) {
			/* No sense in waiting for something that can't be updated */
			XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] += XDEBUG_MSG_OVERHEAD_LEN;
			XDEBUG_Memory_Flags[CUR_MSGS_IN_POS]++;
			return XSTATUS_ERROR;
		}
		X_NDS_OS_Time_Delay(Delay_of_125ms);
		XDEBUG_SERIAL_OUT2("9999 ^00000000 !WRN -XDBG >**** Waiting for legal length. Flush at 0x%lX, input at 0x%lX\r\n", XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS], XDEBUG_Memory_Flags[CUR_BUFFER_P_POS]);
	}
	msg_size = cur_msg_p[XDEBUG_MSG_LEN_POS];
	real_size = msg_size;

	if (!(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E))) {
		if (msg_size == XDEBUG_MAX_MSG_LEN) {
			if (cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_BINARY_DATA_FLAG)) {
				/* A binary message must have a proper length! Note that the next message will be out of sync */
				XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]++;	/* Just a little, so we don't enter an infinate loop */
				XDEBUG_SERIAL_OUT1("9999 ^00000000 !ERR -XDBG >**** Binary message at 0x%lX must have a legal size (next msg will be OOS)!\r\n", XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] - 1u);
				return XSTATUS_ERROR;
			}

			real_size = (XUSHORT) strlen((char *) cur_msg_p + XDEBUG_MSG_START_LEN);
		}

		if (cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_TIME_STAMP_FLAG)) {

			memcpy(&time_stamp, cur_msg_p + XDEBUG_MSG_HEADER_LEN, sizeof (XDEBUG_TIME_STAMP));

			real_size = (XUSHORT) xsnprintf(XDEBUG_Tmp_Buf, sizeof (XDEBUG_Tmp_Buf), HEADER_TIME_STR, time_stamp.block_no, time_stamp.lost_msgs, time_stamp.fullness, XDEBUG_Get_Current_Time(&time_stamp.time, XFALSE));
			if (real_size > (XUSHORT) sizeof (XDEBUG_Tmp_Buf)) {
				real_size = (XUSHORT) sizeof (XDEBUG_Tmp_Buf);
			}

			XDEBUG_SERIAL_OUT(XDEBUG_Tmp_Buf);

			/* If we have an assert to print, and it's already been printed, then we can remind the user about */
			if ((FirstAssert.line != 0) && (FirstAssert.printed == XTRUE)) {
				real_size += (XUSHORT) xsnprintf(XDEBUG_Tmp_Buf, sizeof (XDEBUG_Tmp_Buf), HEADER_TIME_STR2, FirstAssert.filename, FirstAssert.line, FirstAssert.text);
				XDEBUG_SERIAL_OUT(XDEBUG_Tmp_Buf);
			}
#if !defined(XDEBUG_STANDALONE)
			MIL_LOG_3(time_stamp.lost_msgs ? 1 : 0, START_NEW_BLOCK__BLOCK_NO_d_LAST_BLOCK_LOST_d_BUFFER_FULLNESS_d, time_stamp.block_no, time_stamp.lost_msgs, time_stamp.fullness);
#endif											 /* !XDEBUG_STANDALONE */
		} else {

#ifdef XDEBUG_DEBUG
			if (!(cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_UART_MSG_FLAG)))
#endif
			{

				/* We use the RAW flag to indicate that the newline was embedded. If the message was originally RAW but had to be chopped, this flag will have been unset in Check_Ending */
				if (!(cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_RAW_MSG_FLAG))) {
					p = cur_msg_p + XDEBUG_MSG_HEADER_LEN;
					for (offset = real_size; offset != 0u; offset--) {
						if ((*(p + offset) == (XUCHAR) '\0') || (*(p + offset) == (XUCHAR) '\r') || (*(p + offset) == (XUCHAR) '\n')) {
							/* Keep checking */
							continue;
						} else {
							break;
						}
					}
					if (offset == real_size) {
						/* This should not happen! Not sure yet what it means if it does... */
						/* This used to mean a message got chopped; let's assume it still does. Back up offset a little to have room for the newlines */
						XDEBUG_SERIAL_OUT2("9999 ^00000000 !WRN -XDBG >**** No NULL, \\r, or \\n found! Offset = realsize = %d at 0x%lX\r\n", offset, (XULONG) p);
						offset -= 3u;
						*(p + offset) = (XUCHAR) '>';
					}
					*(p + offset + 1u) = (XUCHAR) '\r';
					*(p + offset + 2u) = (XUCHAR) '\n';
					*(p + offset + 3u) = (XUCHAR) '\0';
				}
				if (cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_BINARY_DATA_FLAG)) {
					if (!(cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_RAW_MSG_FLAG)) || (((real_size * 2u) + 3u) < XDEBUG_MAX_MSG_LEN)) {
						/* Binary message must meet certain criteria */
						XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] += (XULONG) real_size + XDEBUG_MSG_OVERHEAD_LEN;
						return XSTATUS_ERROR;
					}
					(void) Write_Binary_to_Serial(cur_msg_p + XDEBUG_MSG_HEADER_LEN, (int) real_size);
				} else {
#ifdef XDEBUG_CONFIG_NETWORKING
					if (XDEBUG_Memory_Flags[D2S_DEST_POS] == E_TARGET_UDP) {
						Send_to_UDP((char *) cur_msg_p + XDEBUG_MSG_HEADER_LEN);
					} else if (XDEBUG_Memory_Flags[D2S_DEST_POS] == E_TARGET_TCP) {
						Send_to_TCP((char *) cur_msg_p + XDEBUG_MSG_HEADER_LEN);
					} else if (XDEBUG_Memory_Flags[D2S_DEST_POS] == E_TARGET_SERIAL) {
#endif											 /* XDEBUG_CONFIG_NETWORKING */
#ifdef XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST
						XDEBUG_PrintBufferStatus("<-");
#else												 /* !XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST */

						XDEBUG_SERIAL_OUT((char *) cur_msg_p + XDEBUG_MSG_HEADER_LEN);

#endif											 /* XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST */
#ifdef XDEBUG_CONFIG_NETWORKING
					} else {
						XDEBUG_SERIAL_OUT1("Error: invalid D2S_DEST_POS value: 0x%lX!\n", XDEBUG_Memory_Flags[D2S_DEST_POS]);
					}
#endif											 /* XDEBUG_CONFIG_NETWORKING */
				}																				 /* !binary */
			}

			/* !UART_MSG */
			/* Once this message has been printed, we can now begin to remind the user about it */
			if (cur_msg_p[XDEBUG_MSG_USR_FLAGS_POS] & XDEBUG_GET_USR_FLAGS_VALUE(XDEBUG_ABORT_FLAG)) {
				FirstAssert.printed = XTRUE;
			}
		}																						 /* !Timestamp */

#ifdef XDEBUG_CONFIG_UART_BAUDRATE							 /* Needed only if the task is not blocked! */
#ifdef XDEBUG_CONFIG_NETWORKING
		if (XDEBUG_Memory_Flags[D2S_DEST_POS] == E_TARGET_SERIAL) {
#endif											 /* XDEBUG_CONFIG_NETWORKING */
			Send_Out_Count += (XULONG) real_size + Xdebug_Msg_Tail_Len;

			if (Send_Out_Count > Bytes_Per_125ms) {
				start_delay_ms = XDEBUG_get_time_in_ms();
				X_NDS_OS_Time_Delay(Delay_of_125ms);		 /* Delay of 125 ms */
				end_delay_ms = XDEBUG_get_time_in_ms();
				if (end_delay_ms > start_delay_ms) {
					end_delay_ms = end_delay_ms - start_delay_ms;
				} else {
					end_delay_ms = (XDEBUG_MAX_MS_SIZE + end_delay_ms) - start_delay_ms;
				}

				if (end_delay_ms > 1000u) {
					end_delay_ms = 1000u;
				}

				Bytes_Per_125ms = ((XULONG) XDEBUG_CONFIG_UART_BAUDRATE * end_delay_ms) / (10u * 1000u);
				Send_Out_Count = 0u;
			}
#ifdef XDEBUG_CONFIG_NETWORKING
		}																						 /* Target == E_TARGET_SERIAL */
#endif											 /* XDEBUG_CONFIG_NETWORKING */
#endif											 /* XDEBUG_CONFIG_UART_BAUDRATE */
	}

	XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] += ((XULONG) msg_size + XDEBUG_MSG_OVERHEAD_LEN);

	if (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] >= XDEBUG_SERIAL_BUFFER_END) {
		XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] = (XULONG) XDEBUG_SERIAL_BUFFER_START;
		XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = NORMAL;
		XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS] = SERIAL_BUF_SIG_MAGIC;	/* One full buffer stamp */
	}

	/* There can only be an overflow if the direction is NORMAL */
	if ((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == NORMAL) && (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] < XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS])) {
		XDEBUG_SERIAL_OUT2("9999 ^00000000 !WRN -XDBG >**** Yikes; OUT (%lX) passed IN (%lX)\r\n", XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS], XDEBUG_Memory_Flags[CUR_BUFFER_P_POS]);
		XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];
	}

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
/** @brief Write the PM dump 
  @return #XSTATUS_OK             Upon successful completion.
  */
PRVFUNC void Write_Post_Mortem(void)
	/*---------------------------------------------------------------------------*/
{
#ifdef XDEBUG_DEBUG
	XDEBUG_SERIAL_OUT2("9999 ^00000000 !MIL -XDBG >#### XDEBUG PM cur_p=0x%lX, end_buf=0x%lX\r\n", XDEBUG_Memory_Flags[CUR_BUFFER_P_POS], XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]);

	XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### XDEBUG PM full_buf=0x%lX\r\n", XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS]);
#endif

	if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) SMART_POST_MORTEM_E)) {
		SERIALPRINT_Write_Current_Buffer(XTRUE, XDEBUG_CONFIG_SMART_POST_MORTEM_BACKUP);
	} else {
		SERIALPRINT_Write_Current_Buffer(XFALSE, 0u /* Not relevant */ );
	}
	return;
}

/*===========================================================================*/
PUBFUNC void SERIALPRINT_Write_Current_Buffer(XBOOL minimal, XULONG overlap)
{
	XUCHAR         *cur_msg_p;
	XULONG          backup_distance = 0u;
	XULONG          serial_buffer_size;
	XUCHAR          sync_errors = 0u;

	XULONG          end_offset;
	XBOOL           check_for_end;
	/* just to make sure - not to be in forever loop */
	XULONG          max_msgs = (XDEBUG_SERIAL_BUFFER_SIZE) / XDEBUG_MSG_OVERHEAD_LEN;
	XDEBUG_DEFINE_FUNC(SERIALPRINT_Write_Current_Buffer)
		;

#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
	XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >**** Flush Started\r\n");
	XDEBUG_MILESTONE_0(0u, "Flush started");
	Flush_in_Progress = XTRUE;
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

	if (minimal == XFALSE) {
		/* We always want to dump the full buffer */
		if (XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS]) {	/* There was one full buffer before reboot */
			/* We'll start from 1 byte after the last position written, and read until the last position written */
			cur_msg_p = (XUCHAR *) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] + 1u;
			serial_buffer_size = XDEBUG_SERIAL_BUFFER_SIZE;
			check_for_end = XFALSE;
		} else {
			/* If we haven't filled an entire buffer, then we start from the beginning */
			XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] = (XULONG) XDEBUG_SERIAL_BUFFER_START;
			cur_msg_p = (XUCHAR *) XDEBUG_SERIAL_BUFFER_START;
			serial_buffer_size = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_SERIAL_BUFFER_START;
			check_for_end = XTRUE;
		}
	} else {
		/* If R < W, then add SIZE to R. Then, find MIN(R-W,CONFIG), and go back by that amount. If that causes a wraparound, handle it. In this case, we can never overrun the W pointer. */

		/* We'll reuse cur_msg_p as a temporary variable here */
		if (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] < XDEBUG_Memory_Flags[CUR_BUFFER_P_POS]) {
			cur_msg_p = (XUCHAR *) (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] + XDEBUG_SERIAL_BUFFER_SIZE);
		} else {
			cur_msg_p = (XUCHAR *) XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];
		}

		/* Compute the distance to retreat */
		if (((XULONG) cur_msg_p - (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] + 1u)) < overlap) {
			backup_distance = (XULONG) cur_msg_p - (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] + 1u);
		} else {
			backup_distance = overlap;
		}

		/* Actually backup */
		cur_msg_p = (XUCHAR *) (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] - backup_distance);

		/* If we went too far, handle the wraparound case */
		if ((XULONG) cur_msg_p < XDEBUG_SERIAL_BUFFER_START) {
			cur_msg_p += XDEBUG_SERIAL_BUFFER_SIZE;
		}

		if (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] < (XULONG) cur_msg_p) {
			/* If we have a loop still to process */
			serial_buffer_size = (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (XULONG) cur_msg_p) + XDEBUG_SERIAL_BUFFER_SIZE;
			check_for_end = XFALSE;
		} else {
			/* No loop around required */
			serial_buffer_size = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (XULONG) cur_msg_p;
			check_for_end = XTRUE;
		}
	}

	/* Check for Start Of Message (XDEBUG_SOM) */

	while ((*cur_msg_p) != XDEBUG_SOM) {
		if ((XULONG) cur_msg_p > (XDEBUG_SERIAL_BUFFER_END + XDEBUG_MAX_MSG_LEN)) {
			cur_msg_p = (XUCHAR *) XDEBUG_SERIAL_BUFFER_START;
			continue;
		}
		cur_msg_p++;
		serial_buffer_size--;
		if (!serial_buffer_size) {
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT("9999 ^00000000 !WRN -XDBG >**** XDEBUG serial buffer is empty\r\n");
#endif
			return;
		}
	}

	START_CRITICAL;

	XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] = (XULONG) cur_msg_p;
	end_offset = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];
	if (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] > XDEBUG_Memory_Flags[CUR_BUFFER_P_POS]) {
		XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = REVERSE;
	} else {
		XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = NORMAL;
	}

	END_CRITICAL;
#ifdef XDEBUG_DEBUG
	XDEBUG_SERIAL_OUT2("9999 ^00000000 !MIL -XDBG >#### XDEBUG PM start_offset=0x%lX, end_offset=0x%lX\r\n", XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS], end_offset);

	XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### XDEBUG PM check_for_end=%d\r\n", check_for_end);
#endif

	while (XTRUE) {

		if (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] <= end_offset) {
			check_for_end = XTRUE;										 /* Set the end case */
		}

		if (check_for_end && (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] >= end_offset)) {
			break;																		 /* we did go around the buffer once */
		}

		if (Write_To_Serial(XTRUE) != XSTATUS_OK) {
			sync_errors++;
		}

		if (sync_errors >= MAX_OUT_OF_SYNC) {
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT("9999 ^00000000 !WRN -XDBG >**** XDEBUG Too many sync_errors quit POST MORTEM\r\n");
#endif
			break;
		}

		if (max_msgs-- == 0u) {											 /* Just to make sure we are not in forever loop (because of a bug) */
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT1("9999 ^00000000 !WRN -XDBG >**** XDEBUG Internal error line=%d\r\n", __LINE__);
#endif
			break;
		}
	}
#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
	XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >**** Flush Finished\r\n");
	XDEBUG_MILESTONE_0(0u, "Flush finished");
	Flush_in_Progress = XFALSE;
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

}

/*===========================================================================*/
void SERIALPRINT_Abnormal_Dump()
{
	XDEBUG_DEFINE_FUNC(SERIALPRINT_Abnormal_Dump)
		;
	XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### XDEBUG Dump POST MORTEM buffer (check for duplication)\r\n");

	Write_Post_Mortem();

	XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### XDEBUG End POST MORTEM dump \r\n");
}

/*===========================================================================*/
/*lint -save -esym(818,v) *//* Can't be const */
void SERIALPRINT_FlushMemMain(void *v)
	/*lint -restore */
{
	XUCHAR          delay_1 = 0u;
	XDEBUG_DEFINE_FUNC(SERIALPRINT_FlushMemMain)
		;

	/* Fixed prototype - unused variable */
	(void) v;

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_SERIAL_NORMAL_RUN_STATE;
	}

	XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "SERIAL_FlushMemMain Started: Lost=%lu bytes_in_buffer=%lu", *Xdebug_Lost_D2s_Msg, XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]);

	while (XTRUE) {

		XDEBUG_last_run_time = XDEBUG_get_time_in_ms();

		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] != UART_TYPE_BUF_MAGIC) {
			/* If the buffer type is NONE, then there's no function that can run a unit test (which also means no one to turn debug back on! We'll use D2S since it's a lower priority than D2D */
			if (XDEBUG_Check_Unit_Test && (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == NONE_TYPE_BUF_MAGIC)) {
				XDEBUG_Check_Unit_Test = XFALSE;
				XDEBUG_Perform_Unit_Test();
			}
			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
			continue;
		}

		if (XDEBUG_Check_Unit_Test) {
			XDEBUG_Check_Unit_Test = XFALSE;
			XDEBUG_Perform_Unit_Test();
			continue;
		}
#ifdef XDEBUG_CONFIG_NETWORKING_MENU
		RUNTIME_CheckIPMenu();
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */

		/* If our buffers are equal (or, *gasp*, passed), delay and loop */
		START_CRITICAL;
		if (((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == NORMAL) && (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] >= XDEBUG_Memory_Flags[CUR_BUFFER_P_POS])
			) || ((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == REVERSE) && (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] <= XDEBUG_Memory_Flags[CUR_BUFFER_P_POS])
				)
		   ) {
			END_CRITICAL;

			X_NDS_OS_Time_Delay(Delay_of_125ms);
			Send_Out_Count = 0u;
			if (XDEBUG_Memory_Flags[XDEBUG_EMPTY_BUF_POS]) {
				XDEBUG_Memory_Flags[XDEBUG_EMPTY_BUF_POS]--;
			}
			continue;
		} else {
			END_CRITICAL;
		}

		/* If the buffers are close, slow down the debug slightly (to reduce the chance of hitting CQ 14806 */
		START_CRITICAL;
		if (((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == NORMAL) && ((XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]) < (3u * XDEBUG_MAX_MSG_LEN))
			) || ((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == REVERSE) && (((XDEBUG_SERIAL_BUFFER_SIZE + XDEBUG_Memory_Flags[CUR_BUFFER_P_POS]) - XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]) < (3u * XDEBUG_MAX_MSG_LEN))
				)
		   ) {
			END_CRITICAL;

			if (!delay_1) {
				delay_1++;
				X_NDS_OS_Time_Delay(Delay_of_125ms);
				Send_Out_Count = 0u;
				continue;
			}

		} else {
			END_CRITICAL;
		}
		delay_1 = 0u;
		XDEBUG_Memory_Flags[XDEBUG_EMPTY_BUF_POS] = XDEBUG_EMPTY_BUF_COUNT;
#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
		/* Do Nothing, but yield */
		X_NDS_OS_Time_Delay(Delay_of_125ms);
#else
		(void) Write_To_Serial(XFALSE);
#endif											 /* defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) */

	}
}

/*===========================================================================*/
void SERIALPRINT_Local_Init()
{
	XDEBUG_DEFINE_FUNC(SERIALPRINT_Local_Init)
		;

	Xdebug_Lost_D2s_Msg = &XDEBUG_Memory_Flags[D2S_LOCAL_LOST_MSGS];
	*Xdebug_Lost_D2s_Msg = Temp_Lost_D2S_Msg;
	Xdebug_Msg_Tail_Len = XDEBUG_D2S_MSG_TAIL_LEN;

	/* Initialize global D2D parameters */
#if !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	/* Ignore the return value, since there's nothing we can do here... */
	(void) DISKPRINT_SetOutputDisk(XDEBUG_CONFIG_FS_ROOT, XFALSE);
#endif
	if ((XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_WARM_REBOOT_STATE) || (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_ABNORMAL_REBOOT_STATE)) {
		return;
	}

	XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = NORMAL;
	XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS] = 0u;

	XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] = UART_TYPE_BUF_MAGIC;

	XDEBUG_Memory_Flags[XDEBUG_EMPTY_BUF_POS] = XDEBUG_EMPTY_BUF_COUNT;

	XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] = XDEBUG_SERIAL_BUFFER_START);
}

/*===========================================================================*/
void SERIALPRINT_check_sanity()
{

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] != UART_TYPE_BUF_MAGIC) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;																			 /* In wrong state - possibly becuase disk load was before */
	}

	if ((XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] < XDEBUG_SERIAL_BUFFER_START) || (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] > XDEBUG_SERIAL_BUFFER_END)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}

	if ((XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] < XDEBUG_SERIAL_BUFFER_START) || (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] > XDEBUG_SERIAL_BUFFER_END)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}

	if ((XDEBUG_Memory_Flags[XDEBUG_STATE_POS] < (XULONG) XDEBUG_SERIAL_INIT_STATE) || (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] > (XULONG) XDEBUG_SERIAL_LAST_STATE)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}

	if ((XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS] != SERIAL_BUF_SIG_MAGIC) && XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS]) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}
	if ((XDEBUG_Memory_Flags[D2S_DEST_POS] != E_TARGET_SERIAL) && (XDEBUG_Memory_Flags[D2S_DEST_POS] != E_TARGET_UDP) && (XDEBUG_Memory_Flags[D2S_DEST_POS] != E_TARGET_TCP)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}
}
#endif											 /* defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) &&  defined(XDEBUG_LEVEL_FATAL_ENABLED) */
