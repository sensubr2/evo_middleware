/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: All internal defines for XDebug

  \*****************************************************************************/

#ifndef _GENERAL_H_
#define _GENERAL_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdarg.h>

#ifdef __cplusplus
extern          "C" {
#endif

	/* project include files */
#include "xdbg_fs.h"
#ifndef XDEBUG_STANDALONE
#include "xtv1_037.h"
#endif /* !XDEBUG_STANDALONE */
#include "xdebug_runtime.h"
#include "xdebug_version.h"
#include "serialprint.h"
#include "diskprint.h"

	/* Include the per-platform defines (options and details) */
#include "local_config.h"

	/* DTV specific functions that are also used by other projects */
	/* In DTV, they have external clients. No other project has this */
	/* TODO: Incorporate this into general.h */

	/* We need this define for a function header, I'm afraid */
#if !defined(XDEBUG_STANDALONE) || defined(XDEBUG_STANDALONE_WITH_FS)
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#include "xtvfsapi.h"
#else
	typedef enum xfs_seek_mode
	{
		XFS_SEEK_MODE_SET = 0,  /* offset from begining of file */
		XFS_SEEK_MODE_CUR = 1,  /* offset from current file pointer */
		XFS_SEEK_MODE_END = 2   /* offset from end of file */
	} XFS_SEEK_MODE;
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */
#include "../export/xdebugxcore.h"
#endif											 /* !XDEBUG_STANDALONE */

#ifdef XDEBUG_LEVEL_HIGH_REPORT_ENABLED
	/* Debug for XDEBUG itself */
#define XDEBUG_DEBUG
#endif

	/*If we ask for Networking, we must define one of the IP stacks */
#if defined(XDEBUG_CONFIG_NETWORKING) && !defined(XDEBUG_CONFIG_NETWORKING_MHW) && !defined(XDEBUG_CONFIG_NETWORKING_OPENTV) && !defined(XDEBUG_CONFIG_NETWORKING_VXWORKS) && !defined(XDEBUG_CONFIG_NETWORKING_LINUX)
#error Cannot use networking without defining an IP stack!
#endif

	/* Reserved for future use (as well as persistant flags) */
#define POST_MORTEM_RESERVED  (2u*1024u)

	/* Split the buffer into 2 for double buffering support in D2D */
#define XDEBUG_BUFFER_SIZE    (((XULONG)XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE - POST_MORTEM_RESERVED) >> 1u)

#define	XDEBUG_FLAGS_OFFSET	  (0u)
	/* Flags are XULONGs (4 bytes) */
#define XDEBUG_FLAGS_SIZE     (XDEBUG_PM_OFFSET >> 2)
#define	XDEBUG_PM_OFFSET	  (2048u)

#define XDEBUG_FLAGS_ADDR     ((XULONG)XDEBUG_CONFIG_POST_MORTEM_ADDRESS + XDEBUG_FLAGS_OFFSET)

	/* The two buffers for D2D */
#define XDEBUG_BUFFER_0_ADDR  ((XULONG)(XDEBUG_CONFIG_POST_MORTEM_ADDRESS) + (XDEBUG_PM_OFFSET))
#define XDEBUG_BUFFER_1_ADDR  ((XDEBUG_BUFFER_0_ADDR) + (XDEBUG_BUFFER_SIZE))

	/* The D2S buffer uses the entire area */
#define XDEBUG_SERIAL_BUFFER_START	(XDEBUG_BUFFER_0_ADDR)

	/* Stop one message before the end */
#define XDEBUG_SERIAL_BUFFER_END	((XDEBUG_SERIAL_BUFFER_START + XDEBUG_SERIAL_BUFFER_SIZE) - (XDEBUG_MAX_MSG_LEN + XDEBUG_MSG_OVERHEAD_LEN))

	/*****************************************************************************\
	  \Definitions
	  \*****************************************************************************/

	/* Consistancy */
#if defined(XDEBUG_STANDALONE) && !defined(XDEBUG_STANDALONE_WITH_FS)
#undef XDEBUG_CONFIG_READ_D2D
#endif
#if defined(XDEBUG_STANDALONE) && !defined(XDEBUG_STANDALONE_WITH_FS) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
#error D2D cannot be used in Standalone mode! Perhaps you meant DT=_d2s_only ?
#endif
#if !defined(XDEBUG_STANDALONE) && defined(XDEBUG_STANDALONE_WITH_FS)
#error XDEBUG_STANDALONE must be defined if XDEBUG_STANDALONE_WITH_FS is defined.
#endif
#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL) && !defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND)
#define XDEBUG_CONFIG_DEBUG_ON_DEMAND
#endif
#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_AUTOMATIC_FLUSH) && !defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL)
#define XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
#endif
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && !defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_AUTOMATIC_FLUSH)
#error D2D only supports DonD if Automatic Flush is enabled!
#endif
#if (defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)) && !defined(XDEBUG_CONFIG_DEFAULT_D2S) && !defined(XDEBUG_CONFIG_DEFAULT_D2D)
#error If you want D2S and D2D, you have to specify the default mode!
#endif

