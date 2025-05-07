/*****************************************************************************
 *
 *  otlayout.c - OpenType layout implementation.
 *
 *  Copyright (C) 2002, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otgdef.h"
#include "otgpos.h"
#include "otgsub.h"
#include "otgtypac.h"
#include "otlayout.h"
#include "pvotlayo.h"


/*lint -esym(750, TsTag_BASE, TsTag_JSTF) */
#define TsTag_BASE TsMakeTag('B','A','S','E')
#define TsTag_GDEF TsMakeTag('G','D','E','F')
#define TsTag_GPOS TsMakeTag('G','P','O','S')
#define TsTag_GSUB TsMakeTag('G','S','U','B')
#define TsTag_JSTF TsMakeTag('J','S','T','F')

#ifdef TS_OT_DEBUG
typedef struct TsLangTagTableEntry_
{
    TsChar *name;
    TsTag tag;
}TsLangTableEntry;

#define NUM_LANGS 49uL

static TS_CONST TsLangTableEntry languageTable[NUM_LANGS]=
{
    /* These entries MUST be sorted (by the first field)! */
    { "Arabic",             TsTag_ARA  },
    { "Bengali",            TsTag_BEN  },
    { "Chinese Phonetic",   TsTag_ZHP  },
    { "Chinese Simplified", TsTag_ZHS  },
    { "Chinese Traditional",TsTag_ZHT  },
    { "Danish",             TsTag_DAN  },
    { "Default",            0x00000000 },
    { "Dutch",              TsTag_NLD  },
    { "English",            TsTag_ENG  },
    { "Farsi",              TsTag_FAR  },
    { "Finnish",            TsTag_FIN  },
    { "French",             TsTag_FRA  },
    { "German",             TsTag_DEU  },
    { "Greek",              TsTag_ELL  },
    { "Gujarati",           TsTag_GUJ  },
    { "Hebrew",             TsTag_IWR  },
    { "Hindi",              TsTag_HIN  },
    { "Icelandic",          TsTag_ISL  },
    { "Irish",              TsTag_IRI  },
    { "Italian",            TsTag_ITA  },
    { "Japanese",           TsTag_JAN  },
    { "Kannada",            TsTag_KAN  },
    { "Khmer",              TsTag_KHM  },
    { "Korean",             TsTag_KOR  },
    { "Malayalam Reformed", TsTag_MLR  },
    { "Malayalam",          TsTag_MAL  },
    { "Maltese",            TsTag_MTS  },
    { "Manchu",             TsTag_MCH  },
    { "Marathi",            TsTag_MAR  },
    { "Mongolian",          TsTag_MNG  },
    { "Norwegian",          TsTag_NOR  },
    { "Oriya",              TsTag_ORI  },
    { "Portuguese",         TsTag_PTG  },
    { "Punjabi",            TsTag_PAN  },
    { "Romanian",           TsTag_ROM  },
    { "Russian",            TsTag_RUS  },
    { "Serbian",            TsTag_SRB  },
    { "Sibe",               TsTag_SIB  },
    { "Sindhi",             TsTag_SND  },
    { "Sinhala",            TsTag_SNH  },
    { "Spanish",            TsTag_ESP  },
    { "Swedish",            TsTag_SVE  },
    { "Tamil",              TsTag_TAM  },
    { "Telugu",             TsTag_TEL  },
    { "Thai",               TsTag_THA  },
    { "Todo",               TsTag_TOD  },
    { "Turkish",            TsTag_TRK  },
    { "Urdu",               TsTag_URD  },
    { "Vietnamese",         TsTag_VIT  }
};
#endif /* TS_OT_DEBUG */

struct TsOtLayout_
{
    TsMemMgr *memMgr;
#ifndef OT_MALLOC_TABLE_MODEL
    TsOtFont font;
#endif

    TsOtTable(TsOtGDEFHeader) *gdef;

    TsOtGTYPAccess *gsub;
    TsOtGTYPAccess *gpos;
};

