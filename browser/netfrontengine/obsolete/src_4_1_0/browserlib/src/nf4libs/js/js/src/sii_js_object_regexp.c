/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>


/*                     */
/* jsFCellRegExpObject */
/*                     */

static jsFValue
jsFOwnPropertyRef__RegExpObjectPropertiesGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFCellRegExpObject *regexp;
    jsFCellString *propname;

    regexp = sii_down_cast(jsFCellRegExpObject *, self->fPropertyOwner);
    propname = self->uKey.String; SII_ASSERT(jsFCellString_IsFixedString(propname));

    if (propname == jsFState_StockIdent(in_js, SII_VCID_JSID_lastIndex)) {
        return regexp->fLastIndexProperty;
    } else if (propname == jsFState_StockIdent(in_js, SII_VCID_JSID_source)) {
        return regexp->fSourceProperty;
    } else if (propname == jsFState_StockIdent(in_js, SII_VCID_JSID_global)) {
        return regexp->fGlobalProperty;
    } else if (propname == jsFState_StockIdent(in_js, SII_VCID_JSID_ignoreCase)) {
        return regexp->fIgnoreCaseProperty;
    } else {
        SII_ASSERT(propname == jsFState_StockIdent(in_js, SII_VCID_JSID_multiline));
        return regexp->fMultilineProperty;
    }
}

static sii_bool
jsFOwnPropertyRef__RegExpObjectPropertiesPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(self->uKey.String == jsFState_StockIdent(in_js, SII_VCID_JSID_lastIndex));
    sii_down_cast(jsFCellRegExpObject *, self->fPropertyOwner)->fLastIndexProperty = in_value;
    jsFValue_LocalMark(in_value);
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellRegExpObject_gPropRefVTable = {
    jsFOwnPropertyRef__RegExpObjectPropertiesGet,
    jsFOwnPropertyRef__RegExpObjectPropertiesPut,
    jsFOwnPropertyRef__DeleteNone,
};

#define jsFCellRegExpObject__ValueVTable jsFCellObject__ValueVTable

static void
jsFCellRegExpObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellRegExpObject *regexp;

    regexp = sii_down_cast(jsFCellRegExpObject *, self);
    if (regexp->fRegExp) {
        FRegExp_Delete(regexp->fRegExp);
    }
    jsFCellObject__Tidy(self, in_gs);
}

static void
jsFCellRegExpObject__Mark(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellRegExpObject *self;

    if (jsFCell_GetMarkFlag(self_))
        return;
    jsFCellObject__Mark(self_, in_gs);

    self = sii_down_cast(jsFCellRegExpObject *, self_);
    SII_ASSERT(jsFValue_IsString(self->fSourceProperty));
    jsFCell_Mark(&(jsFValue_GetString(self->fSourceProperty)->b), in_gs);
    jsFValue_Mark(self->fLastIndexProperty, in_gs);
}

static sii_int
jsFCellRegExpObject__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self) + 2;
}

static jsFCell **
jsFCellRegExpObject__GetNthField(jsFCell *self, sii_int in_n)
{
    sii_int ncells;
    jsFCellRegExpObject *o;

    if (in_n < (ncells = jsFCellObject__CountChildCells(self)))
        return jsFCellObject__GetNthField(self, in_n);
    in_n -= ncells;
    o = sii_down_cast(jsFCellRegExpObject *, self);
    if (in_n == 0)
        return jsFValue_PGetCellField(&o->fSourceProperty);
    else
        return jsFValue_PGetCellField(&o->fLastIndexProperty);
}

static jsFPropertyRef_EError
jsFCellRegExpObject__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_lastIndex)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_source)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_global)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_ignoreCase)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_multiline)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_READONLY;
    } else {
        return jsFPropertyRef_E_NOTFOUND;
    }
    out_ownpropref->fPropertyOwner = self;
    out_ownpropref->uKey.String = in_propname;
    out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
    out_ownpropref->v = &jsFCellRegExpObject_gPropRefVTable;
    return jsFPropertyRef_E_FOUND;
}

static jsFPropertyRef_EError
jsFCellRegExpObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (jsFValue_IsString(in_propname)) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname) {
                return jsFPropertyRef_E_FATAL;
            }
        }
        if (jsFCellRegExpObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellRegExpObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    if (jsFCellRegExpObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
        return jsFPropertyRef_E_FOUND;
    }
    return jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
}

#define jsFCellRegExpObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellRegExpObject__Construct jsFCellObject__Construct

sii_bool
jsFCellRegExpObject__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFExecContext *ctx;

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNProgressiveCall++;
#endif
    ctx = jsFState_CurrentContext(in_js);
    ctx->fThis = jsFValue_ValueOfObject(self);
    if (!jsFStack_EnsureMoreCapacity(&in_js->fContextChain.fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
    return jsFExecContext_ActivateRegExpCall(ctx, in_js, sii_down_cast(jsFCellRegExpObject *, self), in_nargs);
}

static jsFCellObject *
jsFCellRegExpObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fRegExpProto);
    return jsFState_HostStock(in_js)->fRegExpProto;
}

#define jsFCellRegExpObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellRegExpObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_RegExp,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellRegExpObject_gVTable = {
    { jsFCellRegExpObject__ValueVTable, jsFCellRegExpObject__Tidy, jsFCellRegExpObject__Mark, jsFCellRegExpObject__CountChildCells, jsFCellRegExpObject__GetNthField, sii_nil, },
    jsFCellRegExpObject__GetOwnRef,
    jsFCellRegExpObject__GetOwnRefK,
    jsFCellRegExpObject__DefaultValue,
    jsFCellRegExpObject__Construct,
    jsFCellObject__Call, /* Note; Outwardly not callable. But a short hand call is usable in standard implementation. See jsFState_DoCall() */
    jsFCellRegExpObject__ExecProgress,
    jsFCellRegExpObject__InitialPrototype,
    jsFCellRegExpObject__EnumerateExtraPropertyName,
    &jsFCellRegExpObject_gClass,
};

