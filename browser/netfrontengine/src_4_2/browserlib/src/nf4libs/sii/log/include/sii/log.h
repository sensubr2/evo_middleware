/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_LOG_H
#define SII_LOG_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_PEER_DEBUG_H
#include <sii/peer_debug.h>
#endif

SII_BEGIN_C_LINKAGE

#ifdef SII_CONFIG_LOOM

#define SII_LOG(n,l,t,a) ((void)0)
#define FLog_SetFilter(in_filter) ((void)0)

#else

#ifdef SII_CONFIG_DEBUG

#define FLog_TYPE_DUMP  0x01
#define FLog_TYPE_PROF  0x02
#define FLog_TYPE_INFO  0x04
#define FLog_TYPE_ERROR 0x08
#define FLog_TYPE_FATAL 0x10

#define SII_LOG_HEAD(n,t) (sii_peer_debug_printf_w("%s: %s: ",(n),FLog_GetTypeStr((t))))
#define SII_LOG_BODY(a) (sii_peer_debug_printf a)
#define SII_LOG(n,l,t,a) {if (FLog_CheckFilter((n),(l),(t))) {SII_LOG_HEAD((n),(t)); SII_LOG_BODY(a);}}

void FLog_SetFilter(sii_char *in_filter);
sii_bool FLog_CheckFilter(sii_char *in_module_name, sii_int in_module_name_len, sii_int in_type);
sii_char *FLog_GetTypeStr(sii_int in_type);

#else
        
#define SII_LOG(n,l,t,a) ((void)0)

#endif /* SII_CONFIG_DEBUG */

#endif /* SII_CONFIG_LOOM */

#define SII_DUMP(in_module_name, in_arg) SII_LOG(SII_T(in_module_name), sii_sizeof(in_module_name)-1, FLog_TYPE_DUMP, in_arg)
#define SII_INFO(in_module_name, in_arg) SII_LOG(SII_T(in_module_name), sii_sizeof(in_module_name)-1, FLog_TYPE_INFO, in_arg)
#define SII_ERROR(in_module_name, in_arg) SII_LOG(SII_T(in_module_name), sii_sizeof(in_module_name)-1, FLog_TYPE_ERROR, in_arg)
#define SII_FATAL(in_module_name, in_arg) SII_LOG(SII_T(in_module_name), sii_sizeof(in_module_name)-1, FLog_TYPE_FATAL, in_arg)
#define SII_PROF(in_module_name, in_arg) SII_LOG(SII_T(in_module_name), sii_sizeof(in_module_name)-1, FLog_TYPE_PROF, in_arg)

SII_END_C_LINKAGE

#endif /* SII_LOG_H */
