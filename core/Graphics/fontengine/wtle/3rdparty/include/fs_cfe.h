/****************************************************************************
 *  fs_cfe.h                                                                   *
 *                                                                          *
 *  Public interface for CFE library                                        *
 *                                                                          *
 *  Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.           *
 *                                                                          *
 *  Confidential information of Monotype Imaging Inc.                       *
 *                                                                          *
 ****************************************************************************/

#ifndef FS_CFE_H
#define FS_CFE_H

#include "fs_itype.h"        /* provides access to the iType API            */

#ifdef __cplusplus
extern "C" {
#endif

#define CFE_MAX_NAME_LENGTH 64
#define CFE_MAX_PATH_LENGTH 256

#define CFE_CACHE_CMAP
#define CFE_CACHE_SIZE 2048

/*****************************************************************************
 * Composite Font Types - CFE_TYPE
 * <GROUP cfestructs>
 */
typedef enum {
    CFE_TYPE_UNKNOWN,    /* Unknown type                  */
    CFE_TYPE_CFR,        /* Composite font representation */
    CFE_TYPE_LTT,        /* Linked font                   */
    CFE_TYPE_FALLBACK,   /* Fallback list                 */
    CFE_TYPE_FONT        /* Single font                   */
} CFE_TYPE;

/*****************************************************************************
 * Composite Font Error Codes - CfeErrorCode
 * <GROUP cfestructs>
 */
typedef enum {
    CFE_SUCCESS,                        /* success                            */
    CFE_INVALID_PARAMETER_ERROR,        /* invalid parameter (internal error) */
    CFE_FILE_NOT_FOUND_ERROR,           /* file not found                     */
    CFE_UNKNOWN_FILE_TYPE_ERROR,        /* unknown file type                  */
    CFE_MALLOC_ERROR,                   /* memory allocation error            */
    CFE_XML_PARSER_ERROR,               /* XML parsing error                  */
    CFE_REQUIRED_ELEMENT_MISSING_ERROR, /* required element missing           */
    CFE_INTERNAL_RENDERER_ERROR         /* iType font engine returned an error*/
} CfeErrCode;

/*****************************************************************************
 * Composite Font Location Callback - FontNameHandler
 *
 *  Description:
 *      User supplied callback function that can be used to locate component
 *      fonts either in memory or via a file path. Component font location 
 *      information is returned either in the user supplied <B>file_buffer</B>
 *      argument for file access or in the <B>address_p</B> argument for memory access. 
 *
 *      <TABLE>
 *      Argument                       Description
 *      ---------------------       ----------------------------
 *      pState                      iType state
 *      szCFEPath                   path to CFE file (used to determine relative path)
 *      szName                      CFC font name
 *      szLocationHint              CFC location hint
 *      pData                       generic user data
 *      file_buffer                 buffer to receive file name
 *      buffer_length               size of buffer to receive file name
 *      address_p                   returned pointer to font data in memory
 *      offset_p                    offset from memory pointer where font data starts
 *      length_p                    size of memory font data
 *      </TABLE>
 * <GROUP cfecallback>
 */
typedef CfeErrCode  (*FontNameHandler) (FS_STATE *pState,              /* iType state */
                                       const char* szCFEPath,          /* path to CFE file (for relative path) */
                                       const char* szName,             /* CFC font name */
                                       const char* szLocationHint,     /* CFC location hint */
                                       void *pData,                    /* generic user data */
                                       char *file_buffer,              /* buffer to receive file name */
                                       FS_ULONG buffer_length,         /* size of buffer to receive file name */
                                       void **address_p,               /* returned pointer to font data in memory */
                                       FS_ULONG *offset_p,             /* offset in above memory pointer where font data starts */
                                       FS_ULONG *length_p              /* size of memory font data */
                                       );

/******************************************************************************/

#ifdef CFE_CACHE_CMAP
typedef struct {
    FS_USHORT usUnicode;        /* Unicode value (if 0-0xFFFF) */
    FS_USHORT usGlyphID;        /* glyph ID to return */
    FS_USHORT usComponentIndex; /* component index the glyph ID came from */
    FS_USHORT usLangID;         /* the language ID used to find the glyphID (0 if language = NULL) */
} CFE_CMAP_CACHE;
#endif


/*****************************************************************************
 * Composite Font Metrics - CFEFontMetrics
 * (All values are optional)
 * <GROUP cfestructs>
 */
typedef struct
{
    FS_USHORT unitsPerEm;         /* effective font units per EM for CFE                       */
    FS_SHORT xMin;                /* minimal X-axis value of the glyph bounding boxes          */
    FS_SHORT yMin;                /* minimal Y-axis value of the glyph bounding boxes          */
    FS_SHORT xMax;                /* maximum X-axis value of the glyph bounding boxes          */
    FS_SHORT yMax;                /* maximum Y-axis value of the glyph bounding boxes          */
    FS_USHORT macStyle;           /* head maxStyle value                                       */
    FS_USHORT lowestRecPPEM;      /* smallest readable size expressed in pixels                */
    FS_SHORT ascender;            /* horizontal typographic ascent in font units               */
    FS_SHORT descender;           /* horizontal typographic descent in font units              */
    FS_SHORT lineGap;             /* horizontal typographic line gap in font units             */
    FS_SHORT vertTypoAscender;    /* vertical typographic ascent in font units                 */
    FS_SHORT vertTypoDescender;   /* vertical typographic descent in font units                */
    FS_SHORT vertTypoLineGap;     /* vertical typographic line gap in font units               */
    FS_USHORT advanceWidthMax;    /* maximum horizontal advance width  in font units           */
    FS_USHORT advanceHeightMax;   /* maximum vertical advance height in font units             */
    FS_SHORT minLeftSideBearing;  /* minimum left sidebearing in font units                    */
    FS_SHORT minRightSideBearing; /* minimum right sidebearing in font units                   */
    FS_SHORT minTopSideBearing;   /* minimum top sidebearing in font units                     */
    FS_SHORT minBottomSideBearing;/* minimum bottom sidebearing in font units                  */
    FS_SHORT xMaxExtent;          /* value of the formula (minLeftSideBearing + (xMax - xMin)) */
    FS_SHORT yMaxExtent;          /* value of the formula (minTopSideBearing + (yMax - yMin))  */
    FS_SHORT caretSlopeRise;      /* used to calculate the slope of the cursor                 */
    FS_SHORT caretSlopeRun;       /* used to calculate the slope of the cursor                 */
    FS_SHORT caretOffset;         /* amount by which a slanted highlight on a glyph needs to be shifted */
    FS_SHORT vertCaretSlopeRise;  /* used to calculate the slope of the cursor                          */
    FS_SHORT vertCaretSlopeRun;   /* used to calculate the slope of the cursor                          */
    FS_SHORT vertCaretOffset;     /* amount by which a slanted highlight on a glyph needs to be shifted */
    FS_FIXED italicAngle;         /* italic angle in counter-clockwise degrees from the vertical (16.16)*/
    FS_SHORT underlinePosition;   /* the top of the underline expressed in font units                   */
    FS_SHORT underlineThickness;  /* suggested value for the underline thickness in font units          */
    FS_ULONG isFixedPitch;        /* specifies whether glyphs are monospaced (non-zero) or proportional (zero) */
    FS_USHORT numGlyphs;          /* implied maximum number of glyphs in the CFE    */
    FS_USHORT weightClass;        /* visual weight of the glyphs in the CFE         */
    FS_USHORT widthClass;         /* relative aspect ratio of the glyphs in the CFE */
    FS_SHORT familyClass;         /* IBM font class and subclass parameter values   */

    FS_BYTE  flags[35];        /* flags to determine if a particular metrics data field is used or not */

} CFEFontMetrics;

/*****************************************************************************
 * Composite Font Matrix - CFEFontMatrix
 * <GROUP cfestructs>
 */
typedef struct CFEMatrix_
{
    float xx;  /* element [0,0] of 2x3 transform matrix in Postscript imaging model */
    float xy;  /* element [0,1] of 2x3 transform matrix in Postscript imaging model */
    float yx;  /* element [1,0] of 2x3 transform matrix in Postscript imaging model */
    float yy;  /* element [1,1] of 2x3 transform matrix in Postscript imaging model */
    float tx;  /* element [2,0] of 2x3 transform matrix in Postscript imaging model */
    float ty;  /* element [2,1] of 2x3 transform matrix in Postscript imaging model */

    FS_USHORT   flags; /* bit flags to determine if the matrix is empty or full - 0 or binary '111111' (0x3F) */

} CFEMatrix;

/*****************************************************************************
 * Composite Font Name  - NameInfo
 * <GROUP cfestructs>
 */
typedef struct NameInfo_
{
    FS_SHORT iType;      /* name ID */
    char szString[64];   /* name string */
    char szLanguage[16]; /* optional BCP 47 tag that identifies the language of the name string */

    /* --- data below this line will not be written to binary file --- */

    FS_USHORT flags; /* bit flags to determine if required data set */

    /* for linked list */
    struct NameInfo_  *next;
} NameInfo;

typedef struct UnicodeRange_
{
    FS_ULONG ulFirst;
    FS_ULONG ulLast;

    /* --- data below this line will not be written to binary file --- */

    /* for linked list */
    struct UnicodeRange_  *next;
} UnicodeRange;

typedef struct cmapOverride_
{
    FS_ULONG  ulUnicode;
    char      szUnicodeName[CFE_MAX_NAME_LENGTH];
    FS_USHORT usGlyphID;
    char      szGlyphName[CFE_MAX_NAME_LENGTH];

    /* --- data below this line will not be written to binary file --- */

    FS_USHORT flags; /* bit flags to determine if required data set */

    /* for linked list */
    struct cmapOverride_  *next;
} cmapOverride;

/*****************************************************************************
 * Composite Font Component - CFC
 * <GROUP cfestructs>
 */
typedef struct CFC_ 
{
    /* name from the CFR data */
    char            szName[CFE_MAX_NAME_LENGTH];

    /* location hint for component name - URL, path, etc. */
    char            szLocationHint[CFE_MAX_PATH_LENGTH];

    /* component tracking as a percentage (future use) */
    float           trackingValue;

    /* linked list of Unicode ranges to use this font */
    FS_USHORT       iRangeCount;     /* count of ranges */
    
    /* linked list of cmap overrides for this font */
    FS_USHORT       iOverrideCount;     /* count of overrides */

    /* transformational matrix for this component (future use) */
    CFEMatrix       Matrix;

    /* --- data below this line will not be written to binary file --- */

    /* parent iType state */
    FS_STATE        *pState;

    char            szPath[CFE_MAX_PATH_LENGTH];  /* file path for iType to load */
    void            *pFontMem;    /* memory location for iType to load */

    char            szFsName[MAX_FONT_NAME_LEN]; /* name returned from iType load */

    UnicodeRange    *pUnicodeRanges;
    cmapOverride    *pCmapOverrides;

    FS_USHORT       sPlatform;      /* for set_cmap */
    FS_USHORT       sEncoding;      /* for set_cmap */
} CFC;

typedef struct CDef_ 
{
    char            szLanguage[16];     /* language for this node - could be empty */
    FS_USHORT       langID;             /* id for the language 0=null */
    CFC             *pCfc;              /* CFC node */

    FS_USHORT       iListIndex;         /* which list is this in - could be 0 for no list */

    struct CDef_    *next;
} CDef;

/*****************************************************************************
 * Composite Font Element - CFE
 * <GROUP cfestructs>
 */
typedef struct
{
    char            szName[64];     /* name of CFE */
    char            szVersion[16];  /* version */
    CFE_TYPE        type;           /* CFE type */

    FS_USHORT       iNameInfoCount; /* count of name info items */
    FS_USHORT       iCfcCount;      /* count of CFCs */

    CFEFontMetrics  MetricsCFC;     /* metrics from CFC */
    CFEFontMetrics  Metrics;        /* optional CFR metrics from FontMetrics */
    CFC             *pMetricsCfc;   /* CFC node used for metrics */

    /* --- data below this line will not be written to binary file --- */

    FS_STATE        *pState;        /* iType state */

    char            szPath[CFE_MAX_PATH_LENGTH];    /* file path */

    FontNameHandler fnHandler;      /* component font name handler */
    void            *pHandlerData;  /* data for the handler */

    NameInfo        *pNameInfoList; /* Name info linked list */

    CDef            *pCDefList;     /* Component definition linked list */

    FS_BOOLEAN      bHasLanguage;   /* flag = true if any component part of a language list */

    FS_USHORT       sPlatform;      /* for set_cmap */
    FS_USHORT       sEncoding;      /* for set_cmap */

    CFC             *currentCfc;

#ifdef CFE_CACHE_CMAP
    CFE_CMAP_CACHE  *cmap_cache;      /* cmap cache unicode & glyph index values  */
    FS_USHORT       cmap_cache_mod;
#endif

} CFE;

/*****************************************************************************
 *
 *  Constructs and loads a composite font element given a file path or memory pointer
 *
 *  Description:
 *      This function allocates a new CFE and loads it with data from a CFR file.
 *      The CFR file can be specified via a file path or memory location and can 
 *      be in either XML format or binary format. An optional FontNameHandler function
 *      can be specified to convert component font names into font locations.
 *
 *  Parameters:
 *      pState      - [in]  pointer to FS_STATE structure
 *      path        - [in]  path name of CFR when CFR is file system based.
 *                          If memptr is defined this argument should be NULL.
 *      memptr      - [in]  address of CFR when CFR is memory-mapped in ROM or RAM.
 *                          If path is defined then this argument should be NULL.
 *      memsize     - [in]  size of CFR data in memory.
 *      handler     - [in]  FontNameHandler function to convert component names to locations.
 *      handlerData - [in]  private data that the FontNameHandler may define and use 
 *      ppCfe       - [out] pointer to CFE that is created
 *
 *  Return value:
 *      CFE error code
 * 
 *    See Also:
 *      CFE_unload()
 *
 *  <GROUP cfeload>
 */
CfeErrCode  CFE_load(FS_STATE *pState, char *path, void *memptr, FS_ULONG memsize, FontNameHandler handler, void *handlerData, CFE **ppCfe);

/*****************************************************************************
 *
 *  Unloads and destroys a composite font element
 *
 *  Description:
 *      This function unloads a CFE and destroys it. 
 *
 *      All memory associated with the CFE is freed.
 *
 *  Parameters:
 *      pCfe   - [in] pointer to CFE to be destroyed
 *
 *  Return value:
 *      CFE error code
 * 
 *    See Also:
 *      CFE_load()
 *
 *  <GROUP cfeload>
 */
CfeErrCode  CFE_unload(CFE *pCfe);

/* CFE data access functions */

/*****************************************************************************
 *
 *  Gets the name of the CFE
 *
 *  Description:
 *      This function returns the name of the CFE in a pre-allocated 
 *      buffer of specified length. The string will be truncated if it exceeds 
 *      the length of the buffer provided.
 *
 *  Parameters:
 *      pCfe        - [in]  pointer to CFE
 *      pName       - [out] pointer to pre-allocated character array
 *      len         - [in]  length of pre-allocated character array
 *
 *  Return value:
 *      CFE error code
 * 
 *  <GROUP cfeaccess>
 */
CfeErrCode  CFE_get_name(CFE *pCfe, char *pName, FS_USHORT len);

/*****************************************************************************
 *
 *  Gets the CFE version string
 *
 *  Description:
 *      This function returns the version string of the CFE in a pre-allocated 
 *      buffer of specified length. The string will be truncated if it exceeds 
 *      the length of the buffer provided.
 *
 *  Parameters:
 *      pCfe        - [in]  pointer to CFE
 *      pVersion    - [out] pointer to pre-allocated character array
 *      len         - [in]  length of pre-allocated character array
 *
 *  Return value:
 *      CFE error code
 * 
 *  <GROUP cfeaccess>
 */
CfeErrCode  CFE_get_version(CFE *pCfe, char *pVersion, FS_USHORT len);

/*****************************************************************************
 *
 *  Gets the type of an existing CFE
 *
 *  Description:
 *      This function returns the type of the CFE in terms of an CFR_TYPE enum.
 *
 *  Parameters:
 *      pCfe        - [in]  pointer to CFE
 *      pType       - [out] CFE type
 *
 *  Return value:
 *      CFE error code
 *
 *  Notes:
 *      Only CFE_TYPE_CFR is supported at this time.
 * 
 *  <GROUP cfeaccess>
 */
CfeErrCode  CFE_get_type(CFE *pCfe, CFE_TYPE *pType);

/*****************************************************************************
 *
 *  Gets the composite font type of a file or memory address
 *
 *  Description:
 *      This function returns the type of the CFE found in a file or memory 
 *      location. The type is returned in terms of an CFE_TYPE enum.
 *
 *  Parameters:
 *      path        - [in]  path name of CFR when CFR is file system based.
 *                          If memptr is defined this argument should be NULL.
 *      memptr      - [in]  address of CFR when CFR is memory-mapped in ROM or RAM.
 *                          If path is defined then this argument should be NULL.
 *      memsize     - [in]  size of CFR data in memory.
 *      pState      - [in]  pointer to FS_STATE structure
 *      pType       - [out] CFE type
 *
 *  Return value:
 *      CFE error code
 * 
 *  Notes:
 *      Only CFE_TYPE_CFR is supported at this time.
 *
 *  <GROUP cfeaccess>
 */
CfeErrCode  CFE_get_file_type(char *path, void *memptr, FS_ULONG memsize, FS_STATE *pState, CFE_TYPE *pType);

/*****************************************************************************
 *
 *  Gets the font metrics for a CFE
 *
 *  Description:
 *      This function returns the font metrics for a CFE. 
 *
 *  Parameters:
 *      pCfe        - [in]  pointer to CFE
 *      szLanguage  - [in]  language string for desired metrics component
 *      pMetrics    - [out] pointer to CFEFontMetrics structure
 *
 *  Return value:
 *      CFE error code
 *
 *  <GROUP cfeaccess>
 */
CfeErrCode  CFE_get_metrics(CFE *pCfe, char *szLanguage, CFEFontMetrics *pMetrics);

/*****************************************************************************
 *
 *  Gets the CFC used to get the font metrics for a CFE
 *
 *  Description:
 *      This function returns the CFC used to get the font metrics for a CFE. 
 *
 *  Parameters:
 *      pCfe            - [in]  pointer to CFE
 *      szLanguage      - [in]  language string for desired metrics component
 *      ppCfc           - [out] pointer to component CFC used for metrics
 *      pComponentIndex - [out] component index for the CFC used for metrics
 *
 *  Return value:
 *      CFE error code
 *
 *  <GROUP cfeaccess>
 */
CfeErrCode  CFE_get_metrics_CFC(CFE *pCfe, char *szLanguage, CFC **ppCfc, FS_USHORT *pComponentIndex);

/*****************************************************************************
 *
 *  Gets the number of components in a CFE
 *
 *  Description:
 *      This function returns the number of components in a CFE.
 *
 *  Parameters:
 *      pCfe        - [in]  pointer to CFE
 *      pCount      - [out] count of components in CFE
 *
 *  Return value:
 *      CFE error code
 *
 *
 *  <GROUP cfecomponentindex>
 */
CfeErrCode  CFE_get_component_count(CFE *pCfe, FS_USHORT *pCount);

/*****************************************************************************
 *
 *  Gets a component from a CFE
 *
 *  Description:
 *      This function returns a CFC component using an index into the CFE.
 *      Component indices are numbered starting from zero.
 *
 *  Parameters:
 *      pCfe            - [in]  pointer to CFE
 *      componentIndex  - [in]  component index into the CFE
 *      ppCfc           - [out] pointer to component CFC
 *
 *  Return value:
 *      CFE error code
 *
 *
 *  See also:
 *      CFE_get_component_count()
 *
 *  <GROUP cfecomponentindex>
 */
CfeErrCode  CFE_get_CFC_from_component_index(CFE *pCfe, FS_USHORT componentIndex, CFC **ppCfc);

/*****************************************************************************
 *
 *  Gets the component index for a particular component within a CFE
 *
 *  Description:
 *      This function returns the component index for a given CFC. The 
 *      component index is for the entire set of components within the CFE.
 *      Component indices are numbered starting from zero.
 *
 *  Parameters:
 *      pCfe             - [in]  pointer to CFE
 *      pCfc             - [in]  pointer to a CFC
 *      pComponentIndex  - [out] component index for the CFC
 *
 *  Return value:
 *      CFE error code
 *
 *  See also:
 *      CFE_get_component_count(), CFE_get_CFC_from_component_index()
 *
 *  <GROUP cfecomponentindex>
 */
CfeErrCode  CFE_get_component_index_from_CFC(CFE *pCfe, CFC *pCfc, FS_USHORT *pComponentIndex);

/*****************************************************************************
 *
 *  Gets the glyph index and component that corresponds to a Unicode code point
 *  and language preference
 *
 *  Description:
 *      This function searches the CFE for the component that contains the
 *      specified Unicode code point given a language preference. It returns
 *      the component and the glyph index into that component for the code point.
 *
 *      A language preferred list is specified by a language string which may 
 *      be NULL. If the language string is NULL, the list consists of the 
 *      entire set of components within the CFE. 
 *       
 *  Parameters:
 *      pCfe            - [in]  pointer to CFE
 *      ulUnicode       - [in]  Unicode code point (32-bit)
 *      szLanguage      - [in]  language string for desired list
 *      pGlyphID        - [out] glyph index of code point within component CFC
 *      ppCfc           - [out] pointer to component CFC
 *      pComponentIndex - [out] component index of CFC
 *
 *  Return value:
 *      CFE error code
 *
 *  Notes:
 *      if szLanguage is NULL, language list is considered to be the entire CFE
 *
 *  See also:
 *      CFE_get_unicode_data_variant()
 *
 *  <GROUP cfeunicode>
 */
CfeErrCode  CFE_get_unicode_data(CFE *pCfe, FS_ULONG ulUnicode, char *szLanguage, 
                                 FS_USHORT *pGlyphID, CFC **ppCfc, FS_USHORT *pComponentIndex);

/*****************************************************************************
 *
 *  Gets the glyph index and component that corresponds to a Unicode code point
 *  with a ideographic variation selector and language preference
 *
 *  Description:
 *      This function searches the CFE for the component that contains the
 *      specified Unicode code point given an ideographic variation selector and
 *      a language preference. It returns the component and the glyph index into 
 *      that component for the code point.
 *
 *      Some fonts have a special cmap (format 14) for getting Ideographic
 *      Variations of glyphs. See iType's FS_map_char_variant().
 *      The variant cmap defines the mapping used to retrieve these variations.
 *      The variant selector specified determines which variant to use.
 *
 *      A language preferred list is specified by a language string which may 
 *      be NULL. If the language string is NULL, the list consists of the 
 *      entire set of components within the CFE. 
 *       
 *  Parameters:
 *      pCfe            - [in]  pointer to CFE
 *      ulUnicode       - [in]  Unicode code point (32-bit)
 *      ulUnicodeVariationSelector - [in] ideographic variation selector
 *      szLanguage      - [in]  language string for desired list
 *      pGlyphID        - [out] glyph index of code point within component CFC
 *      ppCfc           - [out] pointer to component CFC
 *      pComponentIndex - [out] component index of CFC
 *
 *  Return value:
 *      CFE error code
 *
 *  Notes:
 *      if szLanguage is NULL, language list is considered to be the entire CFE.
 *
 *      if ulUnicodeVariationSelector is 0, the default variant is always returned.
 *
 *  See also:
 *      CFE_get_unicode_data()
 *
 *  <GROUP cfeunicode>
 */
CfeErrCode  CFE_get_unicode_data_variant(CFE *pCfe, FS_ULONG ulUnicode, FS_ULONG ulUnicodeVariationSelector, char *szLanguage, 
                                         FS_USHORT *pGlyphID, CFC **ppCfc, FS_USHORT *pComponentIndex);

/*****************************************************************************
 *
 *  Gets the glyph index into a component that corresponds to a Unicode code point.
 *
 *  Description:
 *      This function searches a CFC for the specified Unicode code point.
 *      The component CFC is identified by its component index.
 *       
 *  Parameters:
 *      pCfe            - [in]  pointer to CFE
 *      ulUnicode       - [in]  Unicode code point (32-bit)
 *      ComponentIndex  - [in]  component index of CFC to search within
 *      pGlyphID        - [out] glyph index of code point within component CFC
 *
 *  Return value:
 *      CFE error code
 *
 *
 *  See also:
 *      CFE_get_unicode_data()
 *
 *  <GROUP cfeunicode>
 */
CfeErrCode  CFE_get_unicode_data_for_index(CFE *pCfe, FS_ULONG ulUnicode, FS_USHORT ComponentIndex, FS_USHORT *pGlyphID);

/*****************************************************************************
 *
 *  Gets an array of glyph indices and the component that corresponds to 
 *  an array of Unicode code points and language preference
 *
 *  Description:
 *      This function searches the CFE for the component that contains all the
 *      specified Unicode code points given a language preference. It returns
 *      the component and the glyph indices into that component for the code points.
 *      If all are not found it returns the first component with the most Unicode code points.
 *
 *      A language preferred list is specified by a language string which may 
 *      be NULL. 
 *       
 *  Parameters:
 *      pCfe            - [in]  pointer to CFE
 *      ulUnicodes      - [in]  array of 1-4 Unicode code points (32-bit)
 *      szLanguage      - [in]  language string for desired list
 *      usGlyphIDs      - [out] array of 1-4 glyph indices of code points within component CFC
 *      ppCfc           - [out] pointer to component CFC
 *      pComponentIndex - [out] component index of CFC
 *
 *  Return value:
 *      CFE error code
 *
 *  See also:
 *      CFE_get_unicode_data()
 *
 *  <GROUP cfeunicode>
 */
CfeErrCode  CFE_get_unicode_data_array(CFE *pCfe, FS_ULONG ulUnicodes[4], char *szLanguage, FS_USHORT usGlyphIDs[4], CFC **ppCfc, FS_USHORT *pComponentIndex);

/*****************************************************************************
 *
 *  Sets the component to be the current font in use by iType
 *
 *  Description:
 *      This function sets the CFC component font to be the current font in iType.
 *
 *  Parameters:
 *      pCfe             - [in]  pointer to CFE
 *      pCfc             - [in]  pointer to a CFC
 *
 *  Return value:
 *      CFE error code
 *
 *  <GROUP cfeset>
 */
CfeErrCode  CFE_set_font_CFC(CFE *pCfe, CFC *pCfc);

/*****************************************************************************
 *
 *  Sets the current font in use by iType according to the component index
 *
 *  Description:
 *      This function sets the CFC component font specified by a component index
 *      to be the current font in iType.
 *
 *  Parameters:
 *      pCfe             - [in]  pointer to CFE
 *      componentIndex   - [in]  component index of CFC
 *
 *  Return value:
 *      CFE error code
 *
 *  See also:
 *      CFE_get_component_index_from_CFC()
 *
 *  <GROUP cfeset>
 */
CfeErrCode  CFE_set_font_index(CFE *pCfe, FS_USHORT componentIndex);

/*****************************************************************************
 *
 *  Sets the cmap platform and encoding values for all fonts
 *
 *  Description:
 *      This function sets the cmap platform and encoding for the entire CFE.
 *
 *  Parameters:
 *      pCfe          - [in]  pointer to CFE
 *      cmapPlatform  - [in]  cmap platform 
 *      cmapEncoding  - [in]  cmap encoding 
 *
 *  Return value:
 *      CFE error code
 *
 *  <GROUP cfeset>
 */
CfeErrCode  CFE_set_cmap(CFE *pCfe, FS_USHORT cmapPlatform,  FS_USHORT cmapEncoding);

#ifdef __cplusplus
}
#endif

#endif /* FS_CFE_H */
