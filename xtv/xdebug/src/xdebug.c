/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  \*****************************************************************************/

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#if defined(XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM)
#include <sys/ipc.h>
#ifdef __ANDROID__
#include <linux/shm.h>
#else
#include <sys/shm.h>
#endif
#include <sys/stat.h>
#include <errno.h>
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM */

#if defined(XDEBUG_CONFIG_POST_MORTEM_LINUX)
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_LINUX */

/* project include files */
#include "xdebug_ng.h"
#ifdef XDEBUG_MILESTONES
#include "mil_debug_api.h"
#endif											 /* XDEBUG_MILESTONES */
#if !defined(XDEBUG_STANDALONE)
#include "xtvser_common.h"
#else												 /* XDEBUG_STANDALONE */
#include "xdebug.h"
#endif											 /* XDEBUG_STANDALONE */

#include "xtvtypes.h"
#include "xporting.h"
#if !defined(XDEBUG_STANDALONE)
#include "xt_t048.h"
#endif
#include "xsnprintf.h"
#if !defined(XDEBUG_STANDALONE)
#include "tdate.h"
#endif											 /* !XDEBUG_STANDALONE */
#include "xdebug_ng.h"
#include "general.h"
#if !defined(XDEBUG_STANDALONE)
#include "xtv1_037.h"
#include "meta_def.h"
#endif											 /* !XDEBUG_STANDALONE */

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_VAR(XDBG)
	XDEBUG_DEFINE_FILE("xdebug.c", XDBG)

#if 0 /* Reset indentation from the macros above */
	;
	;
#endif

#if defined(XDEBUG_STANDALONE) || defined(XTVSER_CONFIG_MW_MI_SLAVE)
#undef XDEBUG_CONFIG_SSP_SUPPORT
#endif
	/* Backwards Compatibility for XTV6 -- to be removed after XTV6 1.0.9 is available */
#ifndef _OS_COMP_TASK_DEF_H_
#define E_XTV_XDBGD2D_TASK_PRIORITY X_NDS_OS_PRIORITY_77
#define E_XTV_XDBGD2S_TASK_PRIORITY X_NDS_OS_PRIORITY_99
#endif
#if defined (XTVSER_CONFIG_PROJECT_DIRECTV)
#define D2D_TASK_PRIORITY           X_NDS_OS_PRIORITY_88
#else												 /* XTV */
#define D2D_TASK_PRIORITY           ((int) E_XTV_XDBGD2D_TASK_PRIORITY)
#endif
#if defined (XTVSER_CONFIG_PROJECT_DIRECTV)
#define D2S_TASK_PRIORITY           X_NDS_OS_PRIORITY_89
#else
#define D2S_TASK_PRIORITY           ((int) E_XTV_XDBGD2S_TASK_PRIORITY)
#endif											 /* !XTVSER_CONFIG_PROJECT_MOR */
#define TASK_STACK_SIZE         (8u*1024u)
#define TASK_MSG_QUEUE_SIZE		  (10u)
	/* Reasons to disable the halt on abort */
#define	ABORT_HOOK_REASON			1u
#define	DISK_PRINT_REASON			2u
#define	ABORT_HOOK_FAILED_REASON	3u
#define	OSD_MENU_ABORT_DISABLED_REASON		4u

	/*****************************************************************************/
	/* XDEBUG support for native-code calls from O-code */
	/* max allowed registered native code hooks */
#define XDEBUG_MAX_NATIVE_HOOKS		16
	/* native code hook callback info structure */
	typedef struct _XDEBUG_NATIVE_HOOK_INFO {
		char            name[32];
		int             event;	/* event for which the callback is registered */
		XDEBUG_NATIVE_HOOK_CALLBACK func;	/* callback function */
	} XDEBUG_NATIVE_HOOK_INFO;

/*****************************************************************************\
  \Variables
  \*****************************************************************************/

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */

/* abort hook callback function */

/*lint -save -e611 *//* NULL function ptr */
static XDEBUG_ABORT_HOOK_CALLBACK AbortHookCb = XDEBUG_ABORT_HOOK_CALLBACK_NONE;
/*lint -restore */

/* registered native code hooks info */
static XDEBUG_NATIVE_HOOK_INFO NativeHookInfo[XDEBUG_MAX_NATIVE_HOOKS];

static XDEBUG_NEW_REGISTRATION_CALLBACK NewRegistrationCallbacks[5];

XULONG          Delay_of_125ms = 12u;


#if defined(XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM) || defined(XDEBUG_CONFIG_POST_MORTEM_LINUX)
/* We need the pointer, although there's no buffer allocated */
XUCHAR         *XDEBUG_post_mortem_p = NULL;
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM */

#if !defined(XDEBUG_CONFIG_POST_MORTEM_SUPPORTED)
/* Post mortem goes on the heap */
XULONG          XDEBUG_post_mortem_ULONG_buf[XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE >> 2];
XUCHAR         *XDEBUG_post_mortem_p = (XUCHAR *) & XDEBUG_post_mortem_ULONG_buf[0];
#endif											 /* !XDEBUG_CONFIG_POST_MORTEM_SUPPORTED*/

#endif											 /* XDEBUG_FLD_COMPILE_LEVEL */

/* global for storing result of division by zero for ASSERT. Prevents optimizing out the division */
/* not static */ volatile int XDEBUG_DivideByZeroResult;

/* Array for opening D2D files for reading */
#if defined(XDEBUG_LEVEL_FATAL_ENABLED) && (!defined(XDEBUG_STANDALONE) || (defined(XDEBUG_STANDALONE_WITH_FS) && defined(XDEBUG_CONFIG_D2S_VIA_CORE)))
static XDBG_FS_HANDLE DbgFileHandles[MAX_DISK_FILES + LOOP_EXTRA_SIZE];
#endif											 /* XDEBUG_FLD_COMPILE_LEVEL  && !XDEBUG_STANDALONE */

#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
/* encrypted debug  variables*/
static int      KeysNum;	/* number of keys */
static XUCHAR   EncArray[MAX_KEYS][ASCII_LENGTH];	/* arrays of look up table */
static XUCHAR   DecArray[MAX_KEYS][ASCII_LENGTH];	/* arrays of look up table */
/* encrypted debug  func declaration*/
static XSTATUS  EncInit(void);
static int      KeyArr[] = KEYS_ARRAY;	/* encrypted debug arr */
#endif											 /* XDEBUG_CONFIG_ENCRYPTION_ON */

/* version string. Note that XDEBUG_VERSION now contains the _entire_ string */
#if !defined(XDEBUG_STANDALONE)
#ifdef XTVSER_VERSION_STRING_F									 /* Will be true when the new xtvser_common.h is ready */
const char     *DBG_VersionString = XTVSER_VERSION_STRING_F("XDEBUG", XDEBUG_VERSION, XDEBUG_FEATURE_STR);
#else												 /* !XTVSER_VERSION_STRING_F */
const char     *DBG_VersionString = XTVSER_VERSION_STRING("XDEBUG", XDEBUG_VERSION);
const char     *DBG_FeatureString = "@(#) XTVSer: XDEBUG features (tmp): " XDEBUG_FEATURE_STR;
#endif											 /* !XTVSER_VERSION_STRING_F */
#else												 /* XDEBUG_STANDALONE */
const char     *DBG_VersionString = "@(#) XDEBUG SA:" XDEBUG_VERSION " FEATURES " XDEBUG_FEATURE_STR;
#endif											 /* XDEBUG_STANDALONE */
#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */

#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && !defined(XTVSER_CONFIG_MW_MI_SLAVE)
static XULONG   DISKPRINT_FlushMemTaskHandle;
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && !defined(XTVSER_CONFIG_MW_MI_SLAVE)
static XULONG   SERIALPRINT_FlushMemTaskHandle;
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && !defined(XDEBUG_STANDALONE)
/* Global XDEVMAN variables */
XDEVMAN_USER_HANDLE XdebugClientHandle = XDEVMAN_ILLEGAL_HANDLE;
XDEVMAN_LOGICAL_DEVICE_HANDLE XdebugDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && ! defined(XDEBUG_STANDALONE) */
/* Pointer to the PM flag area. All PM flags are accessed as offsets of this */
XULONG         *XDEBUG_Memory_Flags = NULL;

/* DELETEME - do we need this? */
XULONG          XDEBUG_Gloabl_Mask_Level;

int             XDEBUG_Init_Was_Called = XDEBUG_NOT_INITIALIZED;

#ifdef XDEBUG_CONFIG_UART_READY_ON_BOOT
/* Platforms which use printf (Linux, etc generally can print on boot. Others might not be able to until after an initialization */
XBOOL           XDEBUG_uart_ready = XTRUE;
#else												 /* !XDEBUG_CONFIG_UART_READY_ON_BOOT */
XBOOL           XDEBUG_uart_ready = XFALSE;
#endif											 /* !XDEBUG_CONFIG_UART_READY_ON_BOOT */

XBOOL           XDEBUG_Start_was_called = XFALSE;

XULONG          XDEBUG_last_run_time;

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
XBOOL           XDEBUG_DiskPrintEnabled = XTRUE;
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

/* Store information about the first Abort (Assert) */
ASSERT_STRUCT   FirstAssert = { STR25, 0, STR85, XFALSE, XFALSE };
ASSERT_STRUCT   LatestAssert = { STR25, 0, STR85, XFALSE, XFALSE };

/* Static string to print the value of a LARGE_BITMASK */
char            bitmask_str[(2u * (XULONG) sizeof (LARGE_BITMASK)) + 1u];

#ifdef XDEBUG_CONFIG_READ_D2D
/* During a D2D read, we don't want _anything_ to interfere. The normal serial dump will not be a problem, since this runs as a unit test. However, all of the calls to XDEBUG_SERIAL_OUT_foo are affected. We only wrap calls, though, that could occur while a unit test is in progress*/
XBOOL           Exclusive_UART = XFALSE;
#endif											 /* XDEBUG_CONFIG_READ_D2D */

/* NOTE: the module Print functions may be called before module Init - so set all the initial values to allow debug output, where possible */

#ifdef XDEBUG_CONFIG_NETWORKING
int             DebugSocketUDP = -1;
int             DebugSocketTCP = -1;
int             TftpSocket = -1;
#ifdef XDEBUG_CONFIG_NETWORKING_MENU
int             MenuSocket = -1;
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */
#endif											 /* XDEBUG_CONFIG_NETWORKING */

/* When converting seconds to milliseconds, we need to know if there are more or less than one tick per second.
 * If there are more, then we can say CurTick/(TickPerSec/1000). If there are fewer, then TickPerSec will be less
 * than 1000 and therefor the denominator evaluates to 0. In that case, we calculate as CurTick * (1000/TickPerSec) */
static XULONG   Convert_Factor = 1u;
static XBOOL    Tick_per_sec_gt_1000 = XTRUE;

/* Buffer for all non-threaded prints */
char            XDEBUG_Tmp_Buf[XDEBUG_TMP_BUF_SIZE];

static char     Time_Str[TIME_STR_LEN];

#ifdef XDEBUG_CONFIG_SEMAPHORE
void           *XDEBUG_Semaphore = NULL;
#endif											 /* XDEBUG_CONFIG_SEMAPHORE */

XBOOL           Xdebug_Is_Ready = XFALSE;
XUCHAR          Xdebug_Msg_Tail_Len = XDEBUG_D2S_MSG_TAIL_LEN;
/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
/* Function with which we register */
extern void     XMW_set_callback(Xdebug_callback);
/* Function called by CORE for each D2D message to be saved */
void            XDEBUG_callback(int log_msg_len, char *log_msg);
/* We allocate msg numbers (for D2S) based on our own counter */
PRVFUNC void    XDEBUG_get_msg_no(XULONG * msg_no);
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

/* Shorten the length, write to the serial port for LABU, UART, or direct to uart as appropriate, and format the message metadata header */
PRVFUNC XSTATUS Check_Ending(XUCHAR * start_msg_p, XUSHORT msg_len, XULONG level_flags, XULONG msg_no, XBOOL can_wrap, XBOOL correct_len);
/*lint -save -e960 *//* var_args */
PRVFUNC XSTATUS Local_Format_Text(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *text, ...);
/*lint -restore */
PRVFUNC XSTATUS Local_Format_Msg(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *format, va_list args, size_t * skip);

#ifdef XDEBUG_CONFIG_SSP_SUPPORT
/*lint -save -e960 *//* var_args */
typedef         XSTATUS(*SSP_call_back) (XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, const char *format, ...);
/*lint -restore */
extern void     SSP_set_debug_callback(SSP_call_back cb);
#endif

#ifdef OTV_XDEBUG_SUPPORT
/* BSkyB's OpenTV, where they pass us the entire message */
typedef void    (*OTV_call_back) (XUSHORT __len, char *__str);
/* This function is also called by our putchar (as in Foxtel) to handle formatting */
void            XDEBUG_Otv_Text_Msg(XUSHORT text_len, char *text);

/* Foxtel's OpenTV, where we register as a putchar device (will probably work for BSkyB as well, but slower */
typedef int     (*putchar_func) (int __i);
extern putchar_func set_putchar(putchar_func special_putchar);
#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined (XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
int             XDEBUG_Otv_Putchar(int c);
#endif											 /* Foxtel */
#endif

#ifdef XDEBUG_CONFIG_PM_STATUS
PRVFUNC void    Print_PM_Status(void);
/* Store the flags for PM status */
XULONG          Tmp_Flags[XDEBUG_LAST_FLAG_POS];
#endif											 /* XDEBUG_CONFIG_PM_STATUS */

PRVFUNC void    Xdebug_Hello(void);
PRVFUNC void    Write_Boot_Type(char *boot_type, XUCHAR forced_type);

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/

/* FIXME DELETEME */
#ifndef XDEBUG_STANDALONE
XSTATUS         XDEVMAN_WaitForDiskIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XULONG nTimeout);
XSTATUS XDEVMAN_WaitForDiskIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XULONG nTimeout)
{
	/* Stub -- pending on Igor */
	(void) hDeviceUser;
	(void) hLDevice;
	(void) nTimeout;
	/* X_NDS_OS_Time_Delay(2*X_NDS_OS_Time_Tick_Per_Sec()); */
	return XSTATUS_OK;
}
#endif

PUBFUNC XULONG XDEBUG_Checksum(XBOOL set)
{
	XULONG          checksum = 0uL;
	XULONG          cur_comp;

	XDEBUG_DEFINE_FUNC(XDEBUG_Checksum)
		;

	/* Independant flags */
	checksum ^= XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS];
	checksum ^= XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS];
	checksum ^= XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS + 1u];

	/* Component Flags */
	for (cur_comp = 0u; cur_comp < XDEBUG_MAX_COMPONENT; cur_comp++) {
		checksum ^= XDEBUG_Memory_Flags[XDEBUG_COMP_LEVEL_MASK_POS + (2u * cur_comp)];
		checksum ^= XDEBUG_Memory_Flags[XDEBUG_COMP_LEVEL_MASK_POS + (2u * cur_comp) + 1u];
	}

	if (set == XTRUE) {
		XDEBUG_Memory_Flags[XDEBUG_CKSUM_USER_POS] = checksum;
	}

	/*  XDEBUG_MILESTONE_2(0u,"%s checksum: 0x%lX", set ? "Got" : "Set", checksum); */

	return checksum;
}

/*===========================================================================*/
PUBFUNC char   *LARGE_BITMASK2STR(const LARGE_BITMASK * m)
{
	/* Convert a LARGE_BITMASK to a string. Uses a global variable- not threadsafe! */
	XULONG          i;
	/* Copy it to a local variable so we can handle raw data cast to a LARGE_BITMASK */
	LARGE_BITMASK   mask;
	XDEBUG_DEFINE_FUNC(LARGE_BITMASK2STR)
		;
	memcpy(&mask, m, sizeof (mask));
	memset(bitmask_str, 0, sizeof (bitmask_str));
	for (i = 0u; i < (XULONG) sizeof (mask); i++) {
		sprintf(bitmask_str, "%s%02X", bitmask_str, (mask).mask[i]);
	}
	return bitmask_str;
}

PRVFUNC void Xdebug_Hello(void)
{
	/* This function creates a type of version string which has all the info we need about the current XDebug run (including config data which is not in the version string */
	XDEBUG_DEFINE_FUNC(Xdebug_Hello)
		;

	strcpy(XDEBUG_Tmp_Buf, "XDEBUG Start ");

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
#ifdef XDEBUG_CONFIG_DEFAULT_D2D
	strcat(XDEBUG_Tmp_Buf, "*");
#endif
	strcat(XDEBUG_Tmp_Buf, "D2D, ");
#endif

#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
#ifdef XDEBUG_CONFIG_DEFAULT_D2S
	strcat(XDEBUG_Tmp_Buf, "*");
#endif
	strcat(XDEBUG_Tmp_Buf, "D2S, ");
#endif

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		strcat(XDEBUG_Tmp_Buf, "OUT:S ");
	}
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		strcat(XDEBUG_Tmp_Buf, "OUT:D ");
	}
#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
	sprintf(&XDEBUG_Tmp_Buf[strlen(XDEBUG_Tmp_Buf)], "PM Buf size=%lu: @ 0x%lX ", (XULONG) XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE, (XULONG) XDEBUG_CONFIG_POST_MORTEM_ADDRESS);
#else
	sprintf(&XDEBUG_Tmp_Buf[strlen(XDEBUG_Tmp_Buf)], "Buf size=%lu: @ 0x%lX ", (XULONG) XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE, (XULONG) XDEBUG_CONFIG_POST_MORTEM_ADDRESS);
#endif

#ifdef XDEBUG_MILESTONES
	strcat(XDEBUG_Tmp_Buf, "MILS ");
#endif

#ifdef XDEBUG_LAB_COMPILE_LEVEL
	strcat(XDEBUG_Tmp_Buf, "LAB: ");
#elif defined (XDEBUG_FLD_COMPILE_LEVEL)
	strcat(XDEBUG_Tmp_Buf, "FLD: ");
#endif

#ifdef XDEBUG_CONFIG_COMPILE_LEVEL
	sprintf(&XDEBUG_Tmp_Buf[strlen(XDEBUG_Tmp_Buf)], "LEVEL=%d: ", (int) XDEBUG_CONFIG_COMPILE_LEVEL);
#endif

#ifdef XDEBUG_CONFIG_UART_BAUDRATE
	sprintf(&XDEBUG_Tmp_Buf[strlen(XDEBUG_Tmp_Buf)], "Baud rate=%d: ", XDEBUG_CONFIG_UART_BAUDRATE);
#endif

#ifndef XDEBUG_CONFIG_SSP_SUPPORT
	strcat(XDEBUG_Tmp_Buf, "NO SSP: ");
#endif

#ifndef OTV_XDEBUG_SUPPORT
	strcat(XDEBUG_Tmp_Buf, "NO OTV D2D: ");
#endif

#ifndef XDEBUG_CONFIG_STACK_CHECK
	strcat(XDEBUG_Tmp_Buf, "NO STACK CK: ");
#endif

	sprintf(&XDEBUG_Tmp_Buf[strlen(XDEBUG_Tmp_Buf)], "AbortDelay=%d ", XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME);

	sprintf(&XDEBUG_Tmp_Buf[strlen(XDEBUG_Tmp_Buf)], "MAX MSG=%d", XDEBUG_MAX_MSG_LEN);

	XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "%s", XDEBUG_Tmp_Buf);
}

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
/*===========================================================================*/
void XDEBUG_callback(int log_msg_len, char *log_msg)
{
	XULONG          msg_no = 0u;
	XUCHAR         *start_msg_p;
	XSTATUS         res;

	if ((0 == log_msg_len) || (NULL == log_msg) || ('\0' == log_msg[0])) {
		return;
	}

	if (XDEBUG_DiskPrintEnabled) {
		start_msg_p = DISKPRINT_XDEBUG_get_buf(log_msg_len, 0, &msg_no);
		if (start_msg_p != NULL) {
			start_msg_p += XDEBUG_MSG_START_LEN;
			memcpy(start_msg_p, log_msg, log_msg_len);
			res = Check_Ending(start_msg_p, log_msg_len, 0, msg_no, XFALSE, XTRUE);
		}
	}
}
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

