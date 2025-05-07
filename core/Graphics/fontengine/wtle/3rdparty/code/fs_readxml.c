/****************************************************************************
 *  fs_readxml.c                                                            *
 *                                                                          *
 * Copyright (C) 2013-2016 Monotype Imaging Inc. All rights reserved.       *
 *                                                                          *
 * Confidential information of Monotype Imaging Inc.                        *
 *                                                                          *
 ****************************************************************************/
#include "fs_cfe.h"

#include "fs_xml_parser.h"

/* tag handles of interest */
enum CFE_XML_TAGS{
    TAG_POSINGFONT,           /* PosingFont start tag              */
    TAG_POSINGFONT_END,       /* PosingFont end tag                */
    TAG_FONTMETRICS,          /* FontMetris start tag              */
    TAG_FONTMETRICS_END,      /* FontMetrics end tag               */
    TAG_COMPONENTS,           /* Components start tag              */
    TAG_COMPONENTS_END,       /* Components start tag              */
    TAG_COMPONENTDEF,         /* ComponentDef tag                  */
    TAG_LANGUAGEPREFLIST,     /* LanguagePreferredList             */
    TAG_LANGUAGEPREFLIST_END, /* LanguagePreferredList end tag     */
    TAG_LANGUAGEPREFCOMP,     /* LanguagePreferredComponentDef tag */
    TAG_LANGUAGEPREFCOMP_END, /* LanguagePreferredComponentDef end */
    TAG_LANGUAGE,             /* Language tag                      */
    TAG_CMAPOVERRIDE,         /* cmapOverride tag                  */
    TAG_CMAPOVERRIDE_END,     /* cmapOverride end tag              */
    TAG_MAP,                  /* Map tag                           */
    TAG_NAME,                 /* Name tag                          */
    TAG_UNICODECHARSET,       /* Unicode character set tag         */
    TAG_MATRIX                /* Matrix tag                        */
} CFE_XML_TAGS;

#define MAX_CFR_CONTENT 256
#define MAX_CFR_UNICODECONTENT 2048

typedef struct ParseData_
{
    CFE         *pCfe;
    FS_BOOLEAN  bLanguageList;
    char        szLanguage[16];
    FS_USHORT   iListIndex;
    CFC         *pCurrentCfc;
    FS_USHORT   iFinishedParsing;
} ParseData;

static FS_FIXED strtoFS_FIXED(char *str)
{
    char *end;
    FS_FIXED val;
    FS_BOOLEAN isNegative = false;

    val = SYS_STRTOL(str, &end, 10);
    if (val < 0)
    {
        /* flag if negative and set positive */
        isNegative = true;
        val *= -1;
    }

    val <<= 16;

    if (*end == '.')
    {
        FS_USHORT ix;
        FS_ULONG dx;
        int len;

        str = end + 1;
        
        len = SYS_STRLEN(str);
        len = MIN(7, len);

        dx = 1;
        for (ix = 0; ix < len; ix++, str++)
        {
            dx *= 10;
            val += (((*str - '0') << 16) + (dx >> 1)) / dx;
        }
    }

    /* if the string was negative, multiply by -1 FIXED (0xFFFF0000) */
    if (isNegative)
        val = FixMul(val, (FS_FIXED)0xFFFF0000);

    return val;
}

static void update_cfc(CFC *pCurrentCfc, FsXmlParser* pXmlParser)
{
    char content[MAX_CFR_CONTENT];
    FS_BOOLEAN found;

    if (pCurrentCfc == NULL)
        return;

    found = FS_XML_GetStringAttribute(pXmlParser, "name", content, MAX_CFR_CONTENT);
    if (found)
    {
        SYS_STRNCPY(pCurrentCfc->szName, content, sizeof(pCurrentCfc->szName)-1);
        pCurrentCfc->szName[sizeof(pCurrentCfc->szName)-1] = '\0';
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "locationHint", content, MAX_CFR_CONTENT);
    if (found)
    {
        SYS_STRNCPY(pCurrentCfc->szLocationHint, content, sizeof(pCurrentCfc->szLocationHint)-1);
        pCurrentCfc->szLocationHint[sizeof(pCurrentCfc->szLocationHint)-1] = '\0';
    }
}

