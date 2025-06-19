/************************ *****************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2021                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : Browser Util APIs
 *  File Name             : browser_utils.c
 *  Originated            :
 *
 *  Description           : App Engine interface header file for
 *                          Browser module utils
 *
 *******************************************************************************/
/* FTS file headers */
#include <stdio.h>
#include <sys/stat.h>
#include <fts.h>
#include <errno.h>

/* AppEngine file headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apigui.h"
#include "applog.h"

/* Browser file headers */
#include "bz_config_project.h"
#include "browser_utils.h"

/* Currently the Blaze process handler are registered only when the
 * Webapplication is active.So task app context only deletion is performed.
 *
 * Deletes browser cache which will remove the App account details (E.g. zee5)
 * Deactivation must restore the  application to the
 * original state when initially installed on the device  */
STATUS BROWSER_UTILS_deleteBlazeCacheDirectory(const char *dir)
{
    FTS *ftsp = NULL;
    FTSENT *curr = NULL;
    STATUS status = OK;
    /* Cast needed (in C) because fts_open() takes a "char * const *", instead
     * of a "const char * const *", which is only allowed in C++. fts_open()
     * does not modify the argument. */
    char *files[] = { (char *) dir, NULL };

    /* FTS_NOCHDIR  - Avoid changing cwd, which could cause unexpected behavior
     *                in multithreaded programs
     * FTS_PHYSICAL - Don't follow symlinks. Prevents deletion of files outside
     *                of the specified directory
     * FTS_XDEV     - Don't cross filesystem boundaries */
    ftsp = fts_open(files, FTS_NOCHDIR | FTS_PHYSICAL | FTS_XDEV, NULL);
    if (ftsp)
    {
        while ((curr = fts_read(ftsp)))
        {
           switch (curr->fts_info)
           {
              case FTS_D:
                   /* Do nothing. Need depth-first search, so directories are deleted
                      in FTS_DP */
                   break;

              case FTS_DP:
              case FTS_F:
              case FTS_SL:
              case FTS_SLNONE:
              case FTS_DEFAULT:
                   if (remove(curr->fts_accpath) < 0)
                   {
                       EPGE_EXIT_DBG(("%s: Failed to remove: %d",
                            curr->fts_path, strerror(curr->fts_errno)));
                       status = ERROR;
                   }
                   break;
              case FTS_NS:
              case FTS_DNR:
              case FTS_DC:
              case FTS_DOT:
              case FTS_NSOK:
              case FTS_ERR:
                   EPGE_EXIT_DBG(("%s: fts_read error: %d",
                        curr->fts_accpath, strerror(curr->fts_errno)));
                   break;
           }
           if (chown(curr->fts_path, getuid(),getgid()) < 0)
           {
              EPGE_EXIT_DBG(("chown failed for path %s error =  %d",
                             curr->fts_path,
                             strerror(errno)));
           }
           if (chmod(curr->fts_path, S_IRWXU | S_IRWXG) < 0)
           {
              EPGE_EXIT_DBG(("chmod failed for path %s error =  %d",
                              curr->fts_path,
                              strerror(errno)));
           }
        }
    fts_close(ftsp);
    }

    return status;
}

STATUS BROWSER_UTILS_getBlazeCacheDirectory(const char **dir)
{
   STATUS status = ERROR;
   if ( BZ_BROWSER_PERSISTENT_STORAGE_ROOT_PATH != NULL)
   {
      *dir = BZ_BROWSER_PERSISTENT_STORAGE_ROOT_PATH;
      status = OK;
   }
   return status;
}