PRVFUNC void Xdebug_reboot_init(XUCHAR reboot_type)
{
	/* This function handles any time the system is reset, including switching modes */
	XDEBUG_DEFINE_FUNC(Xdebug_reboot_init)
		;

	/* Always start from msg counter=0 */
	XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS] = 0u;

	switch (reboot_type) {
		case (XUCHAR) XDEBUG_FORCED_COLD_BOOT_STATE:
		case (XUCHAR) XDEBUG_WARM_REBOOT_STATE:
		case (XUCHAR) XDEBUG_ABNORMAL_REBOOT_STATE:
		case (XUCHAR) XDEBUG_DISK_NOT_ACTIVE_STATE:
			/* In any of these cases, we have meaningful data in the PM area, and thus don't need to reset the disk, output path, or reset the configuration. However, we have to re-init XDebug */
			RUNTIME_Init();
			/* This registration should always succeed */
			(void) XDEBUG_REGISTER(XDBG, XTRUE, EXTRA_DEBUG, DBG_VersionString, XDEBUG_Test);
			break;
		case (XUCHAR) XDEBUG_SWITCH_STATE:
			/* No inits, or anything here */
			break;
		default:
			/* Any other case requires reinitializing everything */
			XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER] = 0u;
			XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] = 0u;
			XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = 0u;
			XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] = 0u;
			XDEBUG_Memory_Flags[IP_ADDR_POS] = 0u;
			XDEBUG_Memory_Flags[NETMASK_POS] = 0u;
			XDEBUG_Memory_Flags[GATEWAY_POS] = 0u;
			XDEBUG_Memory_Flags[PORT_POS] = 0u;
			XDEBUG_Memory_Flags[D2S_DEST_POS] = E_TARGET_SERIAL;

			/* We save this here so that we can identify a default version string without a strncmp */
			strncpy((char *) &XDEBUG_Memory_Flags[XDEBUG_VERSION_TAG_POS], XDEBUG_VERSION + 3, 4u);

			/* If we have only D2S or D2D, that's obviously the mode. If we have both, one is set as the default */
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && \
			(defined(XDEBUG_CONFIG_DEFAULT_D2S) || !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT))
			XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] = UART_TYPE_BUF_MAGIC;
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) &&  \
			(defined(XDEBUG_CONFIG_DEFAULT_D2D) || !defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT))
			XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] = DISK_TYPE_BUF_MAGIC;
#endif

			/* Reset the dynamic registration area */
			memset(&XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS], 0, XDEBUG_MAX_COMPONENT * sizeof (XULONG));
			memset(&XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS], 0, XDEBUG_MAX_COMPONENT * sizeof (XULONG));
			memset(&XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS], 0, XDEBUG_MAX_COMPONENT * sizeof (XULONG));
			memset(&XDEBUG_component[0], 0, sizeof (XDEBUG_component));

			RUNTIME_Init();

			/* Reset all components to their default values (in practice, odds are no components registered yet */
			RUNTIME_ResetDefaults(XTRUE, 0u);

			/* This registration should always succeed */
			(void) XDEBUG_REGISTER(XDBG, XTRUE, EXTRA_DEBUG, DBG_VersionString, XDEBUG_Test);
			break;
	}

	/* Initialize the relevant flush module. The mode was either set above (cold reboot) or in the XDEBUG_SwitchOutput function (switch) or remains from the previous run (warm or abnormal reboot) */
	/* We do not init the Slave here, since it will overwrite parameters from the master. This assumes the Slave will NEVER start before the master */
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		SERIALPRINT_Local_Init();
	}
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		DISKPRINT_Local_Init();
	}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
#endif

	/* cached config variabels */
	memcpy((void *) &XDEBUG_API_group_mask_large, (const void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], sizeof (XDEBUG_API_group_mask_large));

	XDEBUG_API_level_flags_mask = XDEBUG_Memory_Flags[XDEBUG_LEVEL_MASK_POS];
	memcpy((void *) XDEBUG_API_level_mask_large, (const void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_LEVEL_MASK_POS], 16u * sizeof (LARGE_BITMASK));

	if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DISABLE_ERRORS_E)) {
		XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL);
	} else {
		XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_LEVEL_ERROR_GROUP;
	}

#if !defined(XDEBUG_STANDALONE) && !defined(XTVSER_CONFIG_PROJECT_DIRECTV)
	if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ENABLE_RB_4MIN_E)) {
		RB_time_before_split = (4 * MILI_PER_MIN);
	}
#endif

	/* We're now ready */
	XDEBUG_Init_Was_Called = XDEBUG_INITIALIZED;

	/* And actually set the ready bit. Each of these functions checks XDEBUG_BUFFER_TYPE, so we don't need to check it here */
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	DISKPRINT_XDEBUG_Ck_Ready();
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	SERIALPRINT_XDEBUG_Ck_Ready();
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */

	if (reboot_type == (XUCHAR) XDEBUG_SWITCH_STATE) {
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
			/* Normally this is done in the flush task init, but here, it was already ready. We don't want to mark the disk as ready until XDebug itself is ready */
			if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_READY_STATE) {
				XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_ACTIVE_STATE;
			}
		}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
	}

	/* Final print */
	switch (reboot_type) {
		case XDEBUG_ABNORMAL_REBOOT_STATE:
			Write_Boot_Type("Abnormal", reboot_type);
			RUNTIME_Start();
			break;
		case XDEBUG_WARM_REBOOT_STATE:
		case XDEBUG_DISK_NOT_ACTIVE_STATE:
			Write_Boot_Type("Warm", reboot_type);
			RUNTIME_Start();
			break;
		case XDEBUG_SWITCH_STATE:
			Write_Boot_Type("Switch", reboot_type);
			/* We don't need RUNTIME_Start, which just (re-)registers all the components */
			break;
		default:
			Write_Boot_Type("Cold", reboot_type);
			RUNTIME_Start();
			break;
	}

	/* A status print is always useful */
	RUNTIME_Status();

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */
	/* Always print the version strings, to make sure the logs are as complete as possible */
	XDEBUG_Print_Version();
#endif

	XDEBUG_SET_CKSUM;
}

/*===========================================================================*/
PUBFUNC char   *XDEBUG_Get_Current_Time(const XTIME * block_time, XBOOL short_form)
{
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && !defined(XDEBUG_STANDALONE)	/* TODO: Port this */
	XTIME           cur_time;
	XSTATUS         status = XSTATUS_OK;
	XDURATION       offset;
	TDATE_GREGORIAN gtime;
#endif
	XDEBUG_DEFINE_FUNC(XDEBUG_Get_Current_Time)
		;

	Time_Str[0] = ' ';
	Time_Str[1] = '\0';

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && !defined(XDEBUG_STANDALONE)
	/* Make sure the system is ready - so the we can get TIME */
	if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] >= (XULONG) XDEBUG_DISK_INIT_STATE) {

		if ((block_time != NULL) && (block_time->time != 0u)) {
			memcpy(&cur_time, block_time, sizeof (XTIME));
		} else {
			status = (XSTATUS) TDATE_GetCurrent(&cur_time);
		}
		if (status != XSTATUS_OK) {
			Time_Str[0] = '1';
			return Time_Str;
		}

		if ((cur_time.time == 0u) && (cur_time.milli == 0u)) {
			strcpy(Time_Str, "00:00:00");
			return Time_Str;
		}
		status = TDATE_GetTimeZone(&offset);
		if (status != XSTATUS_OK) {
			Time_Str[0] = '2';
			return Time_Str;
		}

		cur_time = TDATE_Add(cur_time, offset);
		if (status != XSTATUS_OK) {
			Time_Str[0] = '3';
			return Time_Str;
		}

		status = TDATE_ToGregorian(cur_time, &gtime);

		if (status != XSTATUS_OK) {
			Time_Str[0] = '4';
			return Time_Str;
		}
		if (short_form == XTRUE) {
			/* YYMMDD_HHMMSS */
			(void) xsnprintf(Time_Str, sizeof (Time_Str), "%04d%02d%02d_%02d%02d%02d", gtime.year, gtime.month, gtime.day, gtime.hours, gtime.mins, gtime.secs);
		} else {
			/* DD/MM/YYYY HH:MM:SS */
			(void) xsnprintf(Time_Str, sizeof (Time_Str), "%d/%d/%d %d:%02d:%02d", gtime.day, gtime.month, gtime.year, gtime.hours, gtime.mins, gtime.secs);
		}
	}
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE || XDEBUG_STANDALONE */
	return Time_Str;
}

/*===========================================================================*/
void XDEBUG_WarmBoot(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_WarmBoot)
		;
	/* TODO -- convince core to use normal APIs */
	XTVServicesMWReboot();
}

PRVFUNC void Write_Boot_Type(char *boot_type, XUCHAR cold_type)
{
	XDEBUG_DEFINE_FUNC(Write_Boot_Type)
		;

	XDEBUG_MILESTONE_3(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "detect %s-%lu reboot started %s", boot_type, (XULONG) cold_type, XDEBUG_Get_Current_Time(NULL, XFALSE));
	Xdebug_Hello();
}

/*===========================================================================*/
PUBFUNC void XDEBUG_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status)
{
	/* In general, this function should handle MOUNT/UNMOUNT events (for D2S; UART available / not available) */
	XULONG          cur_xdebug_state = XDEBUG_Memory_Flags[XDEBUG_STATE_POS];
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
	int             i;
	XSTATUS         status = XSTATUS_OK;
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
	XDEBUG_DEFINE_FUNC(XDEBUG_Disk_Status)
		;
	XDEBUG_MILESTONE_3(XDEBUG_LABU_MSG_FLAG, "Current state=%lu, event=%d (on disk %s)", XDEBUG_Memory_Flags[XDEBUG_STATE_POS], disk_status, disk_name);

	switch (cur_xdebug_state) {
		/* Any type of boot */
		case XDEBUG_ABNORMAL_REBOOT_STATE:
		case XDEBUG_WARM_REBOOT_STATE:
		case XDEBUG_COLD_BOOT_STATE:
			switch (disk_status) {
				/* Disk connected */
				case XDEBUG_EVENT_MOUNT:
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
					if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_INIT_STATE;
						if ((status = DISKPRINT_SetOutputDisk(disk_name, XTRUE)) != XSTATUS_OK) {
							XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Fail to open DBG=%lu, error=0x%x", XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], status);
#ifdef XDEBUG_DEBUG
							XDEBUG_SERIAL_OUT2("9999 ^00000000 !ERR -XDBG >**** XDEBUG Fail to open DBG=%lu, error=0x%x\r\n", XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], status);
#endif											 /* XDEBUG_DEBUG */
						}
					}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */

					XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_SERIAL_INIT_STATE;

					/* Slave should never do a PM dump (since the slave "reboot" happens after the master is up already */
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
					/* If this is not a cold boot, we need a PM dump */
					if (cur_xdebug_state != (XULONG) XDEBUG_COLD_BOOT_STATE) {
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
						if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
							/* Disable TCP / UDP output for the PM Dump. FIXME! */
							XULONG          fixme = XDEBUG_Memory_Flags[D2S_DEST_POS];
							XDEBUG_Memory_Flags[D2S_DEST_POS] = (XULONG) E_TARGET_SERIAL;
							SERIALPRINT_Abnormal_Dump();
							XDEBUG_Memory_Flags[D2S_DEST_POS] = fixme;
							/* End FIXME */
						}
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
#if defined XDEBUG_CONFIG_SUPPORT_DISK_PRINT
						if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
							if (XSTATUS_OK == status) {
								DISKPRINT_Abnormal_Dump();
							}
						}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
					}
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
					if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
						if (XSTATUS_OK == status) {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_READY_STATE;
						} else {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_NOT_READY_STATE;
						}
					}
#endif
					/* On a cold boot, we don't need this */
					if (cur_xdebug_state != (XULONG) XDEBUG_COLD_BOOT_STATE) {
						Xdebug_reboot_init((XUCHAR) cur_xdebug_state);
					}

					/* We're now ready; set the MAGIC indicating normal running */
					XDEBUG_Memory_Flags[MAGIC_POS] = ABNORMAL_REBOOT_MAGIC;

					/* Autoinitialize IP */
#ifdef  XDEBUG_CONFIG_NETWORKING_AUTO_INITIALIZE
					Unit_Test_Code = (XULONG) INITIALIZE_IP;
					Unit_Test_Sub_Code = (XULONG) - 1;
					XDEBUG_Check_Unit_Test = XTRUE;
#endif											 /* XDEBUG_CONFIG_NETWORKING_AUTO_INITIALIZE */

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
#ifndef XDEBUG_CONFIG_SUPPORT_FAST_DEBUG_TRACE_SUPPORT
					if (X_NDS_OS_CreateProcess("D2D", DISKPRINT_FlushMemMain, D2D_TASK_PRIORITY, TASK_STACK_SIZE, TASK_MSG_QUEUE_SIZE, (int) sizeof (int), &DISKPRINT_FlushMemTaskHandle) != X_NDS_OS_STATUS_OK) {
#ifdef XDEBUG_DEBUG
						XDEBUG_SERIAL_OUT("9999 ^00000000 !ERR -XDBG >#### Error fail to start DISKPRINT_FlushMemMain\r\n");
#endif											 /* XDEBUG_DEBUG */
					}
#endif 											/* ifndef XDEBUG_CONFIG_SUPPORT_FAST_DEBUG_TRACE_SUPPORT*/					
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */

#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
#ifndef XDEBUG_CONFIG_SUPPORT_FAST_DEBUG_TRACE_SUPPORT

					if (X_NDS_OS_CreateProcess("D2S", SERIALPRINT_FlushMemMain, D2S_TASK_PRIORITY, TASK_STACK_SIZE, TASK_MSG_QUEUE_SIZE, (int) sizeof (int), &SERIALPRINT_FlushMemTaskHandle) != X_NDS_OS_STATUS_OK) {
#ifdef XDEBUG_DEBUG
						XDEBUG_SERIAL_OUT("9999 ^00000000 !ERR -XDBG >#### Error fail to start SERIALPRINT_FlushMemMain\r\n");
#endif											 /* XDEBUG_DEBUG */
					}
#endif 												/* ifndef XDEBUG_CONFIG_SUPPORT_FAST_DEBUG_TRACE_SUPPORT*/										
#endif												 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */

#else												 /* XTVSER_CONFIG_MW_MI_SLAVE */

#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
					/* Normally, this is done in the flush task... */
					if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == XDEBUG_DISK_READY_STATE) {
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = XDEBUG_DISK_ACTIVE_STATE;
					}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */

#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
					break;

				default:
					XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Unexpected disk_status=%d in state=%lu", disk_status, XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
					break;
			}																						 /* switch (disk_status) for BOOT states */
			break;

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
			/* No matter what we're doing, if the disk is available... */
		case XDEBUG_DISK_ACTIVE_STATE:
		case XDEBUG_COPY_BUF_READY_STATE:
		case XDEBUG_START_BUF_ENC_STATE:
		case XDEBUG_END_BUF_ENC_STATE:
		case XDEBUG_END_BUF_WRITE_STATE:
			/* Even in D2D, if we're running in serial mode, we don't care about this */
			if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
				switch (disk_status) {
					case XDEBUG_EVENT_UMOUNT:
						/* Wait for the disk to finish writing */
						if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] != (XULONG) XDEBUG_DISK_ACTIVE_STATE) {
							for (i = 0; i < 8; i++) {							 /* Make sure we get out */
								/* delay for 125 ms */
								X_NDS_OS_Time_Delay((X_NDS_OS_Time_Tick_Per_Sec() >> 3));
								if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_ACTIVE_STATE) {
									break;
								}
							}
							/* If we timed out */
							if (i >= 8) {
								XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "Error: Stuck is state=%lu", XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
							}
						}
						/* Mark the disk as unavailable */
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_NOT_ACTIVE_STATE;
						break;

					default:
						XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Unexpected disk_status=%d in state=%lu", disk_status, XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
						break;
				}																					 /* switch (disk_status) for RUNNING states for D2D */
			}
			break;

			/* If we're not ready yet */
		case XDEBUG_DISK_NOT_ACTIVE_STATE:
			switch (disk_status) {
				case XDEBUG_EVENT_MOUNT:
					if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_INIT_STATE;
						if ((status = DISKPRINT_SetOutputDisk(disk_name, XTRUE)) != XSTATUS_OK) {
							XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Fail to open DBG=%lu, error=0x%x", XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], status);
#ifdef XDEBUG_DEBUG
							XDEBUG_SERIAL_OUT2("9999 ^00000000 !ERR -XDBG >#### Failed to open DBG=%lu, error=0x%x\r\n", XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], status);
#endif											 /* XDEBUG_DEBUG */
						}
						if (XSTATUS_OK == status) {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_READY_STATE;
						} else {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_NOT_READY_STATE;
						}

						Xdebug_reboot_init((XUCHAR) cur_xdebug_state);
						if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_READY_STATE) {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_ACTIVE_STATE;
						}

					}
#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
					if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
						Xdebug_reboot_init((XUCHAR) XDEBUG_SWITCH_STATE);
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_SERIAL_NORMAL_RUN_STATE;
					}
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
					break;

				default:
					XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Unexpected disk_status=%d in state=%lu", disk_status, XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
					break;
			}																						 /* switch (disk_status) DISK_NOT_ACTIVE_STATE */
			break;
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
		case XDEBUG_SWITCH_STATE:
			switch (disk_status) {
				case XDEBUG_EVENT_MOUNT:
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
					if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_INIT_STATE;

						/* Wait to make sure the disk is powered up */
#if !defined(XDEBUG_STANDALONE)
						(void) XDEVMAN_SetDeviceNeed(XdebugClientHandle, XdebugDeviceHandle, XDEVMAN_DEVICE_NEED_SHARE);
						(void) XDEVMAN_WaitForDeviceIsReadyForUser(XdebugClientHandle,XdebugDeviceHandle,XDEBUG_WAIT_DEVICE_TIMEOUT);
					/*	(void) XDEVMAN_WaitForDiskIsReadyForUser(XdebugClientHandle, XdebugDeviceHandle, (XULONG) - 1);*/
#endif											 /* XDEBUG_STANDALONE */

						if ((status = DISKPRINT_SetOutputDisk(disk_name, XTRUE)) != XSTATUS_OK) {
							XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Fail to open DBG=%lu, error=0x%x", XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], status);
#ifdef XDEBUG_DEBUG
							XDEBUG_SERIAL_OUT2("9999 ^00000000 !ERR -XDBG >#### Failed to open DBG=%lu, error=0x%x\r\n", XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], status);
#endif
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_NOT_READY_STATE;
						} else {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_READY_STATE;
						}

						Xdebug_reboot_init((XUCHAR) XDEBUG_SWITCH_STATE);
						if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_READY_STATE) {
							XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_ACTIVE_STATE;
						}

					}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
					if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
						Xdebug_reboot_init((XUCHAR) XDEBUG_SWITCH_STATE);
						XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_SERIAL_NORMAL_RUN_STATE;
					}
#endif
					break;

				default:
					XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Unexpected disk_status=%d in state=%lu", disk_status, XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
					break;
			}
			break;

		default:
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
			XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Unexpected disk_status=%d in state=%lu", disk_status, XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
#endif
			break;
	}
}

/*===========================================================================*/
PUBFUNC void XDEBUG_Start()
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Start)
		;
	if (XDEBUG_Start_was_called) {
#ifdef XDEBUG_DEBUG
		XDEBUG_SERIAL_OUT("9999 ^00000000 !WRN -XDBG >**** XDEBUG Warning second call for XDEBUG_Start()\r\n");
#endif
		return;
	}
	XDEBUG_uart_ready = XTRUE;
	XDEBUG_Start_was_called = XTRUE;

#ifdef XDEBUG_MILESTONES
	MIL_Start();
#endif

	if (XDEBUG_Init_Was_Called != XDEBUG_INITIALIZED) {
		XDEBUG_SERIAL_OUT("9999 ^00000000 !WRN -XDBG >XDEBUG_Init() was not yet called! Calling now (please add a call from control.c:ctl_decoer_init2()\r\n");

		XDEBUG_Init();
	}

	/* Foxtel needs to have this done again. Roee F. will open a bug for them so that this code will be temporary */
#ifdef OTV_XDEBUG_SUPPORT
#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined (XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
	set_putchar(XDEBUG_Otv_Putchar);
#endif
#endif											 /* OTV_XDEBUG_SUPPORT */

#if defined(XDEBUG_DEBUG) && defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	XDEBUG_SERIAL_OUT2("9999 ^00000000 !MIL -XDBG >XDEBUG_Start: in_msgs=%lu, bytes_in_buffer=%lu\r\n", XDEBUG_Memory_Flags[CUR_MSGS_IN_POS], (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] > XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]) ? (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]) : ((XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS]) + XDEBUG_SERIAL_BUFFER_SIZE));
#endif

