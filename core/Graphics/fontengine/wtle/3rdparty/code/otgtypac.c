/*****************************************************************************
 *
 *  otgtypac.c - OpenType layout Glyph TYPographical table access implementation.
 *
 *  Copyright (C) 2002, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otfeatur.h"
#include "otgtyp.h"
#include "otgtypac.h"
#include "otlkumgr.h"
#include "otscript.h"

struct TsOtGTYPAccess_
{
    TsOtHeader(TsOtGTYPHeader) *gtyp;
    TsOtTable(TsOtGDEFHeader) *gdef;
    TsTag script;
    TsOtTable(TsOtLangSys) *langSys;
    TsOtLookupManager *lookups;
    TsMemMgr *memMgr;
};

static TsResult
TsOtGTYPAccess_assemble(TS_CONST TsOtGTYPAccess *acc);

TsOtGTYPAccess *
TsOtGTYPAccess_new(TsOtHeader(TsOtGTYPHeader) *t, TsMemMgr *memMgr, TsTag scriptTag,
                   TsTag langSysTag, TsOtTable(TsOtGDEFHeader) *g)
{
    TsOtTable(TsOtScript) *script;
    TsOtGTYPAccess *acc;

    if (t == NULL)
        return(NULL);

    TS_SET_MEMSTR(memMgr, "TsOtGTYPAccess_new");
    acc = TsMemMgr_malloc(memMgr, sizeof(TsOtGTYPAccess));
    TS_CLEAR_MEMSTR(memMgr);
    if (acc == NULL)
        return(NULL);

    acc->memMgr = TsMemMgr_copyHandle(memMgr);
    acc->gtyp = t;
    acc->gdef = g;
#ifdef OT_MALLOC_TABLE_MODEL
    script = TsOtGTYPHeader_findScript(acc->gtyp, &scriptTag);
#else
    script = TsOtGTYPHeader_findScript(acc->gtyp->base, &scriptTag);
#endif
    if (script == NULL)
    {
#ifdef TS_OT_DEBUG_VERBOSE
        TsChar tstr[5];

        TS_OT_TRACE(("Script `%s' not defined in font layout tables!\n",
                     TsTag_toString(scriptTag, tstr)));
#endif /* TS_OT_DEBUG_VERBOSE */
#ifdef ALLOW_ANY_SCRIPT_IN_FONT_AS_LAST_RESORT
        script = TsOtGTYPHeader_firstScript(acc->gtyp);
#else
        TS_SET_MEMSTR(memMgr, "TsOtGTYPAccess_new");
        TsMemMgr_free(memMgr, acc);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
        return(NULL);
#endif
    }
#ifdef TS_OT_DEBUG_VERBOSE
    {
        TsChar tstr[5];

        TS_OT_TRACE(("Found script `%s' in font layout tables!\n",
                     TsTag_toString(scriptTag, tstr)));
    }
#endif
    acc->script = scriptTag;
    acc->langSys = TsOtScript_findLangSys(script, langSysTag);
    if (acc->langSys == NULL)
    {
#ifdef TS_OT_DEBUG_VERBOSE
        TsChar tstr[5];

        TS_OT_TRACE(("LangSys `%s' not defined in font layout tables!\n",
                     TsTag_toString(langSysTag, tstr)));
#endif /* TS_OT_DEBUG_VERBOSE */
#ifdef ALLOW_ANY_LANGSYS_IN_FONT_AS_LAST_RESORT
        acc->langSys = TsOtScript_firstLangSys(script);
#else
        TS_SET_MEMSTR(memMgr, "TsOtGTYPAccess_new");
        TsMemMgr_free(memMgr, acc);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
        return(NULL);
#endif
    }
#ifdef TS_OT_DEBUG_VERBOSE
    {
        TsChar tstr[5];

        TS_OT_TRACE(("Found langSys `%s' in font layout tables!\n",
                     TsTag_toString(langSysTag, tstr)));
    }
#endif
    acc->lookups = TsOtLookupManager_new(memMgr);
    if (acc->lookups == NULL)
    {
        TS_SET_MEMSTR(memMgr, "TsOtGTYPAccess_new");
        TsMemMgr_free(memMgr, acc);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
        return(NULL);
    }

    TsOtGTYPAccess_assemble(acc);

    return(acc);
}

