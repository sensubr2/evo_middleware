/******************************************************************************
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    FUSION
*  Task/Module Name    :    CDI GLUE
*  File Name           :    CDI_VERSION.H
*  Author              :    Julia Rabinovich
*  Creation Date       :    23/05/2006
*  Description         :    File implements CDI Glue Library Versioning 
*
******************************************************************************/

#ifndef H_CDI_VERSION
#define H_CDI_VERSION

#define VERSION_ID	"CDI 1.3.3"

#ifdef WIN32
 #define PLATFORM_ID "Win"
#endif

#ifdef PSTBS
 #define PLATFORM_ID "STBS"
#endif

#ifdef P7401
 #define PLATFORM_ID "7401"
#endif

#ifdef P7038
 #define PLATFORM_ID "7038"
#endif

#ifdef CDI_FLOW_CONTROL
 #define DEBUG_STR " DEBUG"
#else
 #define DEBUG_STR " "
#endif


/**************/
/* BUILD_DATE */
/**************/
/* It's created automatically */
#define BUILD_DATE __DATE__" " __TIME__

/******************************/
/* CDI_VERSION_STR Definition */
/******************************/
static const char *cdi_version_str = "@(#) CDI Glue: " VERSION_ID ": ("PLATFORM_ID") " DEBUG_STR " " BUILD_DATE;



#endif /*H_CDI_VERSION*/