#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	DISKPRINT_XDEBUG_Ck_Ready();
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	SERIALPRINT_XDEBUG_Ck_Ready();
#endif

	if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E)) {

		Write_Boot_Type("Forced Cold", (XUCHAR) XDEBUG_FORCED_COLD_BOOT_STATE);

		RUNTIME_Status();
	}
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
#if !defined(XDEBUG_STANDALONE) && defined(XDEBUG_CONFIG_FS_XTVFS)
	DISKPRINT_Disk_Reg();
#endif											 /* XDEBUG_STANDALONE */
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */

	XDEBUG_Disk_Status(XDEBUG_CONFIG_FS_ROOT, XDEBUG_EVENT_MOUNT);
}

PRVFUNC XSTATUS Check_Ending(XUCHAR * start_msg_p, XUSHORT msg_len, XULONG level_flags, XULONG msg_no, XBOOL can_wrap, XBOOL correct_len)
{
	XUCHAR         *start_buf_p = start_msg_p - XDEBUG_MSG_START_LEN;
	XUSHORT         real_size;
	XDEBUG_DEFINE_FUNC(Check_Ending)
		;

	if (!(level_flags & XDEBUG_RAW_MSG_FLAG)) {		 /* In case of RAW we didn't "take" a msg_no */
		msg_no++;
	}

	/* Save the real size to check (after the critical section) if the message is too long */
	real_size = msg_len;

	/* If the correct length was given, we don't need to enter a critical section, since we won't modify the global pointer */
	if (!correct_len && !(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
		START_CRITICAL;
	}

	/* If the correct length was allocated in the *PRINT_gef_buf() function, then we don't want to consider shrinking it. TBD if the serial code in the middle is relevent [but in any case, at the moment, this is DTV only, which is only D2D] */
	if (!correct_len) {
		/* if this is true, then no other messages have been allocated, and we can shrink the allocated length to the actual message size */
		if ((msg_no == XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS]) && (msg_len < XDEBUG_MAX_MSG_LEN) && (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] == ((XULONG) start_buf_p + XDEBUG_MAX_MSG_LEN + XDEBUG_MSG_OVERHEAD_LEN))) {
			XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = ((XULONG) start_buf_p + msg_len + XDEBUG_MSG_OVERHEAD_LEN);
#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
			if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
				if (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] >= XDEBUG_SERIAL_BUFFER_END) {
					XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = XDEBUG_SERIAL_BUFFER_START;
					XDEBUG_Memory_Flags[DIRECTION_TEST_POS] = REVERSE;
					XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS] = SERIAL_BUF_SIG_MAGIC;	/* One full buffer stamp */
				}
			}
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
		} else {
			/* If the message couldn't be shrunk, or was longer than XDEBUG_MAX_MSG_LEN, we only store XMML. */
			msg_len = XDEBUG_MAX_MSG_LEN;
		}
	}

	/* This is the counterpart to the early header from *print.c. If this test fails, then it's possible that our header might overwrite someone elses message, and so we don't want to do that. */
	if (start_buf_p[XDEBUG_MSG_SOM_POS] == XDEBUG_SOM) {
		/* start_buf_p[XDEBUG_MSG_SOM_POS] = XDEBUG_SOM; It's already there! */
		start_buf_p[XDEBUG_MSG_LEN_POS] = (XUCHAR) msg_len;	/* This length is the _printed_ length, not the _submitted_ length */

		start_buf_p[XDEBUG_MSG_OFC_LEVELS_POS] = XDEBUG_GET_OFC_LEVELS_VALUE(level_flags);
		start_buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(level_flags);
		start_buf_p[XDEBUG_MSG_USR_LEVELS_POS] = XDEBUG_GET_USR_LEVELS_VALUE(level_flags);
		start_buf_p[XDEBUG_MSG_USR_FLAGS_POS] = XDEBUG_GET_USR_FLAGS_VALUE(level_flags);
	}

	if (!correct_len && !(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
		END_CRITICAL;
	}

	if (real_size > XDEBUG_MAX_MSG_LEN) {
		if (can_wrap != XTRUE) {
#ifdef XDEBUG_DEBUG
#ifdef XDEBUG_CONFIG_READ_D2D
			if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
			{
				char            idx[5];
				memcpy(idx, start_msg_p, 4u);
				idx[4] = '\0';
				XDEBUG_SERIAL_OUT2("9999 ^00000000 !WRN -XDBG >**** XDEBUG detect long msg (seq #%s). Length=%d\r\n", idx, real_size);
			}
#endif
			start_msg_p[XDEBUG_MAX_MSG_LEN - 1u] = (XUCHAR) '>';
		}
		/* Unset the RAW flag, to make sure that a newline gets added (since we probably chopped off the newline that they gave us */
		level_flags &= ~XDEBUG_RAW_MSG_FLAG;
		start_buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(level_flags);
	}
	start_msg_p[msg_len] = (XUCHAR) '\0';					 /* Make sure we have \0  */

#ifdef XTVSER_CONFIG_COMPRESSED_DEBUG
	/* For compressed debug, we need to make sure a newline gets added (since it was probably compressed away...) */
	level_flags &= ~XDEBUG_RAW_MSG_FLAG;
	start_buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(level_flags);
#endif											 /* XTVSER_CONFIG_COMPRESSED_DEBUG */

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {

#if 0																						 /* Why do we have this test here? Why not output to the serial, even if the disk is not ready??? */
		if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] > (XULONG) XDEBUG_DISK_READY_STATE)
#endif											 /* 0 */
		{

#ifndef XDEBUG_CONFIG_D2S_VIA_CORE

#if defined(XDEBUG_DEBUG)
#ifdef XDEBUG_CONFIG_READ_D2D
			if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
			{
				if ((level_flags & XDEBUG_LABU_MSG_FLAG) || (level_flags & XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL))) {
					if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ENABLE_SERIAL_PRINTS_E)) {
#ifdef XDEBUG_CONFIG_PRINTF_RECEIVES_ARGUMENTS
						XDEBUG_SERIAL_OUT1("%s\r\n", start_msg_p);
#else
						XDEBUG_SERIAL_OUT(start_msg_p);
						XDEBUG_SERIAL_OUT("\r\n");
#endif
					}
					level_flags &= ~XDEBUG_LABU_MSG_FLAG;
					start_buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(level_flags);
				}
			}
#endif											 /* DEBUG_DEBUG */

#ifdef XDEBUG_CONFIG_READ_D2D
			if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
			{
				if (level_flags & XDEBUG_UART_MSG_FLAG) {
					if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ENABLE_SERIAL_PRINTS_E)) {

						if (level_flags & XDEBUG_RAW_MSG_FLAG) {
							XDEBUG_SERIAL_OUT((char *) start_msg_p);
						} else {
#ifdef XDEBUG_CONFIG_PRINTF_RECEIVES_ARGUMENTS
							XDEBUG_SERIAL_OUT1("%s\r\n", start_msg_p);
#else
							XDEBUG_SERIAL_OUT(start_msg_p);
							XDEBUG_SERIAL_OUT("\r\n");
#endif
						}
					}
					level_flags &= ~XDEBUG_UART_MSG_FLAG;
					start_buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(level_flags);
				}
			}
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */
		}
	}

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
#ifdef XDEBUG_CONFIG_READ_D2D
		if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
		{
			if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E)) {
#ifdef XDEBUG_CONFIG_PRINTF_RECEIVES_ARGUMENTS
				XDEBUG_SERIAL_OUT1("%s\r\n", start_msg_p);
#else
				XDEBUG_SERIAL_OUT(start_msg_p);
				XDEBUG_SERIAL_OUT("\r\n");
#endif
			} else {
				/* Send all debug to the serial, just in case we don't make it to starting the task */
				if (XDEBUG_Start_was_called == XFALSE) {
#ifdef XDEBUG_CONFIG_SEMAPHORE
					(void) X_NDS_OS_RequestSemaphore(XDEBUG_Semaphore);
#endif											 /* XDEBUG_CONFIG_SEMAPHORE */
					XDEBUG_SERIAL_OUT("_");
					XDEBUG_SERIAL_OUT((char *) start_msg_p);
					XDEBUG_SERIAL_OUT("\r\n");
#ifdef XDEBUG_CONFIG_SEMAPHORE
					(void) X_NDS_OS_ReleaseSemaphore(XDEBUG_Semaphore);
#endif											 /* XDEBUG_CONFIG_SEMAPHORE */
				}
			}
		}
		/* For D2S, disable these flags, so that it will be printed regularly */
		level_flags &= ~XDEBUG_LABU_MSG_FLAG;
		level_flags &= ~XDEBUG_UART_MSG_FLAG;
		start_buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(level_flags);
	}

	if (level_flags & XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL)) {
		(void) XDEBUG_Abort(1u, "XDEBUG_LEVEL_FATAL was used! check the above 'FTL' error message", __FILE__, __LINE__);
	}
#ifdef XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST
	XDEBUG_PrintBufferStatus("->");
#endif											 /* XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST */

	return XSTATUS_OK;
}

#ifdef XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST
/*===========================================================================*/
PUBFUNC void XDEBUG_PrintBufferStatus(char *direction)
{
	char            buf[XDEBUG_MAX_MSG_LEN];
	long            bytes_in_buffer = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];
	XUCHAR          fullness;

	if (bytes_in_buffer < 0) {
		bytes_in_buffer += XDEBUG_SERIAL_BUFFER_SIZE;
	}
	fullness = (XUCHAR) ((bytes_in_buffer * 100) / XDEBUG_SERIAL_BUFFER_SIZE);

	xsnprintf(buf, sizeof (buf), "%s XX\tI: %X \tO: %X: %02dp \r\n", direction, XDEBUG_Memory_Flags[CUR_BUFFER_P_POS], XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS], fullness,);
	XDEBUG_SERIAL_OUT(buf);
}
#endif											 /* XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST */

#ifdef XDEBUG_CONFIG_STACK_CHECK
/*===========================================================================*/
PUBFUNC int XDEBUG_StackChecking(XUCHAR group_id, char *file_name, int line_no)
{
	XUSHORT         msg_len;
	XULONG          level_flags = XDEBUG_LEVEL_NONE;
	int             status;
	char            stack_err_msg[64];
	XULONG          msg_no = 0u;
	XUCHAR         *start_msg_p = NULL;
	XULONG          used_bytes;
	XULONG          total_bytes;
	XDEBUG_DEFINE_FUNC(XDEBUG_StackChecking)
		;

	status=X_NDS_OS_GetStackInfo(&used_bytes, &total_bytes);
	if (status != X_NDS_OS_STATUS_OK) {
		return -1;
	}

#ifdef XTVSER_FEATURE_STACK_CHECKING_ASSERT
	if ((total_bytes - used_bytes) < (XULONG) XTVSER_FEATURE_STACK_CHECKING_ASSERT) {
		msg_len = (XUSHORT) sprintf(stack_err_msg, "STACK CK: %08lx/%08lx used", used_bytes, total_bytes);
		level_flags = XDEBUG_LEVEL_FATAL;
		start_msg_p = NULL;
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
			start_msg_p = SERIALPRINT_XDEBUG_get_buf(0u, XDEBUG_BIT_ID(level_flags), &msg_no);
		}
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
			start_msg_p = DISKPRINT_XDEBUG_get_buf(0u, XDEBUG_BIT_ID(level_flags), &msg_no);
		}
#endif

		if (start_msg_p == NULL) {
			return -1;
		}

		start_msg_p += XDEBUG_MSG_START_LEN;

		msg_len = (XUSHORT) xsnprintf((char *) start_msg_p, XDEBUG_MAX_MSG_LEN, "%04u ^%08lu !%s -%s <F:%s L:%ld >%s", (unsigned int) msg_no & 0x1FFFu, (unsigned int) XDEBUG_get_time_in_ms(), XDEBUG_levels[level_flags].c_name, GET_COMP_NAME(group_id), file_name, line_no, stack_err_msg);

		level_flags = XDEBUG_BIT_ID(level_flags) | XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_ENCRYPT_FLAG;

		(void) Check_Ending(start_msg_p, msg_len, level_flags, msg_no, XFALSE, XFALSE);
	}
#endif /* XTVSER_FEATURE_STACK_CHECKING_ASSERT */
#ifdef XTVSER_FEATURE_STACK_CHECKING_WARN
	if ((total_bytes - used_bytes) < (XULONG) XTVSER_FEATURE_STACK_CHECKING_WARN) {
		msg_len = (XUSHORT) sprintf(stack_err_msg, "STACK CK: %08lx/%08lx used", used_bytes, total_bytes);
		level_flags = XDEBUG_LEVEL_WARNING;
		start_msg_p = NULL;
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
			start_msg_p = SERIALPRINT_XDEBUG_get_buf(0u, XDEBUG_BIT_ID(level_flags), &msg_no);
		}
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
			start_msg_p = DISKPRINT_XDEBUG_get_buf(0u, XDEBUG_BIT_ID(level_flags), &msg_no);
		}
#endif

		if (start_msg_p == NULL) {
			return -1;
		}

		start_msg_p += XDEBUG_MSG_START_LEN;

		msg_len = (XUSHORT) xsnprintf((char *) start_msg_p, XDEBUG_MAX_MSG_LEN, "%04u ^%08lu !%s -%s <F:%s L:%ld >%s", (unsigned int) msg_no & 0x1FFFu, (unsigned int) XDEBUG_get_time_in_ms(), XDEBUG_levels[level_flags].c_name, GET_COMP_NAME(group_id), file_name, line_no, stack_err_msg);

		level_flags = XDEBUG_BIT_ID(level_flags) | XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_ENCRYPT_FLAG;

		(void) Check_Ending(start_msg_p, msg_len, level_flags, msg_no, XFALSE, XFALSE);
	}
#endif /* XTVSER_FEATURE_STACK_CHECKING_WARN*/

	return ((int) total_bytes - (int) used_bytes);
}
#endif /* XDEBUG_CONFIG_STACK_CHECK */

static char    *Last_Event;
static char    *Last_Event_Pointer;
static XUSHORT  Event_Count;
static XULONG   Last_Msg_No;
PRVFUNC void Ck_Close_Event(void)
{

	if (Event_Count && (Last_Msg_No == XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS])) {
		sprintf(Last_Event_Pointer, "%4d", Event_Count);
	}

	Event_Count = 0u;
	Last_Msg_No = 0u;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC XSTATUS XDEBUG_PrintMsg_ln(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *format, ...)
	/*lint -restore */
{
	va_list         args;
	XSTATUS         status = XSTATUS_OK;
	size_t          skip;
	XDEBUG_DEFINE_FUNC(XDEBUG_PrintMsg_ln)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, *(msgInfo->groupId))) {
		return XSTATUS_ERROR;
	}

	if ((msgInfo->fileInfo->fileName != NULL) && (msgInfo->fileInfo->fileName[0] == '\0')) {
		msgInfo->fileInfo->fileName = NULL;
	}

	if ((msgInfo->funcInfo->funcName != NULL) && (msgInfo->funcInfo->funcName[0] == '\0')) {
		msgInfo->funcInfo->funcName = NULL;
	}

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, format);
		/*lint -restore */
		status = Local_Format_Msg(msgInfo, line_no, level_flags, format, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}
	return status;
}

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
PRVFUNC void XDEBUG_get_msg_no(XULONG * msg_no)
{
	static XULONG   global_msg_no = 0;
	XDEBUG_DEFINE_FUNC(XDEBUG_get_msg_no)
		;
	START_CRITICAL;
	global_msg_no++;
	if (global_msg_no == 10000) {
		global_msg_no = 0;
	}
	*msg_no = global_msg_no;
	END_CRITICAL;
	return;
}
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Print_Text_ln(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *text)
{
	XSTATUS         status = XSTATUS_OK;
	XDEBUG_DEFINE_FUNC(XDEBUG_Print_Text_ln)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, *(msgInfo->groupId))) {
		return XSTATUS_ERROR;
	}

	if ((msgInfo->fileInfo->fileName != NULL) && (msgInfo->fileInfo->fileName[0] == '\0')) {
		msgInfo->fileInfo->fileName = NULL;
	}

	if ((msgInfo->funcInfo->funcName != NULL) && (msgInfo->funcInfo->funcName[0] == '\0')) {
		msgInfo->funcInfo->funcName = NULL;
	}

	status = Local_Format_Text(msgInfo, line_no, level_flags, text);
	return status;
}

/*lint -save -e960 *//* var_args */
PRVFUNC XSTATUS Local_Format_Text(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *text, ...)
	/*lint -restore */
{
	/* This function really should never be called with any varargs, but it allows a clean way to wrap Local_Format_Msg */
	XSTATUS         status = XSTATUS_OK;
	size_t          skip;
	va_list         args;
	XDEBUG_DEFINE_FUNC(Local_Format_Text)
		;

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, text);
		/*lint -restore */
		status = Local_Format_Msg(msgInfo, line_no, level_flags, text, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}
	return status;
}
PRVFUNC XSTATUS Local_Format_Msg(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *format, va_list args, size_t * skip)
{
	XUSHORT         msg_len = 0u;
	size_t          bytes_remaining = (size_t) XDEBUG_MAX_MSG_LEN;
	XUCHAR         *start_msg_p;
	XULONG          msg_no = 0u;
#ifndef XTVSER_CONFIG_COMPRESSED_DEBUG
	char           *task_name = NULL;
	XULONG          task_id = 0u;
#endif											 /* !XTVSER_CONFIG_COMPRESSED_DEBUG */
	XUCHAR          level_id = (XUCHAR) (level_flags & XDEBUG_MAX_MASK_LEVELS);	/* Up to 16 levels */
#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
	char            strToFmt[2 * XDEBUG_HDD_MAX_MSG_LENGTH /* + 3 */ ];
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */
	XDEBUG_DEFINE_FUNC(Local_Format_Msg)
		;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	/* Convert to bit fields */
	level_flags = (level_flags & ~(XDEBUG_MAX_MASK_LEVELS)) | XDEBUG_BIT_ID(level_id);

#ifdef XDEBUG_CONFIG_STACK_CHECK
	if (!(level_flags & XDEBUG_NO_STACK_CK_FLAG)) {
		(void) XDEBUG_StackChecking(*(msgInfo->groupId), (char *) msgInfo->fileInfo->fileName, line_no);
	}
#endif

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
	start_msg_p = (XUCHAR *) strToFmt;
	XDEBUG_get_msg_no(&msg_no);
#else												 /* !XDEBUG_CONFIG_D2S_VIA_CORE */
	start_msg_p = NULL;
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		start_msg_p = SERIALPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		start_msg_p = DISKPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif

	if (start_msg_p == NULL) {
		return XSTATUS_ERROR;
	}
	start_msg_p += XDEBUG_MSG_START_LEN;
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

	if (!(level_flags & XDEBUG_RAW_MSG_FLAG)) {
#ifdef XTVSER_CONFIG_COMPRESSED_DEBUG

		/* Compressed is SSSS^TTTTTTTT!L-CMP, where level is a number. */
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "%04u^%08u!%u-%s>", (unsigned int) msg_no & 0x1FFF, (unsigned int) XDEBUG_get_time_in_ms(), level_id, GET_COMP_NAME(*(msgInfo->groupId)));

#else												 /* ! XTVSER_CONFIG_COMPRESSED_DEBUG */

		/* Always start with SEQ, Time, Level, and Comp */
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
#ifdef XDEBUG_CONFIG_SUPPRESS_TIMESTAMP
		msg_len += (XUSHORT) xsnprintf((char *) (start_msg_p + msg_len), bytes_remaining, "%04lu !%-3s -%-4s ", (unsigned int) msg_no & 0x1FFFu, XDEBUG_levels[level_id].c_name, GET_COMP_NAME(*(msgInfo->groupId)));
#else												 /* !XDEBUG_CONFIG_SUPPRESS_TIMESTAMP */
		msg_len += (XUSHORT) xsnprintf((char *) (start_msg_p + msg_len), bytes_remaining, "%04lu ^%08lu !%-3s -%-4s ", (unsigned int) msg_no & 0x1FFFu, (unsigned int) XDEBUG_get_time_in_ms(), XDEBUG_levels[level_id].c_name, GET_COMP_NAME(*(msgInfo->groupId)));
#endif											 /* !XDEBUG_CONFIG_SUPPRESS_TIMESTAMP */
#if defined(XDEBUG_SUPPORT_MMAC_NUCLEUS)
		task_name = XDEBUG_Get_Task_Name();
#endif											 /* XDEBUG_SUPPORT_MMAC_NUCLEUS */
#if defined (XDEBUG_CONFIG_PRINT_TASK_ID)
		task_id = X_NDS_OS_Get_Task_Handle();
#endif											 /* XDEBUG_CONFIG_PRINT_TASK_ID */

#if !defined(XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE)	/* In Dual, we always add I:M or I:S here */
		if (msgInfo->fileInfo->fileName || msgInfo->funcInfo->funcName || line_no || task_name || task_id)
#endif
		{
			CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
			msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "<");

#if defined(XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE)
			CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
			msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "I:M ");