static CFC *add_cfc(CFE *pCfe, ParseData *pData)
{
    CFC *pCfc;
    CDef *pCDef;
    CDef *px;

    /* allocate a new CFC and set state */
    pCfc = FS_malloc(pCfe->pState, sizeof(CFC));
    if (pCfc == NULL)
        return NULL;
    SYS_MEMSET(pCfc, 0, sizeof(CFC));
    pCfc->pState = pCfe->pState;

    /* allocate a new CDef and set CFC */
    pCDef = FS_malloc(pCfe->pState, sizeof(CDef));
    if (pCDef == NULL)
    {
        FS_free(pCfe->pState, pCfc);
        return NULL;
    }
    SYS_MEMSET(pCDef, 0, sizeof(CDef));
    pCDef->pCfc = pCfc;

    /* if in a language list, set the list index amd language */
    if (pData->bLanguageList)
    {
        pCDef->iListIndex = pData->iListIndex;
        SYS_STRNCPY(pCDef->szLanguage, pData->szLanguage, sizeof(pCDef->szLanguage)-1);
        pCDef->szLanguage[sizeof(pCDef->szLanguage)-1] = '\0';
    }

    /* append the CFC to the end of the normal linked list */
    pCfe->iCfcCount++;
    if (pCfe->pCDefList == NULL)
    {
        pCfe->pCDefList = pCDef;
        return pCfc;
    }
    for (px = pCfe->pCDefList; px->next != NULL; px = px->next)
        ;
    px->next = pCDef;

    return pCfc;
}

static void add_cfc_range(CFC *pCurrentCfc, FS_ULONG ulFirst, FS_ULONG ulLast)
{
    UnicodeRange *pUr;
    UnicodeRange *px;

    if (pCurrentCfc == NULL)
        return;

    /* allocate new range(s) */
    pUr = FS_malloc(pCurrentCfc->pState, sizeof(UnicodeRange));
    if (pUr == NULL)
        return;
    SYS_MEMSET(pUr, 0, sizeof(UnicodeRange));
    pUr->ulFirst = ulFirst;
    pUr->ulLast = ulLast;

    /* append the range(s) to the end of the linked list */
    pCurrentCfc->iRangeCount++;
    if (pCurrentCfc->pUnicodeRanges == NULL)
    {
        pCurrentCfc->pUnicodeRanges = pUr;
        return;
    }
    for (px = pCurrentCfc->pUnicodeRanges; px->next != NULL; px = px->next)
        ;
    px->next = pUr;
}

static int parse_cfc_range(CFC *pCurrentCfc, const char *szRange)
{
    int count=0;
    char *px = (char *)szRange;
    unsigned int ulFirst;
    unsigned int ulLast;

    /* scan the range string looking for "[\uxxxx-\uxxxx]" or "[\uxxxx]" - could be one or several */
    while (px != NULL)
    {
        count = sscanf(px, "[\\u%X-\\u%X]", &ulFirst, &ulLast);/*lint !e566*/
        if (count == 2)
            add_cfc_range(pCurrentCfc, ulFirst, ulLast);
        else
        {
            count = sscanf(px, "[\\u%X]", &ulFirst);/*lint !e566*/
            if (count == 1)
                add_cfc_range(pCurrentCfc, ulFirst, ulFirst);
        }
        px = SYS_STRCHR(px+1, '[');
    }
    return count;
}

static void add_cfc_cmapOverride(CFC *pCurrentCfc)
{
    cmapOverride *pCo;
    cmapOverride *px;

    if (pCurrentCfc == NULL)
        return;

    /* allocate new override and leave it empty */
    pCo = FS_malloc(pCurrentCfc->pState, sizeof(cmapOverride));
    if (pCo == NULL)
        return;
    SYS_MEMSET(pCo, 0, sizeof(cmapOverride));

    /* append the range(s) to the end of the linked list */
    pCurrentCfc->iOverrideCount++;
    if (pCurrentCfc->pCmapOverrides == NULL)
    {
        pCurrentCfc->pCmapOverrides = pCo;
        return;
    }
    for (px = pCurrentCfc->pCmapOverrides; px->next != NULL; px = px->next)
        ;
    px->next = pCo;

}