#if defined(XTVSER_FEATURE_STACK_CHECKING_WARN) || defined(XTVSER_FEATURE_STACK_CHECKING_ASSERT)
#define XDEBUG_CONFIG_STACK_CHECK
#endif

	/* If this is changed, the structure (LARGE_BITMASK) must also be updated. Additionally, another 4 bytes (1 flag) will be required */
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#define XDEBUG_MAX_COMPONENT		32u
#else
#define XDEBUG_MAX_COMPONENT		128u
#endif

	/* Available flags (each is an XULONG) */
#define MAGIC_POS				 0u
#define USED_BUFFER_POS			 1u
#define CUR_BUFFER_P_POS		 2u
#define CUR_MSGS_IN_POS			 3u
#define D2S_END_BUFFER_P_POS		 4u
#define COPY_OUT_BUFFER_POS		 5u
#define DIRECTION_TEST_POS               6u
#define NORMAL 0x12343412uL
#define REVERSE 0x43212143uL
#define LAST_OUT_BUFFER_POS		 7u
#define LAST_END_BUFFER_POS		 8u
#define XDEBUG_STATE_POS		 9u
#define LOG_BLOCK_NUMBER		 10u
#define XDEBUG_LAST_STATE_POS	 11u
#define XDEBUG_BUFFER_TYPE_POS	 12u
#define XDEBUG_MSG_COUNTER_POS	 13u
#define XDEBUG_MAX_DISK_FILES	 14u	/* What is the max log files loop (depend on disk size */
#define XDEBUG_CUR_DISK_SIZE	 15u	/* Size will be in bytes - max supported is 4GB (normal is 100MB) */
#define XDEBUG_CUR_DISK_NUMBER	 16u	/* What is the working "nn" log number of the DBG_nn.LOG file */
#define XDEBUG_FIRST_DISK_NUMBER 17u	/* What is the first number in the disk */
#define XDEBUG_SERIAL_FULL_POS   18u	/* Will be set to one; after one full buffer will be full */
#define XDEBUG_CUR_BUF_IN_POS    19u	/* Like CUR_MSGS_IN_POS, but will get increament before alocating a buffer */
#define	XDEBUG_VERSION_TAG_POS	 20u

	/* Run time configuration flags */
#define	XDEBUG_FIXED_TRACE_POS	 21u	/* Will be used to perform XDEBUG FIXED TRACES MENU commands, as defined in _FIXED_TRACE */
#define	XDEBUG_COMP_MASK_POS	 22u	/* XTV groups; each 32 components take one XULONG */
#define XDEBUG_LEVEL_MASK_POS    (XDEBUG_COMP_MASK_POS+(XDEBUG_MAX_COMPONENT/32u)) /* XTV debug levels to be printed */
#define XDEBUG_CKSUM_USER_POS	 (XDEBUG_LEVEL_MASK_POS+1u)	/* Checksum of the runtime configuration */

#define	XDEBUG_EMPTY_BUF_POS	 (XDEBUG_CKSUM_USER_POS+1u)
#define D2D_END_BUFFER_P_POS  (XDEBUG_EMPTY_BUF_POS+1u)

#define D2D_LOCAL_LOST_MSGS (D2D_END_BUFFER_P_POS+1u)
#define D2S_LOCAL_LOST_MSGS (D2D_LOCAL_LOST_MSGS+1u)
#define D2D_LOCAL_END_BUFFER_P_POS (D2S_LOCAL_LOST_MSGS+1u)

#define XDEBUG_COMP_LEVEL_MASK_POS (D2D_LOCAL_END_BUFFER_P_POS+1u)
#define SIZE_COMP_LEVEL_MASK (XDEBUG_MAX_COMPONENT/2u) /* Each component takes 16 bits = 1/2 long */
#define XDEBUG_COMP_STR_POS (XDEBUG_COMP_LEVEL_MASK_POS + SIZE_COMP_LEVEL_MASK + 1u)
#define XDEBUG_COMP_VERSIONSTRING_POS (XDEBUG_COMP_STR_POS + XDEBUG_MAX_COMPONENT + 1u)
#define XDEBUG_COMP_UNITTEST_POS (XDEBUG_COMP_VERSIONSTRING_POS + XDEBUG_MAX_COMPONENT + 1u)
#define XDEBUG_NO_VERSION_STRING_POS (XDEBUG_COMP_UNITTEST_POS + XDEBUG_MAX_COMPONENT + 1u)	/* "No Version String" : 18 bytes */

