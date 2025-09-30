/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/cwmp_rpc_methods.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _CWMP_RPC_METHODS_H_
#define _CWMP_RPC_METHODS_H_

#include "cwmp_session.h"

typedef struct cwmp_rpc_methods_t cwmp_rpc_methods_t;

cwmp_rpc_methods_t *cwmp_rpc_methods_open(cwmp_method_ops_t *methods);
void *cwmp_rpc_methods(void *context, xml_t **args, cwmp_session_t *sess);
void cwmp_rpc_methods_close(cwmp_rpc_methods_t *rpc_methods);

#endif

