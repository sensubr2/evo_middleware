/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <jsb/jsbinding.h>
#include <sii/memory.h>
#include <jsb/idl_jsbinding_pagescriptowner.h>

/* page origin */

jsbFPageOrigin *
jsbFPageOrigin_NewURI(jsbFBindContext *in_bindcontext, FURIString *in_uri)
{
    jsbFPageOrigin_URI *self;
    sii_wchar *buf;

    buf = FURIString_PeekBuffer(in_uri);

    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageOrigin_URI));
    if (self == sii_nil)
        return sii_nil;
    self->fType = jsbFPageOrigin_TYPE_URI;
    self->fInitialScheme = in_uri->fSchemeInfo;
    self->fInitialHost = FString_NewSS(buf + in_uri->fComponentOffLen[FURIString_COMPONENT_TYPE_HOST].off, in_uri->fComponentOffLen[FURIString_COMPONENT_TYPE_HOST].len);
    if (self->fInitialHost == sii_nil)
        goto nomem;
    self->fInitialPort = FURIString_GetPort(in_uri);
    self->fScriptScheme = self->fInitialScheme;
    self->fScriptHost = FString_NewFS(self->fInitialHost);
    if (self->fScriptHost == sii_nil)
        goto nomem;
    self->fScriptPort = self->fInitialPort;
    return sii_reint_cast(jsbFPageOrigin *, self);

nomem:
    if (self->fScriptHost != sii_nil) {
        FString_Delete(self->fScriptHost);
    }
    if (self->fInitialHost != sii_nil) {
        FString_Delete(self->fInitialHost);
    }
    sii_memory_free(self);
    return sii_nil;
}

jsbFPageOrigin *
jsbFPageOrigin_NewIdentifier(jsbFBindContext *in_bindcontext)
{
    jsbFPageOrigin_Identifier *self;

    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageOrigin_Identifier));
    if (self == sii_nil)
        return sii_nil;
    self->fType = jsbFPageOrigin_TYPE_Identifier;
    return sii_reint_cast(jsbFPageOrigin *, self);
}

jsbFPageOrigin *
jsbFPageOrigin_NewFromDocumentURI(jsbFBindContext *in_bindcontext, FURIString *in_document_uri)
{
    switch (FURIString_GetSchemeId(in_document_uri)) {
    case FURIStringSchemeInfo_SCHEME_ID_HTTP:
    case FURIStringSchemeInfo_SCHEME_ID_HTTPS:
        return jsbFPageOrigin_NewURI(in_bindcontext, in_document_uri);
    default:
        return jsbFPageOrigin_NewIdentifier(in_bindcontext);
    }
}

void
jsbFPageOrigin_Delete(jsbFPageOrigin *self)
{
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        FString_Delete(self->uURI.fScriptHost);
        FString_Delete(self->uURI.fInitialHost);
        break;
    case jsbFPageOrigin_TYPE_Identifier:
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
    sii_memory_free(self);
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
            FString_EqualFS(self->uURI.fScriptHost, in_other->uURI.fScriptHost);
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
    switch (self->uCommon.fType) {
    case jsbFPageOrigin_TYPE_URI:
        return (self->uURI.fInitialScheme == in_uri->fSchemeInfo) &&
            (self->uURI.fInitialPort == FURIString_GetPort(in_uri)) &&
            FString_EqualSS(self->uURI.fInitialHost, FURIString_PeekBuffer(in_uri) + in_uri->fComponentOffLen[FURIString_COMPONENT_TYPE_HOST].off, in_uri->fComponentOffLen[FURIString_COMPONENT_TYPE_HOST].len);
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
            SII_DP(("jsbFPageOrigin(%p): Initial (%d %.*w %d) Script (%d %.*w %d)",
                self,
                uri->fInitialScheme->fSchemeId, FString_Length(uri->fInitialHost), FString_GetBuffer(uri->fInitialHost), uri->fInitialPort,
                uri->fScriptScheme->fSchemeId,  FString_Length(uri->fScriptHost),  FString_GetBuffer(uri->fScriptHost), uri->fScriptPort));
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
jsbFPageScript_New(jsbFPageScriptList *in_pagescriptlist, jsbFPageScriptOwner *in_pagescriptowner, jsbFFunctionObject *in_function_object)
{
    jsbFPageScript *self, **item;

    self = sii_memory_zeroalloc(sii_sizeof(jsbFPageScript));
    if (self == sii_nil)
        return sii_nil;
    item = FList_NewItem(&in_pagescriptlist->fBase, sii_sizeof(jsbFPageScript *));
    if (item == sii_nil) {
        sii_memory_free(self);
        return sii_nil;
    }
    FList_Append(&in_pagescriptlist->fBase, item);
    *item = self;
    self->fPageScriptList = in_pagescriptlist;
    self->fPageScriptOwner = in_pagescriptowner;
    self->fFunctionObject = in_function_object;
    SII_ASSERT(self->fPageScriptOwner != sii_nil);
    return self;
}

void
jsbFPageScript_Delete(jsbFPageScript *self)
{
    jsbFPageScript **item;

    if (!(self->fFlag & jsbFPageScript_FLAG_INVALID)) {
        item = jsbFPageScriptList_FindPageScriptItem(self->fPageScriptList, self);
        SII_ASSERT(item != sii_nil);
        FList_DeleteItem(&self->fPageScriptList->fBase, item);
    }
    sii_memory_free(self);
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