#define IP_ADDR_POS (XDEBUG_NO_VERSION_STRING_POS + 18u + 1u)
#define NETMASK_POS (IP_ADDR_POS + 1u)
#define GATEWAY_POS (NETMASK_POS + 1u)
#define TARGET_POS  (GATEWAY_POS + 1u)
#define PORT_POS    (TARGET_POS + 1u)
#define D2S_DEST_POS (PORT_POS + 1u)
#define E_TARGET_SERIAL (0uL)
#define E_TARGET_UDP (1uL)
#define E_TARGET_TCP (2uL)
#define XDEBUG_LAST_FLAG_POS	 (D2S_DEST_POS + 1u)

	/* Compile time assert ; sanity check on sizes */
#if (XDEBUG_LAST_FLAG_POS > (XDEBUG_FLAGS_SIZE - 1u))
#error XDEBUG_LAST_FLAG POS is too large to fit in memory
#endif

#define	XDEBUG_EMPTY_BUF_COUNT	3u

	/* Known types of reboots (i.e., we can prepare ahead of time) */
#define ABNORMAL_REBOOT_MAGIC   0xDEADDEADu	/* Unexpected reboot */
#define WARM_REBOOT_MAGIC		    0xABABABABu	/* Set either by XTVServicesMWReboot or during an ASSERT induced halt */
#define DISK_TYPE_BUF_MAGIC     0xDDDDDDDDu	/* Set by XDEBUG_Local_init to indicate the type of debug */
#define NONE_TYPE_BUF_MAGIC     0x55555555u	/* Indicates pseudo-nondebug ("none") */
#define UART_TYPE_BUF_MAGIC     0xCCCCCCCCu	/* Set by XDEBUG_Local_init to indicate the type of debug */
#define BOTH_TYPE_BUF_MAGIC     0xCDCDCDCDu
#define SERIAL_BUF_SIG_MAGIC		0xEEEEEEEEu	/* Stored in XDEBUG_SERIAL_FULL_POS when a buffer is filled (means that PM should dump the entire thing */

#define XDEBUG_D2D_MSG_TAIL_LEN		1u	/* need to add \n and  */
#define XDEBUG_D2S_MSG_TAIL_LEN		3u	/* need to add \r \n and \0 */
	extern XUCHAR   Xdebug_Msg_Tail_Len;
	/* Format of an XDEBUG Message in the buffer */
#define XDEBUG_MSG_SOM_POS			0u	/* Start Of Message (position 0) */
#define XDEBUG_MSG_LEN_POS			1u	/* The position is after XDEBUG_SOM */
#define XDEBUG_MSG_OFC_LEVELS_POS	2u	/* Officially defined priority */
#define XDEBUG_MSG_USR_LEVELS_POS	3u	/* User defined priority */
#define XDEBUG_MSG_USR_FLAGS_POS	4u	/* User defined flags */
#define XDEBUG_MSG_OFC_FLAGS_POS	5u	/* Officially defined flags */
#define XDEBUG_MSG_HEADER_LEN		6u	/* 1 byte for SOM + 1 byte for length + 4 bytes flags (all of the above) */
#define XDEBUG_MSG_OVERHEAD_LEN		(XDEBUG_MSG_HEADER_LEN + (XULONG) Xdebug_Msg_Tail_Len)
#define XDEBUG_MSG_START_LEN		(XDEBUG_MSG_HEADER_LEN )
#define XDEBUG_MSG_LEVEL_FLAGS_SIZE	(XDEBUG_MSG_HEADER_LEN - 2u)

#define XDEBUG_GET_OFC_LEVELS_VALUE(level_flags)	((XUCHAR)(((level_flags) >>  0) & 0xFFu))	/* The basic/ofc priority levels */
#define XDEBUG_GET_USR_LEVELS_VALUE(level_flags)	((XUCHAR)(((level_flags) >>  8) & 0xFFu))
#define XDEBUG_GET_USR_FLAGS_VALUE(level_flags)		((XUCHAR)(((level_flags) >> 16) & 0xFFu))
#define XDEBUG_GET_OFC_FLAGS_VALUE(level_flags)		((XUCHAR)(((level_flags) >> 24) & 0xFFu))

	/* Magic Numbers related to the buffers */
#define XDEBUG_SOM                  ((XUCHAR) 0xA5u)	/* Start Of Message char (appears as a type of Y: ¥) */
#define GOT_CORRECT_MSG_LEN         0xFFFFFFFF	/* The current msg request the exact needed memory size from get_buf */

	/* Allowable invalid entries before giving up */
#define MAX_OUT_OF_SYNC	5u

	/* Hardcode the lengths for D2D, where we pre-allocate space */
#define TIME_STR_LEN	30u
#define HEADER_TIME_STR_LEN	(104u + TIME_STR_LEN)

	/*Periodic Headers (for each block) */
