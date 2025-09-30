/*
	command.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_COMMAND_H_PRIVATE
#define SLIM_WWW_COMMAND_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define TBrowserCommand_IsZapped(self) ((self)->fFlag & SLIM_BRCMD_FLAG_ZAPPED)
#define TBrowserCommand_SetZapped(self) ((self)->fFlag |= SLIM_BRCMD_FLAG_ZAPPED)

/* find command */


/* command queue */

#define SLIM_CMDQUEUE_FLAG_HAS_ZAPPED	0x0001
#define SLIM_CMDQUEUE_FLAG_HAS_POSTED	0x0002

/*
 * private methods
 */


/* post */
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
#endif

/* virus check */

/* zap related commands */

/* command queue */
#define TBrowserCommandQueue_IsLocked(self) ((self)->fLockCount > 0)
#define SLIM_CMDQUEUE_APPEND_FIRST	0x00000001
#define SLIM_CMDQUEUE_APPEND_NOMEM	0x00000002
#define SLIM_CMDQUEUE_APPEND_IMG_NOMEM	0x00000004
#define SLIM_CMDQUEUE_APPEND_MASK_NOMEM	(SLIM_CMDQUEUE_APPEND_NOMEM|SLIM_CMDQUEUE_APPEND_IMG_NOMEM)
#define TBrowserCommandQueue_Push(self,cmd) TBrowserCommandQueue_AppendX((self),(cmd),SLIM_FLAG_NONE)
#define TBrowserCommandQueue_Unshift(self,cmd) TBrowserCommandQueue_AppendX((self),(cmd),SLIM_CMDQUEUE_APPEND_FIRST)
#define TBrowserCommandQueue_UnshiftNoMem(self,cmd) TBrowserCommandQueue_AppendX((self),(cmd),SLIM_CMDQUEUE_APPEND_FIRST|SLIM_CMDQUEUE_APPEND_NOMEM)
#define TBrowserCommandQueue_UnshiftNoMemImg(self,cmd) TBrowserCommandQueue_AppendX((self),(cmd),SLIM_CMDQUEUE_APPEND_FIRST|SLIM_CMDQUEUE_APPEND_IMG_NOMEM)
#define TBrowserCommandQueue_Remove(self,pix) TBrowserCommandQueue_RemoveX((self),(pix),slim_true)
#define TBrowserCommandQueue_RemoveWithoutTidy(self,pix) TBrowserCommandQueue_RemoveX((self),(pix),slim_false)


/*
 * BrowserCommandHandler
 */

/* API */



SLIM_END_C_LINKAGE

#endif
