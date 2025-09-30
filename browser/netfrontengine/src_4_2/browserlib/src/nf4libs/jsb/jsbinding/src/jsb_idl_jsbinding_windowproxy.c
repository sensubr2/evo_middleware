/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifdef SII_CONFIG_WIN32
#pragma warning(disable: 4100)
#endif

#include <jsb/jsbinding_glue.h>
#include <jsb/idl_jsbinding_windowproxy.h>
SII_ROM sii_iid jsbFIEventTargetProxy_cIID = {
    sii_sizeof(jsbFIEventTargetProxy),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x8f835f0c, /* fUniqueId    */
    0x0000000c, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIEventTargetProxy"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIEventTargetProxy *jsbFIEventTargetProxy_TYPECHECK(jsbFIEventTargetProxy *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIWindowProxy_cIID = {
    sii_sizeof(jsbFIWindowProxy),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x5ba76f8c, /* fUniqueId    */
    0x0000000c, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIWindowProxy"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIWindowProxy *jsbFIWindowProxy_TYPECHECK(jsbFIWindowProxy *self) {return self;}
jsbFIEventTargetProxy *jsbFIWindowProxy_tojsbFIEventTargetProxy(jsbFIWindowProxy *self) {return ((jsbFIEventTargetProxy *)(self));}
#endif /* SII_CONFIG_DEBUG */