#define HEADER_TIME_STR  "9999 ^00000000 !MIL -XDBG >#### XDEBUG START block=%lu, last_block_lost=%lu, usage=%3u, stamp %s\r\n"
	/*This is only sent for D2S */
#define HEADER_TIME_STR2 "9999 ^00000000 !MIL -XDBG >#### Note there was an assert in F:%s, L:%d (Text was:%s)\r\n"

#define XDEBUG_MAX_MS_SIZE	0x4000000uL	/* Should be up to 8 digits */

#define	XDEBUG_ULONG_MASK_SIZE		32	/* XULONG bits */

#define XDEBUG_MAX_SUB_COMPONENT	XDEBUG_ULONG_MASK_SIZE

	/* Assert */
#define STR25 {'0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0'}
#define STR85 {'0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0','0'}
	typedef struct _ASSERT_STRUCT {
		char            filename[25];
		int             line;
		char            text[85];
		XBOOL           printed;
		XBOOL           halt;
	} ASSERT_STRUCT;

	extern ASSERT_STRUCT FirstAssert;
	extern ASSERT_STRUCT LatestAssert;

	extern XULONG Delay_of_125ms;

	/* Used for short prints that never enter the normal */
#define XDEBUG_TMP_BUF_SIZE 300
	extern char     XDEBUG_Tmp_Buf[XDEBUG_TMP_BUF_SIZE];

	/* Used by both the menu as well as xdebug itself for names */
	typedef struct {
		XUCHAR          entry_type;	/* MENU_TYPE, CMD_TYPE, MASK_TYPE */
		XUCHAR          menu_id; /* ID of the group */
		char           *c_name;	 /* name of the group */
	} GROUP_TYPE;

	typedef struct {
		XUCHAR          compile_type;
#ifdef XDEBUG_CONFIG_UI_FORMAT
		char			ui_name[11];
#endif
		char            c_name[5];
		XULONG          default_levels;
	} XDEBUG_COMPONENT;

	extern XDEBUG_COMPONENT XDEBUG_component[XDEBUG_MAX_COMPONENT];

	/* Fixed moved to xdebug_runtime.h */

	extern GROUP_TYPE XDEBUG_levels[XDEBUG_MAX_LEVELS];

	/* Known Unit tests */

	/*lint -save -e960 *//* Don't complain about initiailizing only one element; we want the final to have a known value, but the elements in this enum must be sequential, and can change... */
	typedef enum {
		XDEBUG_SYSTEM_INFO,
#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
		DUMP_BUFFER,
		DUMP_BUFFER_SMART,
#endif											 /* defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) */
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
		SWITCH_D2S,
		SWITCH_D2D,
		SWITCH_NONE,
#endif											 /* XDEBUG_CONFIG_SUPPORT_DISK_PRINT && XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT */
		COMPONENTS_VERSION,
		TEST_LONG_MESSAGE,
		TEST_ASCII_CHARACTERS,
		TEST_ALL_CHARACTERS,
		TEST_FATAL_ERROR,
		TEST_FAILED_ASSERT,
		TEST_CLEAR_ASSERT,
		TEST_SERIAL_OUT,
		TEST_STACK_CHECK,
		TEST_ERROR_MACROS,
		ABNORMAL_STB_KILL,
		TEST_XCOM_INTERFACE,
		DISPLAY_D2D_FILES,
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
		START_NEW_D2D_FILE,
#endif
#if defined (XDEBUG_CONFIG_READ_D2D)
		READ_D2D_FILES_ALL,
		READ_D2D_FILES_FIRST_100,
		READ_D2D_FILES_LAST_1MB,
#endif											 /* XDEBUG_CONFIG_READ_D2D */
#ifdef XDEBUG_CONFIG_NETWORKING
		DOWNLOAD_D2D_FILES,
#endif											 /* XDEBUG_CONFIG_NETWORKING */
		DISPLAY_DISK_LISTING,
		DELETE_D2D_FILES,
#ifdef XDEBUG_CONFIG_NETWORKING
		CONFIGURE_IP,
		INITIALIZE_IP,
		REFRESH_DHCP,
		RELEASE_DHCP,
		FLUSH_TFTP,
		TOGGLE_SERIAL,
		TOGGLE_UDP,
		TOGGLE_TCP,
#ifdef XDEBUG_CONFIG_NETWORKING_CALLBACK
		INCIDENT_REPORT,
#endif											 /* XDEBUG_CONFIG_NETWORKING_CALLBACK */
#endif
		SAVE_CONFIG,
		LOAD_CONFIG,
		DELETE_CONFIG,
#ifdef XDEBUG_CONFIG_SCRAMBLE
		SCRAMBLE_MEMORY_FULL,
		SCRAMBLE_MEMORY_BUFFER,
#endif											 /* XDEBUG_CONFIG_SCRAMBLE */
		COMP_UNIT_TEST = 254,
		LAST_UNIT_TEST = 255
	} _UT_CODS;
	/*lint -restore */

	/* Interesting Files FIXME: Generic! */
	typedef enum _FILES {
		FILE_ROOT_DIR_CP0 = MAX_DISK_FILES + LOOP_EXTRA_SIZE,
		FILE_OTVERT_MAP,
		FILE_XCLIENT_DBF,
		FILE_XSETUP_DBF,
		FILE_JOPA,
		FILE_PMAN_DBF,
		FILE_SIGNUP_DBF,
		FILE_CMD_DBF,
		FILE_XSI_DB,
		FILE_MDSKVT,
		FILE_CRID_DBF,
		FILE_MAX
	} FILES;

	/* Pointer to the flags */
	extern XULONG  *XDEBUG_Memory_Flags;
	extern XBOOL    XDEBUG_Check_Unit_Test;
	extern XULONG   Unit_Test_Code;
	extern XULONG   Unit_Test_Sub_Code;

	/*Defined in xdebug.c, used by *print.c */