/* forward decl */
static sii_bool jsFCellRegExpProto_Method_exec_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
static sii_bool jsFCellRegExpProto_Method_exec_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
static sii_bool jsFCellRegExpProto_Method_exec_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRegExpProto_Method_exec[] = {
    jsFCellRegExpProto_Method_exec_00,
    jsFCellRegExpProto_Method_exec_01,
    jsFCellRegExpProto_Method_exec_02,
};

static sii_bool
jsFCellRegExpObject_Initialize(jsFCellRegExpObject *self, jsFState *in_js, jsFCellString *in_pattern, jsFCellString *in_flags)
{
    sii_int flags, chars;
    sii_wchar *s;
    sii_bool global;

    self->fRegExp = sii_nil;
    self->fErrorCode = FRegExp_ERR_C00;
    self->fErrorOffset = 0;
    self->fCallProcArray = jsFCellRegExpProto_Method_exec; /* It's standard implementation, not ECMA-262 3rd. */
    global = sii_false;

    if (!jsFCellObject_Initialize(&self->b, in_js)) {
        goto internal_error_exit;
    }
    if (!in_pattern) {
        in_pattern = jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string);
    }
    /* parse flags */
    flags = FRegExp_FLAG_NONE;
    if (in_flags) {
        s = jsFCellString_GetBuffer(in_flags);
        chars = jsFCellString_Length(in_flags);
        while (chars-- > 0) {
            switch (*s++) {
            case 'i':
                if (flags & FRegExp_FLAG_CASELESS) {
                    self->fErrorCode = FRegExp_ERR_C20; /* unknown option bit(s) set */
                    goto syntax_error_exit;
                }
                flags |= FRegExp_FLAG_CASELESS;
                break;
            case 'm':
                if (flags & FRegExp_FLAG_MULTILINE) {
                    self->fErrorCode = FRegExp_ERR_C20; /* unknown option bit(s) set */
                    goto syntax_error_exit;
                }
                flags |= FRegExp_FLAG_MULTILINE;
                break;
            case 'g':
                if (global) {
                    self->fErrorCode = FRegExp_ERR_C20; /* unknown option bit(s) set */
                    goto syntax_error_exit;
                }
                global = sii_true;
                break;
            default:
                self->fErrorCode = FRegExp_ERR_C20; /* unknown option bit(s) set */
                goto syntax_error_exit;
            }
        }
    }
    /* properties of RegExp Instance */
    self->fSourceProperty = jsFValue_ValueOfString(in_pattern);
    jsFCell_LocalMark(&in_pattern->b); /* write barrier */
    self->fLastIndexProperty = jsFValue_ValueOfNumberInteger(0);
    self->fGlobalProperty = jsFValue_ValueOfBoolean(global);
    self->fIgnoreCaseProperty = jsFValue_ValueOfBoolean(flags & FRegExp_FLAG_CASELESS);
    self->fMultilineProperty = jsFValue_ValueOfBoolean(flags & FRegExp_FLAG_MULTILINE);
    /* compile pattern */
    s = jsFCellString_GetBuffer(in_pattern);
    chars = jsFCellString_Length(in_pattern);
    self->fRegExp = FRegExp_New(jsFGlobalState_Bag(jsFState_GlobalState(in_js)), s, chars, flags, &self->fErrorCode, &self->fErrorOffset);
    if (self->fRegExp) {
        SII_ASSERT(self->fErrorCode == FRegExp_ERR_C00);
        return sii_true;
    }
    switch (self->fErrorCode) {
    case FRegExp_ERR_C01: /* \ at end of pattern */
    case FRegExp_ERR_C02: /* \c at end of pattern */
    case FRegExp_ERR_C03: /* unrecognized character follows \ */
    case FRegExp_ERR_C04: /* numbers out of order in {} quantifier */
    case FRegExp_ERR_C05: /* number too big in {} quantifier */
    case FRegExp_ERR_C06: /* missing terminating ] for character class */
    case FRegExp_ERR_C07: /* range out of order in character class */
    case FRegExp_ERR_C08: /* nothing to repeat */
    case FRegExp_ERR_C10: /* unrecognized character after (? */
    case FRegExp_ERR_C11: /* missing ) */
    case FRegExp_ERR_C15: /* unmatched parentheses */
        goto syntax_error_exit;
    case FRegExp_ERR_C09: /* internal error: unexpected repeat */
    case FRegExp_ERR_C12: /* internal error: miscounted caputering parentheses */
    case FRegExp_ERR_C13: /* regular expression is too large */
    case FRegExp_ERR_C14: /* failed to get memory */
    case FRegExp_ERR_C16: /* internal error: code overflow */
    case FRegExp_ERR_C19: /* internal error: overran compiling workspace */
        goto internal_error_exit;
    case FRegExp_ERR_C17: /* hit bracket limit */
    case FRegExp_ERR_C18: /* hit recursion limit */
        goto internal_error_exit;
    case FRegExp_ERR_C20: /* unknown option bit(s) set */
    default:
        SII_ASSERT(sii_false);
        goto internal_error_exit;
    }

syntax_error_exit:
    return sii_true;
internal_error_exit:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}

jsFCellObject *
jsFState_NewCellRegExpObject(jsFState *self, jsFCellString *in_pattern, jsFCellString *in_flags)
{
    jsFCellRegExpObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellRegExpObject_gVTable.b);
    if (!jsFCellRegExpObject_Initialize(o, self, in_pattern, in_flags))
        return sii_nil;
    return &o->b;
}

