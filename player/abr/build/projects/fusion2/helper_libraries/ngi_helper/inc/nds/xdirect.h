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
#if defined(__linux__)

#if defined O_DIRECT
#define STORAGE_O_DIRECT        O_DIRECT
#else
#define STORAGE_O_DIRECT        040000
#endif

#else /*STBS and OS20*/

#define CMAOS_O_DIRECT          0x00010000      /* BSD_VFS define */
#define STORAGE_O_DIRECT        CMAOS_O_DIRECT
#endif

/* Direct I/O operations */
extern int xdirect_open(const char * path, int oflag, ...);
extern int xdirect_close(int fd);
ssize_t xdirect_write ( int fd, const void *buf, size_t nbyte );
ssize_t xdirect_read ( int fd, void *buf, size_t nbyte );

#endif