#define XDEBUG_NOT_INITIALIZED 0
#define XDEBUG_INITIALIZING 1
#define XDEBUG_INITIALIZED 2
	extern int      XDEBUG_Init_Was_Called;
	extern XBOOL    Xdebug_Is_Ready;

	/*Allows updating of the RB split time */
	extern int      RB_time_before_split;

	/*When the FLUSH tasks last ran */
	extern XULONG   XDEBUG_last_run_time;

#ifdef XDEBUG_CONFIG_READ_D2D
	extern XBOOL    Exclusive_UART;
#endif

	typedef enum {
		XDEBUG_INIT_STATE,
		XDEBUG_COLD_BOOT_STATE,	 /* Unknown / general cold boot - cold-1 */
		XDEBUG_COLD_0_BOOT_STATE,	/* Magic was 0 on boot cold-2 */
		XDEBUG_COLD_1_BOOT_STATE,	/* New version loaded cold-3 */
		XDEBUG_COLD_2_BOOT_STATE,	/* Sanity check failed cold-4 */
		XDEBUG_COLD_3_BOOT_STATE,	/* Checksum failed cold-5 */
		XDEBUG_FORCED_COLD_BOOT_STATE,	/* Forced cold (direct to UART or no need for PM (Smart / Short) - cold-6 */
		XDEBUG_WARM_REBOOT_STATE,	/* warm-7 */
		XDEBUG_ABNORMAL_REBOOT_STATE,	/* abnormal-8 */
		XDEBUG_SWITCH_STATE,
		XDEBUG_DISK_INIT_STATE,
		XDEBUG_DISK_NOT_READY_STATE,
		XDEBUG_DISK_READY_STATE,
		XDEBUG_DISK_NOT_ACTIVE_STATE,
		XDEBUG_DISK_ACTIVE_STATE,
		XDEBUG_COPY_BUF_READY_STATE,
		XDEBUG_START_BUF_ENC_STATE,
		XDEBUG_END_BUF_ENC_STATE,
		XDEBUG_END_BUF_WRITE_STATE,
		XDEBUG_LAST_DISK_STATE,
		XDEBUG_SERIAL_INIT_STATE,
		XDEBUG_SERIAL_LOW_RUN_STATE,
		XDEBUG_SERIAL_NORMAL_RUN_STATE,
		XDEBUG_SERIAL_12_16_FULL_STATE,
		XDEBUG_SERIAL_14_16_FULL_STATE,
		XDEBUG_SERIAL_15_16_FULL_STATE,
		XDEBUG_SERIAL_LAST_STATE,
		XDEBUG_LAST_STATE
	} _XDEBUG_STATES;

	/* Sleep on abort time */
#ifndef XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME
#define XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME (5)
#endif											 /* XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME */

	/* Encryption / decryption info */

#define MAX_KEYS                    5
#define FIRST_PRINTABLE_CHR         48
#define LAST_PRINTABLE_CHR          126
#define CHR_RANGE                   ( (LAST_PRINTABLE_CHR - FIRST_PRINTABLE_CHR) + 1)
#define ASCII_LENGTH                256

#ifdef XDEBUG_CONFIG_NETWORKING
	extern int      DebugSocketUDP;
	extern int      DebugSocketTCP;
	extern int      TftpSocket;
#ifdef XDEBUG_CONFIG_NETWORKING_MENU
	extern int      MenuSocket;
#endif /* XDEBUG_CONFIG_NETWORKING_MENU */
#endif											 /* XDEBUG_CONFIG_NETWORKING */

	/* The array of offset key - the number of the keys can be changed (if changed
	 * - change also MAX_KEYS abobve*/
#define KEYS_ARRAY                 { 4, 5, 6, 7, 0 }

	/* Critical section handling */
