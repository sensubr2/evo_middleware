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
#include<stdio.h>

/* private include*/
#include <utils_priv_int.h>
/**
* @brief UTILITIES Helper baseline Version
*/
#define UTILITIES_HELPER_VERSION "v1.0.18"

/**
 * * @brief Date on which the baseline was released (DD/MM/YYYY)
 * */
#define DATE_OF_RELEASE "27/Mar/2012"

void display_baseline_version(void)
{
   OSI_UTILITIES_INFO(("------------------------------------------------------------------------- \n"));
   OSI_UTILITIES_INFO(("UTILITIES_HELPER Baseline: [%s], Date of Release: [%s] \n",UTILITIES_HELPER_VERSION,DATE_OF_RELEASE));
   OSI_UTILITIES_INFO(("------------------------------------------------------------------------- \n"));
}