static TsResult
TsOtGTYPAccess_applyFeature(TS_CONST TsOtGTYPAccess *acc,
                            TsOtTable(TsOtFeature) *f, TsTag tag)
{
    TsUInt16 i;
    TsUInt16 lc;
    lc = TsOtFeature_lookupCount(f);
    for (i = 0; i < lc; i++)
    {
        TsUInt16 index;
        index = TsOtFeature_lookupListIndex(f, i);
        TsOtLookupManager_insert(acc->lookups, index, tag);
    }
    return(TS_OK);
}

static TsResult
TsOtGTYPAccess_assemble(TS_CONST TsOtGTYPAccess *acc)
{
    TsOtLookupManager_clear(acc->lookups);
    {
        TsUInt16 reqIndex;
        reqIndex = TsOtLangSys_reqFeatureIndex(acc->langSys);
        if (reqIndex != TsOt_noReqFeatureIndex)
        {
            TsOtTable(TsOtFeatureRecord) *fr;
            TsTag tag;
            TsOtTable(TsOtFeature) *f;
            TsOtTable(TsOtFeatureList) *fListBegin;

#ifdef OT_MALLOC_TABLE_MODEL
            fListBegin = TsOtGTYPHeader_getFeatureList(acc->gtyp);
            fr = TsOtGTYPHeader_getFeatureRecord(acc->gtyp, reqIndex);
#else
            fListBegin = TsOtGTYPHeader_getFeatureList(acc->gtyp->base);
            fr = TsOtGTYPHeader_getFeatureRecord(acc->gtyp->base, reqIndex);
#endif
            if (fr == NULL)
                return (TS_ERR);
            (void)TsOtFeatureRecord_tag(fr);
            f = TsOtFeatureRecord_feature(fr TsOtOptArg(fListBegin));

            tag = TsTag_REQD;
            TsOtGTYPAccess_applyFeature(acc, f, tag);
        }
    }
    {
        TsUInt16 i;
        TsUInt16 fc;
        fc = TsOtLangSys_featureCount(acc->langSys);
        for (i = 0; i < fc; i++)
        {
            TsUInt16 index;
            TsOtTable(TsOtFeatureRecord) *fr;
            TsTag tag;
            TsOtTable(TsOtFeature) *f;
            TsOtTable(TsOtFeatureList) *fListBegin;

            index = TsOtLangSys_featureIndex(acc->langSys, i);

#ifdef OT_MALLOC_TABLE_MODEL
            fListBegin = TsOtGTYPHeader_getFeatureList(acc->gtyp);
            fr = TsOtGTYPHeader_getFeatureRecord(acc->gtyp, index);
#else
            fListBegin = TsOtGTYPHeader_getFeatureList(acc->gtyp->base);
            fr = TsOtGTYPHeader_getFeatureRecord(acc->gtyp->base, index);
#endif
            if (fr == NULL) return (TS_ERR);
            tag = TsOtFeatureRecord_tag(fr);
            f = TsOtFeatureRecord_feature(fr TsOtOptArg(fListBegin));

            TsOtGTYPAccess_applyFeature(acc, f, tag);
        }
    }
    return(TS_OK);
}