#ifdef XDEBUG_CONFIG_SEMAPHORE
#define START_CRITICAL (void) X_NDS_OS_RequestSemaphore(XDEBUG_Semaphore)
#define END_CRITICAL (void) X_NDS_OS_ReleaseSemaphore(XDEBUG_Semaphore)
	extern void    *XDEBUG_Semaphore;
#else												 /* !XDEBUG_CONFIG_SEMAPHORE */
#define START_CRITICAL X_NDS_OS_Enter_Critical()
#define END_CRITICAL X_NDS_OS_Exit_Critical()
#endif											 /* !XDEBUG_CONFIG_SEMAPHORE */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && !defined(XDEBUG_STANDALONE)
	extern XDEVMAN_USER_HANDLE XdebugClientHandle;
	extern XDEVMAN_LOGICAL_DEVICE_HANDLE XdebugDeviceHandle;
#endif /* !XTVSER_CONFIG_MW_MI_SLAVE */


	extern XULONG   XDEBUG_API_level_flags_mask;
	/*****************************************************************************\
	  \Functions prototypes
	  \*****************************************************************************/

	/* Per-project prototypes */
	/*lint -save -e960 */ /* varargs for trace */
	extern void     trace(char *fmt, ...); /* FOXTEL IQ1 doesn't receive ... */
	/*lint -restore */
	extern void     XMW_Printf(XUCHAR * str);
	extern void     XMW_SerialPrintf(const char * str);
	extern void     SerialDbg_DebugToSerial_Wrapper(char * str);

	/* Macro to make sure we always pass a legal value to xv?snprintf */
	/* Since these are unsigned, we can't just subtract */
#define CALC_REMAINING(rem,max,delta) \
	do{ \
		if ((delta) > (max)) { \
			rem = (size_t) 0; \
		} else { \
			rem = ((size_t) (max) - (size_t) (delta)); \
		} \
	} while(0)

	void            RUNTIME_Init(void);

	void            RUNTIME_Start(void);

	XUCHAR          XDEBUG_Perform_Cmd(XUCHAR menu, XUCHAR pos, XULONG menu_value);

	/*===========================================================================*/
	XUCHAR         *DISKPRINT_XDEBUG_get_buf(XUSHORT msg_len, XULONG level_flags, XULONG * msg_no);
	XUCHAR         *SERIALPRINT_XDEBUG_get_buf(XUSHORT msg_len, XULONG level_flags, XULONG * msg_no);
	/*!<
	  \Description: return buffer to place the trace message
	  \Parameters:
	  \- msg_len : the requested full size; if 0 MAX SIZE will be given
	  \- level_flags :  the message priority level and flags
	  \Returns: the buffer pointer or NULL if faild
	  \*===========================================================================*/

	/*===========================================================================*/
	XULONG          XDEBUG_get_time_in_ms(void);
	/*!<
	  \Description: convert current tick to milliseconds
	  \Parameters: none
	  \Returns: current tick in milliseconds (retun 0 in case of error)
	  \*===========================================================================*/

	/*===========================================================================*/
	char           *XDEBUG_Get_Current_Time(const XTIME * block_time, XBOOL short_format);
	/*!<
	  \Description: Return current date and time string
	  \Parameters: none
	  \Returns: date and time string. will return empty string in case of error
	  \*===========================================================================*/

	/*===========================================================================*/
	void		XDEBUG_EncMessage(char *msg, int len);
	/*!<
	  \Description: encode the message
	  \Parameters: msg to encode, len of the msg
	  \Returns: none
	  \*===========================================================================*/

	/*===========================================================================*/
	void		XDEBUG_DecMessage(char *msg, int len);
	/*!<
	  \Description: decode the message
	  \Parameters: msg to decode, len of the msg
	  \Returns: none
	  \*===========================================================================*/

	/*===========================================================================*/
	char           *LARGE_BITMASK2STR(const LARGE_BITMASK * m);
	/*!<
	  \Description: Converts a LARGE_BITMASK to a string. Requires a global variable for output
	  \Parameters: m : LARGE_BITMASK

	  \Returns: String representation
	  \*===========================================================================*/

	/*===========================================================================*/
	void		XDEBUG_DoHalt(void);
	/*!<
	  \Description: cause the cpu to halt
	  \Parameters:
	  \- void :
	  \Returns:
	  \*---------------------------------------------------------------------------*/
	void            XDEBUG_Print_Version(void);

	void		XDEBUG_Otv_Text_Msg(XUSHORT text_len, char *text);

	void		XDEBUG_Perform_Unit_Test(void);

	void            RUNTIME_Status(void);

	void		XDEBUG_Add_Time_Stamp(XUCHAR * buf_p, XULONG lost_msgs);

	void		XDEBUG_Add_Lost_Msgs_Report(XUCHAR * buf_p, XUSHORT lost_msgs);

	char           *XDEBUG_Get_Task_Name(void);

	void            DISKPRINT_XDEBUG_Ck_Ready(void);
	void            SERIALPRINT_XDEBUG_Ck_Ready(void);
	void            XDEBUG_SwitchOutput(XULONG type);
	/*===========================================================================*/
	XSTATUS XDEBUG_StartNewLogFile(void);
	/*!<
	  \Description: Starts a new log file
	  \Parameters: 
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/

	/*===========================================================================*/
	void            Find_Last_Log_File(XULONG * current, XULONG * first);
	/*!<
	  \Description: Returns the current and first D2D files in use.
	  \Parameters: 
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/


	/*===========================================================================*/
	XSTATUS         RUNTIME_GetFileNameAndSize(XUCHAR cur_file, char **c_name);
	/*!<
	  \Description: Get the filename and load the size
	  \Parameters: cur_file - index of the desired file
	  c_name pointer to the pointer to the string
	  \Returns: XSTATUS_OK
	  \*===========================================================================*/

