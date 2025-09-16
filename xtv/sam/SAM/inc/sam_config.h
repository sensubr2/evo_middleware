 /********************************************************************************\
 Copyright (C) 2011  : NDS Ltd.
 
 P R O P R I E T A R Y        C O N F I D E N T I A L
 
 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.
 
 ===========================================================================
 \Purpose: SAM API
 
 ===========================================================================
 
 \*****************************************************************************/

#ifndef _SAM_CONFIG_H_
#define _SAM_CONFIG_H_
#include "xtvtypes_new_xi64.h"

#define MAX_CLIENTS 32

#define MAX_WRITE_CHUNK_SIZE 98304 /* 96KB 32KB  16384 = 1024*16 (16 KB)*/

typedef enum _SAM_CLIENT_CLASS{
	SAM_PVR_CLIENT = 0,
	SAM_PRIVLIDGED_CLIENT,
	SAM_NON_PRIVILIDGED_CLIENT,
	SAM_QUOTA_CLIENT,
}SAM_CLIENT_CLASS;

typedef struct _SAM_CLIENT_DATA{ /*use diff name*/
XI64 max_quota_size;
XI64 quota_size_used;
XLONG clientid;
XLONG priority;
XLONG quota_Percent;
SAM_CLIENT_CLASS clientClass;
XLONG client_filesystem;
XLONG quota_allocated;
XLONG additional_quota_allocated;
}SAM_CLIENT_DATA;

typedef struct _SAM_USER_CLIENT_DATA{ /*use diff name*/
XLONG clientid;
XLONG priority;
XLONG quota_Percent;
SAM_CLIENT_CLASS clientClass;
}SAM_USER_CLIENT_DATA;


void SAM_QuotaInit(void);


#endif