#else
			msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "I:S ");
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
#endif											 /* XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE */

			if (msgInfo->fileInfo->fileName) {
				CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
				msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "F:%s ", msgInfo->fileInfo->fileName);
			}
			if (msgInfo->funcInfo->funcName) {
				CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
				msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "P:%s ", msgInfo->funcInfo->funcName);
			}
			if (line_no) {
				CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
				msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "L:%d ", line_no);
			}
			if (task_id) {
				CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
				msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "T:%lu ", task_id);
			}
			if (task_name) {
				CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
				msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "T:%s ", task_name);
			}

			/* Remove the last space */
			/* REMOVED: consistant with the old spec, and other components (e.g., NDS core) */
			/* msg_len--; */
		}
		/* This is part of the standard, not the closing of the "<" above... */
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, ">");

#endif											 /* !XTVSER_CONFIG_COMPRESSED_DEBUG */
	}
	/* format message text */
	if ((format != NULL) && (*format != '\0')) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xvsnprintf((char *) start_msg_p + msg_len, bytes_remaining, format, args, skip);
	} else {
		if (skip != NULL) {
			*skip = (size_t) -1;
		}
	}
#ifdef XDEBUG_DEBUG
	if (!msg_len) {
		XDEBUG_SERIAL_OUT("9999 ^00000000 !WRN -XDBG >**** XDEBUG Unexpected zero size msg_len\r\n");
	}
#endif
#else
	char            strToFmt[2 * XDEBUG_HDD_MAX_MSG_LENGTH /* + 3 */ ];
	start_msg_p = (XUCHAR *) strToFmt;
	CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
	msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "<");

	if (msgInfo->fileInfo->fileName) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "F:%s ", msgInfo->fileInfo->fileName);
	}
	if (msgInfo->funcInfo->funcName) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "P:%s ", msgInfo->funcInfo->funcName);
	}
	if (line_no) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "L:%d ", line_no);
	}
	if (task_id) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "T:%lu ", task_id);
	}
	if (task_name) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xsnprintf((char *) start_msg_p + msg_len, bytes_remaining, "T:%s ", task_name);
	}
	if ((format != NULL) && (*format != '\0')) {
		CALC_REMAINING(bytes_remaining, XDEBUG_MAX_MSG_LEN, msg_len);
		msg_len += (XUSHORT) xvsnprintf((char *) start_msg_p + msg_len, bytes_remaining, format, args, skip);
	} else {
		if (skip != NULL) {
			*skip = (size_t) -1;
		}
	}
#endif
#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
	if (start_msg_p[msg_len - 1] == '\n') {
		msg_len--;
	}
	if (start_msg_p[msg_len - 1] == '\r') {
		msg_len--;
	}
	msg_len += sprintf((char *) start_msg_p + msg_len, "\r\n");
	XDEBUG_ASSERT(msg_len < sizeof (strToFmt));

	XMW_Printf(start_msg_p);
	return XSTATUS_OK;
#else
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
__android_log_print(3, "XDEBUG_ANDROID",start_msg_p);
#else
	/*lint -save -e960 *//* The inline ?: is cleaner than the alternative */
	return Check_Ending(start_msg_p, msg_len, level_flags, msg_no, (skip != NULL) ? XTRUE : XFALSE, XFALSE);
	/*lint -restore */
#endif
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC int XDEBUG_Printf(unsigned char group_id, unsigned long level_flags, const char *format, ...)
	/*lint -restore */
{
	va_list         args;
	XDEBUG_DEFINE_FUNC(XDEBUG_Printf)
		;
	/*lint -save -e530 *//* varargs */
	va_start(args, format);
	/*lint -restore */
	(void) XDEBUG_FullVPrintf(group_id, NULL, NULL, 0, level_flags, format, args);
	/*lint -save -e950 *//* varargs */
	va_end(args);
	/*lint -restore */
	return 0;
}

PUBFUNC int XDEBUG_FullVPrintf(unsigned char group_id, char *file_name, char *func_name, int line, unsigned long level_flags, const char *format, va_list args)
{
	XDEBUG_MSG_INFO msgInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_DEFINE_FUNC(XDEBUG_FullVPrintf)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return 0;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, group_id)) {
		return 0;
	}

	msgInfo.groupId = &group_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = file_name;
	msgInfo.funcInfo->funcName = func_name;

	(void) Local_Format_Msg(&msgInfo, line, level_flags, format, args, NULL);
	return 0;

}

/*lint -save -e960 *//* var_args */
PUBFUNC int XDEBUG_FullPrintf(unsigned char group_id, char *file_name, char *func_name, int line, unsigned long level_flags, const char *format, ...)
	/*lint -restore */
{
	va_list         args;
	XDEBUG_MSG_INFO msgInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_FILE_INFO fileInfo;
	size_t          skip;
	XSTATUS         status = XSTATUS_OK;
	XDEBUG_DEFINE_FUNC(XDEBUG_FullPrintf)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return 0;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, group_id)) {
		return 0;
	}

	msgInfo.groupId = &group_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = file_name;
	msgInfo.funcInfo->funcName = func_name;

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, format);
		/*lint -restore */
		status = Local_Format_Msg(&msgInfo, line, level_flags, format, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}
	return 0;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_RegisterComp(const char *comp_name, XUCHAR * comp_id, XBOOL enabled, XULONG default_levels, const char *version_string, XDEBUG_UNIT_TEST unit_test_cb)
{
	XUSHORT         cur_pos;
	XUCHAR          empty[4];
	XBOOL           already_found = XFALSE;
	char            level_str[19];
	int             i;
	XDEBUG_DEFINE_FUNC(XDEBUG_RegisterComp)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	memset(empty, 0, (size_t) 4);

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Attempting to register component %s...", comp_name);

	if (XDEBUG_Init_Was_Called != XDEBUG_INITIALIZED) {
		/* Only allow XDebug to register */
		if (strncmp(comp_name, "XDBG", (size_t) 4) != 0) {
			return XSTATUS_NOT_AVAILABLE;
		}
	}

	START_CRITICAL;

	/* Find the string in memory (either from a previous registration, or from pre-loading) */
	for (cur_pos = 0u; cur_pos <= XDEBUG_MAX_COMPONENT; cur_pos++) {
		if (strncmp(comp_name, (const char *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + cur_pos], (size_t) 4) == 0) {
			*comp_id = (XUCHAR) cur_pos;
			already_found = XTRUE;
			break;
		}
	}

	/* If it wasn't found, and we don't have a fixed location, then search for an empty space */
	if (already_found == XFALSE) {
		for (cur_pos = 0u; cur_pos <= XDEBUG_MAX_COMPONENT; cur_pos++) {
			if (memcmp((void *) empty, (const void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + cur_pos], (size_t) 4) == 0) {
				*comp_id = (XUCHAR) cur_pos;
				break;
			}
		}
	}

	/* If it's still 0xFF, then we didn't find space */
	if (*comp_id == 0xFFu) {
		END_CRITICAL;
		XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "Error registering component %s: no space found!", comp_name);
		return XSTATUS_IN_USE;
	}

	strncpy((char *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + *comp_id], comp_name, (size_t) 4);

	END_CRITICAL;

	if (version_string == NULL) {
		version_string = (char *) &XDEBUG_Memory_Flags[XDEBUG_NO_VERSION_STRING_POS];
	}

	/* We allow component to reregister. The name, of course, cannot change. The version string can be set, but not unset. The default level will always take the latest one */
	/* Update the cached copy */
	#ifdef XDEBUG_CONFIG_UI_FORMAT
	strncpy(XDEBUG_component[*comp_id].ui_name, comp_name, (size_t) 10);
	#endif
	strncpy(XDEBUG_component[*comp_id].c_name, comp_name, (size_t) 4);

	/* Save the default settings (these aren't PMed) */
	XDEBUG_component[*comp_id].default_levels = default_levels;
	if (enabled == XTRUE) {
		XDEBUG_component[*comp_id].default_levels |= 0x80000000uL;
	}

	/* We'll use the lack of a version string as a way to identify the first registration for a component (since after it registers (but NOT during pre-assignment), the Version String will always be set (even if it's just to NO_VersionString)) */
	if (XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + *comp_id] == 0uL) {
		/* (Re-)Apply the defaults, if any */
		RUNTIME_ResetDefaults(XFALSE, *comp_id);

		XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + *comp_id] = (XULONG) version_string;
	} else if ((XULONG) version_string != XDEBUG_Memory_Flags[XDEBUG_NO_VERSION_STRING_POS]) {
		/* Only update the version string if it's got a real string */
		XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + *comp_id] = (XULONG) version_string;
	} else {
		/* Nothing to do */
	}

	/* Always update the unit test */
	XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + *comp_id] = (XULONG) unit_test_cb;

	/* Notify anyone who's interested */
	for (i = 0; i < 5; i++) {
		/*lint -save -e611 *//* NULL function ptr */
		if (NewRegistrationCallbacks[i] != (XDEBUG_NEW_REGISTRATION_CALLBACK) NULL) {
			/*lint -restore */
			(*(NewRegistrationCallbacks[i])) (comp_name, *comp_id);
		}
	}

	XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG, "Registered %s component %s as #%u (UT:0x%lX):", (already_found == XTRUE) ? "existing" : "new", comp_name, *comp_id, (XULONG) unit_test_cb);
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "%s", (char *) XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + *comp_id]);
	memset(level_str, 0, sizeof(level_str));
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "%s", RUNTIME_GetCompLevelsStr(*comp_id, level_str, (int) sizeof(level_str)));
	return XSTATUS_OK;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC XSTATUS XDEBUG_NG_Format_Msg(const XDEBUG_MSG_INFO2 * msgInfo, /*const unsigned char * comp, char * file, char * func, */ int line, XULONG flags, const char *format, ...)
	/*lint -restore */
{
	XSTATUS         status = XSTATUS_OK;
	XDEBUG_FUNC_INFO funcInfoOld;
	XDEBUG_FILE_INFO fileInfoOld;
	XDEBUG_MSG_INFO msgInfoOld;
	va_list         args;
	size_t          skip;
	XDEBUG_DEFINE_FUNC(XDEBUG_NG_Format_Msg)
		;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	/* If the component is UNK, then we only allow LOW and above... TODO: FIXME! */
	if (**(msgInfo->groupId) == 0xFFu) {
		/* The level is stored as the lowest nibble of flags */
		if (((flags) & 0xFu) > XDEBUG_LEVEL_LOW_REPORT) {
			return XSTATUS_ERROR;
		}
	} else if (!(((XDEBUG_CK_MASK(**(msgInfo->groupId), XDEBUG_API_level_mask_large[((flags) & 0xFu)])) && (XDEBUG_CK_MASK(**(msgInfo->groupId), XDEBUG_API_group_mask_large))) || ((XDEBUG_API_enable_errors & XDEBUG_BIT_ID(((flags) & 0xFu))) && !(XDEBUG_CK_MASK(**(msgInfo->groupId), XDEBUG_API_group_mask_large))))) {
		/* Pass this message if either the component is enabled and the level is enabled, or if the component is disabled and the level is considered an "error */
		return XSTATUS_ERROR;
	} else {
		/* Everything's ok... */
	}
#endif
	/* The new format has an extra * in the groupId */
	fileInfoOld.fileName = msgInfo->fileInfo->fileName;
	funcInfoOld.funcName = msgInfo->funcInfo->funcName;
	msgInfoOld.groupId = *(msgInfo->groupId);
	msgInfoOld.fileInfo = &fileInfoOld;
	msgInfoOld.funcInfo = &funcInfoOld;

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, format);
		/*lint -restore */
		status = Local_Format_Msg(&msgInfoOld, line, flags, format, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}

	return status;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC XSTATUS XDEBUG_Format_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, const char *format, ...)
	/*lint -restore */
{
	XSTATUS         status = XSTATUS_OK;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;
	va_list         args;
	size_t          skip;
	XDEBUG_DEFINE_FUNC(XDEBUG_Format_Msg)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, group_id)) {
		return XSTATUS_ERROR;
	}

	msgInfo.groupId = &group_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = file_name;
	msgInfo.funcInfo->funcName = NULL;

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, format);
		/*lint -restore */
		status = Local_Format_Msg(&msgInfo, line_no, level_flags, format, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}
	return status;
}

#ifdef XDEBUG_CONFIG_SSP_SUPPORT
/*lint -save -e960 *//* var_args */
PRVFUNC XSTATUS XDEBUG_Ssp_Format_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, const char *format, ...)
	/*lint -restore */
{
	XSTATUS         status = XSTATUS_OK;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;
	XUCHAR          comp_id;
	va_list         args;
	size_t          skip;
	XDEBUG_DEFINE_FUNC(XDEBUG_Ssp_Format_Msg)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("SSP", &comp_id);

	if (!XDEBUG_G_CK_FILTER(XDEBUG_LEVEL_ALL_OLD, comp_id)) {
		return XSTATUS_OK;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = file_name;
	msgInfo.funcInfo->funcName = NULL;

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, format);
		/*lint -restore */
		status = Local_Format_Msg(&msgInfo, line_no, XDEBUG_LEVEL_ALL_OLD, format, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}
	return status;
}
#endif
#ifdef OTV_XDEBUG_SUPPORT
#define OTV_PREFIX_LEN	26

#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined (XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
#define OTV_LINE_BUFFER_SIZE 255
static char     OTV_Putchar_Buf[OTV_LINE_BUFFER_SIZE + 1];
static int      OTV_Putchar_Buf_Idx = 0;

/*===========================================================================*/
PUBFUNC int XDEBUG_Otv_Putchar(int c)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Otv_Putchar)
		;

	OTV_Putchar_Buf[OTV_Putchar_Buf_Idx++] = c;
	if ((c == '\n') || (OTV_Putchar_Buf_Idx == OTV_LINE_BUFFER_SIZE)) {
		/* Null is added in XDEBUG_Otv_Text_Msg */
		XDEBUG_Otv_Text_Msg(OTV_Putchar_Buf_Idx, OTV_Putchar_Buf);
		OTV_Putchar_Buf_Idx = 0;
	}
	return c;																			 /* Required by OpenTV's putchar function definition */
}
#endif											 /* Foxtel */