sii_bool
jsFCellRegExpObject_HandleExecError(jsFCellRegExpObject *self, jsFState *in_js, sii_int in_rc)
{
    switch (in_rc) {
    case FRegExp_ERR_E_UNKNOWN_OPCODE:
    case FRegExp_ERR_E_NOMEMORY:
    case FRegExp_ERR_E_INTERNAL:
        goto internal_error_exit;
    case FRegExp_ERR_E_MATCHLIMIT:
    case FRegExp_ERR_E_RECURSIONLIMIT:
        goto internal_error_exit; /* Ugh!: Is RangeError exception better? */
    default:
        SII_ASSERT(sii_false);
        goto internal_error_exit;
    }
internal_error_exit:
    jsFState_SetLastError(in_js, jsFState_E_FATAL);
    return sii_false;
}


/*                   */
/* jsFCellRegExpFunc */
/*                   */

static jsFValue
jsFOwnPropertyRef__RegExpFuncStaticPropertiesGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFCellRegExpFunc *func;
    jsFCellString *name, *string;
    sii_int n2;

    func = sii_down_cast(jsFCellRegExpFunc *, self->fPropertyOwner);
    name = self->uKey.String;

    if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_input) || name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_abbr_input)) {
        return jsFValue_IsVoid(func->fInput) ? jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string) : func->fInput;
    }
    if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_lastMatch) || name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_abbr_lastMatch)) {
        string = jsFCellString_MakeSubstring(func->fSubject, in_js, func->fDollarN[0 * 2 + 0], func->fDollarN[0 * 2 + 1]);
    } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_lastParen) || name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_abbr_lastParen)) {
        string = jsFCellString_MakeSubstring(func->fSubject, in_js, func->fLastParen[0], func->fLastParen[1]);
    } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_leftContext) || name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_abbr_leftContext)) {
        string = jsFCellString_MakeSubstring(func->fSubject, in_js, 0, func->fDollarN[0 * 2 + 0]);
    } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_rightContext) || name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_abbr_rightContext)) {
        string = jsFCellString_MakeSubstring(func->fSubject, in_js, func->fDollarN[0 * 2 + 1], jsFCellString_Length(func->fSubject));
    } else {
        if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar1)) {
            n2 = 1 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar2)) {
            n2 = 2 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar3)) {
            n2 = 3 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar4)) {
            n2 = 4 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar5)) {
            n2 = 5 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar6)) {
            n2 = 6 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar7)) {
            n2 = 7 * 2;
        } else if (name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar8)) {
            n2 = 8 * 2;
        } else {
            SII_ASSERT(name == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_dollar9));
            n2 = 9 * 2;
        }
        string = jsFCellString_MakeSubstring(func->fSubject, in_js, func->fDollarN[n2], func->fDollarN[n2 + 1]);
    }
    return string ? jsFValue_ValueOfString(string) : jsFValue_ValueOfError();
}

static sii_bool
jsFOwnPropertyRef__RegExpFuncStaticPropertiesPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(self->uKey.String == jsFState_StockIdent(in_js, SII_VCID_JSID_input) ||
               self->uKey.String == jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_abbr_input));

    /* Ugh!: Need ToString(in_value), but it's very difficult when in_value is not primitive. */
    sii_down_cast(jsFCellRegExpFunc *, self->fPropertyOwner)->fInput = in_value;
    jsFValue_LocalMark(in_value);
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellRegExpFunc_gPropRefVTable = {
    jsFOwnPropertyRef__RegExpFuncStaticPropertiesGet,
    jsFOwnPropertyRef__RegExpFuncStaticPropertiesPut,
    jsFOwnPropertyRef__DeleteNone,
};

#define jsFCellRegExpFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellRegExpFunc__Tidy jsFCellFunctionProgressive__Tidy

static void
jsFCellRegExpFunc__Mark(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellRegExpFunc *self;

    if (jsFCell_GetMarkFlag(self_))
        return;
    jsFCellFunctionProgressive__Mark(self_, in_gs);

    self = sii_down_cast(jsFCellRegExpFunc *, self_);
    jsFValue_Mark(self->fInput, in_gs);
    jsFCellObject__Mark(&self->fSubject->b, in_gs);
}

static sii_int
jsFCellRegExpFunc__CountChildCells(jsFCell *self)
{
    return jsFCellFunctionProgressive__CountChildCells(self) + 2;
}

static jsFCell **
jsFCellRegExpFunc__GetNthField(jsFCell *self, sii_int in_n)
{
    sii_int ncells;
    jsFCellRegExpFunc *o;

    if (in_n < (ncells = jsFCellFunctionProgressive__CountChildCells(self)))
        return jsFCellFunctionProgressive__GetNthField(self, in_n);
    in_n -= ncells;
    o = sii_down_cast(jsFCellRegExpFunc *, self);
    if (in_n == 0)
        return jsFValue_PGetCellField(&o->fInput);
    else
        return sii_reint_cast(jsFCell **, &o->fSubject);
}

/* Ugh!: RegExp.multiline is not implemented. It's very difficult since sii/regexp cannot accept multiline flag in exec-time. */
SII_PRIVATE SII_ROM sii_int jsFCellRegExpFunc_gStaticProperties[][2] = {
    {SII_VCID_JSID_input,                    jsFProperty_FLAG_DONTDELETE                                                        },
    {SII_VCID_JSID_regexp_abbr_input,        jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM                            },
    {SII_VCID_JSID_lastMatch,                jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_abbr_lastMatch,    jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_lastParen,                jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_abbr_lastParen,    jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_leftContext,              jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_abbr_leftContext,  jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_rightContext,             jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_abbr_rightContext, jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar1,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar2,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar3,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar4,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar5,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar6,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar7,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar8,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY},
    {SII_VCID_JSID_regexp_dollar9,           jsFProperty_FLAG_DONTDELETE |                             jsFProperty_FLAG_READONLY}
};

