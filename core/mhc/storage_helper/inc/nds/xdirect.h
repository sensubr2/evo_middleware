/**
 * @file       xdirect.h
 *
 *
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       STORAGE HELPER LIB internal interface
 */

#ifndef _X_DIRECT_H
#define _X_DIRECT_H




/* Direct I/O define */
#if defined (_STORAGE_PHI_STM_ST20_OS20_GNS_01) ||  \
    defined (_STORAGE_SAM_STM_ST20_OS20_GNS_01) ||  \
    defined (_STORAGE_NDS_INTEL_X86_WIN_STBS_01) || \
    defined (_STORAGE_NDS_INTEL_X86_WIN_STBS_02) || \
    defined (_STORAGE_NDS_INTEL_X86_LNUX_FLIP_01)
#define CMAOS_O_DIRECT          0x00010000      /* BSD_VFS define */
#define STORAGE_O_DIRECT        CMAOS_O_DIRECT
#elif defined (_STORAGE_NDS_INTEL_X86_NATIVE) || \
      defined (_STORAGE_STM_STM_ST40_LNUX_MB422_01) || \
      defined (_STORAGE_STM_STM_ST40_LNUX_HDREF_02)
#define STORAGE_O_DIRECT        040000
#else
#define STORAGE_O_DIRECT        O_DIRECT
#endif


/* Direct I/O operations */
extern int xdirect_open(const char * path, int oflag, ...);
extern int xdirect_close(int fd);
ssize_t xdirect_write ( int fd, const void *buf, size_t nbyte );
ssize_t xdirect_read ( int fd, void *buf, size_t nbyte );

#endif