static void update_cfc_cmapOverride(CFC *pCurrentCfc, FsXmlParser* pXmlParser, FS_USHORT *added)
{
    cmapOverride *pCo;
    char content[MAX_CFR_CONTENT];
    FS_BOOLEAN found;

    /* return if no overrides */
    if (pCurrentCfc == NULL || pCurrentCfc->pCmapOverrides == NULL)
        return;

    /* find the last added override in the list */
    for (pCo = pCurrentCfc->pCmapOverrides; pCo->next != NULL; pCo = pCo->next)
        ;

    found = FS_XML_GetStringAttribute(pXmlParser, "charValue", content, MAX_CFR_CONTENT);
    if (found)
    {
        unsigned int unicode;
        sscanf(content, "u%X", &unicode);/*lint !e566*/
        pCo->ulUnicode = unicode;
        pCo->flags |= 0x1; /* required */
    }
    else
        return;

    found = FS_XML_GetStringAttribute(pXmlParser, "charName", content, MAX_CFR_CONTENT);
    if (found)
    {
        SYS_STRNCPY(pCo->szUnicodeName, content, sizeof(pCo->szUnicodeName)-1);
        pCo->szUnicodeName[sizeof(pCo->szUnicodeName)-1] = '\0';
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "glyphRefID", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCo->usGlyphID = (FS_USHORT)atoi(content);
        pCo->flags |= 0x2;  /* required */
    }
    else
        return;

    found = FS_XML_GetStringAttribute(pXmlParser, "glyphName", content, MAX_CFR_CONTENT);
    if (found)
    {
        SYS_STRNCPY(pCo->szGlyphName, content, sizeof(pCo->szGlyphName)-1);
        pCo->szGlyphName[sizeof(pCo->szGlyphName)-1] = '\0';
    }
    (*added)++;
}

static void add_cfc_matrix(CFC *pCurrentCfc, FsXmlParser* pXmlParser)
{
    char content[MAX_CFR_CONTENT];
    FS_BOOLEAN found;

    if (pCurrentCfc == NULL)
        return;

    found = FS_XML_GetStringAttribute(pXmlParser, "xx", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCurrentCfc->Matrix.xx = (float)atof(content);
        pCurrentCfc->Matrix.flags |= 0x1;
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "xy", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCurrentCfc->Matrix.xy = (float)atof(content);
        pCurrentCfc->Matrix.flags |= 0x2;
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "yx", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCurrentCfc->Matrix.yx = (float)atof(content);
        pCurrentCfc->Matrix.flags |= 0x4;
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "yy", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCurrentCfc->Matrix.yy = (float)atof(content);
        pCurrentCfc->Matrix.flags |= 0x8;
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "tx", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCurrentCfc->Matrix.tx = (float)atof(content);
        pCurrentCfc->Matrix.flags |= 0x10;
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "ty", content, MAX_CFR_CONTENT);
    if (found)
    {
        pCurrentCfc->Matrix.ty = (float)atof(content);
        pCurrentCfc->Matrix.flags |= 0x20;
    }

}

static void add_name_info(CFE *pCfe)
{
    NameInfo *pNI;
    NameInfo *px;

    if (pCfe == NULL)
        return;

    /* allocate new name info node */
    pNI = FS_malloc(pCfe->pState, sizeof(NameInfo));
    if (pNI == NULL)
        return;
    SYS_MEMSET(pNI, 0, sizeof(NameInfo));
    
    /* append the node to the end of the linked list */
    pCfe->iNameInfoCount++;
    if (pCfe->pNameInfoList == NULL)
    {
        pCfe->pNameInfoList = pNI;
        return;
    }
    for (px = pCfe->pNameInfoList; px->next != NULL; px = px->next)
        ;
    px->next = pNI;
}

