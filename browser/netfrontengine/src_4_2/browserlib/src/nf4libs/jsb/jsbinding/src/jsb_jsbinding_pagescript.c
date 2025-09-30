/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/jsbinding.h>
#include <sii/memory.h>
#include <sii/inet.h>
#include <sii/uri.h>
#include <jsb/idl_jsbinding_pagescriptowner.h>
#include <sii/js.h>

/* page origin */

jsbFPageOrigin *
jsbFPageOrigin_NewByURI(jsbFBindContext *in_bindcontext, FURIString *in_uri)
{
    jsbFPageOrigin_URI *self;
    sii_wchar *host_s, *s;
    sii_int host_len, len;
    sii_ip_addr addr;


    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageOrigin_URI));
    if (self == sii_nil)
        return sii_nil;
    self->fType = jsbFPageOrigin_TYPE_URI;
    self->fRefCount = 1;
    self->fInitialURI = FURIString_MakeFUS(in_uri);
    if (self->fInitialURI == sii_nil) {
        goto nomem;
    }
    self->fScriptScheme = in_uri->fSchemeInfo;

    /* Remove the brackets '[' and ']' from the host name if it is an
       IPv6 address. See HTML5, "6.4.1 Relaxing the same-origin
       restriction"
       (http://www.whatwg.org/specs/web-apps/current-work/multipage/origin-0.html#dom-document-domain) */
    s = host_s = FURIString_PeekHostStringBuffer(in_uri);
    len = host_len = FURIString_HostStringLength(in_uri);
    SII_ASSERT(len > 0);
    if (s[0] == SII_C('[') && s[len - 1] == SII_C(']')) {
        s++;
        len -= 2;
    }
    if (sii_inet_uc_pton(SII_IP_ADDR_TYPE_V6, s, len, &addr)) {
        self->fScriptHost = jsbFBindContext_NewBindStringSS(in_bindcontext, s, len);
    } else {
        SII_ASSERT(host_s[0] != SII_C('[') && host_s[host_len - 1] != SII_C(']'));
        self->fScriptHost = jsbFBindContext_NewBindStringSS(in_bindcontext, host_s, host_len);
    }
    if (self->fScriptHost == sii_nil)
        goto nomem;

    self->fScriptPort = FURIString_GetPort(in_uri);
    return sii_reint_cast(jsbFPageOrigin *, self);

nomem:
    if (self->fInitialURI != sii_nil) {
        FURIString_Delete(self->fInitialURI);
    }
    sii_memory_free(self);
    return sii_nil;
}

jsbFPageOrigin *
jsbFPageOrigin_NewByIdentifier(jsbFBindContext *in_bindcontext)
{
    jsbFPageOrigin_Identifier *self;

    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageOrigin_Identifier));
    if (self == sii_nil)
        return sii_nil;
    self->fType = jsbFPageOrigin_TYPE_Identifier;
    self->fRefCount = 1;
    return sii_reint_cast(jsbFPageOrigin *, self);
}

jsbFPageOrigin *
jsbFPageOrigin_NewFromDocumentURI(jsbFBindContext *in_bindcontext, FURIString *in_document_uri)
{
    switch (FURIString_GetSchemeId(in_document_uri)) {
    case FURIStringSchemeInfo_SCHEME_ID_HTTP:
    case FURIStringSchemeInfo_SCHEME_ID_HTTPS:
        return jsbFPageOrigin_NewByURI(in_bindcontext, in_document_uri);
    default:
        /** @todo [TBD] file: */
        return jsbFPageOrigin_NewByIdentifier(in_bindcontext);
    }
}

static void
jsbFPageOrigin_Delete(jsbFPageOrigin *self)
{
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        jsbFBindString_DelRef(self->uURI.fScriptHost);
        FURIString_Delete(self->uURI.fInitialURI);
        break;
    case jsbFPageOrigin_TYPE_Identifier:
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
    sii_memory_free(self);
}

void
jsbFPageOrigin_AddRef(jsbFPageOrigin *self)
{
    SII_ASSERT(self->uCommon.fRefCount >= 1);
    self->uCommon.fRefCount++;
}

void
jsbFPageOrigin_DelRef(jsbFPageOrigin *self)
{
    SII_ASSERT(self->uCommon.fRefCount >= 1);
    self->uCommon.fRefCount--;
    if (self->uCommon.fRefCount <= 0) {
        jsbFPageOrigin_Delete(self);
    }
}