/*===========================================================================*/
PUBFUNC void XDEBUG_Otv_Text_Msg(XUSHORT text_len, char *text)
{
	XULONG          level_flags;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;
	XUCHAR          comp_id;
	XDEBUG_DEFINE_FUNC(XDEBUG_Otv_Text_Msg)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	RUNTIME_GetCompId("OTV", &comp_id);

	if (!(XDEBUG_CK_MASK(comp_id, XDEBUG_API_group_mask_large))) {
		return;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = NULL;
	msgInfo.funcInfo->funcName = NULL;

	level_flags = XDEBUG_LEVEL_ALL_OLD;

	if (text_len > XDEBUG_MAX_MSG_LEN) {
		text_len = XDEBUG_MAX_MSG_LEN;
	}

	text[text_len] = '\0';

	(void) Local_Format_Text(&msgInfo, 0, level_flags, text);
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Xtvfs_Msg(const char *format, va_list args)
{

	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;
	XUCHAR          comp_id;
	XDEBUG_DEFINE_FUNC(XDEBUG_Xtvfs_Msg)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("XFS", &comp_id);

	if (!XDEBUG_G_CK_FILTER(XDEBUG_LEVEL_ALL_OLD, comp_id)) {
		return XSTATUS_OK;
	}

	if (*format == '\n') {
		format++;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = NULL;
	msgInfo.funcInfo->funcName = NULL;

#ifdef XDEBUG_DEBUG
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (!XDEBUG_Start_was_called) {
		if (!XDEBUG_uart_ready) {
			XDEBUG_uart_ready = XTRUE;
			SERIALPRINT_XDEBUG_Ck_Ready();
		}
		return Local_Format_Msg(&msgInfo, 0, XDEBUG_LEVEL_ALL_OLD | XDEBUG_UART_MSG_FLAG, format, args, NULL);
	}
#endif
#endif
	return Local_Format_Msg(&msgInfo, 0, XDEBUG_LEVEL_ALL_OLD, format, args, NULL);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Mlc2_Msg(char *spec_prefix, const char *is_error, const char *format, va_list args)
{
	XULONG          level_flags;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;
	XUCHAR          comp_id;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("BDOM", &comp_id);

	if ((is_error != NULL) && (*is_error == 'E')) {
		level_flags = XDEBUG_LEVEL_ERROR;
	} else {
		level_flags = XDEBUG_LEVEL_LOW_REPORT;
	}

	if ((spec_prefix != NULL) && (*spec_prefix == '\0')) {
		spec_prefix = NULL;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, comp_id)) {
		return XSTATUS_OK;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = spec_prefix;
	msgInfo.funcInfo->funcName = NULL;

	return Local_Format_Msg(&msgInfo, 0, level_flags, format, args, NULL);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Mlc_Msg(int nLevel, const char *format, va_list args)
{

	XULONG          level_flags;
	XDEBUG_MSG_INFO msgInfo;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XUCHAR          comp_id;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("BDOM", &comp_id);

	if ((XULONG) nLevel & 0x1u) {
		level_flags = XDEBUG_LEVEL_HIGH_REPORT;
	} else {
		if (nLevel < 0x80) {
			level_flags = XDEBUG_LEVEL_LOW_REPORT;
		} else {
			level_flags = XDEBUG_LEVEL_ERROR;
		}
	}
	if (!XDEBUG_G_CK_FILTER(level_flags, comp_id)) {
		return XSTATUS_OK;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = NULL;
	msgInfo.funcInfo->funcName = NULL;

	return Local_Format_Msg(&msgInfo, 0, level_flags, format, args, NULL);
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC XSTATUS XDEBUG_Ver_Msg(const char *format, ...)
	/*lint -restore */
{
	XDEBUG_MSG_INFO msgInfo;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XUCHAR          comp_id;
	size_t          skip;
	XSTATUS         status = XSTATUS_OK;
	va_list         args;

	XULONG          level_flags = XDEBUG_LEVEL_LOW_REPORT;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("VER", &comp_id);

	if (!XDEBUG_G_CK_FILTER(level_flags, comp_id)) {
		return XSTATUS_OK;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = NULL;
	msgInfo.funcInfo->funcName = NULL;

	skip = (size_t) 0;
	while((XSTATUS_OK == status) && (skip != (size_t) -1)) {
		/*lint -save -e530 *//* varargs */
		va_start(args, format);
		/*lint -restore */
		status = Local_Format_Msg(&msgInfo, 0, level_flags, format, args, &skip);
		/*lint -save -e950 *//* varargs */
		va_end(args);
		/*lint -restore */
	}
	return status;
}

#if !defined(XDEBUG_STANDALONE)
/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Mdi_Msg(int nLevel, const char *format, va_list args)
{
	XULONG          level_flags;

	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;
	XUCHAR          comp_id;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("MDI", &comp_id);

	switch (nLevel) {

		case META_MESSAGE_REQUIRED:
		case META_MESSAGE_DEBUG:

			level_flags = XDEBUG_LEVEL_LOW_REPORT;
			break;

		case META_MESSAGE_ERROR:

			level_flags = XDEBUG_LEVEL_ERROR;
			break;

		case META_MESSAGE_ALL:
		case META_MESSAGE_NONE:
			level_flags = XDEBUG_LEVEL_ALL_OLD;
			break;

		default:
			level_flags = XDEBUG_LEVEL_HIGH_REPORT;
			break;
	}
	if (!XDEBUG_G_CK_FILTER(level_flags, comp_id)) {
		return XSTATUS_OK;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = NULL;
	msgInfo.funcInfo->funcName = NULL;

	return Local_Format_Msg(&msgInfo, 0, level_flags, format, args, NULL);
}
#endif											 /* !XDEBUG_STANDALONE */
#if defined(XDEBUG_SUPPORT_MMAC_NUCLEUS)
#include "mmac/debug.h"
/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Mmac_print(XUCHAR level, const char *format, va_list args)
{
	XULONG          level_flags;
	XUCHAR          comp_id;
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("STB", &comp_id);

	switch (level) {

		case MMAC_DEBUG_MSG:
		case MMAC_DEBUG_LOG:
		case MMAC_DEBUG_REPORT:
			level_flags = XDEBUG_LEVEL_LOW_REPORT;
			break;

		case MMAC_DEBUG_WARN:
			level_flags = XDEBUG_LEVEL_WARNING;
			break;

		case MMAC_DEBUG_ERROR:
			level_flags = XDEBUG_LEVEL_ERROR;
			break;

		case MMAC_DEBUG_FATAL:
			level_flags = XDEBUG_LEVEL_FATAL;
			break;

		default:
			level_flags = XDEBUG_LEVEL_ALL_OLD;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, comp_id)) {
		return XSTATUS_OK;
	}

	msgInfo.groupId = &comp_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = NULL;
	msgInfo.funcInfo->funcName = NULL;

	return Local_Format_Msg(&msgInfo, 0, level_flags, format, args, NULL);
}
#else
/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Mmac_print(XUCHAR level, const char *format, va_list args)
{
	/* Stub function */
	(void) level;
	(void) format;
	(void) args;

	return XSTATUS_ERROR;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Text_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT text_len, char *text)
{
	XDEBUG_FILE_INFO fileInfo;
	XDEBUG_FUNC_INFO funcInfo;
	XDEBUG_MSG_INFO msgInfo;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, group_id)) {
		return XSTATUS_ERROR;
	}

	msgInfo.groupId = &group_id;
	msgInfo.fileInfo = &fileInfo;
	msgInfo.funcInfo = &funcInfo;
	msgInfo.fileInfo->fileName = file_name;
	msgInfo.funcInfo->funcName = NULL;

	if (text_len) {
		text[text_len] = '\0';
	}

	return Local_Format_Text(&msgInfo, line_no, level_flags, text);
}

/*===========================================================================*/
/*lint -save -esym(818,file_name) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_Binary_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT data_len, const void *data)
/*lint -restore */
{
	XUCHAR         *start_msg_p;
	XUSHORT         msg_len;
	XULONG          msg_no = 0u;
	XUCHAR          level_id = (XUCHAR) (level_flags & XDEBUG_MAX_MASK_LEVELS);	/* Up to 16 levels */
	XDEBUG_DEFINE_FUNC(XDEBUG_Binary_Msg)
		;

	(void) line_no;																 /* We don't need this parameter, but we want a universal prototype */

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (!XDEBUG_G_CK_FILTER(level_flags, group_id)) {
		return XSTATUS_ERROR;
	}

	/* Binary data is always printed "Raw" and as Binary */
	level_flags |= XDEBUG_BINARY_DATA_FLAG;
	level_flags |= XDEBUG_RAW_MSG_FLAG;

	/* Convert to bit fields */
	level_flags = (level_flags & ~(XDEBUG_MAX_MASK_LEVELS)) | XDEBUG_BIT_ID(level_id);

	if (*file_name == '\0') {
		file_name = NULL;
	}
#ifdef XDEBUG_CONFIG_STACK_CHECK
	if (!(level_flags & XDEBUG_NO_STACK_CK_FLAG)) {
		(void) XDEBUG_StackChecking(group_id, file_name, line_no);
	}
#endif

	if (data == NULL) {
		data_len = 1u;
	}

	start_msg_p = NULL;
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		start_msg_p = SERIALPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		start_msg_p = DISKPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif

	if (start_msg_p == NULL) {
		return XSTATUS_ERROR;
	}

	start_msg_p += XDEBUG_MSG_START_LEN;

	msg_len = data_len;

	if ((data != NULL) && (msg_len != 0u)) {
		memcpy(start_msg_p, data, (size_t) msg_len);
	}

	return Check_Ending(start_msg_p, msg_len, level_flags, msg_no, XFALSE, XFALSE);
}

/*===========================================================================*/
/*lint -save -esym(818,file_name) *//* Can't be const */
PUBFUNC void XDEBUG_Repeat_Event(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, char *event)
	/*lint -restore */
{
	XUCHAR         *start_msg_p;
	XUSHORT         msg_len;
	XULONG          msg_no = 0u;
	XUCHAR          level_id;
	XDEBUG_DEFINE_FUNC(XDEBUG_Repeat_Event)
		;

	if (!XDEBUG_G_CK_FILTER(level_flags, group_id)) {
		return;
	}

	if (Event_Count && (event == Last_Event)) {
		Event_Count++;
		return;
	} else {
		Ck_Close_Event();
	}
	Last_Event = event;
	Event_Count++;

	level_id = (XUCHAR) (level_flags & XDEBUG_MAX_MASK_LEVELS);	/* Up to 16 levels */
	/* Convert to bit fields */
	level_flags = (level_flags & ~(XDEBUG_MAX_MASK_LEVELS)) | XDEBUG_BIT_ID(level_id);

	start_msg_p = NULL;
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		start_msg_p = SERIALPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		start_msg_p = DISKPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif

	if (start_msg_p == NULL) {
		return;
	}

	start_msg_p += XDEBUG_MSG_START_LEN;

	msg_len = (XUSHORT) xsnprintf((char *) start_msg_p, XDEBUG_MAX_MSG_LEN, "%04u ^%08u !%s -%s <F:%s L:%d >%s - %4d", (unsigned int) msg_no & 0x1FFFu, (unsigned int) XDEBUG_get_time_in_ms(), XDEBUG_levels[level_id].c_name, GET_COMP_NAME(group_id), file_name, line_no, event, Event_Count);

	(void) Check_Ending(start_msg_p, msg_len, level_flags, msg_no, XFALSE, XFALSE);

	Last_Msg_No = msg_no + 1u;
	Last_Event_Pointer = (char *) ((XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - Xdebug_Msg_Tail_Len) - 4u);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_PrintText(XUSHORT str_len, XULONG level_flags, char *string)
{
	XUCHAR          comp_id;
	XDEBUG_DEFINE_FUNC(XDEBUG_PrintText)


#ifndef XTV_VERSION_NUMBER
		int             i;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("EPG", &comp_id);

	if (!(XDEBUG_CK_MASK(comp_id, XDEBUG_API_group_mask_large)))
		return XSTATUS_OK;

	for (i = 0; i < 16; i++) {

		if ((level_flags & XDEBUG_MAX_MASK_LEVELS) == XDEBUG_BIT_ID(i))
			break;
	}
	if (i >= 16) {
		level_flags = (level_flags & (~XDEBUG_MAX_MASK_LEVELS)) | XDEBUG_LEVEL_ALL_OLD;
	} else {
		level_flags = (level_flags & (~XDEBUG_MAX_MASK_LEVELS)) | i;
	}
#endif
	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompId("EPG", &comp_id);
	return XDEBUG_Text_Msg(comp_id, NULL, 0, level_flags, str_len, string);
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_get_time_in_ms()
{

	XULONG          cur_time_in_ms = X_NDS_OS_Get_Time_In_Ticks();

	if (Tick_per_sec_gt_1000) {
		cur_time_in_ms /= Convert_Factor;
	} else {
		cur_time_in_ms *= Convert_Factor;
	}

	return (cur_time_in_ms & (XDEBUG_MAX_MS_SIZE - 1u));
}

/*===========================================================================*/
PUBFUNC void XDEBUG_Add_Time_Stamp(XUCHAR * buf_p, XULONG lost_msgs)
{
	XUCHAR          len;
	long            bytes_in_buffer;
	XUCHAR          fullness;
	XDEBUG_DEFINE_FUNC(XDEBUG_Add_Time_Stamp)
		;

	bytes_in_buffer = (long) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (long) XDEBUG_Memory_Flags[USED_BUFFER_POS];

	if (bytes_in_buffer < 0) {
		bytes_in_buffer += (long) XDEBUG_SERIAL_BUFFER_SIZE;
	}

	fullness = (XUCHAR) (((XULONG) bytes_in_buffer * 100u) / XDEBUG_BUFFER_SIZE);

	len = (XUCHAR) sprintf((char *) buf_p + (int) XDEBUG_MSG_START_LEN, HEADER_TIME_STR, XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER]++, lost_msgs, fullness, XDEBUG_Get_Current_Time(NULL, XFALSE));

	len -= 2u;																		 /* Remove the '\r\n' in the end */
	for (; len < HEADER_TIME_STR_LEN; len++) {
		buf_p[XDEBUG_MSG_START_LEN + len] = (XUCHAR) ' ';	/* pad with blanks */
	}

	buf_p[XDEBUG_MSG_START_LEN + HEADER_TIME_STR_LEN] = (XUCHAR) '\0';

	buf_p[XDEBUG_MSG_SOM_POS] = XDEBUG_SOM;
	buf_p[XDEBUG_MSG_LEN_POS] = HEADER_TIME_STR_LEN;	/* set the message len */

	buf_p[XDEBUG_MSG_OFC_LEVELS_POS] = XDEBUG_GET_OFC_LEVELS_VALUE(XDEBUG_LEVEL_MILESTONE);
	buf_p[XDEBUG_MSG_OFC_FLAGS_POS] = XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_NO_ENCRYPT_FLAG | XDEBUG_LABU_MSG_FLAG);

	buf_p[XDEBUG_MSG_USR_LEVELS_POS] = 0u;
	buf_p[XDEBUG_MSG_USR_FLAGS_POS] = 0u;
}

#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EncInit()
	/*!<
	  \Description: inititialze encryption variables
	  \Parameters:
	  \- keys :
	  \- num :
	  \Returns: XSTATUS_OK
	  \*--------------------------------------------------------------------------- */
{
	int             i;
	int             j;
	int             num = (int) sizeof (KeyArr) / (int) sizeof (KeyArr[0]);

	if (num > MAX_KEYS) {
		return XSTATUS_ERROR;
	}

	KeysNum = num;
	for (j = 0; j < KeysNum; j++) {
		for (i = 0; i < ASCII_LENGTH; i++) {
			EncArray[j][i] = (XUCHAR) i;
			DecArray[j][i] = (XUCHAR) i;
		}

		/*remove '\n' and '\r' from the massages */
		EncArray[j][10] = (XUCHAR) ' ';
		/* Note: this isn't really \r... not sure what IC was intending here */
		EncArray[j][11] = (XUCHAR) ' ';

		for (i = 0; i < CHR_RANGE; i++) {
			EncArray[j][i + FIRST_PRINTABLE_CHR] = (((XUCHAR) i + (XUCHAR) KeyArr[j]) % (XUCHAR) CHR_RANGE) + (XUCHAR) FIRST_PRINTABLE_CHR;
			DecArray[j][i + FIRST_PRINTABLE_CHR] = ((((XUCHAR) i - (XUCHAR) KeyArr[j]) + (XUCHAR) CHR_RANGE) % (XUCHAR) CHR_RANGE) + (XUCHAR) FIRST_PRINTABLE_CHR;
		}
	}
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC void XDEBUG_EncMessage(char *msg, int len)
{
	int             i;
	int             j;

	for (i = len - 1; i >= 0; i--) {
		j = i % KeysNum;
		msg[i] = (char) EncArray[j][msg[i]];
	}
}

/*===========================================================================*/
PUBFUNC void XDEBUG_DecMessage(char *msg, int len)
{
	int             i;
	int             j;

	for (i = len - 1; i >= 0; i--) {
		if ((msg[i] >= (char) 32) && (msg[i] <= (char) LAST_PRINTABLE_CHR)) {

			j = i % KeysNum;
			msg[i] = (char) DecArray[j][msg[i]];
		} else {
			msg[i] = ' ';
		}
	}
}
#endif
/*===========================================================================*/
/*lint -save -e550 *//* Not supposed to return */
PUBFUNC void XDEBUG_DoHalt(void)
{
	/* make this volatile since some compilers (e.g., TMM R15 ARM) are smart enough to detect that 5-5 = 0, and throw a warning */
	volatile int    i = 0;
	XDEBUG_DEFINE_FUNC(XDEBUG_DoHalt)
		;

#if defined(XTVSER_CONFIG_CPU_ST5514) || defined(XTVSER_CONFIG_CPU_ST5528) || defined(XTVSER_CONFIG_PLATFORM_HERMES) || defined(XDEBUG_CONFIG_ENDLESS_LOOP_ABORT)

	/* division by zero does not halt on these platforms - so start a critical section and do an endless loop */
	X_NDS_OS_Enter_Critical();
	while (1) {
		i++;
	}
#elif defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
	i = *(int *) (0x80000003);
#else

	/* cause the halt by division by zero */
	i = 5;
	/*lint -save -e414 */ /* Division by zero */
	XDEBUG_DivideByZeroResult = 10 / (i - 5);
	/*lint -restore */

#endif
}

/*lint -restore */

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Abort_With_Arg(unsigned char do_abort, const char *text, char *fileName, int lineNum, const char *expression)
{
	char            abort_text[XDEBUG_MAX_MSG_LEN];
	XDEBUG_DEFINE_FUNC(XDEBUG_Abort_With_Arg)
		;
	(void) xsnprintf(abort_text, sizeof (abort_text), "%s %s", text, expression);
	return (XSTATUS) XDEBUG_Abort(do_abort, abort_text, fileName, lineNum);
}

/*===========================================================================*/
PUBFUNC int XDEBUG_Abort(XUCHAR do_abort, const char *text, char *fileName, int lineNum)
{
	XUCHAR         *start_msg_p;
	XSTATUS         status = XSTATUS_OK; /* Do we halt or not (OK == halt) */
	XUSHORT         msg_len;
	XULONG          level_flags;
	XULONG          msg_no = 0u;
	XUCHAR          abort_diabled_reason = 0u;
#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
	char            strToFmt[2 * XDEBUG_HDD_MAX_MSG_LENGTH /* + 3 */ ];
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */
	XDEBUG_DEFINE_FUNC(XDEBUG_Abort)
		;

	if (*fileName == '\0') {
		fileName = NULL;
	}

	/* Don't use XDEBUG_LEVEL_FATAL here !! - it will go into loop! */
	level_flags = XDEBUG_ABORT_FLAG | XDEBUG_LABU_MSG_FLAG | XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR);

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
	start_msg_p = (XUCHAR *) strToFmt;
	XDEBUG_get_msg_no(&msg_no);
#else												 /* !XDEBUG_CONFIG_D2S_VIA_CORE */

	start_msg_p = NULL;
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		start_msg_p = SERIALPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		start_msg_p = DISKPRINT_XDEBUG_get_buf(0u, level_flags, &msg_no);
	}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */

#endif											 /* !XDEBUG_CONFIG_D2S_VIA_CORE */

	if (start_msg_p != NULL) {
		start_msg_p += XDEBUG_MSG_START_LEN;

		msg_len = (XUSHORT) xsnprintf((char *) start_msg_p, XDEBUG_MAX_MSG_LEN, "%04lu XDBG: XDEBUG_Abort: from file=%s, line=%d: error=<%s>\r\n", (unsigned int) msg_no & 0x1FFFu, fileName, lineNum, text);

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
		XMW_Printf(start_msg_p);
#else												 /* XDEBUG_CONFIG_D2S_VIA_CORE */
		(void) Check_Ending(start_msg_p, msg_len, level_flags, msg_no, XFALSE, XFALSE);
#endif											 /* ! XDEBUG_CONFIG_D2S_VIA_CORE */
	}

	/* Save information for periodic printout, if this is the first assert */
	if (FirstAssert.line == 0) {
		if (fileName) {
			strncpy(FirstAssert.filename, fileName, sizeof (FirstAssert.filename));
		} else {
			strcpy(FirstAssert.filename, "?");
		}
		FirstAssert.filename[sizeof (FirstAssert.filename) - 1u] = '\0';
		strncpy(FirstAssert.text, text, sizeof (FirstAssert.text));
		FirstAssert.text[sizeof (FirstAssert.text) - 1u] = '\0';
		FirstAssert.printed = XFALSE;
		FirstAssert.halt = XFALSE;
		FirstAssert.line = lineNum;
	}

	/* Always save the latest assert so we know if we need to stop */
	if (fileName) {
		strncpy(LatestAssert.filename, fileName, sizeof (LatestAssert.filename));
	} else {
		strcpy(LatestAssert.filename, "?");
	}
	LatestAssert.filename[sizeof (LatestAssert.filename) - 1u] = '\0';
	strncpy(FirstAssert.text, text, sizeof (LatestAssert.text));
	LatestAssert.text[sizeof (LatestAssert.text) - 1u] = '\0';
	LatestAssert.printed = XFALSE;
	LatestAssert.line = lineNum;

	/*lint -save -e611 *//* NULL function ptr */
	if (AbortHookCb != XDEBUG_ABORT_HOOK_CALLBACK_NONE) {	/* we have an abort hook callback func */
		/*lint -restore */
		do_abort = 0u;
		status = (*AbortHookCb) (text, fileName, lineNum);
		abort_diabled_reason = ABORT_HOOK_REASON;
	}

	if ((XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ABORT_DISABLED_E)) || (status != XSTATUS_OK)) {
		LatestAssert.halt = XFALSE;
	} else {
#ifndef XDEBUG_CONFIG_DISABLE_ABORT
		LatestAssert.halt = XTRUE;
#endif
	}

	if (!(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ABORT_DISABLED_E))) {

		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) STB_ABORT_HAPPEN_E);

		XDEBUG_SET_CKSUM;

#if 0
		/* Disable Abort so the box could function */
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID(ABORT_DISABLED_E);
#endif

#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
			msg_no = 0u;

			while (((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == NORMAL) && (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] < XDEBUG_Memory_Flags[CUR_BUFFER_P_POS])
				   ) || ((XDEBUG_Memory_Flags[DIRECTION_TEST_POS] == REVERSE) && (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] > XDEBUG_Memory_Flags[CUR_BUFFER_P_POS])
					   )
				  ) {
				/* wait a  to make sure the next try will get dump */
				X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
				/* So we don't get stuck forever */
				if (msg_no++ > (XDEBUG_SERIAL_BUFFER_SIZE / (XDEBUG_MSG_OVERHEAD_LEN + XDEBUG_MIN_PREFIX_LEN))) {
					break;
				}
			}
		}
#endif

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
			msg_no = 0u;
			/* Don't wait more than 30 seconds */
			while (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] != (XULONG) XDEBUG_DISK_ACTIVE_STATE) {
				X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
				if (msg_no++ > 30u) {
					break;
				}
			}

			/* Dump the current buffer */
			XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] = XDEBUG_Memory_Flags[USED_BUFFER_POS];
			XDEBUG_Memory_Flags[D2D_END_BUFFER_P_POS] = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];
			XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_COPY_BUF_READY_STATE;

#ifdef XDEBUG_DEBUG
#ifdef XDEBUG_CONFIG_READ_D2D
			if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
			{
				XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### XDEBUG D2D block is ready (in assert) T=%lu\r\n", XDEBUG_get_time_in_ms());
			}
#endif											 /* XDEBUG_DEBUG */

			/* Wait for the dump to take place */
			msg_no = 0u;
			while (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] != (XULONG) XDEBUG_DISK_ACTIVE_STATE) {
				X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
				/* Don't wait more than 30 seconds */
				if (msg_no++ > 30u) {
					break;
				}
			}
		}
#endif

		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * (XULONG) XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME);	/* Wait for OpenTV buffer to clear */

		/* Requested by Benka and Eyal to flush the buffer for the master */
#if defined(XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE) && !defined(XTVSER_CONFIG_MW_MI_SLAVE)
		{
			int             index = 0;
			for (index = 0; index < 5000; index++) {
				o_printf("\ndbk@nds::in XDEBUG_DoHalt() :message padding to push the abort prints into the uart buffer : iteration # : [%d] - !!!!!!!! \n", index);
			}
		}
#endif											 /* defined(XTVSER_CONFIG_PLATFORM_DUAL_DECODE1 ) && !defined(XTVSER_CONFIG_MW_MI_SLAVE) */

		if ((status == XSTATUS_OK) || do_abort) {
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) || defined(XDEBUG_LEVEL_HIGH_REPORT_ENABLED)
			XDEBUG_Memory_Flags[MAGIC_POS] = WARM_REBOOT_MAGIC;
			#ifdef XDEBUG_CONFIG_DISABLE_ABORT
				XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "XDEBUG_Abort was disabled XDEBUG_CONFIG_DISABLE_ABORT defined !!!!");			
			#else
				XDEBUG_DoHalt();   /* does not return */
			#endif
			
#else
			abort_diabled_reason = DISK_PRINT_REASON;