#define XDEBUG_DISK_EVENT 	int
    void            XDEBUG_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status);

#ifdef XDEBUG_CONFIG_NETWORKING
	void            Send_to_UDP(const char *string);
	void            Send_to_TCP(char *string);
	XSTATUS         XDEBUG_Download_D2D_Files(XUCHAR req_file);
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST
	void            XDEBUG_PrintBufferStatus(char *direction);
#endif											 /* XDEBUG_CONFIG_PRINT_BUFFER_STATUS_TEST */

	/* Internal functions that only MOR seems to want prototypes for: */
	XSTATUS         XDEBUG_Delete_D2D_Files(void);
	void            XDEBUG_Display_D2D_Files(void);
	void            XDEBUG_Test(XULONG p1);
	void            Test_Stack(void);
	void            XDEBUG_WarmBoot(void);
	XSTATUS         XDEBUG_Mmac_print(XUCHAR level, const char *format, va_list args);
	XSTATUS         XDEBUG_Set_Levels_Osd(XUSHORT cmd, char *osd_msgs);
	XSTATUS         XDEBUG_getEPGDebugLevel(XULONG * epg_mask, XULONG * epg_sub_g_mask);
	void            XDEBUG_Init(void);
	void            XTVServicesMWReboot(void);
	XSTATUS XDEBUG_ConvertIpToString(XULONG ip_int, char * ip_string);
	XSTATUS XDEBUG_ConvertStringToIp(char * ip_string, XULONG * ip_int);

#ifdef __cplusplus
}
#endif
/* Internal information - not intended for external use. Also, stuff that's just not important to users... *//* Version String Defines (and their meanings) */
#ifndef STR
#define STR(x) #x
#endif
#ifndef XSTR
#define XSTR(x) STR(x)
#endif
/* Debug to Disk */
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
#ifdef XDEBUG_CONFIG_DEFAULT_D2D
#define XDBG_F1  "*D2D "
#else
#define XDBG_F1  "D2D "
#endif
#else
#define XDBG_F1
#endif
/* Debug to Serial */
#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
#ifdef XDEBUG_CONFIG_DEFAULT_D2S
#define XDBG_F2  "*D2S "
#else
#define XDBG_F2  "D2S "
#endif
#else
#define XDBG_F2
#endif
/* Standalone support */
#ifdef XDEBUG_STANDALONE
#if defined (XDEBUG_STANDALONE_WITH_FS)
#define XDBG_F3 "STAND-FS "
#else /* !XDEBUG_STANDALONE_WITH_FS */
#define XDBG_F3 "STAND "
#endif /* !XDEBUG_STANDALONE_WITH_FS */
#else /* !XDEBUG_STANDALONE */
#define XDBG_F3
#endif /* !XDEBUG_STANDALONE */
/* Support for SSP debug via a callback */
#ifdef	XDEBUG_CONFIG_SSP_SUPPORT
#define XDBG_F4 "SSP "
#else
#define XDBG_F4
#endif
/* Integration with OpenTV. For Foxtel, register as a putchar device. Otherwise, register for lines */
#ifdef OTV_XDEBUG_SUPPORT
#define XDBG_F5 "OTV "
#else
#define XDBG_F5
#endif
/* Stack checking */
#ifdef XDEBUG_CONFIG_STACK_CHECK
#define XDBG_F6 "STCK:"
#else
#define XDBG_F6
#endif
#ifdef XTVSER_FEATURE_STACK_CHECKING_WARN
#define XDBG_F7 "W:" XSTR(XTVSER_FEATURE_STACK_CHECKING_WARN) " "
#else
#define XDBG_F7
#endif
#ifdef XTVSER_FEATURE_STACK_CHECKING_WARN
#define XDBG_F8 "A:" XSTR(XTVSER_FEATURE_STACK_CHECKING_ASSERT) " "
#else
#define XDBG_F8
#endif