sii_bool
jsbFPageOrigin_SetScriptHost(jsbFPageOrigin *self, jsbFBindString *in_host)
{
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        jsbFBindString_AddRef(in_host);
        jsbFBindString_DelRef(self->uURI.fScriptHost);
        self->uURI.fScriptHost = in_host;
        self->uURI.fScriptPort = jsbFPageOrigin_PORT_MANUALOVERRIDE;
        return sii_true;
    case jsbFPageOrigin_TYPE_Identifier:
        /* do nothing */
        return sii_true;
    default:
        SII_ASSERT(sii_false);
        return sii_false;
    }
}

jsbFBindString *
jsbFPageOrigin_MakeScriptHostString(jsbFPageOrigin *self, jsbFBindContext *in_bindcontext)
{
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        jsbFBindString_AddRef(self->uURI.fScriptHost);
        return self->uURI.fScriptHost;
    case jsbFPageOrigin_TYPE_Identifier:
        return jsbFBindContext_NewBindStringSS(in_bindcontext, sii_nil, 0);
    default:
        SII_ASSERT(sii_false);
        return sii_nil;
    }
}

sii_bool
jsbFPageOrigin_EqualAsScript(jsbFPageOrigin *self, jsbFPageOrigin *in_other)
{
    if (self->uCommon.fType != in_other->uCommon.fType)
        return sii_false;
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        return (self->uURI.fScriptScheme == in_other->uURI.fScriptScheme) &&
            (self->uURI.fScriptPort == in_other->uURI.fScriptPort) &&
            jsbFBindString_EqualFBS(self->uURI.fScriptHost, in_other->uURI.fScriptHost);
    case jsbFPageOrigin_TYPE_Identifier:
        return self == in_other;
    default:
        SII_ASSERT(sii_false);
        return sii_false;
    }
}

sii_bool
jsbFPageOrigin_EqualURIAsInitial(jsbFPageOrigin *self, FURIString *in_uri)
{
    FURIString *initial_uri;

    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        initial_uri = self->uURI.fInitialURI;
        return (initial_uri->fSchemeInfo == in_uri->fSchemeInfo) &&
            (FURIString_GetPort(initial_uri) == FURIString_GetPort(in_uri)) &&
            sii_uc_ss_streq_ss(FURIString_PeekHostStringBuffer(initial_uri), FURIString_HostStringLength(initial_uri),
                               FURIString_PeekHostStringBuffer(in_uri), FURIString_HostStringLength(in_uri));    
    case jsbFPageOrigin_TYPE_Identifier:
        /** @todo [TBD] handle identifier */
        return sii_false;
    default:
        SII_ASSERT(sii_false);
        return sii_false;
    }
}

#ifdef SII_CONFIG_DEBUG
void
jsbFPageOrigin_DebugDump(jsbFPageOrigin *self)
{
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        {
            jsbFPageOrigin_URI *uri = &self->uURI;
            FURIString *initial_uri = uri->fInitialURI;
            SII_DP(("jsbFPageOrigin(%p): Initial (%d %.*w %d) Script (%d %.*w %d)",
                self,
                initial_uri->fSchemeInfo->fSchemeId, FURIString_HostStringLength(initial_uri), FURIString_PeekHostStringBuffer(initial_uri), FURIString_GetPort(initial_uri),
                uri->fScriptScheme->fSchemeId, jsbFBindString_Length(uri->fScriptHost), jsbFBindString_GetBuffer(uri->fScriptHost), uri->fScriptPort));
        }
        break;
    case jsbFPageOrigin_TYPE_Identifier:
        SII_DP(("jsbFPageOrigin(%p)", self));
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
}
#endif

/* jsbFPageScriptList */

void
jsbFPageScriptList_Finalize(jsbFPageScriptList *self)
{
    jsbFPageScript **item;

    while (!FList_IsEmpty(&self->fBase)) {
        item = FList_First(&self->fBase);
        (*item)->fFlag |= jsbFPageScript_FLAG_INVALID;
        FList_DeleteItem(&self->fBase, item);
    }
    FList_Finalize(&self->fBase);
}

static jsbFPageScript **
jsbFPageScriptList_FindPageScriptItem(jsbFPageScriptList *self, jsbFPageScript *in_pagescript)
{
    jsbFPageScript **item;

    item = FList_First(&self->fBase);
    while (item != sii_nil) {
        if (*item == in_pagescript)
            return item;
        item = FList_Next(&self->fBase, item);
    }
    return sii_nil;
}

/* jsbFPageScript */

