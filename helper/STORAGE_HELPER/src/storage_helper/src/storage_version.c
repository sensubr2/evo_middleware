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
/* private include */
#include <storage_priv.h>

#if defined (_STORAGE_HELPER_DEBUG)
/* Date Format: DD-MONTH-YYYY */
static const char _storage_last_updated_date[]  = "22-May-2015"; /**< @brief Storage Helper baseline Date */
static const char _storage_baseline[]           = "F80.0.3.REL"; /**< @brief Storage Helper baseline Version */

void storage_display_baseline_version(void)
{
	DBUG_PRINT("xstore_initialise", ("INFO## last updated date:[%s]", _storage_last_updated_date));	
	DBUG_PRINT("xstore_initialise", ("INFO## STORAGE_HELPER Baseline:[%s] ", _storage_baseline));
}
#endif

