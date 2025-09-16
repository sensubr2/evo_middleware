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

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Abort_With_Arg(unsigned char do_abort, const char *text, char *fileName, int lineNum, const char *expression)
{
        return 0;
}

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
PUBFUNC XSTATUS XDEBUG_NG_Format_Msg(const XDEBUG_MSG_INFO2 * msgInfo, /*const unsigned char * comp, char * file, char * func, */ int line, XULONG flags, const char *format, ...)
        /*lint -restore */
{
        return 0;
}

/*lint -save -e960 *//* var_args */
PUBFUNC int XDEBUG_FullPrintf(unsigned char group_id, char *file_name, char *func_name, int line, unsigned long level_flags, const char *format, ...)
        /*lint -restore */
{
        return 0;
}

XSTATUS XDEBUG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action, _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag)
{
	return 0;
}

/*===========================================================================*/
PUBFUNC void    XDEBUG_Init(void)
{
	/* We run this just to make sure that the version strings are kept */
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

/*===========================================================================*/
PUBFUNC void XTVServicesMWDebugInit(void)
{
	XDEBUG_Init();
}

/*===========================================================================*/
PUBFUNC void XTVServicesMWReboot(void)
{
}

XSTATUS RUNTIME_SetFixedStatus(XUCHAR comp_id, RUNTIME_CONFIG status)
{
  return 0;
}

PUBFUNC XSTATUS XDEBUG_PrintMsg_ln(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level_flags, const char *format, ...)
{
	return 0;
}

XSTATUS RUNTIME_GetCompId(const char *comp_name, XUCHAR * comp_id)
{
	return 0;
}

PUBFUNC XSTATUS XDEBUG_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XSTOP_DEVICE_REASON reason, XINIT_STOP_DEVICE_CALLBACK cb_func, XULONG compTag)
{
	(void) hDevice;
	(void) reason;
	(void) cb_func;
	(void) compTag;
	return XSTATUS_OK;
}


PUBFUNC XSTATUS XDEBUG_Xtvfs_Msg(const char *format, va_list args)
{
	return 0;
}