static TsResult
TsOtGTYPAccess_dispatch(TS_CONST TsOtGTYPAccess *acc, TsTag tag,
                        TsOtTable(TsOtLookup) *lookup,
                        TsOtWordBlockIter *iter,
                        TsOtTable(TsOtLookupList) *lookupList)
{
    TsContextPosition context, nextContext;
    TsOtWordBlockIterState saveState;

    switch (acc->script)
    {
    case TsTag_arab:
    case TsTag_nko:
    case TsTag_mong:
        switch (tag)
        {
        case TsTag_isol:
            if (TsOtWordBlockIter_getContext(iter) != TS_ISOLATED)
                return(TS_OK);
            break;
        case TsTag_init:
            if (TsOtWordBlockIter_getContext(iter) != TS_INITIAL)
                return(TS_OK);
            break;
        case TsTag_medi:
            if (TsOtWordBlockIter_getContext(iter) != TS_MEDIAL)
                return(TS_OK);
            break;
        case TsTag_fina:
            if (TsOtWordBlockIter_getContext(iter) != TS_FINAL)
                return(TS_OK);
            break;
        default:
            break;
        }
        break;
    case TsTag_deva: /* Devanagari      */
    case TsTag_dev2: /* Devanagari v.2  */
    case TsTag_beng: /* Bengali         */
    case TsTag_bng2: /* Bengali v.2     */
    case TsTag_gujr: /* Gujarati        */
    case TsTag_gjr2: /* Gujarati v.2    */
    case TsTag_guru: /* Gurmukhi        */
    case TsTag_gur2: /* Gurmukhi v.2    */
    case TsTag_knda: /* Kannada         */
    case TsTag_knd2: /* Kannada v.2     */
    case TsTag_mlym: /* Malayalam       */
    case TsTag_mlm2: /* Malayalam v.2   */
    case TsTag_orya: /* Oriya           */
    case TsTag_ory2: /* Oriya v.2       */
    case TsTag_sinh: /* Sinhala         */
    case TsTag_taml: /* Tamil           */
    case TsTag_tml2: /* Tamil v.2       */
    case TsTag_telu: /* Telugu          */
    case TsTag_tel2: /* Telugu v.2      */
        context = TsOtWordBlockIter_getContext(iter);
        switch (tag)
        {
            case TsTag_abvs: /* above-base matra conjuncts, reph conjuncts, vowel modifiers, stress & tone marks */
                /* Note: do NOT restrict 'abvs' based on context */
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_akhn: /* akhand ligatures */
                if ((context != TS_INDIC_CONTEXT_C_BASE)
                 && (context != TS_INDIC_CONTEXT_C_PRE ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 3)
                    return(TS_OK);
                break;
            case TsTag_blwf: /* below-base forms of consonants */
                if ((context != TS_INDIC_CONTEXT_C_BELOW       )
                 && (context != TS_INDIC_CONTEXT_C_BELOW_HALANT)
                 && (context != TS_INDIC_CONTEXT_C_VATTU       ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_blws: /* below-base consonant conjuncts, matra conjuncts, vowel modifiers, stress & tone marks */
                /*  Notes on "blws" context requirements seen so far:

                    Must accept:
                        TS_CONTEXT_NONE, TS_INDIC_CONTEXT_C_BASE, TS_INDIC_CONTEXT_C_BELOW,
                        TS_INDIC_CONTEXT_C_BELOW_HALANT, TS_INDIC_CONTEXT_C_PRE,
                        TS_INDIC_CONTEXT_C_VATTU, TS_INDIC_CONTEXT_LM_BELOW,
                        TS_INDIC_CONTEXT_M_BELOW

                    Possibly OK to reject:
                        TS_INDIC_CONTEXT_C_POST TS_INDIC_CONTEXT_C_POST_HALANT
                        TS_INDIC_CONTEXT_C_RAKAR TS_INDIC_CONTEXT_C_REPH
                        TS_INDIC_CONTEXT_LM_ABOVE TS_INDIC_CONTEXT_LM_POST
                        TS_INDIC_CONTEXT_M_ABOVE TS_INDIC_CONTEXT_M_POST
                        TS_INDIC_CONTEXT_M_PRE TS_INDIC_CONTEXT_M_PRE_INIT
                        TS_INDIC_CONTEXT_SM_ABOVE TS_INDIC_CONTEXT_SM_BELOW
                        TS_INDIC_CONTEXT_VM_ABOVE TS_INDIC_CONTEXT_VM_BELOW
                        TS_INDIC_CONTEXT_VM_POST TS_INDIC_CONTEXT_VO

                    Since both the accept list and the reject list are relatively long (and
                    thus involve a lot of comparisons), and since there are some similar
                    contexts in both lists (e.g. *_PRE and *_BELOW), we're going to just do
                    a length check here.
                */
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_half: /* half forms of pre-base consonants */
                if (context != TS_INDIC_CONTEXT_C_PRE)
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                saveState = TsOtWordBlockIter_getState(iter);
                if(TsOtWordBlockIter_next(iter))
                    nextContext = TsOtWordBlockIter_getContext(iter);
                else
                    nextContext = TS_CONTEXT_NONE;
                TsOtWordBlockIter_setState(iter, saveState);
                if (nextContext != TS_INDIC_CONTEXT_C_PRE)
                    return(TS_OK);
                break;
            case TsTag_haln: /* halant form of base consonant */
                if ((context != TS_INDIC_CONTEXT_C_BASE         )
                  && (context != TS_INDIC_CONTEXT_C_PRE          ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_init: /* Initial form */
                /* this can be a single glyph, so don't bother checking TsOtWordBlockIter_length() */
                if (context != TS_INDIC_CONTEXT_M_PRE_INIT)
                    return(TS_OK); /* Note: This only seems to be needed for \u09C7 and \u09C8. */
                break;
            case TsTag_nukt: /* nukta forms */
                if ((context != TS_INDIC_CONTEXT_C_BASE         )
                 && (context != TS_INDIC_CONTEXT_C_PRE          )
                 && (context != TS_INDIC_CONTEXT_VO             ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_pres: /* pre-base consonant conjuncts and matra conjuncts */
                if ((context != TS_INDIC_CONTEXT_C_BASE         )
                 && (context != TS_INDIC_CONTEXT_C_PRE          )
                 && (context != TS_INDIC_CONTEXT_C_VATTU        )
                 && (context != TS_INDIC_CONTEXT_M_PRE          )
                 && (context != TS_INDIC_CONTEXT_M_PRE_INIT     ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_pstf: /* post-base form */
                if ((context != TS_INDIC_CONTEXT_C_POST        )
                 && (context != TS_INDIC_CONTEXT_C_BELOW       )
                 && (context != TS_INDIC_CONTEXT_C_RAKAR       )
                 && (context != TS_INDIC_CONTEXT_C_POST_HALANT ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_psts: /* post-base consonant conjuncts, matra conjuncts, and vowel modifiers */
                /*  Notes on "psts" context requirements seen so far:

                    Probably need to accept all of:
                        TS_INDIC_CONTEXT_C_BASE, TS_INDIC_CONTEXT_C_PRE,
                        TS_INDIC_CONTEXT_C_BELOW, TS_INDIC_CONTEXT_C_VATTU,
                        TS_INDIC_CONTEXT_M_BELOW, TS_INDIC_CONTEXT_M_POST,
                        TS_INDIC_CONTEXT_LM_ABOVE, TS_INDIC_CONTEXT_LM_POST,
                        TS_INDIC_CONTEXT_VM_ABOVE,

                    So, let's just check the length and leave it at that.
                */
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_rphf: /* reph glyph */
                if (context != TS_INDIC_CONTEXT_C_REPH)
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            case TsTag_vatu: /* (vattu) ligatures of consonant + Ra */
                if ((context != TS_INDIC_CONTEXT_C_PRE          )
                 && (context != TS_INDIC_CONTEXT_C_BASE         )
                 && (context != TS_INDIC_CONTEXT_C_VATTU        )
                 && (context != TS_INDIC_CONTEXT_C_BELOW        )
                 && (context != TS_INDIC_CONTEXT_C_POST         )
                 && (context != TS_INDIC_CONTEXT_M_BELOW        ))
                    return(TS_OK);
                if(TsOtWordBlockIter_length(iter) < 2)
                    return(TS_OK);
                break;
            default:
                break;
        }
        break;
    case TsTag_khmr: /* Khmer */
        context = TsOtWordBlockIter_getContext(iter);
        switch (tag)
        {
            case TsTag_cfar: /* Conjunct Form After Ro */
                /* see the following for more info.:
                   http://www.microsoft.com/typography/OTSPEC/features_ae.htm */
                if (context != TS_INDIC_CONTEXT_POST_RO)
                    return(TS_OK);
                break;
            default:
                break;
        }
        break;

    case TsTag_tibt: /* Tibetan */
        /* the default processing is sufficient for Tibetan */
        break;

    default:
        break;
    }
    return(TsOtLookup_apply(lookup, iter,
                            lookupList TsOtOptArg(acc->gtyp->map)));
}

#define DONT_DO_UNISCRIBE_FEATURE_ORDER
#ifndef DONT_DO_UNISCRIBE_FEATURE_ORDER
static TS_CONST TsTag TsOtFO_ARAB[] =
{
    TsTag_ccmp, TsTag_isol, TsTag_fina, TsTag_medi, TsTag_init, TsTag_rlig,
    TsTag_calt, TsTag_liga, TsTag_dlig, TsTag_cswh, TsTag_mset, TsTag_curs,
    TsTag_kern, TsTag_mark, TsTag_mkmk
};

#define TsOtFO_Num_ARAB (sizeof(TsOtFO_ARAB) / sizeof(TsTag))
#endif

TsResult
TsOtGTYPAccess_apply(TS_CONST TsOtGTYPAccess *acc,
                     TsOtWordBlock *word, TsOtScaledFont scaledFont)
{
    TsUInt16 j;
    TsLength numLookups;
    TsOtTable(TsOtLookupList) *lookupList;
    TsOtWordBlockIter iter;

#ifdef TS_OT_DEBUG
    TsUInt16 lookup_type;
    TsChar tstr[5];
    TS_CONST TsChar *subLookupTypeNames[] = { "Single Substitution", "Multiple Substitution", "Alternate Substitution", "Ligature Substitution", "Context Substitution", "Chaining Substitution", "Extension Substitution", "Reverse Substitution" };
    TS_CONST TsChar *posLookupTypeNames[] = { "Single Adjustment Positioning", "Pair Adjustment Positioning", "Cursive Attachment Positioning", "MarkToBase Attachment Positioning", "MarkToLigature Attachment Positioning", "MarkToMark Attachment Positioning", "Context Positioning", "Chained Context Positioning", "Extension Positioning" };
#endif
#ifdef TS_OT_DEBUG_VERBOSE
    /* ********** TRACE CODE ********** */
    {
    TsChar tstr_2[5];

    TS_OT_TRACE(("\n"));

    TS_OT_TRACE(("Using script: %s\n", TsTag_toString(acc->script, tstr_2)));

    TS_OT_TRACE(("WORD: unicode: "));
    for (j = 0; j < TsOtWordBlock_length(word); j++)
    {
        TS_OT_TRACE((" 0x%05x", TsOtWordBlock_getUnicode(word, j)));
    }
    TS_OT_TRACE(("\n"));
    TS_OT_TRACE(("WORD: glyph i: "));
    for (j = 0; j < TsOtWordBlock_length(word); j++)
    {
        TS_OT_TRACE(("   %5d", TsOtWordBlock_getGlyphID(word, j)));
    }
    TS_OT_TRACE(("\n"));
    TS_OT_TRACE(("WORD: context: "));
    for (j = 0; j < TsOtWordBlock_length(word); j++)
    {
        TS_OT_TRACE(("   %5d", TsOtWordBlock_getContext(word, j)));
    }
    TS_OT_TRACE(("\n"));
    }
    /* ********** END TRACE CODE ********** */
#endif

    TsOtWordBlockIter_init(&iter, word, 0, acc->gdef, scaledFont);

#ifdef OT_MALLOC_TABLE_MODEL
    lookupList = TsOtGTYPHeader_getLookupList(acc->gtyp);
#else
    lookupList = TsOtGTYPHeader_getLookupList(acc->gtyp->base);
#endif

#ifndef DONT_DO_UNISCRIBE_FEATURE_ORDER
    {
    TsUInt16 f, numOrder;
    TS_CONST TsTag *fOrder;
    switch (acc->script)
    {
    case TsTag_arab:
        fOrder = TsOtFO_ARAB;
        numOrder = TsOtFO_Num_ARAB;
        break;
    default:
        fOrder = NULL;
        numOrder = 1;
        break;
    }
    for (f = 0; f < numOrder; f++, fOrder++)
    {
#endif

    numLookups = TsOtLookupManager_count(acc->lookups);
    for (j = 0; j < numLookups; j++)
    {
        TsUInt16 lind;
        TsTag tag;
        TsOtTable(TsOtLookup) *lookup;

        lind = TsOtLookupManager_lookup(acc->lookups, j);
        tag = TsOtLookupManager_feature(acc->lookups, j);

#ifndef DONT_DO_UNISCRIBE_FEATURE_ORDER
        if (fOrder && (*fOrder != tag))
        {
            continue;
        }
#endif
        switch (tag)
        {
        case TsTag_aalt:    /* this would be chosen via UI and selection */
        case TsTag_afrc:    /* all of the rest are just "off by default" */
        case TsTag_cpct:
        case TsTag_cswh:
        case TsTag_cv01:
        case TsTag_cv02:
        case TsTag_cv03:
        case TsTag_cv04:
        case TsTag_cv05:
        case TsTag_cv06:
        case TsTag_cv07:
        case TsTag_cv08:
        case TsTag_cv09:
        case TsTag_cv10:
        case TsTag_cv11:
        case TsTag_cv12:
        case TsTag_cv13:
        case TsTag_cv14:
        case TsTag_cv15:
        case TsTag_cv16:
        case TsTag_cv17:
        case TsTag_cv18:
        case TsTag_cv19:
        case TsTag_cv20:
        case TsTag_cv21:
        case TsTag_cv22:
        case TsTag_cv23:
        case TsTag_cv24:
        case TsTag_cv25:
        case TsTag_cv26:
        case TsTag_cv27:
        case TsTag_cv28:
        case TsTag_cv29:
        case TsTag_cv30:
        case TsTag_cv31:
        case TsTag_cv32:
        case TsTag_cv33:
        case TsTag_cv34:
        case TsTag_cv35:
        case TsTag_cv36:
        case TsTag_cv37:
        case TsTag_cv38:
        case TsTag_cv39:
        case TsTag_cv40:
        case TsTag_cv41:
        case TsTag_cv42:
        case TsTag_cv43:
        case TsTag_cv44:
        case TsTag_cv45:
        case TsTag_cv46:
        case TsTag_cv47:
        case TsTag_cv48:
        case TsTag_cv49:
        case TsTag_cv50:
        case TsTag_cv51:
        case TsTag_cv52:
        case TsTag_cv53:
        case TsTag_cv54:
        case TsTag_cv55:
        case TsTag_cv56:
        case TsTag_cv57:
        case TsTag_cv58:
        case TsTag_cv59:
        case TsTag_cv60:
        case TsTag_cv61:
        case TsTag_cv62:
        case TsTag_cv63:
        case TsTag_cv64:
        case TsTag_cv65:
        case TsTag_cv66:
        case TsTag_cv67:
        case TsTag_cv68:
        case TsTag_cv69:
        case TsTag_cv70:
        case TsTag_cv71:
        case TsTag_cv72:
        case TsTag_cv73:
        case TsTag_cv74:
        case TsTag_cv75:
        case TsTag_cv76:
        case TsTag_cv77:
        case TsTag_cv78:
        case TsTag_cv79:
        case TsTag_cv80:
        case TsTag_cv81:
        case TsTag_cv82:
        case TsTag_cv83:
        case TsTag_cv84:
        case TsTag_cv85:
        case TsTag_cv86:
        case TsTag_cv87:
        case TsTag_cv88:
        case TsTag_cv89:
        case TsTag_cv90:
        case TsTag_cv91:
        case TsTag_cv92:
        case TsTag_cv93:
        case TsTag_cv94:
        case TsTag_cv95:
        case TsTag_cv96:
        case TsTag_cv97:
        case TsTag_cv98:
        case TsTag_cv99:
        case TsTag_c2pc:
        case TsTag_c2sc:
        case TsTag_case:    /* case sensitive forms */
        case TsTag_dnom:
        case TsTag_dlig:
        case TsTag_expt:
        case TsTag_falt:
        case TsTag_frac:
        case TsTag_fwid:
        case TsTag_halt:
        case TsTag_hist:
        case TsTag_hkna:
        case TsTag_hlig:
        case TsTag_hngl:
        case TsTag_hojo:
        case TsTag_hwid:
        case TsTag_ital:
        case TsTag_jalt:
        case TsTag_jp78:
        case TsTag_jp83:
        case TsTag_jp90:
        case TsTag_jp04:
        case TsTag_lfbd:
        case TsTag_lnum:
        case TsTag_ltra:
        case TsTag_ltrm:
        case TsTag_mgrk:
        case TsTag_nalt:
        case TsTag_numr:
        case TsTag_nlck:
        case TsTag_onum:    /* old-style numerals */
        case TsTag_opbd:
        case TsTag_ordn:
        case TsTag_ornm:    /* ornaments */
        case TsTag_palt:
        case TsTag_pcap:
        case TsTag_pnum:
        case TsTag_pkna:
        case TsTag_pwid:
        case TsTag_qwid:
        case TsTag_rand:
        case TsTag_rtbd:
        case TsTag_rtla:
        case TsTag_rtlm:
        case TsTag_ruby:
        case TsTag_salt:    /* stylistic alternatives */
        case TsTag_sinf:
        case TsTag_smcp:
        case TsTag_smpl:
        case TsTag_ss01:
        case TsTag_ss02:
        case TsTag_ss03:
        case TsTag_ss04:
        case TsTag_ss05:
        case TsTag_ss06:
        case TsTag_ss07:
        case TsTag_ss08:
        case TsTag_ss09:
        case TsTag_ss10:
        case TsTag_ss11:
        case TsTag_ss12:
        case TsTag_ss13:
        case TsTag_ss14:
        case TsTag_ss15:
        case TsTag_ss16:
        case TsTag_ss17:
        case TsTag_ss18:
        case TsTag_ss19:
        case TsTag_ss20:
        case TsTag_subs:
        case TsTag_sups:
        case TsTag_swsh:    /* swash */
        case TsTag_titl:
        case TsTag_tnam:
        case TsTag_tnum:
        case TsTag_trad:
        case TsTag_twid:
        case TsTag_unic:
        case TsTag_valt:
        case TsTag_vert:    /* vertical writing substiutions */
        case TsTag_vhal:
        case TsTag_vkna:
        case TsTag_vkrn:
        case TsTag_vpal:
        case TsTag_vrt2:    /* more vertical writing substitutions */
        case TsTag_zero:
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TsChar tstr[5];
                TS_OT_TRACE(("NOT applying %s -- off by default\n", TsTag_toString(tag, tstr)));
#endif /* TS_OT_DEBUG_VERBOSE */
            }
            continue;
        default:
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TsChar tstr[5];
                TS_OT_TRACE(("applying %s\n", TsTag_toString(tag, tstr)));
#endif /* TS_OT_DEBUG_VERBOSE */
            }
            break;
        }

        lookup = TsOtLookupList_get(lookupList, lind);
        if (lookup == NULL) return(TS_ERR);

        TsOtWordBlockIter_reset(&iter);
        TsOtWordBlockIter_setFlags(&iter, TsOtLookup_flags(lookup));

#ifdef TS_OT_DEBUG

        lookup_type = TsOtLookup_type(lookup);
        if( word->tableType == 1 )
        {
            if(lookup_type == 7)
            {
                TS_OT_TRACE(("Lookup %d (Feature: %s) (%s) ", lind, TsTag_toString(tag, tstr), subLookupTypeNames[lookup_type-1]));
            }
            else if (lookup_type > 0 && lookup_type < 9)
            {
                TS_OT_TRACE(("Lookup %d (Feature: %s) (%s) entry\n", lind, TsTag_toString(tag, tstr), subLookupTypeNames[lookup_type-1]));
            }
        }
        else if ( word->tableType == 2)
        {
            if(lookup_type == 9)
            {
                TS_OT_TRACE(("Lookup %d (Feature: %s) (%s) ", lind, TsTag_toString(tag, tstr), posLookupTypeNames[lookup_type-1]));
            }
            else if (lookup_type > 0 && lookup_type < 9)
            {
                TS_OT_TRACE(("Lookup %d (Feature: %s) (%s) entry\n", lind, TsTag_toString(tag, tstr), posLookupTypeNames[lookup_type-1]));
            }
        }

#endif
        while (TsOtWordBlockIter_next(&iter))
        {
            TsOtGTYPAccess_dispatch(acc, tag, lookup, &iter, lookupList);
        }

#ifdef TS_OT_DEBUG
        if(word->tableType == 1 && lookup_type > 0 && lookup_type < 9)
        {
            TS_OT_TRACE(("Lookup %d exit\n",lind));
        }
        else if(word->tableType == 2 && lookup_type > 0 && lookup_type < 10)
        {
            TS_OT_TRACE(("Lookup %d exit\n",lind));
        }
#endif

    }
#ifndef DONT_DO_UNISCRIBE_FEATURE_ORDER
    }
    }
#endif
    return(TS_OK);
}

void
TsOtGTYPAccess_delete(TsOtGTYPAccess *acc TsOtOptArg(TS_CONST TsOtFont *font))
{
    TsMemMgr *memMgr;
#ifndef OT_MALLOC_TABLE_MODEL
    TsOtFont_releaseTable(font, acc->gtyp->base);
#endif

    memMgr = acc->memMgr;
    TsOtGTYPHeader_delete(acc->gtyp);
    TsOtLookupManager_delete(acc->lookups);
    TS_SET_MEMSTR(memMgr, "TsOtGTYPAccess_delete");
    TsMemMgr_free(memMgr, acc);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}

TsTag 
TsOtGTYPAccess_getScript(TS_CONST TsOtGTYPAccess *acc)
{
    return acc->script;
}

#ifdef TS_OT_DUMP

void
TsOtGTYPAccess_dump(TsOtGTYPAccess *acc)
{
    TS_OT_PRINT(("GTYP ******************************:\n"));
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtGTYPHeader_dump(acc->gtyp);
#else
    TsOtGTYPHeader_dump(acc->gtyp->base, acc->gtyp->map);
#endif
}

#endif /* TS_OT_DUMP */