static void update_name_info(CFE *pCfe, FsXmlParser* pXmlParser)
{
    NameInfo *pNI;
    char content[MAX_CFR_CONTENT];
    FS_BOOLEAN found;

    if (pCfe == NULL)
        return;

    /* return if no name infos */
    if (pCfe->pNameInfoList == NULL)
        return;

    /* find the last added name info in the list */
    for (pNI = pCfe->pNameInfoList; pNI->next != NULL; pNI = pNI->next)
        ;

    found = FS_XML_GetStringAttribute(pXmlParser, "type", content, MAX_CFR_CONTENT);
    if (found)
    {
        pNI->iType = (FS_SHORT)atoi(content);
        pNI->flags |= 0x1;  /* required */
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "string", content, MAX_CFR_CONTENT);
    if (found)
    {
        SYS_STRNCPY(pNI->szString, content, sizeof(pNI->szString)-1);
        pNI->szString[sizeof(pNI->szString)-1] = '\0';
        pNI->flags |= 0x2;  /* required */
    }

    found = FS_XML_GetStringAttribute(pXmlParser, "language", content, MAX_CFR_CONTENT);
    if (found)
    {
        SYS_STRNCPY(pNI->szLanguage, content, sizeof(pNI->szLanguage)-1);
        pNI->szLanguage[sizeof(pNI->szLanguage)-1] = '\0';
    }

}