static jsFPropertyRef_EError
jsFCellRegExpFunc__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    sii_int i;

    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    for (i = 0; i < SII_ARRAYSIZE(jsFCellRegExpFunc_gStaticProperties); i++) {
        if (in_propname == jsFState_StockIdent(in_js, jsFCellRegExpFunc_gStaticProperties[i][0])) {
            out_ownpropref->fPropertyOwner = self;
            out_ownpropref->uKey.String = in_propname;
            out_ownpropref->fPropertyFlag = jsFCellRegExpFunc_gStaticProperties[i][1];
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            out_ownpropref->v = &jsFCellRegExpFunc_gPropRefVTable;
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFPropertyRef_E_NOTFOUND;
}

static jsFPropertyRef_EError
jsFCellRegExpFunc__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (jsFValue_IsString(in_propname)) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname) {
                return jsFPropertyRef_E_FATAL;
            }
        }
        if (jsFCellRegExpFunc__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFCellFunctionProgressive__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellRegExpFunc__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    if (jsFCellRegExpFunc__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
        return jsFPropertyRef_E_FOUND;
    }
    return jsFCellFunctionProgressive__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
}

#define jsFCellRegExpFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellRegExpFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellRegExpFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellRegExpFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellRegExpFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellRegExpFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellRegExpFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fRegExpProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fRegExpProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellRegExpFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellRegExpFunc_gVTable = {
    { { jsFCellRegExpFunc__ValueVTable, jsFCellRegExpFunc__Tidy, jsFCellRegExpFunc__Mark, jsFCellRegExpFunc__CountChildCells, jsFCellRegExpFunc__GetNthField, sii_nil, },
        jsFCellRegExpFunc__GetOwnRef,
        jsFCellRegExpFunc__GetOwnRefK,
        jsFCellRegExpFunc__DefaultValue,
        jsFCellRegExpFunc__Construct,
        jsFCellRegExpFunc__Call,
        jsFCellRegExpFunc__ExecProgress,
        jsFCellRegExpFunc__InitialPrototype,
        jsFCellRegExpFunc__EnumerateExtraPropertyName,
        &jsFCellRegExpFunc_gClass, },
    jsFCellRegExpFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellRegExpFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoJumpRel(in_js, 4);
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsObject(v) && !jsFCellObject_BelongsToRegExpClass(jsFValue_GetObject(v))) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    if (in_nargs == 1) {
        return jsFState_DoJumpRel(in_js, 4);
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellRegExpFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    if (in_nargs == 1) {
        return jsFState_DoJumpRel(in_js, 3);
    }
    return sii_true;
}

