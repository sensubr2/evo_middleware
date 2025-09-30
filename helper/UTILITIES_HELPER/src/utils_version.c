/**
 * @file    utils_version.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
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
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 *
 */

 /********************************************************************************/
/*** I N C L U D E S *********************************************************/
/********************************************************************************/

/* posix headers */
#if defined (_STORAGE_UTILITIES_DEBUG)
#include    <stdio.h>
#endif

#ifndef _PLATFORM_STBS
#include <sys/utsname.h>
#endif
/* private include*/
#include "utils_priv_int.h"
/**
* @brief UTILITIES Helper baseline Version
*/
#define UTILITIES_HELPER_VERSION "F66.2.REL"

/**
 * * @brief Date on which the baseline was released (DD/MM/YYYY)
 * */
#define DATE_OF_RELEASE "07/Nov/2013"

void display_baseline_version(void)
{
   static int version_check = 0;
   
#ifndef _PLATFORM_STBS
   struct utsname uname_info;
#endif
   if(version_check==0)
   {
	  OSI_UTILITIES_INFO(("------------------------------------------------------------------------- \n"));
	  OSI_UTILITIES_INFO(("UTILITIES_HELPER Baseline: [%s], Date of Release: [%s] \n",UTILITIES_HELPER_VERSION,DATE_OF_RELEASE));
	  OSI_UTILITIES_INFO(("------------------------------------------------------------------------- \n"));

#ifndef _PLATFORM_STBS
	  if (!uname (&uname_info)){
	    OSI_UTILITIES_INFO(("OS: %s, release: %s, version:%s, machine:%s", \
		uname_info.sysname,uname_info.release,uname_info.version,uname_info.machine));	
	  }
#endif
	  version_check++;
   }
}