#endif
		} else {
			if (abort_diabled_reason != 0u) {
				abort_diabled_reason = ABORT_HOOK_FAILED_REASON;
			}
		}
	} else {
		abort_diabled_reason = OSD_MENU_ABORT_DISABLED_REASON;
	}

	XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "XDEBUG_Abort was disabled, reason=%u", abort_diabled_reason);
	return (int) status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func)
{
	AbortHookCb = func;

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_SetNewRegistrationCallback(XDEBUG_NEW_REGISTRATION_CALLBACK func, XBOOL set)
{
	int             i;
	XBOOL           found = XFALSE;
	XDEBUG_DEFINE_FUNC(XDEBUG_SetNewRegistrationCallback)
		;

	if (XDEBUG_Init_Was_Called != XDEBUG_INITIALIZED) {
		return XSTATUS_ERROR;
	}

	XDEBUG_HIGH_REPORT_2(0u, "%s Func = 0x%lX", (set == XTRUE) ? "Setting" : "Unsetting", (XULONG) func);

	for (i = 0; (i < 5) && !found; i++) {
		if (NewRegistrationCallbacks[i] == func) {
			found = XTRUE;
			if (set == XTRUE) {
				XDEBUG_WARNING_1(0u, "Can't set callback %lX; already set!\n", (XULONG) func);
			} else {
				/*lint -save -e611 *//* NULL function ptr */
				NewRegistrationCallbacks[i] = (XDEBUG_NEW_REGISTRATION_CALLBACK) NULL;
				/*lint -restore */
			}
		}
	}

	if (!found && !set) {
		XDEBUG_WARNING_1(0u, "Can't unset callback %lX; not set!\n", (XULONG) func);
	}

	if (!found && set) {
		for (i = 0; (i < 5) && !found; i++) {
			/*lint -save -e611 *//* NULL function ptr */
			if (NewRegistrationCallbacks[i] == (XDEBUG_NEW_REGISTRATION_CALLBACK) NULL) {
				/*lint -restore */
				found = XTRUE;
				NewRegistrationCallbacks[i] = func;
			}
		}
		if (!found) {
			XDEBUG_WARNING_1(0u, "Unable to set callback %lX; no room!\n", (XULONG) func);
		}
	}

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_RegisterNativeHook(char *name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func)
{
	int             i;
	int             found;
	XDEBUG_DEFINE_FUNC(XDEBUG_RegisterNativeHook)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	XDEBUG_HIGH_REPORT_4(0u, "name= %s, event= %d= 0x%x, func= 0x%lX", ((name == NULL) ? "(none)" : name), event, event, (XULONG) func);

	/* NOTE: there is no semaphore to save resources. So this API is not thread-safe */

	/*lint -save -e611 *//* NULL function ptr */
	if (func == XDEBUG_NATIVE_HOOK_CALLBACK_NONE) {	/* unregister a hook */
		for (i = 0; i < XDEBUG_MAX_NATIVE_HOOKS; i++) {	/* check all slots */
			if (NativeHookInfo[i].event == event) {
				NativeHookInfo[i].func = XDEBUG_NATIVE_HOOK_CALLBACK_NONE;
			}
		}
	} else {																			 /* register a hook */
		/* look for a free slot or the same event in the registered hooks */
		found = -1;
		for (i = 0; i < XDEBUG_MAX_NATIVE_HOOKS; i++) {	/* check all slots */
			if ((NativeHookInfo[i].event == event) && (NativeHookInfo[i].func != XDEBUG_NATIVE_HOOK_CALLBACK_NONE)) {	/* same event */
				found = i;
				break;																	 /* allow only one entry for this event */
			}
			if ((found == -1) && (NativeHookInfo[i].func == XDEBUG_NATIVE_HOOK_CALLBACK_NONE)) {	/* free slot */
				found = i;
				/* do not stop search here - we must check if the event exists in all the list */
			}
		}
		/*lint -restore */

		if (found == -1) {													 /* no space */
			XDEBUG_ERROR_4(0u, "name= %s, event= %d= 0x%x, func= 0x%lX - no space to register new hooks", ((name == NULL) ? "(none)" : name), event, event, (XULONG) func);
			return XSTATUS_ERROR;
		}

		/* update registered hooks entry */
		strncpy(NativeHookInfo[found].name, (name == NULL) ? "(none)" : name, ((unsigned int) sizeof (NativeHookInfo[found].name)) - 1u);
		NativeHookInfo[found].name[(unsigned int) sizeof (NativeHookInfo[found].name) - 1u] = '\0';	/* add a null terminator */
		NativeHookInfo[found].event = event;
		NativeHookInfo[found].func = func;

		XDEBUG_HIGH_REPORT_5(0u, "name= %s, event= %d= 0x%x, func= 0x%lX - added at slot= %d", ((name == NULL) ? "(none)" : name), event, event, (XULONG) func, found);
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_NativeHook(int event, int dataLen, char *data)
{
	int             i;
	int             found;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDEBUG_NativeHook)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	XDEBUG_HIGH_REPORT_3(0u, "event= %d= 0x%x, dataLen= %d", event, event, dataLen);

	/* look for the event in the registered hooks */
	found = -1;
	for (i = 0; i < XDEBUG_MAX_NATIVE_HOOKS; i++) {	/* check all slots */
		/*lint -save -e611 *//* NULL function ptr */
		if ((NativeHookInfo[i].event == event) && (NativeHookInfo[i].func != XDEBUG_NATIVE_HOOK_CALLBACK_NONE)) {	/* same event */
			/*lint -restore */
			found = i;
			break;																		 /* should be only one entry for this event */
		}
	}

	if (found == -1) {														 /* no such event */
		XDEBUG_HIGH_REPORT_2(0u, "event= %d= 0x%x - no registered hooks for this event", event, event);
		return XSTATUS_ERROR;
	}

	/* call the hook function */
	XDEBUG_HIGH_REPORT_5(0u, "event= %d= 0x%x - calling function at slot= %d, name= %s, func= 0x%lX", event, event, found, NativeHookInfo[found].name, (XULONG) NativeHookInfo[found].func);

	status = (*NativeHookInfo[found].func) (event, dataLen, data);

	return status;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_Init(void)
{

	int             i;
	XUCHAR          cold_type = 0u;
	XUCHAR          disable_post_mortem = 0u;
	XDEBUG_DEFINE_FUNC(XDEBUG_Init)
		;

	if (XDEBUG_Init_Was_Called != XDEBUG_NOT_INITIALIZED) {
		return;
	}
#ifdef XDEBUG_CONFIG_SEMAPHORE
	if (X_NDS_OS_STATUS_OK != X_NDS_OS_CreateSemaphore(&XDEBUG_Semaphore, 1)) {
		XDEBUG_SERIAL_OUT("9999 ^00000000 !ERR -XDBG >**** Couldn't create XDEBUG semaphore!\r\n");
		X_NDS_OS_Time_Delay(5u * X_NDS_OS_Time_Tick_Per_Sec());
		XDEBUG_DoHalt();
	}
#endif											 /* XDEBUG_CONFIG_SEMAPHORE */

	XDEBUG_Init_Was_Called = XDEBUG_INITIALIZING;

#ifdef XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM
	{
		key_t           key;
		int             shmid = -1;
		void           *ptr;

		key = 0x933284;															 /* 0xXDEBUG on the telephone */

		XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### Requesting PM in shared memory (size: %lu)\r\n", (unsigned long) XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE);

		/* Request PM area. If the app crashes, and you want to free the shmem, run ipcrm -M 0x933284 (note that this requires ipcrm, which is not available on MOR) */
		/*lint -save -e960 *//* signed | */
		shmid = shmget(key, XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE, IPC_CREAT | S_IRUSR | S_IWUSR);
		/*lint -restore */

		if (shmid == -1) {
			XDEBUG_SERIAL_OUT1("9999 ^00000000 !ERR -XDBG >**** Can't allocate memory! %d\r\n", errno);
			return;
		}

		XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### Attaching shmid %d...\r\n", shmid);
		/* Attach to the shared memory */
		/*lint -save -e960 *//* Octal */
		ptr = (XUCHAR *) shmat(shmid, (const void *) 0, SHM_RND /* 0 */ );
		/*lint -restore */
		if ((char *) ptr == (char *) -1) {
			XDEBUG_SERIAL_OUT2("9999 ^00000000 !ERR -XDBG >**** Can't attach to %d! (%d)\r\n", shmid, errno);
			return;
		}

		XDEBUG_post_mortem_p = (XUCHAR *) ptr;

		XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### Post Mortem successfully created and attached at 0x%lX\r\n", (unsigned long) XDEBUG_post_mortem_p);
	}
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_POSIX_SHMEM */
#ifdef XDEBUG_CONFIG_POST_MORTEM_LINUX
	{
		int             fd;
		fd = open("/dev/xdebug", O_RDWR | O_SYNC);
		if (fd == -1) {
			XDEBUG_SERIAL_OUT1("Couldn't open /dev/xdebug: errno is %d\r\n", errno);
			XDEBUG_DoHalt();
		}
		XDEBUG_post_mortem_p = (XUCHAR *) mmap(0, XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE, PROT_READ | PROT_WRITE, MAP_FILE | MAP_SHARED, fd, 0);
		if (XDEBUG_post_mortem_p == MAP_FAILED) {
			XDEBUG_SERIAL_OUT1("mmap failed: errno is %d\r\n", errno);
			XDEBUG_DoHalt();
		}
	}
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_LINUX */

	XDEBUG_Memory_Flags = (XULONG *) XDEBUG_FLAGS_ADDR;

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
	XMW_set_callback((Xdebug_callback) XDEBUG_callback);
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

	/* Global delay constant */
	Delay_of_125ms = X_NDS_OS_Time_Tick_Per_Sec() >> 3;

#ifndef XDEBUG_STANDALONE
	/* Initialize all file handles to 0 */
	for (i = 0; i < (int) (sizeof (DbgFileHandles) / sizeof (XDBG_FS_HANDLE)); i++) {
		DbgFileHandles[i] = XDBG_FS_INVALID_HANDLE;
	}
#endif											 /* XDEBUG_STANDALONE */

	/* Store the permanent version string */
	strncpy((char *) &XDEBUG_Memory_Flags[XDEBUG_NO_VERSION_STRING_POS], "No Version String", (size_t) 18);

#ifdef XDEBUG_CONFIG_PM_STATUS
	/* Store a copy of the flags for debugging purposes. TODO: Optimize this to use XDEBUG_Tmp_Buf */
	memcpy((void *) Tmp_Flags, (const void *) XDEBUG_Memory_Flags, sizeof (Tmp_Flags));
#endif											 /* XDEBUG_CONFIG_PM_STATUS */

	/* check the HW for Tick time stamp once */
	if (X_NDS_OS_Time_Tick_Per_Sec() > 1000u) {
		Convert_Factor = X_NDS_OS_Time_Tick_Per_Sec() / 1000u;
	} else {
		Tick_per_sec_gt_1000 = XFALSE;
		Convert_Factor = 1000u / X_NDS_OS_Time_Tick_Per_Sec();
	}

	/* init registered native hooks list */
	for (i = 0; i < XDEBUG_MAX_NATIVE_HOOKS; i++) {	/* check all slots */
		NativeHookInfo[i].name[0] = '\0';
		NativeHookInfo[i].event = 0;
		/*lint -save -e611 *//* NULL function ptr */
		NativeHookInfo[i].func = XDEBUG_NATIVE_HOOK_CALLBACK_NONE;
		/*lint -restore */
	}

	for (i = 0; i < 5; i++) {
		/*lint -save -e611 *//* NULL function ptr */
		NewRegistrationCallbacks[i] = (XDEBUG_NEW_REGISTRATION_CALLBACK) NULL;
		/*lint -restore */
	}

	if ((XDEBUG_Memory_Flags[MAGIC_POS] != ABNORMAL_REBOOT_MAGIC) && (XDEBUG_Memory_Flags[MAGIC_POS] != WARM_REBOOT_MAGIC)) {
		if (XDEBUG_Memory_Flags[MAGIC_POS] == 0u) {
			cold_type = (XUCHAR) XDEBUG_COLD_0_BOOT_STATE;
		} else {
			cold_type = (XUCHAR) XDEBUG_COLD_BOOT_STATE;
		}
	}

	if (!cold_type) {
		if (0 != strncmp((char *) &XDEBUG_Memory_Flags[XDEBUG_VERSION_TAG_POS], XDEBUG_VERSION + 3u, 4u)) {
			cold_type = (XUCHAR) XDEBUG_COLD_1_BOOT_STATE;
		}
	}

	if (!cold_type) {
		if ((XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] != UART_TYPE_BUF_MAGIC) && (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] != DISK_TYPE_BUF_MAGIC)) {
			XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		}
#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
			SERIALPRINT_check_sanity();
		}
#endif
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
			DISKPRINT_check_sanity();
		}
#endif

		if (XDEBUG_Memory_Flags[MAGIC_POS] == 0u) {
			cold_type = (XUCHAR) XDEBUG_COLD_2_BOOT_STATE;
		} else {
			if (XDEBUG_CKSUM_FAILED) {
				cold_type = (XUCHAR) XDEBUG_COLD_3_BOOT_STATE;
			}
		}
	}
	if (!cold_type) {

		cold_type = (XUCHAR) XDEBUG_WARM_REBOOT_STATE;

		/* Save the state that was in memory - from last boot */
		XDEBUG_Memory_Flags[XDEBUG_LAST_STATE_POS] = XDEBUG_Memory_Flags[XDEBUG_STATE_POS];

		if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E)) {	/* Direct to UART */
			disable_post_mortem = (XUCHAR) DIRECT_TO_UART_E;
		}

		if (!disable_post_mortem && !(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) POST_MORTEM_E))) {	/* Post mortem disabled */
			disable_post_mortem = (XUCHAR) POST_MORTEM_E;
		}

		if (!disable_post_mortem && (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) SHORT_POST_MORTEM_E)) && (XDEBUG_Memory_Flags[XDEBUG_EMPTY_BUF_POS] == 0u)) {
			disable_post_mortem = (XUCHAR) SHORT_POST_MORTEM_E;
		}

		if (!disable_post_mortem && (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) SMART_POST_MORTEM_E))
				&& (XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS] == XDEBUG_Memory_Flags[CUR_BUFFER_P_POS])) {
			disable_post_mortem = (XUCHAR) SMART_POST_MORTEM_E;
		}

		if (disable_post_mortem) {
			XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_COLD_BOOT_STATE;
			cold_type = (XUCHAR) XDEBUG_FORCED_COLD_BOOT_STATE;
		} else {
			if (XDEBUG_Memory_Flags[MAGIC_POS] == ABNORMAL_REBOOT_MAGIC) {
				XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_ABNORMAL_REBOOT_STATE;
			} else {
				XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_WARM_REBOOT_STATE;
			}
		}
	} else {
		XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_COLD_BOOT_STATE;
	}

	if (cold_type != (XUCHAR) XDEBUG_WARM_REBOOT_STATE) {

		Xdebug_reboot_init(cold_type);

		if (disable_post_mortem) {

			XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "No need for POST MORTEM dump (reason=%d)", disable_post_mortem);
		}
	} else {
		/* The flush modules weren't initialized in reboot init, but we need to do this on all boot types */
#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
			SERIALPRINT_Local_Init();
			XDEBUG_Init_Was_Called = XDEBUG_INITIALIZED;
			SERIALPRINT_XDEBUG_Ck_Ready();
		}
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
		if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
			DISKPRINT_Local_Init();
			XDEBUG_Init_Was_Called = XDEBUG_INITIALIZED;
			DISKPRINT_XDEBUG_Ck_Ready();
		}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT */

	}

#ifdef XDEBUG_CONFIG_PM_STATUS
	Print_PM_Status();
#endif											 /* XDEBUG_CONFIG_PM_STATUS */

#ifdef XDEBUG_CONFIG_SSP_SUPPORT
	SSP_set_debug_callback(XDEBUG_Ssp_Format_Msg);
#endif

#ifdef OTV_XDEBUG_SUPPORT
#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined (XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
	set_putchar(XDEBUG_Otv_Putchar);
#else
	(void) o_printf_redirect_set_msg_callback(XDEBUG_Otv_Text_Msg);
#endif
#endif

#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
	if (EncInit() != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "Internal error");
	}
#endif

#ifdef XDEBUG_MILESTONES
	MIL_Init();
#endif

}

void XDEBUG_SwitchOutput(XULONG type)
{
	
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && !defined(XDEBUG_STANDALONE)
	XDEVMAN_LOGICAL_DEVICE_HANDLE LDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT num_devices=0;
	XSTATUS status;
	XUSHORT i=0;
	XBOOL  found = XFALSE;
#endif
	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}
	/* CQ01258487 : for external disk support D2D */
#ifndef XDEBUG_CONFIG_USE_EXTERNAL_DISK 
	#ifndef XDEBUG_CONFIG_LOG_TO_DISK	

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == type) {
		XDEBUG_SERIAL_OUT1("9999 ^0000 -WRN !XDBG >#### Not switching; already set as %lX\r\n", type);
	} else {
	#endif	
#endif
		Xdebug_Is_Ready = XFALSE;
		if (type == NONE_TYPE_BUF_MAGIC) {
			XDEBUG_SERIAL_OUT1("9999 ^0000 -MIL !XDBG >#### XDebug disabled (new mode %lX)\r\n", type);
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && !defined(XDEBUG_STANDALONE)
			(void) XDEVMAN_SetDeviceNeed(XdebugClientHandle, XdebugDeviceHandle, XDEVMAN_DEVICE_NEED_NONE);
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT && !XDEBUG_STANDALONE */
		} else {
			XDEBUG_SERIAL_OUT1("9999 ^0000 -MIL !XDBG >#### Suspending XDebug in preparation for switch to %lX\r\n", type);
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && !defined(XDEBUG_STANDALONE)
		status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, LDevices, &num_devices);
		if (status != XSTATUS_OK) {
			XDEBUG_SERIAL_OUT1("9999 ^0000 -MIL !XDBG >#### XDEVMAN_GetConnectedDevices returned an error(%d)\r\n",status);
			return;
		}
		/*Find the Internal/External disks */
		for (i = 0u; i < num_devices; i++) {
			XDEVMAN_LOGICAL_DEVICE_INFO device_info;
			status = XDEVMAN_GetDeviceInfo(LDevices[i], &device_info);
			if (status != XSTATUS_OK) {
				XDEBUG_SERIAL_OUT1("9999 ^0000 -MIL !XDBG >#### XDEVMAN_GetDeviceInfo returned an error(%d)\r\n",status);
				return;
				}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		if((status == X_OK) && ((device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) != 0)){
#endif
			if ((device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)
			#ifdef XDEBUG_CONFIG_USE_EXTERNAL_DISK
				 ||(device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION)
			#endif 			
			   )
				{
					XDEBUG_SERIAL_OUT2("9999 ^0000 -MIL !XDBG >#### Found a disk (offset %d) Type(%d)\r\n",i,device_info.deviceType);
					found = XTRUE;

					XdebugDeviceHandle = LDevices[i];
					(void) xsnprintf(XDEBUG_CONFIG_FS_ROOT, sizeof (device_info.deviceSpec.diskInfo.driveLetter), "%s", device_info.deviceSpec.diskInfo.driveLetter);
					break;
				}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		}
#endif
		}
		
			if(found)
			{
				/* Request power */
				status =  XDEVMAN_SetDeviceNeed(XdebugClientHandle, XdebugDeviceHandle, XDEVMAN_DEVICE_NEED_SHARE);
				if (status != XSTATUS_OK) {
						XDEBUG_SERIAL_OUT1("9999 ^0000 -MIL !XDBG >#### XDEVMAN_SetDeviceNeed returned an error(%d)\r\n",status);
						return;
				}
	/*			(void) XDEVMAN_WaitForDiskIsReadyForUser(XdebugClientHandle, XdebugDeviceHandle, (XULONG) - 1);*/
				status = XDEVMAN_WaitForDeviceIsReadyForUser(XdebugClientHandle,XdebugDeviceHandle,XDEBUG_WAIT_DEVICE_TIMEOUT);
				if (status != XSTATUS_OK) {
						XDEBUG_SERIAL_OUT1("9999 ^0000 -MIL !XDBG >#### XDEVMAN_WaitForDeviceIsReadyForUser returned an error(%d)\r\n",status);
						return;
				}
			}
			else {
				  XDEBUG_SERIAL_OUT("9999 ^0000 -MIL !XDBG >#### NO device detected by Device Manager\r\n");
				}
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT && !XDEBUG_STANDALONE */
			
			/* Restart the task */
			XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] = type;
			XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_SWITCH_STATE;
			XDEBUG_SERIAL_OUT("9999 ^0000 -MIL !XDBG >#### Remounting the \"disk\"...\r\n");
			XDEBUG_Disk_Status(XDEBUG_CONFIG_FS_ROOT, XDEBUG_EVENT_MOUNT);
		}
/* CQ01258487 : for external disk support D2D */
#ifndef XDEBUG_CONFIG_USE_EXTERNAL_DISK 
	#ifndef XDEBUG_CONFIG_LOG_TO_DISK	
	}
	#endif	
#endif
	return;
}