static sii_bool
jsFCellRegExpFunc_ConstructImpl_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs >= 2);
    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellRegExpFunc_ConstructImpl_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    SII_ASSERT(in_nargs >= 2);
    jsFState_SetArgument(in_js, 1, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellRegExpFunc_ConstructImpl_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;
    jsFCellString *pattern, *flags;
    jsFCellRegExpObject *regexp;
    sii_char *t, buf[3];
    sii_int flags_len;

    pattern = sii_nil;
    flags = sii_nil;
    if (in_nargs >= 1) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_BelongsToRegExpClass(v)) {
            if (in_nargs >= 2) {
                if (!jsFValue_IsUndefined(jsFState_GetArgument(in_js, 1))) {
                    obj = jsFState_NewCellTypeErrorObject(in_js);
                    if (obj) {
                        jsFState_PushObject(in_js,obj);
                    }
                    return sii_false;
                }
            }
            regexp = jsFValue_GetRegExpObject(v);
            SII_ASSERT(jsFValue_IsString(regexp->fSourceProperty));
            pattern = jsFValue_GetString(regexp->fSourceProperty);
            t = buf;
            SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
            if (jsFValue_IsBooleanTrue(regexp->fGlobalProperty)) {
                *t++ = 'g';
            }
            SII_ASSERT(jsFValue_IsBoolean(regexp->fIgnoreCaseProperty));
            if (jsFValue_IsBooleanTrue(regexp->fIgnoreCaseProperty)) {
                *t++ = 'i';
            }
            SII_ASSERT(jsFValue_IsBoolean(regexp->fMultilineProperty));
            if (jsFValue_IsBooleanTrue(regexp->fMultilineProperty)) {
                *t++ = 'm';
            }
            flags_len = t - buf;
            if (flags_len == 0) {
                /* do nothing */
            } else if (flags_len == 1) {
                SII_ASSERT(buf[0] < jsFGlobalStock_MAX_ONE_CHAR_STRING);
                flags = jsFState_StockOneCharString(in_js, buf[0]);
            } else {
                flags = jsFState_NewCellStringSSA(in_js, buf, flags_len);
                if (!flags) {
                    return sii_false;
                }
            }
        } else {
            SII_ASSERT(jsFValue_IsPrimitive(v));
            if (!jsFValue_IsUndefined(v)) {
                if (!jsFValue_IsString(v)) {
                    v = jsFValue_PrimitiveToString(v, in_js);
                    if (jsFValue_Failed(v))
                        return sii_false;
                }
                pattern = jsFValue_GetString(v);
            }
            if (in_nargs >= 2) {
                v = jsFState_GetArgument(in_js, 1);
                if (!jsFValue_IsUndefined(v)) {
                    if (!jsFValue_IsString(v)) {
                        v = jsFValue_PrimitiveToString(v, in_js);
                        if (jsFValue_Failed(v))
                            return sii_false;
                    }
                    flags = jsFValue_GetString(v);
                }
            }
        }
    }
    obj = jsFState_NewCellRegExpObject(in_js, pattern, flags);
    if (!obj) {
        return sii_false;
    }
    if (!sii_down_cast(jsFCellRegExpObject *, obj)->fRegExp) {
        obj = jsFState_NewCellSyntaxErrorObject(in_js);
        if (obj) {
            jsFState_PushObject(in_js, obj);
        }
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRegExpFunc_ConstructImpl[] = {
    jsFCellRegExpFunc_ConstructImpl_00,
    jsFCellRegExpFunc_ConstructImpl_01,
    jsFCellRegExpFunc_ConstructImpl_02,
    jsFCellRegExpFunc_ConstructImpl_03,
    jsFCellRegExpFunc_ConstructImpl_04,
};


#define jsFCellRegExpFunc_CallImpl_00 jsFCellRegExpFunc_ConstructImpl_00
#define jsFCellRegExpFunc_CallImpl_01 jsFCellRegExpFunc_ConstructImpl_01
#define jsFCellRegExpFunc_CallImpl_02 jsFCellRegExpFunc_ConstructImpl_02
#define jsFCellRegExpFunc_CallImpl_03 jsFCellRegExpFunc_ConstructImpl_03

static sii_bool
jsFCellRegExpFunc_CallImpl_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;
    jsFCellString *pattern, *flags;

    pattern = sii_nil;
    flags = sii_nil;
    if (in_nargs >= 1) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_BelongsToRegExpClass(v)) {
            if (in_nargs >= 2) {
                if (!jsFValue_IsUndefined(jsFState_GetArgument(in_js, 1))) {
                    obj = jsFState_NewCellTypeErrorObject(in_js);
                    if (obj) {
                        jsFState_PushObject(in_js,obj);
                    }
                    return sii_false;
                }
            }
            return jsFState_DoReturn(in_js, v);
        } else {
            SII_ASSERT(jsFValue_IsPrimitive(v));
            if (!jsFValue_IsUndefined(v)) {
                if (!jsFValue_IsString(v)) {
                    v = jsFValue_PrimitiveToString(v, in_js);
                    if (jsFValue_Failed(v))
                        return sii_false;
                }
                pattern = jsFValue_GetString(v);
            }
            if (in_nargs >= 2) {
                v = jsFState_GetArgument(in_js, 1);
                if (!jsFValue_IsUndefined(v)) {
                    if (!jsFValue_IsString(v)) {
                        v = jsFValue_PrimitiveToString(v, in_js);
                        if (jsFValue_Failed(v))
                            return sii_false;
                    }
                }
                flags = jsFValue_GetString(v);
            }
        }
    }
    obj = jsFState_NewCellRegExpObject(in_js, pattern, flags);
    if (!obj) {
        return sii_false;
    }
    if (!sii_down_cast(jsFCellRegExpObject *, obj)->fRegExp) {
        obj = jsFState_NewCellSyntaxErrorObject(in_js);
        if (obj) {
            jsFState_PushObject(in_js,obj);
        }
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRegExpFunc_CallImpl[] = {
    jsFCellRegExpFunc_CallImpl_00,
    jsFCellRegExpFunc_CallImpl_01,
    jsFCellRegExpFunc_CallImpl_02,
    jsFCellRegExpFunc_CallImpl_03,
    jsFCellRegExpFunc_CallImpl_04,
};

static sii_bool
jsFCellRegExpFunc_Initialize(jsFCellRegExpFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellRegExpFunc_CallImpl, jsFCellRegExpFunc_ConstructImpl, SII_VCID_JSID_RegExp, 2)) {
        return sii_false;
    }
    self->fInput = jsFValue_ValueOfVoid();
    self->fSubject = jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string);
    self->fLastParen[0] = 0;
    self->fLastParen[1] = 0;
    sii_memset(self->fDollarN, 0, sii_sizeof(self->fDollarN));
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRegExpFunc(jsFState *self)
{
    jsFCellRegExpFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellRegExpFunc_gVTable.b.b);
    if (!jsFCellRegExpFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellRegExpFunc_PrepareStdProps(jsFCellObject *self_, jsFState *in_js)
{
    return sii_true;
}

sii_bool
jsFCellRegExpFunc_UpdateStaticVariables(jsFState *in_js, jsFCellRegExpObject *in_regexp, jsFCellString *in_subject)
{
    jsFCellRegExpFunc *self;
    sii_int head, tail, max_offsets, i;

    self = sii_down_cast(jsFCellRegExpFunc *, jsFState_HostStock(in_js)->fRegExpFunc);

    jsFCell_LocalMark(&in_subject->b); /* for local gc safe */
    self->fInput = jsFValue_ValueOfString(in_subject);
    self->fSubject = in_subject;

    max_offsets = FRegExp_MaxOffsets(in_regexp->fRegExp);

    if (max_offsets > 1 && FRegExp_MatchedOffset(in_regexp->fRegExp, max_offsets - 1, &head, &tail)) {
        self->fLastParen[0] = head;
        self->fLastParen[1] = tail;
    } else {
        self->fLastParen[0] = 0;
        self->fLastParen[1] = 0;
    }

    sii_memset(self->fDollarN, 0, sii_sizeof(self->fDollarN));
    max_offsets = SII_MIN(max_offsets, jsFCellRegExpFunc_DOLLARS);
    for (i = 0; i < max_offsets; i++) {
        if (FRegExp_MatchedOffset(in_regexp->fRegExp, i, &head, &tail)) {
            self->fDollarN[i * 2 + 0] = head;
            self->fDollarN[i * 2 + 1] = tail;
        }
    }
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFCellRegExpObject_InertizeRegExp(jsFCellRegExpObject *self)
{
    jsFCellRegExpObject_InertizeRegExp_(self);
}

#endif


/*                    */
/* jsFCellRegExpProto */
/*                    */

#define jsFCellRegExpProto__ValueVTable jsFCellRegExpObject__ValueVTable

#define jsFCellRegExpProto__Tidy jsFCellRegExpObject__Tidy

#define jsFCellRegExpProto__Mark jsFCellRegExpObject__Mark

#define jsFCellRegExpProto__CountChildCells jsFCellRegExpObject__CountChildCells

#define jsFCellRegExpProto__GetNthField jsFCellRegExpObject__GetNthField

#define jsFCellRegExpProto__GetOwnRef jsFCellRegExpObject__GetOwnRef

#define jsFCellRegExpProto__GetOwnRefK jsFCellRegExpObject__GetOwnRefK

#define jsFCellRegExpProto__DefaultValue jsFCellRegExpObject__DefaultValue

#define jsFCellRegExpProto__Construct jsFCellRegExpObject__Construct

#define jsFCellRegExpProto__ExecProgress jsFCellRegExpObject__ExecProgress

static jsFCellObject *
jsFCellRegExpProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellRegExpProto__EnumerateExtraPropertyName jsFCellRegExpObject__EnumerateExtraPropertyName

#define jsFCellRegExpProto_gClass jsFCellRegExpObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellRegExpProto_gVTable = {
    { jsFCellRegExpProto__ValueVTable, jsFCellRegExpProto__Tidy, jsFCellRegExpProto__Mark, jsFCellRegExpProto__CountChildCells, jsFCellRegExpProto__GetNthField, sii_nil, },
    jsFCellRegExpProto__GetOwnRef,
    jsFCellRegExpProto__GetOwnRefK,
    jsFCellRegExpProto__DefaultValue,
    jsFCellRegExpProto__Construct,
    jsFCellObject__Call, /* Note; Outwardly not callable. But a short hand call is usable in standard implementation. See jsFState_DoCall() */
    jsFCellRegExpProto__ExecProgress,
    jsFCellRegExpProto__InitialPrototype,
    jsFCellRegExpProto__EnumerateExtraPropertyName,
    &jsFCellRegExpProto_gClass,
};

static sii_bool
jsFCellRegExpProto_Initialize(jsFCellRegExpProto *self, jsFState *in_js)
{
    if (!jsFCellRegExpObject_Initialize(&self->b, in_js, sii_nil, sii_nil)) /* Ugh!: should be same as 'new RegExp()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRegExpProto(jsFState *self)
{
    jsFCellRegExpProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellRegExpProto_gVTable.b);
    if (!jsFCellRegExpProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

#define jsFCellRegExpProto_Method_compile_00 jsFCellRegExpFunc_ConstructImpl_00
#define jsFCellRegExpProto_Method_compile_01 jsFCellRegExpFunc_ConstructImpl_01
#define jsFCellRegExpProto_Method_compile_02 jsFCellRegExpFunc_ConstructImpl_02
#define jsFCellRegExpProto_Method_compile_03 jsFCellRegExpFunc_ConstructImpl_03

static sii_bool
jsFCellRegExpProto_Method_compile_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* It's Mozilla JavaScript's extention, not ECMA-262 3rd. */
    /* Note; The following implementation does not consider efficiency against the original intention of this method. */
    /* Note; There is considerably a common part with jsFCellRegExpFunc_ConstructImpl_04, but does not gather it up intentionally because the specifications are vague. */

    jsFCellObject *obj;
    jsFValue v;
    jsFCellString *pattern, *flags;
    jsFCellRegExpObject *arg_regexp, *this_regexp, *temp_regexp;
    sii_char *t, buf[3];
    sii_int flags_len;

    v = *in_this;
    if (!jsFValue_BelongsToRegExpClass(v)) {
        obj = jsFState_NewCellTypeErrorObject(in_js);
        if (!obj) {
            return sii_false;
        }
        jsFState_PushObject(in_js, obj);
        return sii_false;
    }

    pattern = sii_nil;
    flags = sii_nil;
    if (in_nargs >= 1) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_BelongsToRegExpClass(v)) {
            if (in_nargs >= 2) {
                if (!jsFValue_IsUndefined(jsFState_GetArgument(in_js, 1))) {
                    obj = jsFState_NewCellTypeErrorObject(in_js);
                    if (obj) {
                        jsFState_PushObject(in_js,obj);
                    }
                    return sii_false;
                }
            }
            arg_regexp = jsFValue_GetRegExpObject(v);
            SII_ASSERT(jsFValue_IsString(arg_regexp->fSourceProperty));
            pattern = jsFValue_GetString(arg_regexp->fSourceProperty);
            t = buf;
            SII_ASSERT(jsFValue_IsBoolean(arg_regexp->fGlobalProperty));
            if (jsFValue_IsBooleanTrue(arg_regexp->fGlobalProperty)) {
                *t++ = 'g';
            }
            SII_ASSERT(jsFValue_IsBoolean(arg_regexp->fIgnoreCaseProperty));
            if (jsFValue_IsBooleanTrue(arg_regexp->fIgnoreCaseProperty)) {
                *t++ = 'i';
            }
            SII_ASSERT(jsFValue_IsBoolean(arg_regexp->fMultilineProperty));
            if (jsFValue_IsBooleanTrue(arg_regexp->fMultilineProperty)) {
                *t++ = 'm';
            }
            flags_len = t - buf;
            if (flags_len == 0) {
                /* do nothing */
            } else if (flags_len == 1) {
                SII_ASSERT(buf[0] < jsFGlobalStock_MAX_ONE_CHAR_STRING);
                flags = jsFState_StockOneCharString(in_js, buf[0]);
            } else {
                flags = jsFState_NewCellStringSSA(in_js, buf, flags_len);
                if (!flags) {
                    return sii_false;
                }
            }
        } else {
            SII_ASSERT(jsFValue_IsPrimitive(v));
            if (!jsFValue_IsUndefined(v)) {
                if (!jsFValue_IsString(v)) {
                    v = jsFValue_PrimitiveToString(v, in_js);
                    if (jsFValue_Failed(v))
                        return sii_false;
                }
                pattern = jsFValue_GetString(v);
            }
            if (in_nargs >= 2) {
                v = jsFState_GetArgument(in_js, 1);
                if (!jsFValue_IsUndefined(v)) {
                    if (!jsFValue_IsString(v)) {
                        v = jsFValue_PrimitiveToString(v, in_js);
                        if (jsFValue_Failed(v))
                            return sii_false;
                    }
                    flags = jsFValue_GetString(v);
                }
            }
        }
    }
    obj = jsFState_NewCellRegExpObject(in_js, pattern, flags);
    if (!obj) {
        return sii_false;
    }
    if (!sii_down_cast(jsFCellRegExpObject *, obj)->fRegExp) {
        obj = jsFState_NewCellSyntaxErrorObject(in_js);
        if (obj) {
            jsFState_PushObject(in_js, obj);
        }
        return sii_false;
    }

    /* Replace the contents of in_this with the contents of temporary RegExp object. */
    /* Note that temporary RegExp object will be deleted in GC. */
    this_regexp = jsFValue_GetRegExpObject(*in_this);
    temp_regexp = sii_down_cast(jsFCellRegExpObject *, obj);
    FRegExp_Delete(this_regexp->fRegExp);
    this_regexp->fRegExp = temp_regexp->fRegExp;
    temp_regexp->fRegExp = sii_nil; /* Because transferred proprietary. */
    this_regexp->fLastIndexProperty = jsFValue_ValueOfNumberInteger(0); /* This is initialized, not maintained. */
    this_regexp->fSourceProperty = temp_regexp->fSourceProperty;
    this_regexp->fGlobalProperty = temp_regexp->fGlobalProperty;
    this_regexp->fIgnoreCaseProperty = temp_regexp->fIgnoreCaseProperty;
    this_regexp->fMultilineProperty = temp_regexp->fMultilineProperty;
    this_regexp->fErrorCode = temp_regexp->fErrorCode;
    this_regexp->fErrorOffset = temp_regexp->fErrorOffset;
    this_regexp->fCallProcArray = temp_regexp->fCallProcArray; /* Maybe this is redundant. */

    return jsFState_DoReturn(in_js, *in_this);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRegExpProto_Method_compile[] = {
    jsFCellRegExpProto_Method_compile_00,
    jsFCellRegExpProto_Method_compile_01,
    jsFCellRegExpProto_Method_compile_02,
    jsFCellRegExpProto_Method_compile_03,
    jsFCellRegExpProto_Method_compile_04,
};