static void add_cfe_font_metrics(FsXmlParser* pXmlParser, void *data)
{
    ParseData *pData = (ParseData *) data;
    CFE *pCfe = pData->pCfe;
    char content[MAX_CFR_CONTENT];

    pCfe->Metrics.flags[0] = FS_XML_GetStringAttribute(pXmlParser, "unitsPerEm", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[0])
        pCfe->Metrics.unitsPerEm = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[1] = FS_XML_GetStringAttribute(pXmlParser, "xMin", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[1])
        pCfe->Metrics.xMin = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[2] = FS_XML_GetStringAttribute(pXmlParser, "yMin", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[2])
        pCfe->Metrics.yMin = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[3] = FS_XML_GetStringAttribute(pXmlParser, "xMax", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[3])
        pCfe->Metrics.xMax = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[4] = FS_XML_GetStringAttribute(pXmlParser, "yMax", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[4])
        pCfe->Metrics.yMax = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[5] = FS_XML_GetStringAttribute(pXmlParser, "macStyle", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[5])
        pCfe->Metrics.macStyle = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[6] = FS_XML_GetStringAttribute(pXmlParser, "lowestRecPPEM", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[6])
        pCfe->Metrics.lowestRecPPEM = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[7] = FS_XML_GetStringAttribute(pXmlParser, "ascender", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[7])
        pCfe->Metrics.ascender = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[8] = FS_XML_GetStringAttribute(pXmlParser, "descender", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[8])
        pCfe->Metrics.descender = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[9] = FS_XML_GetStringAttribute(pXmlParser, "lineGap", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[9])
        pCfe->Metrics.lineGap = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[10] = FS_XML_GetStringAttribute(pXmlParser, "vertTypoAscender", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[10])
        pCfe->Metrics.vertTypoAscender = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[11] = FS_XML_GetStringAttribute(pXmlParser, "vertTypoDescender", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[11])
        pCfe->Metrics.vertTypoDescender = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[12] = FS_XML_GetStringAttribute(pXmlParser, "vertTypoLineGap", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[12])
        pCfe->Metrics.vertTypoLineGap = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[13] = FS_XML_GetStringAttribute(pXmlParser, "advanceWidthMax", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[13])
        pCfe->Metrics.advanceWidthMax = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[14] = FS_XML_GetStringAttribute(pXmlParser, "advanceHeightMax", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[14])
        pCfe->Metrics.advanceHeightMax = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[15] = FS_XML_GetStringAttribute(pXmlParser, "minLeftSideBearing", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[15])
        pCfe->Metrics.minLeftSideBearing = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[16] = FS_XML_GetStringAttribute(pXmlParser, "minRightSideBearing", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[16])
        pCfe->Metrics.minRightSideBearing = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[17] = FS_XML_GetStringAttribute(pXmlParser, "minTopSideBearing", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[17])
        pCfe->Metrics.minTopSideBearing = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[18] = FS_XML_GetStringAttribute(pXmlParser, "minBottomSideBearing", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[18])
        pCfe->Metrics.minBottomSideBearing = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[19] = FS_XML_GetStringAttribute(pXmlParser, "xMaxExtent", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[19])
        pCfe->Metrics.xMaxExtent = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[20] = FS_XML_GetStringAttribute(pXmlParser, "yMaxExtent", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[20])
        pCfe->Metrics.yMaxExtent = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[21] = FS_XML_GetStringAttribute(pXmlParser, "caretSlopeRise", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[21])
        pCfe->Metrics.caretSlopeRise = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[22] = FS_XML_GetStringAttribute(pXmlParser, "caretSlopeRun", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[22])
        pCfe->Metrics.caretSlopeRun = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[23] = FS_XML_GetStringAttribute(pXmlParser, "caretOffset", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[23])
        pCfe->Metrics.caretOffset = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[24] = FS_XML_GetStringAttribute(pXmlParser, "vertCaretSlopeRise", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[24])
        pCfe->Metrics.vertCaretSlopeRise = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[25] = FS_XML_GetStringAttribute(pXmlParser, "vertCaretSlopeRun", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[25])
        pCfe->Metrics.vertCaretSlopeRun = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[26] = FS_XML_GetStringAttribute(pXmlParser, "vertCaretOffset", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[26])
        pCfe->Metrics.vertCaretOffset = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[27] = FS_XML_GetStringAttribute(pXmlParser, "italicAngle", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[27])
        pCfe->Metrics.italicAngle = strtoFS_FIXED(content);
    pCfe->Metrics.flags[28] = FS_XML_GetStringAttribute(pXmlParser, "underlinePosition", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[28])
        pCfe->Metrics.underlinePosition = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[29] = FS_XML_GetStringAttribute(pXmlParser, "underlineThickness", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[29])
        pCfe->Metrics.underlineThickness = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[30] = FS_XML_GetStringAttribute(pXmlParser, "isFixedPitch", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[30])
        pCfe->Metrics.isFixedPitch = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[31] = FS_XML_GetStringAttribute(pXmlParser, "numGlyphs", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[31])
        pCfe->Metrics.numGlyphs = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[32] = FS_XML_GetStringAttribute(pXmlParser, "weightClass", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[32])
        pCfe->Metrics.weightClass = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[33] = FS_XML_GetStringAttribute(pXmlParser, "widthClass", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[33])
        pCfe->Metrics.widthClass = (FS_SHORT)atoi(content);
    pCfe->Metrics.flags[34] = FS_XML_GetStringAttribute(pXmlParser, "familyClass", content, MAX_CFR_CONTENT);
    if (pCfe->Metrics.flags[34])
        pCfe->Metrics.familyClass = (FS_SHORT)atoi(content);
}

