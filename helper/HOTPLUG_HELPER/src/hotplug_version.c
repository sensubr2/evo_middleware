/**
 * @file    hotplug_version.c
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

/* private include*/
#include "hotplug_handler.h"

#ifdef HOTPLUG_HELPER_DEBUG
/* posix headers */
#include<stdio.h>
#endif	

/**
* @brief Hot-Plug Helper baseline Version
*/ 
#define HOTPLUG_HELPER_VERSION_STR  "F84.0.0.REL"

#define DATE_OF_RELEASE "04-07-2016" 

void hotplug_display_baseline_version(void)
{
#ifdef HOTPLUG_HELPER_DEBUG
    printf("HOTPLUG_HELPER: info: hotplug_version.c : hotplug_display_baseline_version: Baseline: %s, Date: %s\n",HOTPLUG_HELPER_VERSION_STR, DATE_OF_RELEASE);   
#endif	
}