static sii_bool
jsFCellRegExpProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.10.6.4 RegExp.prototype.toString ( ) */

    jsFValue v;
    jsFCellRegExpObject *regexp;
    jsFCellString *source, *s;
    jsFCellObject *error;
    sii_int len;

    v = *in_this;
    if (!jsFValue_BelongsToRegExpClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js);
        if (!error) {
            return sii_false;
        }
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    regexp = jsFValue_GetRegExpObject(v);

    SII_ASSERT(jsFValue_IsString(regexp->fSourceProperty));
    source = jsFValue_GetString(regexp->fSourceProperty);
    if (jsFCellString_Length(source) == 0) {
        source = jsFState_StockIdent(in_js, SII_VCID_JSID_regexp_empty_pattern);
    }
    len = jsFCellString_Length(source);
    s = jsFState_NewCellString(in_js, len + 5); /* +5 means "//gim" */
    if (!s) {
        return sii_false;
    }
    SII_VERIFY(jsFCellString_AppendChar(s, in_js, '/'));
    SII_VERIFY(jsFCellString_AppendSS(s, in_js, jsFCellString_GetBuffer(source), len));
    SII_VERIFY(jsFCellString_AppendChar(s, in_js, '/'));
    SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
    if (jsFValue_IsBooleanTrue(regexp->fGlobalProperty)) {
        SII_VERIFY(jsFCellString_AppendChar(s, in_js, 'g'));
    }
    SII_ASSERT(jsFValue_IsBoolean(regexp->fIgnoreCaseProperty));
    if (jsFValue_IsBooleanTrue(regexp->fIgnoreCaseProperty)) {
        SII_VERIFY(jsFCellString_AppendChar(s, in_js, 'i'));
    }
    SII_ASSERT(jsFValue_IsBoolean(regexp->fMultilineProperty));
    if (jsFValue_IsBooleanTrue(regexp->fMultilineProperty)) {
        SII_VERIFY(jsFCellString_AppendChar(s, in_js, 'm'));
    }
    jsFCellString_TrimToLength(s, in_js);
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