static void parse_XML(FsXmlParser* pXmlParser, void *data)
{
    ParseData *pData = (ParseData *) data;
    CFE *pCfe = pData->pCfe;
    FS_LONG currentTag;
    char content[MAX_CFR_CONTENT];
    FS_USHORT componentTags = 0;
    FS_USHORT languageAdded = 0, componentAdded = 0, mapAdded = 0;

    /* Iterate over tags */
    while (FS_XML_GetNextTag(pXmlParser, &currentTag))
    {
        FS_BOOLEAN found;
        switch (currentTag)
        {
        case TAG_POSINGFONT:
                found = FS_XML_GetStringAttribute(pXmlParser, "name", content, MAX_CFR_CONTENT);
                if (found)
                {
                    SYS_STRNCPY(pCfe->szName, content, sizeof(pCfe->szName)-1);
                    pCfe->szName[sizeof(pCfe->szName)-1] = '\0';
                }
                found = FS_XML_GetStringAttribute(pXmlParser, "version", content, MAX_CFR_CONTENT);
                if (found)
                {
                    SYS_STRNCPY(pCfe->szVersion, content, sizeof(pCfe->szVersion)-1);
                    pCfe->szVersion[sizeof(pCfe->szVersion)-1] = '\0';
                }
                break;
        case TAG_POSINGFONT_END:
                if (componentTags == 2)  /* components processed successfully */
                    pData->iFinishedParsing = 1; /* signal successful parsing */
                break;
        case TAG_FONTMETRICS:
                add_cfe_font_metrics(pXmlParser, data);
                break;
        case TAG_LANGUAGEPREFLIST:
                languageAdded = componentAdded = 0;
                pData->bLanguageList = true;
                pData->iListIndex++;
                break;
        case TAG_LANGUAGEPREFLIST_END:
                pData->bLanguageList = false;
                if (languageAdded == 0 || componentAdded == 0)
                {
                    pData->iFinishedParsing = 2; /* signal missing required element */
                    return;
                }
                break;
        case TAG_LANGUAGEPREFCOMP:
                languageAdded = componentAdded = 0;
                break;
        case TAG_LANGUAGEPREFCOMP_END:
                if (languageAdded == 0 || componentAdded == 0)
                    return;
                break;
        case TAG_LANGUAGE:
                /* update the current language */
                found = FS_XML_GetStringAttribute(pXmlParser, "string", content, MAX_CFR_CONTENT);
                if (found)
                {
                    languageAdded++;
                    if (pData->bLanguageList)
                    {
                        SYS_STRNCPY(pData->szLanguage, content, sizeof(pData->szLanguage)-1);
                        pData->szLanguage[sizeof(pData->szLanguage)-1] = '\0';
                    }
                }
                break;
        case TAG_COMPONENTS:
                componentTags++;
                break;
        case TAG_COMPONENTS_END:
                componentTags++;
                break;
        case TAG_COMPONENTDEF:
                /* adding a new CFC - allocate and add to end of list */
                componentAdded++;
                pData->pCurrentCfc = add_cfc(pCfe, pData);
                /* update cfc info in the latest */
                if (pData->pCurrentCfc)
                    update_cfc(pData->pCurrentCfc, pXmlParser);
                break;
        case TAG_CMAPOVERRIDE:
                mapAdded = 0;
                break;
        case TAG_CMAPOVERRIDE_END:
                if (mapAdded == 0)
                {
                    pData->iFinishedParsing = 2; /* signal missing required element */
                    return;
                }
                break;
        case TAG_MAP:
                /* adding a new cmap_override - allocate and add to end of list */
                add_cfc_cmapOverride(pData->pCurrentCfc);
                if (pData->pCurrentCfc)
                    update_cfc_cmapOverride(pData->pCurrentCfc, pXmlParser, &mapAdded);
                break;
        case TAG_NAME:
                /* adding name info */
                add_name_info(pCfe);
                update_name_info(pCfe, pXmlParser);
                break;
        case TAG_MATRIX:
                /* add the matrix to the current component */
                add_cfc_matrix(pData->pCurrentCfc, pXmlParser);
                break;
        case TAG_UNICODECHARSET:
                {
                    char unicodeContent[MAX_CFR_UNICODECONTENT];
                    /* add the unicode range(s) to the current component */
                    found = FS_XML_GetStringAttribute(pXmlParser, "uset", unicodeContent, MAX_CFR_UNICODECONTENT);
                    if (found)
                    {
                        int count = parse_cfc_range(pData->pCurrentCfc, unicodeContent);
                        if (count == 0)
                        {
                            pData->iFinishedParsing = 2; /* signal missing required element */
                            return;
                        }
                    }
                    else
                    {
                        pData->iFinishedParsing = 2; /* signal missing required element */
                        return;
                    }
                }
                break;
        default:
                break;
        } /* switch */
    } /* while */
}