#ifdef XDEBUG_CONFIG_PM_STATUS
/*---------------------------------------------------------------------------*/
/** @brief  Print the XDebug flags
  @return void
  */
PRVFUNC void Print_PM_Status(void)
	/*---------------------------------------------------------------------------*/
{
	int             i;
	int             j;
	XUCHAR         *p;
	XDEBUG_DEFINE_FUNC(Print_PM_Status)
		;

	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|-----------------------------------------------------------------------------------------|\r\n");
	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|-MAGIC--|Used-Buf|Cur BufP|CurMsgIn|SEndBufP|CopyOut-|Direction|Last-Out|Last-End|DBG Stat|\r\n");
	sprintf(XDEBUG_Tmp_Buf, "|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|\r\n", Tmp_Flags[MAGIC_POS], Tmp_Flags[USED_BUFFER_POS], Tmp_Flags[CUR_BUFFER_P_POS], Tmp_Flags[CUR_MSGS_IN_POS], Tmp_Flags[D2S_END_BUFFER_P_POS], Tmp_Flags[COPY_OUT_BUFFER_POS], Tmp_Flags[DIRECTION_TEST_POS], Tmp_Flags[LAST_OUT_BUFFER_POS], Tmp_Flags[LAST_END_BUFFER_POS], Tmp_Flags[XDEBUG_STATE_POS]);
	XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s", XDEBUG_Tmp_Buf);
	sprintf(XDEBUG_Tmp_Buf, "|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|\r\n", XDEBUG_Memory_Flags[MAGIC_POS], XDEBUG_Memory_Flags[USED_BUFFER_POS], XDEBUG_Memory_Flags[CUR_BUFFER_P_POS], XDEBUG_Memory_Flags[CUR_MSGS_IN_POS], XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS], XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS], XDEBUG_Memory_Flags[DIRECTION_TEST_POS], XDEBUG_Memory_Flags[LAST_OUT_BUFFER_POS], XDEBUG_Memory_Flags[LAST_END_BUFFER_POS], XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
	XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s", XDEBUG_Tmp_Buf);
	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|--------|--------|--------|--------|--------|--------|--------|--------|--------|--------|\r\n");
	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|Log-Blck|LastStat|Buf-Type|MsgCtr-P|Ser-Full|CurBufIn|Version-|-Fixed--|-Comp-1-|-Comp-2-|\r\n");
	sprintf(XDEBUG_Tmp_Buf, "|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|\r\n", Tmp_Flags[LOG_BLOCK_NUMBER], Tmp_Flags[XDEBUG_LAST_STATE_POS], Tmp_Flags[XDEBUG_BUFFER_TYPE_POS], Tmp_Flags[XDEBUG_MSG_COUNTER_POS], Tmp_Flags[XDEBUG_SERIAL_FULL_POS], Tmp_Flags[XDEBUG_CUR_BUF_IN_POS], Tmp_Flags[XDEBUG_VERSION_TAG_POS], Tmp_Flags[XDEBUG_FIXED_TRACE_POS], Tmp_Flags[XDEBUG_COMP_MASK_POS], Tmp_Flags[XDEBUG_COMP_MASK_POS + 1u]);
	XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s", XDEBUG_Tmp_Buf);
	sprintf(XDEBUG_Tmp_Buf, "|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|%08lX|\r\n", XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER], XDEBUG_Memory_Flags[XDEBUG_LAST_STATE_POS], XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS], XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS], XDEBUG_Memory_Flags[XDEBUG_SERIAL_FULL_POS], XDEBUG_Memory_Flags[XDEBUG_CUR_BUF_IN_POS], XDEBUG_Memory_Flags[XDEBUG_VERSION_TAG_POS], XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS], XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS + 1u]);
	XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s", XDEBUG_Tmp_Buf);
	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|--------|--------|--------|--------|--------|--------|--------|--------|--------|--------|\r\n");
	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|-Level--|-ChkSum-|-----------------------------------------------------------------------|\r\n");
	sprintf(XDEBUG_Tmp_Buf, "|%08lX|%08lX|\r\n", Tmp_Flags[XDEBUG_LEVEL_MASK_POS], Tmp_Flags[XDEBUG_CKSUM_USER_POS]);
	XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s", XDEBUG_Tmp_Buf);
	sprintf(XDEBUG_Tmp_Buf, "|%08lX|%08lX|\r\n", XDEBUG_Memory_Flags[XDEBUG_LEVEL_MASK_POS], XDEBUG_Memory_Flags[XDEBUG_CKSUM_USER_POS]);
	XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s", XDEBUG_Tmp_Buf);
	XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "|--------|--------|\r\n");

	/* Each XULONG takes 9 characters to print; we're limited to 197 (for Foxtel). We'll print 20 per line, to keep things simple */

	XDEBUG_MILESTONE_0(0u, "Complete Cached Flags");
	p = (XUCHAR *) Tmp_Flags;
	for (i = 0; i <= (int) ((sizeof (Tmp_Flags) / sizeof (XULONG)) / (size_t) 20); i++) {
		memset(XDEBUG_Tmp_Buf, 0, sizeof (XDEBUG_Tmp_Buf));
		for (j = 20 * i; (j < (20 * (i + 1))) && (j < ((int) sizeof (Tmp_Flags) / (int) sizeof (XULONG))); j++) {
			sprintf(XDEBUG_Tmp_Buf, "%s %02X%02X%02X%02X", XDEBUG_Tmp_Buf, *p, *(p + 1), *(p + 2), *(p + 3));
			p += 4;
		}
		XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s\r\n", XDEBUG_Tmp_Buf);
	}

	XDEBUG_MILESTONE_0(0u, "Current Flags");
	p = (XUCHAR *) XDEBUG_Memory_Flags;
	for (i = 0; i <= (((int) sizeof (Tmp_Flags) / (int) sizeof (XULONG)) / 20); i++) {
		memset(XDEBUG_Tmp_Buf, 0, sizeof (XDEBUG_Tmp_Buf));
		for (j = 20 * i; (j < (20 * (i + 1))) && (j < ((int) sizeof (Tmp_Flags) / (int) sizeof (XULONG))); j++) {
			sprintf(XDEBUG_Tmp_Buf, "%s %02X%02X%02X%02X", XDEBUG_Tmp_Buf, *p, *(p + 1), *(p + 2), *(p + 3));
			p += 4;
		}
		XDEBUG_MILESTONE_1(XDEBUG_RAW_MSG_FLAG, "%s\r\n", XDEBUG_Tmp_Buf);
	}

	return;
}
#endif											 /* XDEBUG_CONFIG_PM_STATUS */

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_GetMaxMsgLen(XULONG * max_len)
{
	*max_len = XDEBUG_MAX_MSG_LEN;
	return XSTATUS_OK;
}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
/*===========================================================================*/
PUBFUNC XULONG XDEBUG_read_dest(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_read_dest)
		/*  XSTATUS result;
			XULONG destination;
			result = XSETUP_GetDebugPrintDestination (&destination);
			if (result==XSTATUS_OK)
			return ((int)destination);
			else
			return(-1); */
		return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_dest(XULONG destination)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_write_dest)
		/*XSTATUS result;
		  result = XSETUP_SetDebugPrintDestination ((XULONG)destination);
		  if (result != XSTATUS_OK)
		  XDEBUG_HIGH_REPORT_0(0u,"Error writing XDEBUG destination"); */
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_group_active(XULONG group_mask, XBOOL enable)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_write_group_active)
		XUCHAR          group_id = 0xFFu;
	switch (group_mask) {
		case XDEBUG_GROUP_PSC:
			RUNTIME_GetCompId("PSC", &group_id);
			break;
		case XDEBUG_GROUP_PANEL:
			RUNTIME_GetCompId("PANL", &group_id);
			break;
		case XDEBUG_GROUP_METADATA:
			RUNTIME_GetCompId("MDI", &group_id);
			break;
		case XDEBUG_GROUP_XUTILS:
			RUNTIME_GetCompId("XUTL", &group_id);
			break;
		case XDEBUG_GROUP_XPUSH:
			RUNTIME_GetCompId("XPSH", &group_id);
			break;
		case XDEBUG_GROUP_XDB:
			RUNTIME_GetCompId("XDB", &group_id);
			break;
		case XDEBUG_GROUP_XOSGLUE:
			RUNTIME_GetCompId("XOS", &group_id);
			break;
		case XDEBUG_GROUP_DEVICEMAN:
			RUNTIME_GetCompId("XDEV", &group_id);
			break;
		case XDEBUG_GROUP_XTVFS:
			RUNTIME_GetCompId("XFS", &group_id);
			break;
		case XDEBUG_GROUP_XSEG:
			RUNTIME_GetCompId("XSEG", &group_id);
			break;
		case XDEBUG_GROUP_SUPPRESS:
			RUNTIME_GetCompId("SUPP", &group_id);
			break;
		default:
			break;
	}
	if (group_id != 0xFFu) {
		RUNTIME_SetCompStatus(group_id, ((enable == XTRUE) ? E_RUNTIME_CONFIG_ON : E_RUNTIME_CONFIG_OFF));
	}

	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_read_group_active(XULONG group_mask, XBOOL * enable)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_read_group_active)
		XUCHAR          group_id = 0xFFu;
	RUNTIME_CONFIG  status;
	switch (group_mask) {
		case XDEBUG_GROUP_PSC:
			RUNTIME_GetCompId("PSC", &group_id);
			break;
		case XDEBUG_GROUP_PANEL:
			RUNTIME_GetCompId("PANL", &group_id);
			break;
		case XDEBUG_GROUP_METADATA:
			RUNTIME_GetCompId("MDI", &group_id);
			break;
		case XDEBUG_GROUP_XUTILS:
			RUNTIME_GetCompId("XUTL", &group_id);
			break;
		case XDEBUG_GROUP_XPUSH:
			RUNTIME_GetCompId("XPSH", &group_id);
			break;
		case XDEBUG_GROUP_XDB:
			RUNTIME_GetCompId("XDB", &group_id);
			break;
		case XDEBUG_GROUP_XOSGLUE:
			RUNTIME_GetCompId("XOS", &group_id);
			break;
		case XDEBUG_GROUP_DEVICEMAN:
			RUNTIME_GetCompId("XDEV", &group_id);
			break;
		case XDEBUG_GROUP_XTVFS:
			RUNTIME_GetCompId("XFS", &group_id);
			break;
		case XDEBUG_GROUP_XSEG:
			RUNTIME_GetCompId("XSEG", &group_id);
			break;
		case XDEBUG_GROUP_SUPPRESS:
			RUNTIME_GetCompId("SUPP", &group_id);
			break;
		default:
			break;
	}
	if (group_id != 0xFFu) {
		RUNTIME_GetCompStatus(group_id, &status);
		*enable = (status == E_RUNTIME_CONFIG_ON ? XTRUE : XFALSE);
	}

	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_group_level(XULONG group_mask, XUCHAR level)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_write_group_level)
		XUCHAR          group_id = 0xFFu;

	switch (group_mask) {
		case XDEBUG_GROUP_PSC:
			RUNTIME_GetCompId("PSC", &group_id);
			break;
		case XDEBUG_GROUP_PANEL:
			RUNTIME_GetCompId("PANL", &group_id);
			break;
		case XDEBUG_GROUP_METADATA:
			RUNTIME_GetCompId("MDI", &group_id);
			break;
		case XDEBUG_GROUP_XUTILS:
			RUNTIME_GetCompId("XUTL", &group_id);
			break;
		case XDEBUG_GROUP_XPUSH:
			RUNTIME_GetCompId("XPSH", &group_id);
			break;
		case XDEBUG_GROUP_XDB:
			RUNTIME_GetCompId("XDB", &group_id);
			break;
		case XDEBUG_GROUP_XOSGLUE:
			RUNTIME_GetCompId("XOS", &group_id);
			break;
		case XDEBUG_GROUP_DEVICEMAN:
			RUNTIME_GetCompId("XDEV", &group_id);
			break;
		case XDEBUG_GROUP_XTVFS:
			RUNTIME_GetCompId("XFS", &group_id);
			if (level >= XDEBUG_LEVEL_LOW_REPORT) {
				level = (XUCHAR) XDEBUG_LEVEL_ALL_OLD;
			}
			break;
		case XDEBUG_GROUP_XSEG:
			RUNTIME_GetCompId("XSEG", &group_id);
			break;
		case XDEBUG_GROUP_SUPPRESS:
			RUNTIME_GetCompId("SUPP", &group_id);
			break;
		default:
			break;
	}

	if (group_id != 0xFFu) {
		RUNTIME_SetLowestCompLevel(group_id, level);
	}

	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_read_group_level(XULONG group_mask, XUCHAR * level)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_read_group_level)
		XUCHAR          group_id = 0xFFu;
	switch (group_mask) {
		case XDEBUG_GROUP_PSC:
			RUNTIME_GetCompId("PSC", &group_id);
			break;
		case XDEBUG_GROUP_PANEL:
			RUNTIME_GetCompId("PANL", &group_id);
			break;
		case XDEBUG_GROUP_METADATA:
			RUNTIME_GetCompId("MDI", &group_id);
			break;
		case XDEBUG_GROUP_XUTILS:
			RUNTIME_GetCompId("XUTL", &group_id);
			break;
		case XDEBUG_GROUP_XPUSH:
			RUNTIME_GetCompId("XPSH", &group_id);
			break;
		case XDEBUG_GROUP_XDB:
			RUNTIME_GetCompId("XDB", &group_id);
			break;
		case XDEBUG_GROUP_XOSGLUE:
			RUNTIME_GetCompId("XOS", &group_id);
			break;
		case XDEBUG_GROUP_DEVICEMAN:
			RUNTIME_GetCompId("XDEV", &group_id);
			break;
		case XDEBUG_GROUP_XTVFS:
			RUNTIME_GetCompId("XFS", &group_id);
			break;
		case XDEBUG_GROUP_XSEG:
			RUNTIME_GetCompId("XSEG", &group_id);
			break;
		case XDEBUG_GROUP_SUPPRESS:
			RUNTIME_GetCompId("SUPP", &group_id);
			break;
		default:
			break;
	}
	if (group_id != 0xFFu) {
		RUNTIME_GetLowestCompLevel(group_id, level);

	}

	return;
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_read_ctlg_freq(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_read_ctlg_freq)
		/*XSTATUS result;
		  XULONG ctlgPrintFreq;
		  result = XSETUP_GetDebugPrintFrequency (&ctlgPrintFreq);
		  if (result==XSTATUS_OK)
		  return ((int)ctlgPrintFreq);
		  else
		  return(-1); */
		return (10);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_write_ctlg_freq(XULONG ctlgPrintFreq)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_write_ctlg_freq)
		/*XSTATUS result;
		  result = XSETUP_SetDebugPrintFrequency ((XULONG)ctlgPrintFreq);
		  if (result != XSTATUS_OK)
		  XDEBUG_HIGH_REPORT_0(0u,"Error writing XDEBUG catalog print frequency"); */
		return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_get_current()
{
	return XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER];
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_get_first(void)
{
	return XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER];
}

#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */

#if !defined(XDEBUG_STANDALONE) || (defined(XDEBUG_STANDALONE_WITH_FS) && defined(XDEBUG_CONFIG_D2S_VIA_CORE))

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_OpenDebugLog(XULONG log, XI64 * debug_log_size)
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XSTATUS         result;
	XI64            filesize;
	char            dbgFileName[100];	/* A:\DBG_XX.LOG + NULL */

#ifdef CORE_DIDNT_YET_ADOPT_NEW_APIS
	return XSTATUS_ERROR;
#endif

	if (log < (XULONG) (sizeof (DbgFileHandles) / sizeof (XDBG_FS_HANDLE))) {
		(void) DISKPRINT_GetFileName(dbgFileName, (int) log);
		result = XDBG_FS_Open(dbgFileName, XDBG_FS_OPEN_MODE_READ, &DbgFileHandles[log]);
		if (result == XSTATUS_OK) {
			result = XDBG_FS_GetFileSize(dbgFileName, &filesize);
			if (result == XSTATUS_OK) {
				*debug_log_size = filesize;
				return XSTATUS_OK;
			} else {
				(void) XDBG_FS_Close(DbgFileHandles[log]);
				DbgFileHandles[log] = XDBG_FS_INVALID_HANDLE;
			}
		}
	}
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_ReadDebugLog(XULONG log, XCHAR * debug_string_buffer, XULONG buffer_size, XULONG * bytes_read)
{
#if defined(CORE_DIDNT_YET_ADOPT_NEW_APIS) || defined(XTVSER_CONFIG_MW_MI_SLAVE)
	return XSTATUS_ERROR;
#else
	int             bytes = -1;
	if ((log < (XULONG) (sizeof (DbgFileHandles) / sizeof (XDBG_FS_HANDLE))) && (DbgFileHandles[log] != XDBG_FS_INVALID_HANDLE)) {
		(void) XDBG_FS_Read(DbgFileHandles[log], (char *) debug_string_buffer, (int) buffer_size, &bytes);
		if (bytes >= 0) {
			*bytes_read = (XULONG) bytes;
			return XSTATUS_OK;
		}
	}
	return XSTATUS_ERROR;
#endif
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_SeekDebugLog(XULONG log, XFS_SEEK_MODE seek_mode, XI64 offset, XI64 * new_offset)
{
	XDBG_FS_SEEK_MODE xdbg_fs_mode;	/* Because of Core... */

	switch (seek_mode) {
		case XFS_SEEK_MODE_SET:
			xdbg_fs_mode = XDBG_FS_SEEK_MODE_SET;
			break;
		case XFS_SEEK_MODE_CUR:
			xdbg_fs_mode = XDBG_FS_SEEK_MODE_CUR;
			break;
		case XFS_SEEK_MODE_END:
			xdbg_fs_mode = XDBG_FS_SEEK_MODE_END;
			break;
		default:
			return XSTATUS_ERROR;
	}

#if defined(CORE_DIDNT_YET_ADOPT_NEW_APIS) || defined(XTVSER_CONFIG_MW_MI_SLAVE)
	return XSTATUS_ERROR;
#else
	if ((log < (XULONG) (sizeof (DbgFileHandles) / sizeof (XDBG_FS_HANDLE))) && (DbgFileHandles[log] != XDBG_FS_INVALID_HANDLE)) {
		if (XSTATUS_OK != XDBG_FS_Seek(DbgFileHandles[log], &offset, xdbg_fs_mode, new_offset)) {
			return XSTATUS_ERROR;
		} else {
			return XSTATUS_OK;
		}
	} else {
		return XSTATUS_ERROR;
	}
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_CloseDebugLog(XULONG log)
{
	XSTATUS status = XSTATUS_ERROR;
#if defined(CORE_DIDNT_YET_ADOPT_NEW_APIS) || defined(XTVSER_CONFIG_MW_MI_SLAVE)
	return XSTATUS_ERROR;
#else
	if ((log < (XULONG) (sizeof (DbgFileHandles) / sizeof (XDBG_FS_HANDLE))) && (DbgFileHandles[log] != XDBG_FS_INVALID_HANDLE)) {
		status = XDBG_FS_Close(DbgFileHandles[log]);
		if (XSTATUS_OK == status) {
			DbgFileHandles[log] = XDBG_FS_INVALID_HANDLE;
		}
	}
	return status;
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
}

/*===========================================================================*/
/* Line must point to a buffer that has at least XDEBUG_HDD_MAX_MSG_LENGTH bytes */
PUBFUNC XSTATUS XDEBUG_GetLogLine(XULONG log, char *line)
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XULONG          bytes_read;
	char           *p;
	int             offset = 0;
	XUCHAR          size = 0u;
#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
	XUCHAR          ofc_flags;
#endif
	char            buf[XDEBUG_HDD_MAX_MSG_LENGTH + 5u];	/* Add a few bytes just in case we have a full message worth of garbage (can happen) */
	XI64            seek_offset;
	XI64            new_offset;
	XI64            zero;
	XI64            difference;

#ifdef CORE_DIDNT_YET_ADOPT_NEW_APIS
	return XSTATUS_ERROR;
#endif

	if ((log >= (XULONG) (sizeof (DbgFileHandles) / sizeof (XDBG_FS_HANDLE))) || (DbgFileHandles[log] == XDBG_FS_INVALID_HANDLE)) {
		return XSTATUS_ERROR;
	}

	p = &buf[0];

	(void) XDBG_FS_Read(DbgFileHandles[log], buf, (int) sizeof (buf), (int *) &bytes_read);
	if (bytes_read == sizeof (buf)) {
		if (*p != (char) XDEBUG_SOM) {
			offset = 0;
			/* We check offset first since if the first test fails (aka *p reached a SOM), the second won't be executed, and offset won't be updated. In that case, we can't jump back by (bytes_read - offset) bytes anymore */
			while ((++offset < (int) sizeof (buf)) && (*p != (char) XDEBUG_SOM)) {
				p++;
			}
			if (*p != (char) XDEBUG_SOM) {
				return XSTATUS_ERROR;
			}
		}
		if (offset != 0) {
			XI64SetLong(&zero, 0, 0u);
			XI64SetLong(&difference, 0, bytes_read - (XULONG) offset);
			XI64Sub(&seek_offset, &zero, &difference);
			if (XSTATUS_OK != XDBG_FS_Seek(DbgFileHandles[log], &seek_offset, XDBG_FS_SEEK_MODE_CUR, &new_offset)) {
				return XSTATUS_ERROR;
			}
			(void) XDBG_FS_Read(DbgFileHandles[log], buf, (int) sizeof (buf), (int *) &bytes_read);
			/* Reset the read pointer */
			p = &buf[0];
			if (bytes_read != sizeof (buf)) {
				return XSTATUS_ERROR;
			}
		}
		/* We're now at a SOM -- lost "offset" bytes */

		/* Size is the second byte */
		size = (XUCHAR) * (++p);

		/* Move to the flags */
		++p;
#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
		ofc_flags = (XUCHAR) * (p + 3);
#endif
		/* Move to the data */
		p += 4;

		/* We have an embedded newline which we need to copy (which is not included in the length) */
		size++;

		memcpy((void *) line, (const void *) p, (size_t) size);

		/* TODO: is this obsoleted by the line[offset+1] statement below */
		line[size] = '\0';

		/* FIXME - do we want this? Test well! */
		/* Remove any CR / LF's that might be present (we'll add them in the caller), but leave a NULL at the end */

		for (offset = (int) size; offset >= 0; offset--) {
			if ((line[offset] == '\0') || (line[offset] == '\r') || (line[offset] == '\n') || (line[offset] == ' ')) {
				/* Keep checking */
				continue;
			} else {
				break;
			}
		}
		line[offset + 1] = '\0';

#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
		/* Note that flags here was copied, and so is LE! */
		if (!(ofc_flags & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_NO_ENCRYPT_FLAG))) {
			XDEBUG_DecMessage(line, (int) size);
		}
#endif

		XI64SetLong(&zero, 0, 0u);

		/* XDebug can be compiled in D2S or D2D mode. In D2S, XDEBUG_MSG_OVERHEAD_LEN does not contain the right value, so we write 7 below instead of a proper define. TODO: Fix this! */
		/* The value is the size - (6 + 1 tail) - 1 for the extra byte we added above (to capture the newline) */
		XI64SetLong(&difference, 0, ((XULONG) sizeof (buf) - ((XULONG) size - 1u)) - 7u);

		XI64Sub(&seek_offset, &zero, &difference);
		if (XSTATUS_OK != XDBG_FS_Seek(DbgFileHandles[log], &seek_offset, XDBG_FS_SEEK_MODE_CUR, &new_offset)) {
			return XSTATUS_ERROR;
		}

	} else {
		return XSTATUS_ERROR;
	}
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_OK;
}

