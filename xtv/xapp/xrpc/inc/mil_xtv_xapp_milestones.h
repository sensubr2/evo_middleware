#ifndef _MIL_XAPP_DEBUG_H
#define _MIL_XAPP_DEBUG_H

#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV
#define MS_SUB_COMPONENTS_ID	_MIL_G_XRPC

typedef enum
{
 /*Starting the script*/
 START_SCRIPT_EXTERNAL_START__SCRIPT_NAME_s=1,
 /*Ending the script*/
 END_SCRIPT__SCRIPT_NAME_s,
 /*Call to service of XAPP*/
 START_SERVICE_EXTERNAL__SERVICE_NAME_s
} XTV_XRPC_MILESTONES;

#endif