CfeErrCode CFE_read_xml(FS_STATE *pState, char *path, void *memptr, unsigned long memsize, CFE **ppCfe)
{
    CFE *pCfe;
    FsXmlParser* pXmlParser;
    ParseData data;

    if (pState == NULL || ppCfe == NULL)
        return CFE_INVALID_PARAMETER_ERROR;
    
    /* initialize to return null */
    *ppCfe = NULL;

    /* allocate the CFE structure and set all to 0/null */
    pCfe = FS_malloc(pState, sizeof(CFE));
    if (pCfe == NULL)
        return CFE_MALLOC_ERROR;
    SYS_MEMSET(pCfe, 0, sizeof(CFE));

    /* hold on to input state */
    pCfe->pState = pState;

    /* create the parser */
    if (memptr != NULL && memsize > 0) 
    {
        pXmlParser = FS_XML_InitParser(pState, NULL, memptr, memsize);
    }
    else if (path != NULL)
    {
        SYS_STRNCPY(pCfe->szPath, path, sizeof(pCfe->szPath)-1);
        pCfe->szPath[sizeof(pCfe->szPath)-1] = '\0';
        pXmlParser = FS_XML_InitParser(pState, path, NULL, 0);
    }
    else
    {
        FS_free(pState, pCfe);
        return CFE_INVALID_PARAMETER_ERROR;
    }

    if (pXmlParser == NULL)
    {
        FS_free(pState, pCfe);
        return CFE_MALLOC_ERROR;
    }

    /* initialize the processing data to all 0 */
    SYS_MEMSET(&data, 0, sizeof(data));
    data.pCfe = pCfe;

    /* register tags of  interest */
    FS_XML_StartEndTag(pXmlParser, "PosingFont", TAG_POSINGFONT,   TAG_POSINGFONT_END); 
    FS_XML_StartEndTag(pXmlParser, "FontMetrics",TAG_FONTMETRICS,  TAG_FONTMETRICS_END); 
    FS_XML_StartEndTag(pXmlParser, "LanguagePreferredList",        TAG_LANGUAGEPREFLIST, TAG_LANGUAGEPREFLIST_END); 
    FS_XML_StartEndTag(pXmlParser, "Components",                   TAG_COMPONENTS, TAG_COMPONENTS_END); 
    FS_XML_StartEndTag(pXmlParser, "LanguagePreferredComponentDef",TAG_LANGUAGEPREFCOMP, TAG_LANGUAGEPREFCOMP_END); 
    FS_XML_StartEndTag(pXmlParser, "cmapOverride",                 TAG_CMAPOVERRIDE, TAG_CMAPOVERRIDE_END); 
    FS_XML_StartTag(pXmlParser, "ComponentDef",                    TAG_COMPONENTDEF); 
    FS_XML_StartTag(pXmlParser, "Language",                        TAG_LANGUAGE); 
    FS_XML_StartTag(pXmlParser, "map",                             TAG_MAP); 
    FS_XML_StartTag(pXmlParser, "Name",                            TAG_NAME); 
    FS_XML_StartTag(pXmlParser, "UnicodeCharSet",                  TAG_UNICODECHARSET); 
    FS_XML_StartTag(pXmlParser, "Matrix",                          TAG_MATRIX); 

    /* Load the XML data into the CFE structure */
    parse_XML(pXmlParser, &data);

    /* free the parser */
    FS_XML_ExitParser(pState, pXmlParser);

    /* if the parser aborted before it finished processing the CFE is no good */
    if (data.iFinishedParsing == 1)
    {
        *ppCfe = pCfe;
        return CFE_SUCCESS;
    }
    else if (data.iFinishedParsing == 2)
    {
        CFE_unload(pCfe);
        return CFE_REQUIRED_ELEMENT_MISSING_ERROR;
    }
    else
    {
        CFE_unload(pCfe);
        return CFE_XML_PARSER_ERROR;
    }
}

