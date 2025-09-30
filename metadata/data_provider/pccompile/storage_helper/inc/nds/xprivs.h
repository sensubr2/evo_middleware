/**
 * @file       xprivs.h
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

#ifndef _X_PRIVS_H
#define _X_PRIVS_H

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************\
  Include dependencies
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

/**************************/
/* Definitions and types. */
/**************************/

/**@name PRIVILEGE BITMAP DEFINES
* Definitions of Privilege Bitmaps
*/
/*@{*/
/* Capability definitions */
#define XPRIV_CAP_NETWORK       (0x00000001) 
#define XPRIV_CAP_DISK          (0x00000002)
#define XPRIV_CAP_TIME          (0x00000004)
#define XPRIV_CAP_SCHEDULING    (0x00000008)
#define XPRIV_CAP_USB           (0x00000010)
/*@}*/

/**************************/
/*       Functions        */
/**************************/

extern int32_t xprivs_switch_user(const char * const user_name,const char *  const group_name);
extern int32_t xprivs_set_privileges(const uint32_t required_privs);
extern int32_t xprivs_get_privileges( uint32_t * const current_privs);

#ifdef __cplusplus
};
#endif


#endif

