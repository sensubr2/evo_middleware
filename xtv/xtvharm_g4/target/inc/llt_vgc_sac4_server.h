#ifndef LLT_SAC4_SERVER_H
#define LLT_SAC4_SERVER_H


#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "drmagent.h"
#include "drmstatus.h"
#include "ucos.h"
#include "new_drm_interface.h"
#include "dsam_interface.h"
#include "llt_vgc.h"


#define VGC_SAC4_STATUS_FAIL			-1
#define VGC_SAC4_STATUS_OK				0

XSTATUS LLT_SAC4_Server_ListenerForClients(LLT_SAC4_Server_Object *  pLltSac4Server);


#endif

