/*****************************************************************************\
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_system_defs ms_system_defs
 * @{
 */
/**
 * 
 * @file   ms_system_defs.h
 * @author Yigal Reiss
 * @date   Mon Jan 24 11:26:20 2011
 * 
 * @brief  MS definitions derived from the system
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

#ifndef MS_SYSTEM_DEFS_H
#define MS_SYSTEM_DEFS_H

/* system include files */							    

/* project include files */						    

#ifdef SYSTEM_TYPE_FUSION
#include "systemlocator.h"
#elif (defined SYSTEM_TYPE_MOR_CDI)
#include "ip_defs.h" /* for IP_DEFS_MAX_HTTP_URL_LEN */
#elif (defined SYSTEM_TYPE_MHA)
#else
/* #error "SYSTEM TYPE NOT DEFINED - DON'T KNOW WHAT TO DO" */
#include "systemlocator.h"
#endif


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/** @brief The maximum size in bytes for HTTP URL
 */
#ifdef SYSTEM_TYPE_MOR_CDI
#define MS_MAX_HTTP_URL_LEN IP_DEFS_MAX_HTTP_URL_LEN
#elif (defined SYSTEM_TYPE_FUSION) /* FUSION */
#define URI_EXTENTION_SIZE 55
#define MS_MAX_HTTP_URL_LEN (SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE + URI_EXTENTION_SIZE)
#elif (defined SYSTEM_TYPE_MHA)
#define MS_MAX_HTTP_URL_LEN 1024
#else
/* #error "MS_MAX_HTTP_URL_LEN can not be defined" */
#define URI_EXTENTION_SIZE 35
#endif /* IP_DEFS_MAX_HTTP_URL_LEN */


#endif /* MS_SYSTEM_DEFS_H */