/* UART Baudrate */
#ifdef XDEBUG_CONFIG_UART_BAUDRATE
#define XDBG_F9 "BAUD:" XSTR(XDEBUG_CONFIG_UART_BAUDRATE) " "
#else
#define XDBG_F9 "BAUD:? "
#endif
/* Dump debug buffer on demand */
#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND
#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
#define XDBG_F10 "DonD(B) "
#else
#define XDBG_F10 "DonD "
#endif
#else
#define XDBG_F10
#endif
/* Enable Direct to UART on boot */
#ifdef XDEBUG_CONFIG_DIRECT_TO_UART
#define XDBG_F11  "2UART "
#else
#define XDBG_F11
#endif
/* Are aborts disabled by default? */
#ifdef XDEBUG_CONFIG_DISABLE_ABORT
#define XDBG_F12  "!AB(" XSTR(XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME) ")/"
#else
#define XDBG_F12  "AB(" XSTR(XDEBUG_CONFIG_SLEEP_ON_ABORT_TIME) ")/"
#endif
/* Are aborts endless loops or division by zero */
#ifdef XDEBUG_CONFIG_ENDLESS_LOOP_ABORT
#define XDBG_F13  "Loop "
#else
#define XDBG_F13 "Div0 "
#endif
/* Networking support */
#ifdef XDEBUG_CONFIG_NETWORKING
#define XDBG_F14  "IP "
#else
#define XDBG_F14
#endif
/* Networking Callback (Incident Report)  support */
#ifdef XDEBUG_CONFIG_NETWORKING_CALLBACK
#define XDBG_F15  "IR "
#else
#define XDBG_F15
#endif
/* Extra PM debug information */
#ifdef XDEBUG_CONFIG_PM_STATUS
#define XDBG_F16  "PMI "
#else
#define XDBG_F16
#endif
/* Networking support */
#ifdef XDEBUG_CONFIG_READ_D2D
#define XDBG_F17  "D2D2S "
#else
#define XDBG_F17
#endif
/* Networking support */
#ifdef XDEBUG_CONFIG_UART_READY_ON_BOOT
#define XDBG_F18  "UoB "
#else
#define XDBG_F18
#endif

#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
#define XDBG_F19 "PM @"
#else
#define XDBG_F19 "BF @"
#endif

#define XDBG_F20  XSTR(XDEBUG_CONFIG_POST_MORTEM_ADDRESS) " "

#define XDBG_F21  XSTR(XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE) " "

#define XDBG_F22 "C: " XSTR(XDEBUG_CONFIG_PRINTF) " "
#if defined(XDEBUG_CONFIG_D2S_VIA_CORE)
#undef XDBG_F22
#define XDBG_F22 "C:CORE/" XSTR(XDEBUG_CONFIG_PRINTF) " "
#endif

#if defined(XDEBUG_CONFIG_FS_LINUX)
#define XDBG_F23 "FS: L "
#elif defined(XDEBUG_CONFIG_FS_XTVFS)
#define XDBG_F23 "FS: X "
#else
#define XDBG_F23 "FS: ! "
#endif

/* Final feature string */
#define XDEBUG_FEATURE_STR XDBG_F1 XDBG_F2 XDBG_F3 XDBG_F4 XDBG_F5 XDBG_F6 XDBG_F7 XDBG_F8 XDBG_F9 XDBG_F10 XDBG_F11 XDBG_F12 XDBG_F13 XDBG_F14 XDBG_F15 XDBG_F16 XDBG_F17 XDBG_F18 XDBG_F19 XDBG_F20 XDBG_F21 XDBG_F22 XDBG_F23
#define XDEBUG_CONFIG_SMART_POST_MORTEM_BACKUP (5u*1024u)
#define GET_COMP_NAME(comp_id) (((comp_id) == 0xFFu) ? "UNK" : XDEBUG_component[(comp_id)].c_name)
#define XDEBUG_CONFIG_VERSION 2

/* This should really be in the makefile, but I'm having trouble with the slashes in cygwin (Linux works just fine) */
#ifdef XDEBUG_CONFIG_FS_XTVFS
extern char XDEBUG_CONFIG_FS_ROOT[];
#define XDEBUG_CONFIG_FS_SEPARATOR "\\"
#endif /* XDEBUG_CONFIG_FS_XTVFS */

#ifdef XDEBUG_CONFIG_FS_LINUX
#define XDEBUG_CONFIG_FS_ROOT "/NDS/bin"
#define XDEBUG_CONFIG_FS_SEPARATOR "/"
#endif /* XDEBUG_CONFIG_FS_LINUX */

#endif /*_GENERAL_H_*/
