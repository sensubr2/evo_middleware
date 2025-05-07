/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffsdbg.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS debugging support functions.
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
*
*****************************************************************************/

#ifdef FFS_USED

/*lint -e607*/

/* ANSI includes */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apixdbg.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "ffs.h"
#include "coredbg.h"

/* Intramodule includes */
#include "ffs_int.h"

/*lint +e607*/

#ifdef FFS_DEBUG


/******************************************
 *
 * Constants
 *
 ******************************************/

/* Byte length of the debug log buffer */
#define FFS_DEBUG_LOG_BUF_SIZE          1024

/******************************************
 *
 * Global Variables
 *
 ******************************************/


/******************************************
 *
 * Local Variables
 *
 ******************************************/

/* Global enable */
/*static BOOLEAN f_debug_Enabled = FALSE;*/
static BOOLEAN f_debug_Enabled = TRUE;

/* Number of nested calls into the FFS API */
static ULONG f_api_entry_count = 0;

/* File output under windows */
#ifdef _WIN32
#define LOG_TO_FILE
#ifdef LOG_TO_FILE
static FILE *f_file = 0;
#endif
#endif

/******************************************
 *
 * Local Functions
 *
 ******************************************/



/****************************************************************************
 *
 *  Function Name : ffs_DebugLog
 *  Description   : Outputs a debug log message
 *
 *  Arguments In  : message     The message string to log.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_DebugLog(const char *message, ...)
{
    if (f_debug_Enabled == TRUE)
    {
        static char buf[FFS_DEBUG_LOG_BUF_SIZE] = ">";
        va_list marker;

        (void)memset(buf + 1, 0x20, f_api_entry_count * 2);

        va_start( marker, message);
        (void)vsprintf(buf + 1 + (f_api_entry_count * 2), message, marker);
        va_end( marker );

#ifdef _WIN32
        {
            extern void win32_debug_log(const char *message);
            extern void win32_Sleep(unsigned long ms);
            win32_debug_log(buf);
            win32_debug_log("\n");

#ifdef LOG_TO_FILE
            if (f_file == 0)
            {
                f_file = fopen("debuglog.txt", "wb");
                setvbuf( f_file, NULL, _IONBF, 0 );
            }
            if (f_file != 0)
            {
                int retry;

                for (retry = 0 ; retry < 10; retry++)
                {
                    if (fwrite(buf, strlen(buf), 1, f_file) == 1)
                        break;
                    win32_Sleep(500);
                }
                for (retry = 0 ; retry < 10; retry++)
                {
                    if (fwrite("\r\n", 2, 1, f_file) == 1)
                        break;
                    win32_Sleep(500);
                }
            }
#endif /* LOG_TO_FILE */
        }
#else

                  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ffs_DebugLog",buf));

#endif
    }
}


/****************************************************************************
 *
 *  Function Name : ffs_DebugAPICount
 *  Description   : Increments or decrements the API nested level count.
 *
 *  Arguments In  : count       Either +1 or -1 depending on entry or exit from
 *                              an API function.
 *
 *  Modifies      : f_api_entry_count file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_DebugAPICount(LONG count)
{
    f_api_entry_count += count;
}


#ifdef FFS_TIF_DEBUG
/****************************************************************************
 *
 *  Function Name : ffstif_GetJournalFromOffset
 *  Description   : Requests a pointer to the journal stored at the specified
 *                  volume offset.
 *
 *  Arguments In  : offset          Byte offset into the FFS volume.
 *
 *  Modifies      :
 *
 *  Returns       : The physical journal pointer.
 *
 ******************************************************************************/
FFS_JOURNAL *ffstif_GetJournalFromOffset(ULONG offset)
{
    return (FFS_JOURNAL*)ffs_MapVolumePositionToAddress(offset);
}
#endif /* FFS_TIF_DEBUG */

#endif /* FFS_DEBUG */

#endif /* FFS_USED*/