#endif											 /* XDEBUG_STANDALONE */
extern char     ip_address[];
extern char     netmask[];
extern char     gateway[];
extern char     target[];
extern char     dbg_udp_port_str[];
extern char     dbg_tcp_port_str[];

#ifdef XDEBUG_CONFIG_NETWORKING
XSTATUS XDEBUG_ConvertIpToString(XULONG ip_int, char *ip_string)
{
	unsigned char   byte_a = (ip_int & 0xFF000000) >> 24u;
	unsigned char   byte_b = (ip_int & 0x00FF0000) >> 16u;
	unsigned char   byte_c = (ip_int & 0x0000FF00) >> 8u;
	unsigned char   byte_d = (ip_int & 0x000000FF);
	XDEBUG_DEFINE_FUNC(XDEBUG_ConvertIpToString)
		;

	sprintf(ip_string, "%u.%u.%u.%u", (unsigned int) byte_a, (unsigned int) byte_b, (unsigned int) byte_c, (unsigned int) byte_d);

	XDEBUG_HIGH_REPORT_2(0u, "Converted 0x%lX to %s", ip_int, ip_string);

	return XSTATUS_OK;
}

XSTATUS XDEBUG_ConvertStringToIp(char *ip_string, XULONG * ip_int)
{
	unsigned int    byte_a = 0;
	unsigned int    byte_b = 0;
	unsigned int    byte_c = 0;
	unsigned int    byte_d = 0;
	XDEBUG_DEFINE_FUNC(XDEBUG_ConvertStringToIp)
		;

	sscanf(ip_string, "%u.%u.%u.%u", &byte_a, &byte_b, &byte_c, &byte_d);

	*ip_int = (byte_a << 24u) + (byte_b << 16u) + (byte_c << 8u) + byte_d;

	XDEBUG_HIGH_REPORT_2(0u, "Converted %s to 0x%lX", ip_string, *ip_int);
	return XSTATUS_OK;
}
#endif

#define XDEBUG_CONFIG_DATA_SIZE (6u + ((XDEBUG_MAX_COMPONENT) * 12u) + (6u * 4u))
/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_SaveCurrentConfig(void)
{
	XSTATUS         status = XSTATUS_OK;
#if !defined(XDEBUG_STANDALONE)
	char            config_file[100];
	XUCHAR          data[XDEBUG_CONFIG_DATA_SIZE];
	XDBG_FS_HANDLE  FP = XDBG_FS_INVALID_HANDLE;
	XUSHORT         cur_comp;
	XULONG          bitmask;
	XBOOL           enabled;
	int             bytesWritten;
#ifdef XDEBUG_CONFIG_NETWORKING
	XULONG          tmp;
#endif											 /* XDEBUG_CONFIG_NETWORKING */
	XDEBUG_DEFINE_FUNC(XDEBUG_SaveCurrentConfig)
		;
	/* Format:
	 * byte 0 - Version
	 * byte 1-4 - Fixed Traces
	 * byte 5 - XDEBUG_MAX_COMPONENT
	 * bytes 6+: components.
	 *  4 bytes string
	 *  4 bytes current config
	 *  4 byte enabled
	 *
	 *  4 bytes for ip_address, netmask, gateway, target, udp port, tcp port
	 */
	memset(data, 0, sizeof (data));
	data[0] = (XUCHAR) XDEBUG_CONFIG_VERSION;
	memcpy((void *) &data[1], (const void *) &XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS], (size_t) 4);
	data[5] = (XUCHAR) XDEBUG_MAX_COMPONENT;
	for (cur_comp = 0u; cur_comp < XDEBUG_MAX_COMPONENT; cur_comp++) {
		strncpy((char *) &data[6u + (cur_comp * 12u)], (char *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + cur_comp], (size_t) 4);
		RUNTIME_GetCompLevels((XUCHAR) cur_comp, &bitmask, &enabled);
		memcpy((void *) &data[6u + 4u + (cur_comp * 12u)], (const void *) &bitmask, (size_t) 4);
		memcpy((void *) &data[6u + 8u + (cur_comp * 12u)], (const void *) &enabled, (size_t) 4);
		XDEBUG_HIGH_REPORT_4(0u, "Component %d: %s, 0x%lX (%d)", cur_comp, GET_COMP_NAME(cur_comp), bitmask, enabled);
	}

#ifdef XDEBUG_CONFIG_NETWORKING
	(void) XDEBUG_ConvertStringToIp(ip_address, &tmp);
	memcpy((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u)], &tmp, (size_t) 4);
	(void) XDEBUG_ConvertStringToIp(netmask, &tmp);
	memcpy((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 4], &tmp, (size_t) 4);
	(void) XDEBUG_ConvertStringToIp(gateway, &tmp);
	memcpy((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 8], &tmp, (size_t) 4);
	(void) XDEBUG_ConvertStringToIp(target, &tmp);
	memcpy((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 12], &tmp, (size_t) 4);
	sscanf(dbg_udp_port_str, "%lu", &tmp);
	memcpy((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 16], &tmp, (size_t) 4);
	sscanf(dbg_tcp_port_str, "%lu", &tmp);
	memcpy((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 20], &tmp, (size_t) 4);
#else
	memset((void *) &data[6u + (XDEBUG_MAX_COMPONENT * 12u)], 0, (size_t) 6 * (size_t) 4);
#endif

	(void) DISKPRINT_GetConfigFileName(config_file);
	status = XDBG_FS_Open(config_file, XDBG_FS_OPEN_MODE_RDWR | XDBG_FS_OPEN_MODE_CREATE, &FP);
	if (status == XSTATUS_OK) {
		if (XSTATUS_OK != XDBG_FS_Write(FP, (char *) data, (int) XDEBUG_CONFIG_DATA_SIZE, &bytesWritten)) {
			XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error writing file %s!", config_file);
		}
	} else {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't open file %s!", config_file);
		status = XSTATUS_ERROR;
	}

	if (FP != XDBG_FS_INVALID_HANDLE) {
		(void) XDBG_FS_Close(FP);
	}
#else
	status = XSTATUS_ERROR;
#endif
	return status;
}
PUBFUNC XSTATUS XDEBUG_DeleteCurrentConfig(void)
{
	XSTATUS         status;
#if !defined(XDEBUG_STANDALONE)
	char            config_file[100];
	XDEBUG_DEFINE_FUNC(XDEBUG_DeleteCurrentConfig)
		;

	(void) DISKPRINT_GetConfigFileName(config_file);
	status = XDBG_FS_Delete(config_file);
	if (status == XSTATUS_OK) {
		XDEBUG_MILESTONE_1(0u, "File %s deleted successfully", config_file);
	} else {
		XDEBUG_ERROR_2(0u, "Couldn't delete file %s: XTVFS_Delete returned 0x%X", config_file, status);
	}
#else
	status = XSTATUS_ERROR;
#endif
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_LoadCurrentConfig(void)
{
	XSTATUS         status = XSTATUS_OK;
#if !defined(XDEBUG_STANDALONE)
	char            config_file[100];
	XUCHAR          data[XDEBUG_CONFIG_DATA_SIZE];
	XDBG_FS_HANDLE  FP = XDBG_FS_INVALID_HANDLE;
	XUSHORT         cur_comp;
	XULONG          bitmask;
	XBOOL           enabled;
	int             bytesRead;
#ifdef XDEBUG_CONFIG_NETWORKING
	XULONG          tmp;
#endif											 /* XDEBUG_CONFIG_NETWORKING */
	XDEBUG_DEFINE_FUNC(XDEBUG_LoadCurrentConfig)
		;
	/* Format:
	 * byte 0 - Version
	 * byte 1-4 - Fixed Traces
	 * byte 5 - XDEBUG_MAX_COMPONENT
	 * bytes 6+: components.
	 *  4 bytes string
	 *  4 bytes current config
	 *  4 byte enabled
	 */
	memset(data, 0, sizeof (data));
	(void) DISKPRINT_GetConfigFileName(config_file);
	status = XDBG_FS_Open(config_file, XDBG_FS_OPEN_MODE_READ, &FP);
	if (status == XSTATUS_OK) {
		if (XSTATUS_OK != XDBG_FS_Read(FP, (char *) data, (int) XDEBUG_CONFIG_DATA_SIZE, &bytesRead)) {
			XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error reading file %s!", config_file);
			status = XSTATUS_ERROR;
		}
	} else {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't open file %s!", config_file);
		status = XSTATUS_ERROR;
	}

	if (FP != XDBG_FS_INVALID_HANDLE) {
		(void) XDBG_FS_Close(FP);
	}

	/* Load the Fixed Trace */
	if (status == XSTATUS_OK) {
		memcpy((void *) &XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS], (const void *) &data[1], (size_t) 4);
		(void) XDEBUG_Checksum(XTRUE);
	}

	if (status == XSTATUS_OK) {
		for (cur_comp = 0u; cur_comp < XDEBUG_MAX_COMPONENT; cur_comp++) {
			char            comp_name[5];
			XUCHAR          comp_id;
			memset(comp_name, 0, sizeof (comp_name));
			strncpy(comp_name, (char *) &data[6u + (cur_comp * 12u)], (size_t) 4);
			memcpy((void *) &bitmask, (const void *) &data[6u + 4u + (cur_comp * 12u)], (size_t) 4);
			memcpy((void *) &enabled, (const void *) &data[6u + 8u + (cur_comp * 12u)], (size_t) 4);

			if (XSTATUS_OK == RUNTIME_GetCompId(comp_name, &comp_id)) {
				RUNTIME_SetCompLevels(comp_id, bitmask);
				/*lint -save -e960 *//* The inline ?: is cleaner than the alternative */
				RUNTIME_SetCompStatus(comp_id, (enabled == XTRUE) ? E_RUNTIME_CONFIG_ON : E_RUNTIME_CONFIG_OFF);
				/*lint -restore */
				XDEBUG_HIGH_REPORT_4(0u, "Component %d: %s, 0x%lX (%d)", cur_comp, comp_name, bitmask, enabled);
			} else {
				XUCHAR          temp_comp_id;
				XDEBUG_WARNING_4(XDEBUG_UART_MSG_FLAG, "Not Found! Component %d: %s, 0x%lX (%d)", cur_comp, comp_name, bitmask, enabled);
				/* "Register" the component. When it later registers, it will NOT take the levels provided, since the version string will be set. This is good. */
				(void) XDEBUG_RegisterComp(comp_name, &temp_comp_id, enabled, bitmask, NULL, XDEBUG_UNIT_TEST_NONE);
				status = XSTATUS_ERROR;
			}
		}
#ifdef XDEBUG_CONFIG_NETWORKING
		memcpy((void *) &tmp, &data[6u + (XDEBUG_MAX_COMPONENT * 12u)], (size_t) 4);
		(void) XDEBUG_ConvertIpToString(tmp, ip_address);
		memcpy((void *) &tmp, &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 4], (size_t) 4);
		(void) XDEBUG_ConvertIpToString(tmp, netmask);
		memcpy((void *) &tmp, &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 8], (size_t) 4);
		(void) XDEBUG_ConvertIpToString(tmp, gateway);
		memcpy((void *) &tmp, &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 12], (size_t) 4);
		(void) XDEBUG_ConvertIpToString(tmp, target);
		memcpy((void *) &tmp, &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 16], (size_t) 4);
		sprintf(dbg_udp_port_str, "%lu", tmp);
		memcpy((void *) &tmp, &data[6u + (XDEBUG_MAX_COMPONENT * 12u) + 20], (size_t) 4);
		sprintf(dbg_tcp_port_str, "%lu", tmp);
#endif											 /* XDEBUG_CONFIG_NETWORKING */
	}
#else
	status = XSTATUS_ERROR;
#endif
	return status;
}

#else												 /* ! XDEBUG_FLD_COMPILE_LEVEL */
/*===========================================================================*/
PUBFUNC void    XDEBUG_Init(void)
{
	/* We run this just to make sure that the version strings are kept */
	RUNTIME_Init();
}

/*lint -save -esym(818,comp_id) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_RegisterComp(const char *comp_name, XUCHAR * comp_id, XBOOL enabled, XULONG default_levels, const char *version_string, XDEBUG_UNIT_TEST unit_test_cb)
	/*lint -restore */
{
	/* Stub function */
	(void) comp_name;
	(void) comp_id;
	(void) enabled;
	(void) default_levels;
	(void) version_string;
	(void) unit_test_cb;

	return XSTATUS_ERROR;
}

/*===========================================================================*/
/*lint -save -esym(818,max_len) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_GetMaxMsgLen(XULONG * max_len)
	/*lint -restore */
{
	/* Stub function */
	(void) max_len;

	return XSTATUS_ERROR;
}

/*===========================================================================*/
/*lint -save -esym(818,data) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_NativeHook(int event, int dataLen, char *data)
	/*lint -restore */
{
	/* Stub function */
	(void) event;
	(void) dataLen;
	(void) data;

	return XSTATUS_ERROR;
}

/*===========================================================================*/
/*lint -save -esym(818,name) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_RegisterNativeHook(char *name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func)
	/*lint -restore */
{
	/* Stub function */
	(void) name;
	(void) event;
	(void) func;
	return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func)
{
	/* Stub function */
	(void) func;
	return XSTATUS_ERROR;
}

PUBFUNC XSTATUS XDEBUG_SetNewRegistrationCallback(XDEBUG_NEW_REGISTRATION_CALLBACK func, XBOOL set)
{
	/* Stub function */
	(void) func;
	(void) set;
	return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_Start()
{
	return;
}

/*===========================================================================*/
/*lint -save -esym(818,string) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_PrintText(XUSHORT str_len, XULONG level_flags, char *string)
	/*lint -restore */
{
	/* Stub function */
	(void) str_len;
	(void) level_flags;
	(void) string;
	return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Mmac_print(XUCHAR level, const char *format, va_list args)
{
	/* Stub function */
	(void) level;
	(void) format;
	(void) args;
	return XSTATUS_ERROR;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC XSTATUS XDEBUG_Ver_Msg(const char *format, ...)
	/*lint -restore */
{
	/* Stub function */
	(void) format;
	return XSTATUS_ERROR;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC int XDEBUG_Printf(unsigned char group_id, unsigned long level_flags, const char *format, ...)
	/*lint -restore */
{
	/* Stub function */
	(void) group_id;
	(void) level_flags;
	(void) format;
	return 1;
}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV

/*===========================================================================*/
PUBFUNC void XDEBUG_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status)
{
	return;
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_read_ctlg_freq(void)
{
	return (10);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_write_ctlg_freq(XULONG ctlgPrintFreq)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_cleanup(void)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_get_first(void)
{
	return (1);
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_get_current(void)
{
	return (1);
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_read_dest(void)
{
	return (0);
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_dest(XULONG dest)
{
	return;
}

/*===========================================================================*/
PUBFUNC XUCHAR XDEBUG_read_level(void)
{
	return (0);
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_level(XUCHAR level)
{
	return;
}

/*===========================================================================*/
PUBFUNC XULONG XDEBUG_read_groups_enabling(void)
{
	return (0);
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_groups_enabling(XULONG enabling)
{
	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_group_level(XULONG group_id, XUCHAR level)
{
	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_write_group_active(XULONG group_id, XBOOL active)
{
	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_read_group_level(XULONG group_id, XUCHAR * level)
{
	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_read_group_active(XULONG group_id, XBOOL * active)
{
	return;
}

/*===========================================================================*/
PUBFUNC void XDEBUG_callback(int log_msg_len, char *log_msg)
{
	return;
}

#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */

#ifndef XDEBUG_STANDALONE

/*===========================================================================*/
/*lint -save -esym(818,debug_log_size) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_OpenDebugLog(XULONG log, XI64 * debug_log_size)
	/*lint -restore */
{
	/* Stub function */
	(void) log;
	(void) debug_log_size;

	return (XSTATUS_OK);
}

/*===========================================================================*/
/*lint -save -esym(818,debug_string_buffer,bytes_read) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_ReadDebugLog(XULONG log, XCHAR * debug_string_buffer, XULONG buffer_size, XULONG * bytes_read)
	/*lint -restore */
{
	/* Stub function */
	(void) log;
	(void) debug_string_buffer;
	(void) buffer_size;
	(void) bytes_read;
	return (XSTATUS_OK);
}

/*===========================================================================*/
/*lint -save -esym(818,new_offset) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_SeekDebugLog(XULONG log, XFS_SEEK_MODE seek_mode, XI64 offset, XI64 * new_offset)
	/*lint -restore */
{
	/* Stub function */
	(void) log;
	(void) seek_mode;
	(void) offset;
	(void) new_offset;
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_CloseDebugLog(XULONG log)
{
	/* Stub function */
	(void) log;
	return (XSTATUS_OK);
}

/*===========================================================================*/
/*lint -save -esym(818,line) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_GetLogLine(XULONG log, char *line)
	/*lint -restore */
{
	/* Stub function */
	(void) log;
	(void) line;
	return (XSTATUS_OK);
}
#endif											 /* XDEBUG_STANDALONE */
/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_SaveCurrentConfig(void)
{
	return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_LoadCurrentConfig(void)
{
	return XSTATUS_ERROR;
}

#endif											 /* ! XDEBUG_FLD_COMPILE_LEVEL */

/*===========================================================================*/
PUBFUNC void XTVServicesMWDebugInit(void)
{
	XDEBUG_Init();
}

/*===========================================================================*/
PUBFUNC void XTVServicesMWReboot(void)
{
#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */
	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	XDEBUG_Memory_Flags[MAGIC_POS] = (XULONG) WARM_REBOOT_MAGIC;
#endif
}