TsOtLayout *
TsOtLayout_new(TsMemMgr *memMgr, TS_CONST TsOtFont *font, TsTag scriptTag, TsTag langSysTag)
{
    TsOtLayout *l;

    TS_SET_MEMSTR(memMgr, "TsOtLayout_new");
    l = TsMemMgr_malloc(memMgr, sizeof(TsOtLayout));
    TS_CLEAR_MEMSTR(memMgr);
    if (l == NULL)
        return(NULL);

    l->memMgr = TsMemMgr_copyHandle(memMgr);

#ifdef TS_OT_DEBUG
    {
        TsChar tstr[5];
        {
            TS_OT_TRACE(("Script: %s ", TsTag_toString(scriptTag, tstr)));
            {
                TsUInt16 i;
                for(i=0; i < NUM_LANGS; i++)
                {
                    if (languageTable[i].tag==langSysTag)
                    {
                        TS_OT_TRACE(("Language: %s\n",languageTable[i].name));
                        break;
                    }
                }
            }
        }
    }
#endif

#ifndef OT_MALLOC_TABLE_MODEL
    l->font = *font;
#endif
    l->gdef = NULL;
    l->gsub = NULL;
    l->gpos = NULL;
    {
        TsOtGDEFTable *t;
        t = TsOtFont_getTable(font, TsTag_GDEF);
        if (t != NULL)
        {
#ifdef OT_MALLOC_TABLE_MODEL
            l->gdef = TsOtGDEFHeader_new(t);
            TsOtFont_releaseTable(font, t);
#else
            l->gdef = t;
#endif
        }
    }
    {
        TsOtGSUBTable *t;
        t = TsOtFont_getTable(font, TsTag_GSUB);
        if (t != NULL)
        {
            TsOtHeader(TsOtGTYPHeader) *head;
            head = TsOtGSUBHeader_new(t, memMgr);
            if (head != NULL)
            {
                l->gsub = TsOtGTYPAccess_new(head, memMgr, scriptTag,
                                             langSysTag, l->gdef);
                if (l->gsub == NULL)
                {
                    TsOtGTYPHeader_delete(head);
#ifndef OT_MALLOC_TABLE_MODEL
                    TsOtFont_releaseTable(font, t);
#endif
                }
            }
#ifndef OT_MALLOC_TABLE_MODEL
            else
#endif
            {
                TsOtFont_releaseTable(font, t);
            }
        }
    }
    {
        TsOtGPOSTable *t;
        t = TsOtFont_getTable(font, TsTag_GPOS);
        if (t != NULL)
        {
            TsOtHeader(TsOtGTYPHeader) *head;
            head = TsOtGPOSHeader_new(t, memMgr);
            if (head != NULL)
            {
                l->gpos = TsOtGTYPAccess_new(head, memMgr, scriptTag,
                                             langSysTag, l->gdef);
                if (l->gpos == NULL)
                {
                    TsOtGTYPHeader_delete(head);
#ifndef OT_MALLOC_TABLE_MODEL
                    TsOtFont_releaseTable(font, t);
#endif
                }
            }
#ifndef OT_MALLOC_TABLE_MODEL
            else
#endif
            {
                TsOtFont_releaseTable(font, t);
            }
        }
    }
    if ((l->gsub == NULL) && (l->gpos == NULL))
    {
        TsOtLayout_delete(l);
        l = NULL;
    }
    return(l);
}


void
TsOtLayout_delete(TsOtLayout *l)
{
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(l);

    memMgr = l->memMgr;

    if (l->gpos != NULL)
    {
        TsOtGTYPAccess_delete(l->gpos TsOtOptArg(&l->font));
    }
    if (l->gsub != NULL)
    {
        TsOtGTYPAccess_delete(l->gsub TsOtOptArg(&l->font));
    }
    if (l->gdef != NULL)
    {
#ifdef OT_MALLOC_TABLE_MODEL
        TsOtGDEFHeader_delete(l->gdef);
#else
        TsOtFont_releaseTable((&l->font), l->gdef);
#endif
    }

    TS_SET_MEMSTR(memMgr, "TsOtLayout_delete");
    TsMemMgr_free(memMgr, l);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}




/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsResult
TsOtLayout_shape(TS_CONST TsOtLayout *l, TsOtWordBlock *word, TsOtScaledFont scaledFont)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(l);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(word);

    if (l->gsub != NULL)
    {
#ifdef TS_OT_DEBUG
        TS_OT_TRACE(("Applying GSUB\n"));
        word->tableType = TS_GSUB;
#endif
        TsOtGTYPAccess_apply(l->gsub, word, scaledFont);
    }
    if (l->gpos != NULL)
    {
#ifdef TS_OT_DEBUG
        TS_OT_TRACE(("Applying GPOS\n"));
        word->tableType = TS_GPOS;
#endif
        TsOtGTYPAccess_apply(l->gpos, word, scaledFont);
    }
    return(TS_OK); /* SUCCESS */
}


TsBool
TsOtLayout_hasGSUB(TS_CONST TsOtLayout *l)
{
    TS_ASSERT(l != NULL);
    if (l == NULL)
        return FALSE;

    return ((l->gsub != NULL) ? TRUE : FALSE);
}


TsBool
TsOtLayout_hasGPOS(TS_CONST TsOtLayout *l)
{
    TS_ASSERT(l != NULL);
    if (l == NULL)
        return FALSE;

    return ((l->gpos != NULL) ? TRUE : FALSE);
}

TsVoid
TsOtLayout_getGSUBScript(TS_CONST TsOtLayout *l, TsTag *scriptTag)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(l);

    if((l->gsub != NULL) &&( scriptTag != NULL ))
        *scriptTag = TsOtGTYPAccess_getScript(l->gsub);
    return;
}
void
TsOtLayout_dump(TsOtLayout *l)
{
#ifdef TS_OT_DUMP
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(l);

    TS_OT_PRINT(("DUMP GDEF\n"));
    if (l->gdef != NULL)
    {
        TS_OT_PRINT(("GDEF ******************************:\n"));
        TsOtGDEFHeader_dump(l->gdef);
    }
    TS_OT_PRINT(("END DUMP GDEF\n"));
    TS_OT_PRINT(("DUMP GSUB\n"));
    if (l->gsub != NULL)
    {
        TsOtGTYPAccess_dump(l->gsub);
    }
    TS_OT_PRINT(("END DUMP GSUB\n"));
    TS_OT_PRINT(("DUMP GPOS\n"));
    if (l->gpos != NULL)
    {
        TsOtGTYPAccess_dump(l->gpos);
    }
    TS_OT_PRINT(("END DUMP GPOS\n"));
#else /* TS_OT_DUMP */
    TS_UNUSED_PARAMETER(l);      /* silence warning */
#endif /* TS_OT_DUMP */
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