jsbFPageScript *
jsbFPageScript_New(jsbFHostContext *in_hostcontext, jsbFPageScriptList *in_pagescriptlist, jsbFPageScriptOwner *in_pagescriptowner, jsbFFunctionObject *in_function_object)
{
    jsbFPageScript *self, **item;
    jsbFBindAny *bind_any;

    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageScript));
    if (self == sii_nil)
        return sii_nil;
    bind_any = jsbFBindContext_NewBindAnyValue(jsbFHostContext_PeekBindContext(in_hostcontext), jsFValue_ValueOfObject(in_function_object));
    if (!bind_any) {
        sii_memory_free(self);
        return sii_nil;
    }
    item = FList_NewItem(&in_pagescriptlist->fBase, sii_sizeof(jsbFPageScript *));
    if (item == sii_nil) {
        jsbFBindAny_DelRef(bind_any);
        sii_memory_free(self);
        return sii_nil;
    }
    FList_Append(&in_pagescriptlist->fBase, item);
    *item = self;
    self->fPageScriptList = in_pagescriptlist;
    self->fPageScriptOwner = in_pagescriptowner;
    self->fFunctionObject = bind_any;
    SII_ASSERT(self->fPageScriptOwner != sii_nil);
    return self;
}

void
jsbFPageScript_Delete(jsbFPageScript *self)
{
    jsbFPageScript **item;

    if (self->fFunctionObject) {
        jsbFBindAny_DelRef(self->fFunctionObject);
    }
    if (!(self->fFlag & jsbFPageScript_FLAG_INVALID)) {
        item = jsbFPageScriptList_FindPageScriptItem(self->fPageScriptList, self);
        SII_ASSERT(item != sii_nil);
        FList_DeleteItem(&self->fPageScriptList->fBase, item);
    }
    sii_memory_free(self);
}

void
jsbFPageScript_SetFunctionObject(jsbFPageScript *self, jsbFFunctionObject *in_function_object)
{
    self->fFunctionObject->fAnyValue = jsFValue_ValueOfObject(in_function_object); /* Ugh!: dirtry (we should create new jsbFBindAny) */
}

sii_int
jsbFPageScript_GetBaseURI(jsbFPageScript *self, FURIString **out_uri)
{
    if (!(self->fFlag & jsbFPageScript_FLAG_INVALID)) {
        return jsbFPageScriptOwner_GetBaseURI(self->fPageScriptOwner, out_uri);
    }
    *out_uri = sii_nil;
    return SII_E_OK;
}

/* jsbFPageScriptBuilder */

jsbFPageScriptBuilder *
jsbFPageScriptBuilder_New(jsbFHostContext *in_hostcontext, jsbFPageScriptOwner *in_owner)
{
    jsbFPageScriptBuilder *self;

    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageScriptBuilder));
    if (self == sii_nil) {
        return sii_nil;
    }
    self->fHostContext = in_hostcontext;
    self->fPageScriptOwner = in_owner;
    self->fThread = jsbFThread_New(in_hostcontext);
    if (self->fThread == sii_nil) {
        sii_memory_free(self);
        return sii_nil;
    }
    self->fProgram = jsbFProgram_NewAsProgram(self->fThread);
    if (self->fProgram == sii_nil) {
        jsbFThread_Delete(self->fThread);
        sii_memory_free(self);
        return sii_nil;
    }
    return self;
}

void
jsbFPageScriptBuilder_Delete(jsbFPageScriptBuilder *self)
{
    if (self->fPageScript != sii_nil) {
        jsbFPageScript_Delete(self->fPageScript);
    }
    jsbFProgram_Delete(self->fProgram, self->fThread);
    jsbFThread_Delete(self->fThread);
    sii_memory_free(self);
}

sii_bool
jsbFPageScriptBuilder_AppendText(jsbFPageScriptBuilder *self, sii_wchar *in_s, sii_int in_len)
{
    return jsbFProgram_AppendText(self->fProgram, in_s, in_len);
}

sii_bool
jsbFPageScriptBuilder_CreatePageScript(jsbFPageScriptBuilder *self)
{
    jsbFFunctionObject *function_object;

    function_object = jsbFThread_NewFunctionObject(self->fThread, self->fProgram, sii_nil /* global context */);
    if (function_object == sii_nil) {
        return sii_false;
    }
    SII_ASSERT(self->fPageScript == sii_nil);
    self->fPageScript = jsbFPageScript_New(self->fHostContext, &self->fHostContext->fPageScriptList, self->fPageScriptOwner, function_object);
    if (self->fPageScript == sii_nil) {
        return sii_false;
    }
    return sii_true;
}
