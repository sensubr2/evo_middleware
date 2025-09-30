#ifndef __PAN_XMLRPC_COMMON_H__
#define __PAN_XMLRPC_COMMON_H__

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#include "xmlrpc-c/base.h"
#include "xmlrpc-c/server.h"
#include "xmlrpc-c/server_abyss.h"
#include "xmlrpc_config.h"  

#include "panmw_common.h"

#define RETURN_IF_FAULT(envP) \
	do { \
		if ((envP)->fault_occurred) \
		return NULL; \
	} while (0)

#define REF_LISTENING_PORT  (4323)	

typedef struct Pair_t {
	char *key;
	char *value;
}Pair_t;

typedef struct Rpc_t 
{
	xmlrpc_value * (*rpc)(xmlrpc_env *const ,xmlrpc_value *const ,void *const);
	char *user_friendly;
}Rpc_t;

int PAN_XMLRPC_COMMON_StartAbyssServer(int ref_port);

xmlrpc_value * PAN_XMLRPC_COMMON_PanInit(xmlrpc_env * const envP,
                                         xmlrpc_value * const param_array,
                                         void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_PanTerm(xmlrpc_env * const envP,
                                         xmlrpc_value * const param_array,
                                         void * const user_data ATTR_UNUSED);

int PAN_XMLRPC_COMMON_GetDict(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		Pair_t **ppDict,
        size_t *pSize);

xmlrpc_value * PAN_XMLRPC_COMMON_ConnectionRequest(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_Echo(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_Sleep(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_ValueChanged(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_RegisterUploader(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_RegisterDownloader(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_GetLastTransferURI(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_COMMON_NotifyTransferStatus(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);


xmlrpc_value * PAN_XMLRPC_Kill(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

PAN_PARAM PAN_XMLRPC_COMMON_FindParamByName(const char * name);

/* symbols defined by specific MW stub */
extern void MW_STUBS_Init(void);
extern void MW_STUBS_Term(void);
extern Rpc_t MW_XMLRPCS[];

#endif /* __PAN_XMLRPC_COMMON_H__ */
