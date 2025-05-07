/****************************************************************************
 *  fs_cfe.c                                                                *
 *                                                                          *
 * Copyright (C) 2013-2014 Monotype Imaging Inc. All rights reserved.            *
 *                                                                          *
 * Confidential information of Monotype Imaging Inc.                        *
 *                                                                          *
 ****************************************************************************/
#include "string.h"

#include "fs_cfe.h"

#define INTERNAL_TYPE_UNKNOWN 0
#define INTERNAL_TYPE_CFR_XML 2

extern CfeErrCode CFE_read_xml(FS_STATE *pState, char *path, void *memptr, FS_ULONG memsize, CFE **ppCfe);
extern CfeErrCode CFE_get_metricsCFC(CFE *pCfe, CFC *pCfc);

/* 16807 is a popular multiplier in linear congurential
 * random number generators. (eg: Parker-Miller MINSTD).
 *
 * 16807 is the smallest number such that
 * power(16807,N) fully covers the range 0..2^31 - 1
 *
 * in this application it's also a 16*16=>32 multiply
 * which almost all modern chips can do quite quickly
 */
#define CMAP_CACHE_SLOT(cfe, id) (FS_USHORT)((16807 * (id)) & (cfe)->cmap_cache_mod)

static CfeErrCode set_language_ids(CFE *pCfe)
{
    CDef *pCDef;
    CDef *pLookBackCDef;
    CDef *pPrevCDef;
    FS_USHORT lastID;
    FS_USHORT id = 0;

    if (pCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* can't process more than 0xFFFF fonts */
    if (pCfe->iCfcCount >= 0xFFFF)
        return CFE_INVALID_PARAMETER_ERROR;

    /* run through the list and assign an ID to each language */
    for (pPrevCDef = NULL, pCDef = pCfe->pCDefList; pCDef != NULL; pPrevCDef = pCDef, pCDef = pCDef->next)
    {
        /* if no language, no need for language ID - continue */
        if (!pCDef->szLanguage[0])
            continue;

        /* at least one component is in a language list - flag in the parent CFE */
        pCfe->bHasLanguage = true;

        /* if the language is the same as the previous - use the same ID and continue */
        if (pPrevCDef != NULL && !SYS_STRCMP(pCDef->szLanguage, pPrevCDef->szLanguage))
        {
            pCDef->langID = pPrevCDef->langID;
            continue;
        }

        /* initialize the highest language ID to 0 */
        lastID = 0;

        /* look back through the whole list for a matching name and use the same ID if found */
        for (pLookBackCDef = pCfe->pCDefList; pLookBackCDef != pCDef; pLookBackCDef = pLookBackCDef->next)
        {
            /* only look at names with a higher language ID than tha last check */
            if (pLookBackCDef->langID > lastID)
            {
                lastID = pLookBackCDef->langID;
                if (!SYS_STRCMP(pLookBackCDef->szLanguage, pCDef->szLanguage))
                {
                    pCDef->langID = pLookBackCDef->langID;
                    break;
                }
            }
        }

        /* we didn't find any matching language - increment the language ID and assign it */
        if (pCDef == pLookBackCDef)
            pCDef->langID = ++id;
    }

    return CFE_SUCCESS;
}

static FS_USHORT get_language_id(CFE *pCfe, char *szLanguage)
{
    CDef *pCDef;
    static FS_USHORT lastID = 0;
    static char lastLanguage[16] = "";
    static const CFE *lastCfe = 0;

    /* return 0 if bad CFE pointer, language is null or there is no language list in the font */
    if (pCfe == NULL || szLanguage == NULL || !pCfe->bHasLanguage)
        return 0;

    /* if language same as the last time return the last ID */
    if(lastCfe == pCfe)
        if (!SYS_STRCMP(szLanguage, lastLanguage))
            return lastID;

    /* run through the list and get the ID for the language */
    for (pCDef = pCfe->pCDefList; pCDef != NULL; pCDef = pCDef->next)
    {
        /* if the languages match */
        if (!SYS_STRCMP(szLanguage, pCDef->szLanguage))
        {
            /* hold on to the last language */
            SYS_STRNCPY(lastLanguage, szLanguage, sizeof(lastLanguage) - 1);
            lastCfe = pCfe;
            lastID = pCDef->langID;

            /* return the ID */
            return pCDef->langID;
        }
    }

    /* hold on to the last language and ID - in this case 0 - no match found */
    lastID = 0;
    SYS_STRNCPY(lastLanguage, szLanguage, sizeof(lastLanguage) - 1);

    return 0;
}

static void override_metrics(CFE *pCfe)
{
    if (pCfe->Metrics.flags[0])
        pCfe->MetricsCFC.unitsPerEm = pCfe->Metrics.unitsPerEm;
    if (pCfe->Metrics.flags[1])
        pCfe->MetricsCFC.xMin = pCfe->Metrics.xMin;
    if (pCfe->Metrics.flags[2])
        pCfe->MetricsCFC.yMin = pCfe->Metrics.yMin;
    if (pCfe->Metrics.flags[3])
        pCfe->MetricsCFC.xMax = pCfe->Metrics.xMax;
    if (pCfe->Metrics.flags[4])
        pCfe->MetricsCFC.yMax = pCfe->Metrics.yMax;
    if (pCfe->Metrics.flags[5])
        pCfe->MetricsCFC.macStyle = pCfe->Metrics.macStyle;
    if (pCfe->Metrics.flags[6])
        pCfe->MetricsCFC.lowestRecPPEM = pCfe->Metrics.lowestRecPPEM;
    if (pCfe->Metrics.flags[7])
        pCfe->MetricsCFC.ascender = pCfe->Metrics.ascender;
    if (pCfe->Metrics.flags[8])
        pCfe->MetricsCFC.descender = pCfe->Metrics.descender;
    if (pCfe->Metrics.flags[9])
        pCfe->MetricsCFC.lineGap = pCfe->Metrics.lineGap;
    if (pCfe->Metrics.flags[10])
        pCfe->MetricsCFC.vertTypoAscender = pCfe->Metrics.vertTypoAscender;
    if (pCfe->Metrics.flags[11])
        pCfe->MetricsCFC.vertTypoDescender = pCfe->Metrics.vertTypoDescender;
    if (pCfe->Metrics.flags[12])
        pCfe->MetricsCFC.vertTypoLineGap = pCfe->Metrics.vertTypoLineGap;
    if (pCfe->Metrics.flags[13])
        pCfe->MetricsCFC.advanceWidthMax = pCfe->Metrics.advanceWidthMax;
    if (pCfe->Metrics.flags[14])
        pCfe->MetricsCFC.advanceHeightMax = pCfe->Metrics.advanceHeightMax;
    if (pCfe->Metrics.flags[15])
        pCfe->MetricsCFC.minLeftSideBearing = pCfe->Metrics.minLeftSideBearing;
    if (pCfe->Metrics.flags[16])
        pCfe->MetricsCFC.minRightSideBearing = pCfe->Metrics.minRightSideBearing;
    if (pCfe->Metrics.flags[17])
        pCfe->MetricsCFC.minTopSideBearing = pCfe->Metrics.minTopSideBearing;
    if (pCfe->Metrics.flags[18])
        pCfe->MetricsCFC.minBottomSideBearing = pCfe->Metrics.minBottomSideBearing;
    if (pCfe->Metrics.flags[19])
        pCfe->MetricsCFC.xMaxExtent = pCfe->Metrics.xMaxExtent;
    if (pCfe->Metrics.flags[20])
        pCfe->MetricsCFC.yMaxExtent = pCfe->Metrics.yMaxExtent;
    if (pCfe->Metrics.flags[21])
        pCfe->MetricsCFC.caretSlopeRise = pCfe->Metrics.caretSlopeRise;
    if (pCfe->Metrics.flags[22])
        pCfe->MetricsCFC.caretSlopeRun = pCfe->Metrics.caretSlopeRun;
    if (pCfe->Metrics.flags[23])
        pCfe->MetricsCFC.caretOffset = pCfe->Metrics.caretOffset;
    if (pCfe->Metrics.flags[24])
        pCfe->MetricsCFC.vertCaretSlopeRise = pCfe->Metrics.vertCaretSlopeRise;
    if (pCfe->Metrics.flags[25])
        pCfe->MetricsCFC.vertCaretSlopeRun = pCfe->Metrics.vertCaretSlopeRun;
    if (pCfe->Metrics.flags[26])
        pCfe->MetricsCFC.vertCaretOffset = pCfe->Metrics.vertCaretOffset;
    if (pCfe->Metrics.flags[27])
        pCfe->MetricsCFC.italicAngle = pCfe->Metrics.italicAngle;
    if (pCfe->Metrics.flags[28])
        pCfe->MetricsCFC.underlinePosition = pCfe->Metrics.underlinePosition;
    if (pCfe->Metrics.flags[29])
        pCfe->MetricsCFC.underlineThickness = pCfe->Metrics.underlineThickness;
    if (pCfe->Metrics.flags[30])
        pCfe->MetricsCFC.isFixedPitch = pCfe->Metrics.isFixedPitch;
    if (pCfe->Metrics.flags[31])
        pCfe->MetricsCFC.numGlyphs = pCfe->Metrics.numGlyphs;
    if (pCfe->Metrics.flags[32])
        pCfe->MetricsCFC.weightClass = pCfe->Metrics.weightClass;
    if (pCfe->Metrics.flags[33])
        pCfe->MetricsCFC.widthClass = pCfe->Metrics.widthClass;
    if (pCfe->Metrics.flags[34])
        pCfe->MetricsCFC.familyClass = pCfe->Metrics.familyClass;
}

CfeErrCode  CFE_get_metrics_CFC(CFE *pCfe, char *szLanguage, CFC **ppCfc, FS_USHORT *pComponentIndex)
{
    CDef *pCDef;
    FS_USHORT ix;

    if (ppCfc != NULL)
        *ppCfc = NULL;
    if (pComponentIndex != NULL)
        *pComponentIndex = 0;

    if (pCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* default to first CFC in list */    
    if (ppCfc != NULL)
        *ppCfc = pCfe->pCDefList->pCfc;

    /* if no language or the first CFC is not in a language list, just return the first CFC */
    if (szLanguage == NULL || pCfe->pCDefList->iListIndex == 0)
        return CFE_SUCCESS;

    /* CFR starts with a language list - look through it for a matching language */
    for (ix = 0, pCDef = pCfe->pCDefList; pCDef != NULL; ix++, pCDef = pCDef->next)
    {
        /* if past the end of the list - stop looking */
        if (pCDef->iListIndex != pCfe->pCDefList->iListIndex)
            break;

        /* if the language matches - return that CFC */
        if (!SYS_STRCMP(szLanguage, pCDef->szLanguage))
        {
            if (ppCfc != NULL)
                *ppCfc = pCDef->pCfc;
            if (pComponentIndex != NULL)
                *pComponentIndex = ix;
            return CFE_SUCCESS;
        }
    }

    /* didn't find a matching language - just return the first CFC */
    return CFE_SUCCESS;
}

static CfeErrCode get_type(char *path, void *memptr, FS_ULONG memsize, FS_USHORT *pType)
{
    FILE *fp;
    char loc_mem[CFE_MAX_PATH_LENGTH] = {0};
    FS_ULONG rd;

    /* initialize to unknown */
    *pType = INTERNAL_TYPE_UNKNOWN;

    /* read the file or memory data */
    if (memptr != NULL && memsize > 0) 
    {
        FS_ULONG lSize;
        lSize = MIN(memsize, sizeof(loc_mem)-1);
        SYS_MEMCPY(loc_mem, memptr, lSize);
    } 
    else if (path != NULL) 
    {
        fp = SYS_FOPEN(path, "rb");
        if (fp == NULL)
            return CFE_FILE_NOT_FOUND_ERROR;
        rd = SYS_FREAD(loc_mem, 1, sizeof(loc_mem)-1, fp);
        SYS_FCLOSE(fp);
        /* if we couldn't read the first 32 bytes - ok, just return success and INTERNAL_TYPE_UNKNOWN */
        if (rd < 32)
            return CFE_SUCCESS;
    } 
    else 
    {
        return CFE_INVALID_PARAMETER_ERROR;
    }

    /* look for "PosingFont" in header */
    if (SYS_STRSTR(loc_mem, "PosingFont"))
        *pType = INTERNAL_TYPE_CFR_XML;

    return CFE_SUCCESS;
}

static void get_default_path(CFE *pCfe, const char *szFontName, const char* szLocationHint, char *szPath, FS_USHORT len)
{
    FILECHAR *sf, *sb;
    FILECHAR compPath[CFE_MAX_PATH_LENGTH];
    FILECHAR *compFile;
    FS_ULONG compLen;

    /* first try the location hint as full path */
    if (SYS_STRLEN(szLocationHint))
    {
        if((SYS_ACCESS(szLocationHint, 0)) != -1)
        {
            SYS_STRNCPY(szPath, szLocationHint, len-1);
            szPath[len-1] = '\0';
            return;
        }
    }

    /* copied from ltt code - isolate the .cfr file path */
    SYS_STRNCPY(compPath, pCfe->szPath, CFE_MAX_PATH_LENGTH-1);
    compPath[CFE_MAX_PATH_LENGTH-1] = '\0';
    sf = SYS_STRRCHR(compPath, '/');
    if (sf) sf++;
    sb = SYS_STRRCHR(compPath, '\\');
    if (sb) sb++;
    compFile = (sf && sb) ? ((sf > sb) ? sf : sb) : (sf ? sf : (sb ? sb : compPath));
    compLen = (FS_ULONG)((CFE_MAX_PATH_LENGTH-1) - (compFile - compPath));

    /* try the location hint as relative path */
    if (SYS_STRLEN(szLocationHint))
    {
        SYS_STRNCPY(compFile, szLocationHint, compLen);
        compFile[compLen-1] = '\0';

        if((SYS_ACCESS(compPath, 0)) != -1)
        {
            SYS_STRNCPY(szPath, compPath, len-1);
            szPath[len-1] = '\0';
            return;
        }
    }

    /* append the component font name to the .cfr file path */
    SYS_STRNCPY(compFile, szFontName, compLen);
    compFile[compLen-1] = '\0';

    /* try name as relative path - name as-is */
    if((SYS_ACCESS(compPath, 0)) != -1)
    {
        SYS_STRNCPY(szPath, compPath, len-1);
        szPath[len-1] = '\0';
        return;
    }

    /* if adding extensions will fit - try them */
    if ((SYS_STRLEN(compPath) + 5) < len)
    {
        /* try as relative path - with ".otf" */
        SYS_STRNCPY(szPath, compPath, len-5);
        SYS_STRNCAT(szPath, ".otf", 4);
        if((SYS_ACCESS(szPath, 0)) != -1)
        {
            return;
        }
        
        /* try as relative path - with ".ttf" */
        SYS_STRNCPY(szPath, compPath, len-5);
        SYS_STRNCAT(szPath, ".ttf", 4);
        if((SYS_ACCESS(szPath, 0)) != -1)
        {
            return;
        }
        /* try as relative path - with ".ltt" */
        SYS_STRNCPY(szPath, compPath, len-5);
        SYS_STRNCAT(szPath, ".ltt", 4);
        if((SYS_ACCESS(szPath, 0)) != -1)
        {
            return;
        }
        /* try as relative path - with ".ccc" */
        SYS_STRNCPY(szPath, compPath, len-5);
        SYS_STRNCAT(szPath, ".ccc", 4);
        if((SYS_ACCESS(szPath, 0)) != -1)
        {
            return;
        }
        /* try as relative path - with ".stf" */
        SYS_STRNCPY(szPath, compPath, len-5);
        SYS_STRNCAT(szPath, ".stf", 4);
        if((SYS_ACCESS(szPath, 0)) != -1)
        {
            return;
        }
    }

    SYS_MEMSET(szPath, 0, len);
}

/* load a component font in iType */
static CfeErrCode cfc_load_font(CFE *pCfe, CFC *pCfc)
{
    char szFsName[MAX_FONT_NAME_LEN];

    if (pCfe == NULL || pCfc == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* return success if already loaded */
    if (pCfc->szFsName[0])
        return CFE_SUCCESS;

    /* load the font file in iType */
    FS_load_font(pCfc->pState, pCfc->szPath, pCfc->pFontMem, 0, MAX_FONT_NAME_LEN, szFsName);
    if (FS_error(pCfc->pState))
    {
        return CFE_INTERNAL_RENDERER_ERROR;
    }

    /* store the itype info */
    SYS_STRNCPY(pCfc->szFsName, szFsName, sizeof(pCfc->szFsName)-1);
    pCfc->szFsName[sizeof(pCfc->szFsName)-1] = '\0';


    return CFE_SUCCESS;
}

static CfeErrCode cfc_get_path(CFE *pCfe, CFC *pCfc)
{
    char szPath[CFE_MAX_PATH_LENGTH] = {0};
    void *pMem = NULL;
    FS_ULONG lMemLength = 0;
    FS_ULONG lMemOffset = 0;

    if (pCfe == NULL || pCfc == NULL) 
        return CFE_INVALID_PARAMETER_ERROR;

    /* if the user provided a handler to convert font name to path/memory - call it. Otherwise use default load */
    if (pCfe->fnHandler != NULL)
        pCfe->fnHandler(pCfe->pState, pCfe->szPath, pCfc->szName, pCfc->szLocationHint, pCfe->pHandlerData, szPath, sizeof(szPath), &pMem, &lMemOffset, &lMemLength);
    else
        get_default_path(pCfe, pCfc->szName, pCfc->szLocationHint, szPath, sizeof(szPath));

    /* if no path or memory pointer found - return error */
    if (SYS_STRLEN(szPath) == 0 && pMem == NULL)
        return CFE_FILE_NOT_FOUND_ERROR;

    SYS_STRNCPY(pCfc->szPath, szPath, sizeof(pCfc->szPath)-1);
    pCfc->szPath[sizeof(pCfc->szPath)-1] = '\0';
    if (pMem != NULL)
        pCfc->pFontMem = pMem;

    return CFE_SUCCESS;
}

static CfeErrCode cfe_check_components(CFE *pCfe)
{
    CDef *pCDef;
    CfeErrCode err;

    if (pCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* run through the list and set/check path */
    for (pCDef = pCfe->pCDefList; pCDef != NULL; pCDef = pCDef->next)
    {
        err = cfc_get_path(pCfe, pCDef->pCfc);
        if (err != CFE_SUCCESS)
            return err;
    }

    return CFE_SUCCESS;
}

static CfeErrCode cfe_check_elements(CFE *pCfe)
{
    NameInfo *pNI;
    CDef *pCDef;
    CFC *pCfc;
    cmapOverride *pCO;
    UnicodeRange *pUR;

    /* at least 1 component, name and version */
    if (pCfe->iCfcCount == 0 || pCfe->szName[0] == 0 || pCfe->szVersion[0] == 0)
    {
        return CFE_REQUIRED_ELEMENT_MISSING_ERROR;
    }

    /* check each NameInfo */
    for (pNI = pCfe->pNameInfoList; pNI != NULL; pNI = pNI->next)
    {
        /* type (0x01) and szString (0x02) are required */
        if (pNI->flags != 0x3)
        {
            return CFE_REQUIRED_ELEMENT_MISSING_ERROR;
        }
    }

    /* check each CFC */
    for (pCDef = pCfe->pCDefList; pCDef != NULL; pCDef = pCDef->next)
    {
        pCfc = pCDef->pCfc;

        /* check the CFC itself */
        if (pCfc->szName[0] == 0)
        {
            return CFE_REQUIRED_ELEMENT_MISSING_ERROR;
        }

        /* if matrix used at all then all fields must be set - binary '111111' (0x3F) */
        if (pCfc->Matrix.flags != 0 && pCfc->Matrix.flags != 0x3F)
        {
            return CFE_REQUIRED_ELEMENT_MISSING_ERROR;
        }

        /* check each range */
        for (pUR = pCfc->pUnicodeRanges; pUR != NULL; pUR = pUR->next)
        {
            /* first cannot be larger than last */
            if (pUR->ulFirst > pUR->ulLast)
            {
                return CFE_XML_PARSER_ERROR;
            }
        }

        /* check each cmap override */
        for (pCO = pCfc->pCmapOverrides; pCO != NULL; pCO = pCO->next)
        {
            /* charValue (0x01) and glyphRefID (0x02) are required */
            if (pCO->flags != 0x3)
            {
                return CFE_REQUIRED_ELEMENT_MISSING_ERROR;
            }
        }
    }

    return CFE_SUCCESS;
}

CfeErrCode  CFE_load(FS_STATE *pState, char *path, void *memptr, FS_ULONG memsize, FontNameHandler fnHandler, void *handlerData, CFE **ppCfe)
{
    CFE *pCfe = NULL;
    FS_USHORT type;
    CfeErrCode err;

    *ppCfe = NULL;

    if (pState == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    err = get_type(path, memptr, memsize, &type);
    if (err != CFE_SUCCESS)
        return err;

    if (type == INTERNAL_TYPE_CFR_XML)
        err = CFE_read_xml(pState, path, memptr, memsize, &pCfe);
    else
        return CFE_UNKNOWN_FILE_TYPE_ERROR;

    if (err != CFE_SUCCESS)
        return err;

    /* if a path is passed in - hold onto it */
    if (path != NULL)
    {
        SYS_STRNCPY(pCfe->szPath, path, sizeof(pCfe->szPath)-1);
        pCfe->szPath[sizeof(pCfe->szPath)-1] = '\0';
    }

    /* hard-wire to CFR for now */
    pCfe->type = CFE_TYPE_CFR;
    /* TODO - check other types */

    /* if the user provided a handler to convert font name to path/memory - store it */
    if (fnHandler != NULL)
    {
        pCfe->fnHandler = fnHandler;
    }
    pCfe->pHandlerData = handlerData;

    /* set the default cmap (3,10) */
    pCfe->sPlatform = 3;
    pCfe->sEncoding = 10;

    /* check that all components are found (but not loaded) */
    /* return error if any are missing */
    err = cfe_check_components(pCfe);
    if (err != CFE_SUCCESS)
    {
        CFE_unload(pCfe);
        return err;
    }

    /* check that all required elements/attributes are found */
    /* return error if any are missing */
    err = cfe_check_elements(pCfe);
    if (err != CFE_SUCCESS)
    {
        CFE_unload(pCfe);
        return err;
    }

    /* convert all the language strings to language IDs */
    err = set_language_ids(pCfe);
    if (err != CFE_SUCCESS)
    {
        CFE_unload(pCfe);
        return err;
    }

#ifdef CFE_CACHE_CMAP
    {
        /* allocate the cache */
        FS_VOID *ptr = FS_malloc(pState, CFE_CACHE_SIZE * sizeof(CFE_CMAP_CACHE));
        if (ptr)
        {
            /* initialize everything to 0xFF (a component ID of 0xFFFF means cache entry not set) */
            SYS_MEMSET(ptr, 0xFF, CFE_CACHE_SIZE * sizeof(CFE_CMAP_CACHE));
            pCfe->cmap_cache = ptr;
            pCfe->cmap_cache_mod = CFE_CACHE_SIZE - 1;
        }
    }
#endif

    *ppCfe = pCfe;

    return CFE_SUCCESS;
}

static void free_cdef(FS_STATE *pState, CDef *pCDef)
{
    CFC *pCfc;
    UnicodeRange *pUr;
    UnicodeRange *pNextUr;
    cmapOverride *pCo;
    cmapOverride *pNextCo;

    if (pState == NULL || pCDef == NULL)
        return;

    pCfc = pCDef->pCfc;

    if (pCfc != NULL)
    {
        /* free any unicode ranges */
        pUr = pCfc->pUnicodeRanges;
        while (pUr != NULL)
        {
            pNextUr = pUr->next;
            FS_free(pState, pUr);
            pUr = pNextUr;
        }

        /* free any cmapOverrides */
        pCo = pCfc->pCmapOverrides;
        while (pCo != NULL)
        {
            pNextCo = pCo->next;
            FS_free(pState, pCo);
            pCo = pNextCo;
        }

        /* delete the font */
        if (SYS_STRLEN(pCfc->szFsName))
            FS_delete_font(pCfc->pState, pCfc->szFsName);

        /* free the CFC itself */
        FS_free(pState, pCfc);
    }

    /* free the CDef itself */
    FS_free(pState, pCDef);
}

CfeErrCode  CFE_unload(CFE *pCfe)
{
    FS_STATE *pState;
    CDef *pCDef;
    CDef *pNextCDef;
    NameInfo *pNI;
    NameInfo *pNextNI;

    if (pCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    pState = pCfe->pState;

    /* free any name infos */
    pNI = pCfe->pNameInfoList;
    while (pNI != NULL)
    {
        pNextNI = pNI->next;
        FS_free(pState, pNI);
        pNI = pNextNI;
    }

    /* free all CDefs/CFCs */
    pCDef = pCfe->pCDefList;
    while (pCDef != NULL)
    {
        pNextCDef = pCDef->next;
        free_cdef(pState, pCDef);
        pCDef = pNextCDef;
    }

#ifdef CFE_CACHE_CMAP
    /* free the cache */
    if (pCfe->cmap_cache) 
        FS_free(pState, pCfe->cmap_cache);
#endif

    /* free the CFE itself */
    FS_free(pState, pCfe);

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_version(CFE *pCfe, char *pVersion, FS_USHORT len)
{
    if (pCfe == NULL || pVersion == NULL || !len)
        return CFE_INVALID_PARAMETER_ERROR;
     
    SYS_STRNCPY(pVersion, pCfe->szVersion, len-1);
    pVersion[len-1] = '\0';

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_name(CFE *pCfe, char *pName, FS_USHORT len)
{
    if (pCfe == NULL || pName == NULL || !len)
        return CFE_INVALID_PARAMETER_ERROR;
     
    SYS_STRNCPY(pName, pCfe->szName, len-1);
    pName[len-1] = '\0';

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_type(CFE *pCfe, CFE_TYPE *pType)
{
    if (pCfe == NULL || pType == NULL)
        return CFE_INVALID_PARAMETER_ERROR;
     
    *pType = pCfe->type;

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_file_type(char *path, void *memptr, FS_ULONG memsize, FS_STATE *pState, CFE_TYPE *pType)
{
    FS_USHORT type; 
    CfeErrCode err;

    if (pState == NULL || pType == NULL)
        return CFE_INVALID_PARAMETER_ERROR;
    
    /* initialize to unknown */
    *pType = CFE_TYPE_UNKNOWN;
    
    /* get the internal type */
    err = get_type(path, memptr, memsize, &type);
    if (err != CFE_SUCCESS)
        return err;

    if (type == INTERNAL_TYPE_CFR_XML)
        *pType = CFE_TYPE_CFR;

    /* TODO - check other types */
    //*pType = CFE_TYPE_FALLBACK;

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_component_count(CFE *pCfe, FS_USHORT *pCount)
{
    if (pCfe == NULL || pCount == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    *pCount = pCfe->iCfcCount;

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_CFC_from_component_index(CFE *pCfe, FS_USHORT componentIndex, CFC **ppCfc)
{
    FS_USHORT ix;
    CDef *pCDef;

    if (ppCfc != NULL)
        *ppCfc = NULL;

    if (pCfe == NULL || ppCfc == NULL || componentIndex >= pCfe->iCfcCount)
        return CFE_INVALID_PARAMETER_ERROR;

    for (pCDef = pCfe->pCDefList, ix = 0; pCDef != NULL; pCDef = pCDef->next, ix++)
    {
        if (componentIndex == ix)
        {
            *ppCfc = pCDef->pCfc;
            return CFE_SUCCESS;
        }
    }

    return CFE_INVALID_PARAMETER_ERROR;
}

CfeErrCode  CFE_get_component_index_from_CFC(CFE *pCfe, CFC *pCfc, FS_USHORT *pComponentIndex)
{
    FS_USHORT ix;
    CDef *pCDef;

    if (pComponentIndex != NULL)
        *pComponentIndex = 0;

    if (pCfe == NULL || pCfc == NULL || pComponentIndex == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    for (pCDef = pCfe->pCDefList, ix = 0; pCDef != NULL; pCDef = pCDef->next, ix++)
    {
        if (pCfc == pCDef->pCfc)
        {
            *pComponentIndex = ix;
            return CFE_SUCCESS;
        }
    }

    return CFE_INVALID_PARAMETER_ERROR;
}

CfeErrCode  CFE_get_metrics(CFE *pCfe, char *szLanguage, CFEFontMetrics *pMetrics)
{
    CFC *pCfc;
    CfeErrCode err;

    if (!pCfe || !pMetrics)
        return CFE_INVALID_PARAMETER_ERROR;

    /* using the language, find the CFC to use for the metrics */
    err = CFE_get_metrics_CFC(pCfe, szLanguage, &pCfc, NULL);
    if (err != CFE_SUCCESS)
        return err;

    /* only load/merge if different than last time (or first time) */
    if (pCfc != pCfe->pMetricsCfc)
    {
        /* hold on the the metrics CFC pointer */
        pCfe->pMetricsCfc = pCfc;
    
        /* fill the MetricsCFC structure with data from the CFC */
        err = CFE_get_metricsCFC(pCfe, pCfc);
        if (err != CFE_SUCCESS)
            return err;

        /* override the any metrics fields explicitly set by the optional metrics data */
        override_metrics(pCfe);
    }

    /* copy the metrics data from the internal data */
    SYS_MEMCPY(pMetrics, &(pCfe->MetricsCFC), sizeof(CFEFontMetrics));

    return CFE_SUCCESS;
}

static CfeErrCode cfc_map_char(CFE *pCfe, CFC *pCfc, FS_ULONG ulUnicode, FS_ULONG ulUnicodeVariationSelector, FS_USHORT *pGlyphID)
{
    cmapOverride *pCo;
    UnicodeRange *pUr;
    FS_BOOLEAN bRange = false;
    FS_BOOLEAN bInRange = false;
    CfeErrCode err;
    FS_LONG iErr; 
    
    /* initialize to none found */
    *pGlyphID = 0;

    /* if a unicode range exists and the value is not in the range - return */
    for (pUr = pCfc->pUnicodeRanges; pUr != NULL; pUr = pUr->next)
    {
        bRange = true;
        if (ulUnicode >= pUr->ulFirst && ulUnicode <= pUr->ulLast)
        {
            /* unicode found - flag and break */
            bInRange = true;
            break;
        }
    }
    if (bRange && !bInRange)
        return CFE_SUCCESS;

    /* only load/set font if this cfc different than current */
    if (pCfe->currentCfc != pCfc)
    {
        pCfe->currentCfc = pCfc;

        /* load the font if not already loaded - return error if the font can't load */
        err = cfc_load_font(pCfe, pCfc);
        if (err != CFE_SUCCESS)
            return err;

        /* set the current font using the name */
        FS_set_font(pCfe->pState, pCfc->szFsName);
        if (FS_error(pCfc->pState))
        {
            return CFE_INTERNAL_RENDERER_ERROR;
        }

        /* set scale for newly loaded component */
        if (pCfc->pState->cur_sfnt == NULL)
            FS_set_scale(pCfc->pState, pCfc->pState->scale[0],pCfc->pState->scale[1],pCfc->pState->scale[2],pCfc->pState->scale[3]);
    }

    /* first look through all the overrides for the unicode and return the glyphID if found */
    for (pCo = pCfc->pCmapOverrides; pCo != NULL; pCo = pCo->next)
    {
        if (ulUnicode == pCo->ulUnicode)
        {
            *pGlyphID = pCo->usGlyphID;
            return CFE_SUCCESS;
        }
    }


    /* only set the cmap if different than last time */
    if (pCfe->sPlatform != pCfc->sPlatform || pCfe->sEncoding != pCfc->sEncoding)
    {
        pCfc->sPlatform = pCfe->sPlatform;
        pCfc->sEncoding = pCfe->sEncoding;

        /* set the cmap to use */
        FS_set_cmap(pCfc->pState, pCfe->sPlatform, pCfe->sEncoding);
        if (FS_error(pCfc->pState))
        {
            return CFE_INTERNAL_RENDERER_ERROR;
        }
    }

    if (ulUnicodeVariationSelector != 0)
    {
        *pGlyphID = FS_map_char_variant(pCfc->pState, ulUnicode, ulUnicodeVariationSelector);
    } else {
        *pGlyphID = FS_map_char(pCfc->pState, ulUnicode);
    }

    /* ignore bad glyph index error - occurs when unicode is outside the cmap. Unicode could be found in another font */
    iErr = FS_error(pCfc->pState);
    if (iErr && iErr != ERR_BAD_GLYF_INDEX)
    {
        return CFE_INTERNAL_RENDERER_ERROR;
    }

    /* set scale for newly loaded component */
    if (pCfc->pState->cur_sfnt == NULL)
        FS_set_scale(pCfc->pState, pCfc->pState->scale[0],pCfc->pState->scale[1],pCfc->pState->scale[2],pCfc->pState->scale[3]);

    return CFE_SUCCESS;
}

/* search through a language list and return glyphID if found. Also set the CDef to the last in the list */
static CfeErrCode cfc_map_char_list(CFE *pCfe, CDef **ppCDef, FS_ULONG ulUnicode, FS_ULONG ulUnicodeVariationSelector, FS_USHORT langID, FS_USHORT *pGlyphID)
{
    CDef *pCDef = *ppCDef;
    CDef *pLastCDef = pCDef;
    FS_USHORT glyphID;
    CfeErrCode err;
    FS_USHORT iListIndex = pCDef->iListIndex;

    /* first look at all CFC's that are the same language */
    for ( ; pCDef != NULL && pCDef->iListIndex == iListIndex; pCDef = pCDef->next)
    {
        if (langID == pCDef->langID)
        {
            err = cfc_map_char(pCfe, pCDef->pCfc, ulUnicode, ulUnicodeVariationSelector, &glyphID);
            if (err != CFE_SUCCESS)
                return err;

            /* if found, store and return */
            if (glyphID != 0)
            {
                *ppCDef = pCDef;
                *pGlyphID = glyphID;
                return CFE_SUCCESS;
            }
        }
    }

    /* then look at all CFC's that are NOT the same language */
    for (pCDef = *ppCDef; pCDef != NULL && pCDef->iListIndex == iListIndex; pCDef = pCDef->next)
    {
        if (langID != pCDef->langID)
        {
            err = cfc_map_char(pCfe, pCDef->pCfc, ulUnicode, ulUnicodeVariationSelector, &glyphID);
            if (err != CFE_SUCCESS)
                return err;

            /* if found, store and return */
            if (glyphID != 0)
            {
                *ppCDef = pCDef;
                *pGlyphID = glyphID;
                return CFE_SUCCESS;
            }
        }
        pLastCDef = pCDef;
    }
    
    *ppCDef = pLastCDef;
    return CFE_SUCCESS;
}

/*lint -e850 Warning -- for loop variable is modified in body of the for loop */
/* given the Unicode value, find and return a match (if any) */
static CfeErrCode get_match_cfc(CFE *pCfe, FS_ULONG ulUnicode, FS_ULONG ulUnicodeVariationSelector, FS_USHORT langID, FS_USHORT *pGlyphID, CFC **ppCfc)
{
    CDef *pCDef;
    FS_USHORT glyphID = 0;
    FS_USHORT iListIndex = 0;
    CfeErrCode err;

    /* loop through fonts looking for a match */
    for (pCDef = pCfe->pCDefList; pCDef != NULL; pCDef = pCDef->next)
    {
        /* if using a language and we hit a language list - look in that list */ 
        if (langID != 0 && pCDef->iListIndex > iListIndex)
        {
            iListIndex = pCDef->iListIndex;
            err = cfc_map_char_list(pCfe, &pCDef, ulUnicode, ulUnicodeVariationSelector, langID, &glyphID);
        }
        else
            err = cfc_map_char(pCfe, pCDef->pCfc, ulUnicode, ulUnicodeVariationSelector, &glyphID);

        /* if there was an error loading/searching - return error */
        if (err != CFE_SUCCESS)
            return err;
        
        /* if we found a glyphID, stop looking and return it and the CFC */
        if (glyphID != 0)
        {
            *ppCfc = pCDef->pCfc;
            *pGlyphID = glyphID;
            break;
        }
    }
    return CFE_SUCCESS;
}
/*lint +e850 Warning -- for loop variable is modified in body of the for loop */

/* get the total glyph IDs found for a given CFC */
static CfeErrCode get_cfc_total(CFE *pCfe, CFC *pCfc, FS_ULONG ulUnicodes[4], FS_USHORT iCount, FS_USHORT usGlyphIDs[4], FS_USHORT *pTotal)
{
    FS_USHORT ix;
    CfeErrCode err;

    /* initialize to 0 */
    *pTotal = 0;

    /* loop through all the unicodes in the array */
    for (ix = 0; ix < iCount; ix++)
    {
        /* see if it exists in this font */
        err = cfc_map_char(pCfe, pCfc, ulUnicodes[ix], 0, &usGlyphIDs[ix]);

        /* if there was an error loading/searching - return error */
        if (err != CFE_SUCCESS)
            return err;

        /* if found, increase the total - first given more importance (+10) */
        if (usGlyphIDs[ix] != 0)
        {
            if (ix == 0)
                *pTotal = 11;
            else
                *pTotal += 1;
        }
    }
    return CFE_SUCCESS;
}

static CfeErrCode get_cfc_total_list(CFE *pCfe, CDef **ppCDef, FS_ULONG ulUnicodes[4], FS_USHORT iCount, FS_USHORT langID,
                                     FS_USHORT usGlyphIDs[4], CFC **ppCfc, FS_USHORT *pTotal)
{
    CDef *pCDef = *ppCDef;
    CDef *pLastCDef = pCDef;
    FS_USHORT iListIndex = pCDef->iListIndex;
    FS_USHORT iTotal = 0;
    FS_USHORT iLargest = 0;
    CfeErrCode err;
    FS_USHORT usTempIDs[4] = {0};

    /* first look at all CFC's that are the same language */
    for ( ; pCDef != NULL && pCDef->iListIndex == iListIndex; pCDef = pCDef->next)
    {
        if (langID == pCDef->langID)
        {
            /* get the total found for this CFC */
            err = get_cfc_total(pCfe, pCDef->pCfc, ulUnicodes, iCount, usTempIDs, &iTotal);
            
            /* if there was an error loading/searching - return error */
            if (err != CFE_SUCCESS)
                return err;

            /* if this CFC has more than any previous, hold this as largest */
            if (iTotal > iLargest)
            {
                iLargest = iTotal;
                SYS_MEMCPY(usGlyphIDs, usTempIDs, sizeof(usTempIDs));
                *pTotal = iTotal;
                if (ppCfc != NULL)
                    *ppCfc = pCDef->pCfc;
            }

            /* if all are found - we're done - return */
            if (iTotal == iCount + 10)
                return CFE_SUCCESS;
        }
    }

    /* then look at all CFC's that are NOT the same language */
    for (pCDef = *ppCDef; pCDef != NULL && pCDef->iListIndex == iListIndex; pCDef = pCDef->next)
    {
        if (langID != pCDef->langID)
        {
            /* get the total found for this CFC */
            err = get_cfc_total(pCfe, pCDef->pCfc, ulUnicodes, iCount, usTempIDs, &iTotal);
            
            /* if there was an error loading/searching - return error */
            if (err != CFE_SUCCESS)
                return err;

            /* if this CFC has more than any previous, hold this as largest */
            if (iTotal > iLargest)
            {
                iLargest = iTotal;
                SYS_MEMCPY(usGlyphIDs, usTempIDs, sizeof(usTempIDs));
                *pTotal = iTotal;
                if (ppCfc != NULL)
                    *ppCfc = pCDef->pCfc;
            }

            /* if all are found - we're done - return */
            if (iTotal == iCount + 10)
                return CFE_SUCCESS;
        }
        pLastCDef = pCDef;
    }
    
    *ppCDef = pLastCDef;
    return CFE_SUCCESS;
}

/*lint -e850 Warning -- for loop variable is modified in body of the for loop */
static CfeErrCode get_unicode_data_array(CFE *pCfe, FS_ULONG ulUnicodes[4], FS_USHORT iCount, FS_USHORT langID,
                                         FS_USHORT usGlyphIDs[4], CFC **ppCfc)
{
    CDef *pCDef;
    FS_USHORT usTempIDs[4] = {0};
    FS_USHORT iTotal = 0;
    FS_USHORT iLargest = 0;
    FS_USHORT iListIndex = 0;
    CFC *pFoundCFC = NULL;
    CfeErrCode err;

    /* loop through font list looking for unicodes - first is worth more than all the others combined */
    for (pCDef = pCfe->pCDefList; pCDef != NULL; pCDef = pCDef->next)
    {
        /* if using a language and we hit a language list - look in that list */ 
        if (langID != 0 && pCDef->iListIndex > iListIndex)
        {
            err = get_cfc_total_list(pCfe, &pCDef, ulUnicodes, iCount, langID, usTempIDs, &pFoundCFC, &iTotal); 

            /* if there was an error loading/searching - return error */
            if (err != CFE_SUCCESS)
                return err;
        }
        else
        {
            err = get_cfc_total(pCfe, pCDef->pCfc, ulUnicodes, iCount, usTempIDs, &iTotal);

            /* if there was an error loading/searching - return error */
            if (err != CFE_SUCCESS)
                return err;

            pFoundCFC = pCDef->pCfc;
        }

        /* if more than the largest - hold the new largest and copy to return array + set return pointers */
        if (iTotal > iLargest)
        {
            iLargest = iTotal;
            SYS_MEMCPY(usGlyphIDs, usTempIDs, sizeof(usTempIDs));
            if (ppCfc != NULL)
            {
                *ppCfc = pFoundCFC;
            }
        }

        /* if all are found - stop looking */
        if (iTotal == iCount + 10)
            break;
    }
    return CFE_SUCCESS;
}
/*lint +e850 Warning -- for loop variable is modified in body of the for loop */

/* */
CfeErrCode  CFE_get_unicode_data_array(CFE *pCfe, FS_ULONG ulUnicodes[4], char *szLanguage, FS_USHORT usGlyphIDs[4], CFC **ppCfc, FS_USHORT *pComponentIndex)
{
    FS_USHORT iCount;
    CfeErrCode err;
    FS_USHORT langID;

    /* init to none */
    usGlyphIDs[0] = 0;
    usGlyphIDs[1] = 0;
    usGlyphIDs[2] = 0;
    usGlyphIDs[3] = 0;
    if (ppCfc != NULL)
        *ppCfc = NULL;
    if (pComponentIndex != NULL)
        *pComponentIndex = 0;

    if (pCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* initialize to the first CFC in the list */
    if (ppCfc != NULL)
        *ppCfc = pCfe->pCDefList->pCfc;

    /* get the count of actual Unicode values */
    for (iCount = 0; iCount < 4; iCount++)
    {
        if (ulUnicodes[iCount] == 0)
            break;
    }

    /* need at least the first */
    if (iCount == 0)
        return CFE_INVALID_PARAMETER_ERROR;

    /* get the language ID */
    langID = get_language_id(pCfe, szLanguage);

    /* find the first, best matching CFC and fill the glyph IDs */
    err = get_unicode_data_array(pCfe, ulUnicodes, iCount, langID, usGlyphIDs, ppCfc);

    if (pComponentIndex != NULL && ppCfc != NULL)
        CFE_get_component_index_from_CFC(pCfe, *ppCfc, pComponentIndex);

    return err;
}

CfeErrCode  CFE_get_unicode_data(CFE *pCfe, FS_ULONG ulUnicode, char *szLanguage, FS_USHORT *pGlyphID, CFC **ppCfc, FS_USHORT *pComponentIndex)
{
    /* call the variant version with 0 as selector - 0 is not a valid selector */
    return CFE_get_unicode_data_variant(pCfe, ulUnicode, 0L, szLanguage, pGlyphID, ppCfc, pComponentIndex);
}

CfeErrCode  CFE_get_unicode_data_variant(CFE *pCfe, FS_ULONG ulUnicode, FS_ULONG ulUnicodeVariationSelector, char *szLanguage, 
                                     FS_USHORT *pGlyphID, CFC **ppCfc, FS_USHORT *pComponentIndex)
{
    CFC *pCfc = NULL;
    CfeErrCode err;
    FS_USHORT langID;

    /* init to none */
    if (pGlyphID != NULL)
        *pGlyphID = 0;
    if (ppCfc != NULL)
        *ppCfc = NULL;
    if (pComponentIndex != NULL)
        *pComponentIndex = 0;

    if (pCfe == NULL || pGlyphID == NULL || pCfe->pCDefList == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* initialize to the first CFC in the list */
    if (ppCfc != NULL)
        *ppCfc = pCfe->pCDefList->pCfc;

    /* get the language ID */
    langID = get_language_id(pCfe, szLanguage);

#ifdef CFE_CACHE_CMAP
    /* check if Unicode is in cache for this CFE (only 0-0xFFFF and no variation) */
    if ((pCfe->cmap_cache != NULL) && (ulUnicode < 0x10000) && ulUnicodeVariationSelector == 0)
    {
        FS_USHORT entry = CMAP_CACHE_SLOT(pCfe, ulUnicode);

        /* if matching Unicode and language ID found (if componentIndex is 0xFFFF then the entry is not set) */
        if (pCfe->cmap_cache[entry].usUnicode == (FS_USHORT)ulUnicode && 
            pCfe->cmap_cache[entry].usLangID == langID && 
            pCfe->cmap_cache[entry].usComponentIndex != 0xFFFF)
        {
            /* found the unicode/glyph in the cache */
            *pGlyphID = pCfe->cmap_cache[entry].usGlyphID;
            
            /* if we need the CFC pointer - get it from the component index */
            if (ppCfc != NULL)
            {
                CFE_get_CFC_from_component_index(pCfe, pCfe->cmap_cache[entry].usComponentIndex, ppCfc);
            }

            /* if we need the component index - set it directly from cache */
            if (pComponentIndex != NULL)
                *pComponentIndex = pCfe->cmap_cache[entry].usComponentIndex;

            return CFE_SUCCESS;
        }
    }
#endif /* FS_CACHE_CMAP */

    /* loop through all the regular CFCs until a matching CFC is found */
    err = get_match_cfc(pCfe, ulUnicode, ulUnicodeVariationSelector, langID, pGlyphID, &pCfc);

    /* if an error occurred during the search, return the error */
    if (err != CFE_SUCCESS)
        return err;

#ifdef CFE_CACHE_CMAP /* cache this result */
    if ((pCfe->cmap_cache != NULL) && (ulUnicode < 0x10000) && ulUnicodeVariationSelector == 0)
    {
        FS_USHORT entry = CMAP_CACHE_SLOT(pCfe, ulUnicode);

        pCfe->cmap_cache[entry].usUnicode = (FS_USHORT)ulUnicode;
        pCfe->cmap_cache[entry].usGlyphID = *pGlyphID; 
        pCfe->cmap_cache[entry].usLangID = langID;

        /* if unicode not found in any font, use first font - else convert from pointer to ID */
        if (pCfc == NULL)
            pCfe->cmap_cache[entry].usComponentIndex = 0; 
        else
            CFE_get_component_index_from_CFC(pCfe, pCfc, &(pCfe->cmap_cache[entry].usComponentIndex));
    }
#endif /* FS_CACHE_CMAP */

    /* if search doesn't find anything - return success */
    if (pCfc == NULL)
        return CFE_SUCCESS;

    /* the user could just pass component index */
    if (ppCfc != NULL)
    {
        *ppCfc = pCfc;
    }

    /* return component index (if pointer not null) */
    if (pComponentIndex != NULL)
    {
        return CFE_get_component_index_from_CFC(pCfe, pCfc, pComponentIndex);
    }

    return CFE_SUCCESS;
}

CfeErrCode  CFE_get_unicode_data_for_index(CFE *pCfe, FS_ULONG ulUnicode, FS_USHORT ComponentIndex, FS_USHORT *pGlyphID)
{
    CFC *pCfc = NULL;
    CfeErrCode err;

    /* init to none */
    if (pGlyphID != NULL)
        *pGlyphID = 0;

    if (pCfe == NULL || pGlyphID == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* find the CFC pointer from the index - return CFE_ERROR if not found */
    err = CFE_get_CFC_from_component_index(pCfe, ComponentIndex, &pCfc);
    if (err != CFE_SUCCESS)
        return err;

    /* find the glyph ID in that CFC */
    return cfc_map_char(pCfe, pCfc, ulUnicode, 0L, pGlyphID);
}

CfeErrCode  CFE_set_font_CFC(CFE *pCfe, CFC *pCfc)
{
    CfeErrCode err;

    if (pCfe == NULL || pCfc == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    /* if the same cfc as current - already set, return success */
    if (pCfe->currentCfc == pCfc)
        return CFE_SUCCESS;

    /* hold on to the current */
    pCfe->currentCfc = pCfc;

    /* load the font if not already loaded */
    err = cfc_load_font(pCfe, pCfc);
    if (err != CFE_SUCCESS)
        return err;

    /* set the current font in iType by name */
    FS_set_font(pCfe->pState, pCfc->szFsName);
    if (FS_error(pCfc->pState))
    {
        return CFE_INTERNAL_RENDERER_ERROR;
    }

    /* set scale for newly loaded component */
    if (pCfc->pState->cur_sfnt == NULL)
        FS_set_scale(pCfc->pState, pCfc->pState->scale[0],pCfc->pState->scale[1],pCfc->pState->scale[2],pCfc->pState->scale[3]);

    return CFE_SUCCESS;
}

CfeErrCode  CFE_set_font_index(CFE *pCfe, FS_USHORT componentIndex)
{
    FS_USHORT ix;
    CDef *pCDef;
    
    if (pCfe == NULL || componentIndex >= pCfe->iCfcCount)
        return CFE_INVALID_PARAMETER_ERROR;

    for (pCDef = pCfe->pCDefList, ix = 0; pCDef != NULL; pCDef = pCDef->next, ix++)
    {
        if (componentIndex == ix)
        {
            return CFE_set_font_CFC(pCfe, pCDef->pCfc);
        }
    }
   
    return CFE_INVALID_PARAMETER_ERROR;
}

CfeErrCode  CFE_set_cmap(CFE *pCfe, FS_USHORT platform, FS_USHORT encoding)
{
    if (pCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;

    pCfe->sPlatform = platform;
    pCfe->sEncoding = encoding;

    return CFE_SUCCESS;
}