static sii_bool
jsFCellRegExpProto_Method_exec_base(jsFState *in_js, jsFValue *in_this, sii_int in_last_index, sii_bool in_test)
{
    /* 15.10.6.2 RegExp.prototype.exec (string) */
    /* 15.10.6.3 RegExp.prototype.test (string) */

    jsFValue v;
    jsFCellRegExpObject *regexp;
    jsFCellObject *array;
    sii_int rc, start_offset, end_offset, array_length, i;
    jsFCellString *subject, *substring;

    SII_ASSERT(jsFValue_BelongsToRegExpClass(*in_this));
    regexp = jsFValue_GetRegExpObject(*in_this);
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    subject = jsFValue_GetString(v);

    /* 15.10.6.2 Step5 */
    SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
    if (jsFValue_IsBooleanFalse(regexp->fGlobalProperty)) {
        in_last_index = 0;
    }
    /* 15.10.6.2 Step7, Step8 and Step9 */
    rc = FRegExp_Exec(regexp->fRegExp, jsFCellString_GetBuffer(subject), jsFCellString_Length(subject), in_last_index, FRegExp_FLAG_NONE);
    if (rc < 0) {
        return jsFCellRegExpObject_HandleExecError(regexp, in_js, rc);
    } else if (rc == FRegExp_ERR_E_NOMATCH) {
        /* 15.10.6.2 Step6 */
        regexp->fLastIndexProperty = jsFValue_ValueOfNumberInteger(0);
        if (in_test) {
            v = jsFValue_ValueOfBooleanFalse();
        } else {
            v = jsFValue_ValueOfNull();
        }
    } else {
        /* RegExp static properties are updated when matched only. In other words, not updated when no-matched. */
        if (!jsFCellRegExpFunc_UpdateStaticVariables(in_js, regexp, subject)) {
            return sii_false;
        }

        /* 15.10.6.2 Step10 */
        SII_VERIFY(FRegExp_MatchedOffset(regexp->fRegExp, 0, &start_offset, &end_offset));
        SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
        if (jsFValue_IsBooleanTrue(regexp->fGlobalProperty)) {
            /* 15.10.6.2 Step11 */
            regexp->fLastIndexProperty = jsFValue_ValueOfNumberInteger(end_offset);
        }
        if (in_test) {
            v = jsFValue_ValueOfBooleanTrue();
        } else {
            /* 15.10.6.2 Step12 */
            array_length = FRegExp_MaxOffsets(regexp->fRegExp);
            /* 15.10.6.2 Step13 */
            array = jsFState_NewCellArrayObject(in_js, sii_reint_cast(sii_word, array_length));
            if (!array) {
                return sii_false;
            }
            if (!jsFCellObject_AddPropertyNumberInt(array, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_index), 0, start_offset)) {
                return sii_false;
            }
            if (!jsFCellObject_AddPropertyString(array, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_input), 0, subject)) {
                return sii_false;
            }
            for (i = 0; i < array_length; i++) {
                if (FRegExp_MatchedOffset(regexp->fRegExp, i, &start_offset, &end_offset)) {
                    substring = jsFCellString_MakeSubstring(subject, in_js, start_offset, end_offset);
                    if (!substring) {
                        return sii_false;
                    }
                    v = jsFValue_ValueOfString(substring);
                } else {
                    v = jsFValue_ValueOfUndefined();
                }
                SII_VERIFY(jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, i), v));
            }
            v = jsFValue_ValueOfObject(array);
        }
    }
    return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsFCellRegExpProto_Method_exec_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj;
    jsFCellRegExpFunc *func;

    v = *in_this;
    if (!jsFValue_BelongsToRegExpClass(v)) {
        obj = jsFState_NewCellTypeErrorObject(in_js);
        if (!obj) {
            return sii_false;
        }
        jsFState_PushObject(in_js, obj);
        return sii_false;
    }

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations. */
        func = sii_down_cast(jsFCellRegExpFunc *, jsFState_HostStock(in_js)->fRegExpFunc);
        v = func->fInput;
        if (jsFValue_IsVoid(v)) {
            obj = jsFState_NewCellSyntaxErrorObject(in_js);
            if (obj) {
                jsFState_PushObject(in_js,obj);
            }
            return sii_false;
        }
    } else {
        v = jsFState_GetArgument(in_js, 0);
    }
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v);  /* this */
        return jsFState_DoCall(in_js, 0);
    }
    if (!jsFValue_IsString(v)) {
        v = jsFValue_PrimitiveToString(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellRegExpProto_Method_exec_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellRegExpObject *regexp;
    jsFValue v;

    regexp = jsFValue_GetRegExpObject(*in_this);
    v = regexp->fLastIndexProperty;
    if (jsFValue_IsObject(v)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, v);  /* this */
        return jsFState_DoCall(in_js, 0);
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellRegExpProto_Method_exec_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_int i;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (jsFValue_IsNumberInteger(v)) {
        i = jsFValue_GetNumberInteger(v);
    } else {
        if (!jsFValue_PrimitiveToInteger(v, in_js, &i)) {
            return sii_false;
        }
    }
    return jsFCellRegExpProto_Method_exec_base(in_js, in_this, i, sii_false);
}

#define jsFCellRegExpProto_Method_test_00 jsFCellRegExpProto_Method_exec_00
#define jsFCellRegExpProto_Method_test_01 jsFCellRegExpProto_Method_exec_01

static sii_bool
jsFCellRegExpProto_Method_test_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_int i;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (jsFValue_IsNumberInteger(v)) {
        i = jsFValue_GetNumberInteger(v);
    } else {
        if (!jsFValue_PrimitiveToInteger(v, in_js, &i)) {
            return sii_false;
        }
    }
    return jsFCellRegExpProto_Method_exec_base(in_js, in_this, i, sii_true);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRegExpProto_Method_test[] = {
    jsFCellRegExpProto_Method_test_00,
    jsFCellRegExpProto_Method_test_01,
    jsFCellRegExpProto_Method_test_02,
};

sii_bool
jsFCellRegExpProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fRegExpFunc, Object);
    SII_JS_TRY_ADD_METHOD(self, in_js, compile, jsFCellRegExpProto_Method_compile, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellRegExpProto_Method_toString, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, exec, jsFCellRegExpProto_Method_exec, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, test, jsFCellRegExpProto_Method_test, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}
