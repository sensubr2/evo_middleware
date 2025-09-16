/******************************************************************************
 *
 * msm_utl.h -- MSM utilities header file
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#ifndef FUSION_TO_IVP_INTERNAL_H_
#define FUSION_TO_IVP_INTERNAL_H_


#include "xdebug.h"


/* XDEBUG group id */
XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_FUSION_WRAPPER, "FUSION_WRAPPER");

/* add definition of _GROUP_ID_ and _FILE_NAME_ for new xdebug */
//#define	_GROUP_ID_      XDEBUG_G_FUSION_WRAPPER
//#define _FILE_NAME_  __FILE__

typedef enum _XDEBUG_FUSION_TO_IVP_WRAPPER_FILE_ID {
    E_XDEBUG_FUSION_TO_IVP_WRAPPER_FILE_ID,
    E_XDEBUG_MSM_UTIL_FILE_ID
} XDEBUG_FUSION_TO_IVP_WRAPPER_FILE_ID;



#endif

