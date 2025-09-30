/*
	slim_widget_config_xml.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_widget_config_xml.h
 */

#ifndef SLIM_WIDGET_CONFIG_XML_H
#define SLIM_WIDGET_CONFIG_XML_H

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

/* Macros */

#ifndef SLIM_WIDGET_DEFAULT_WIDTH 
#define SLIM_WIDGET_DEFAULT_WIDTH 150
#endif /* SLIM_WIDGET_DEFAULT_WIDTH */
#ifndef SLIM_WIDGET_DEFAULT_HEIGHT
#define SLIM_WIDGET_DEFAULT_HEIGHT 300
#endif /* SLIM_WIDGET_DEFAULT_HEIGHT */

#define SLIM_WIDGET_NS_W3C (SLIM_T("http://www.w3.org/ns/widgets"))
#ifdef SLIM_CONFIG_USE_BONDI
#define SLIM_WIDGET_NS_BONDI (SLIM_T("http://bondi.omtp.org/ns/widgets"))
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
#define SLIM_WIDGET_NS_JIL11 (SLIM_T("http://www.jil.org/ns/widgets"))
#define SLIM_WIDGET_NS_JIL12 (SLIM_T("http://www.jil.org/ns/widgets1.2"))
#define SLIM_WIDGET_CONTENT_DEFAULT_SRC (SLIM_T("index.html"))
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

#define WidgetConfigXMLParser_IsWidgetsNS(ns)							\
(slim_ss_streq_cs((ns)->s, (ns)->len, SLIM_WIDGET_NS_W3C))

#define WidgetConfigXMLParser_IsBONDINS(ns)							\
(slim_ss_streq_cs((ns)->s, (ns)->len, SLIM_WIDGET_NS_BONDI))

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
#define WidgetConfigXMLParser_IsJIL11NS(ns)							\
(slim_ss_streq_cs((ns)->s, (ns)->len, SLIM_WIDGET_NS_JIL11))

#define WidgetConfigXMLParser_IsJIL12NS(ns)							\
(slim_ss_streq_cs((ns)->s, (ns)->len, SLIM_WIDGET_NS_JIL12))
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

/* Debug Symbols */

#ifdef SLIM_CONFIG_DEBUG

/*
 * Define the following symbol if you want to use WidgetConfigXMLParser_TEST() in order to do unit
 * test for the config.xml parser when you modify the config.xml parser.
 */
#define SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST

#endif /* SLIM_CONFIG_DEBUG */

/* TWidgetConfigXMLInfo */

struct TWidgetConfigIconXMLInfo_ {
	TString fSrc;	/* XPath: /widget/icon/@src */
};
typedef struct TWidgetConfigIconXMLInfo_ TWidgetConfigIconXMLInfo;

/* fPermissionFlag */
#define SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK 0x00000001
#define SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN  0x00000002
struct TWidgetConfigAccessXMLInfo_ {
	slim_int fPermissionFlag;	/* XPath: /widget/access/@xxx */
};
typedef struct TWidgetConfigAccessXMLInfo_ TWidgetConfigAccessXMLInfo;

struct TWidgetConfigAuthorXMLInfo_ {
	TString fURL;	/* XPath: /widget/author[n]/@url */
	TString fEmail;	/* XPath: /widget/author[n]/@email */
	TString fText;	/* XPath: /widget/author[n]/text() */
};
typedef struct TWidgetConfigAuthorXMLInfo_ TWidgetConfigAuthorXMLInfo;

struct TWidgetConfigLicenseXMLInfo_ {
	TString fHref;	/* XPath: /widget/license[n]/@href */
	TString fText;	/* XPath: /widget/license[n]/text() */
};
typedef struct TWidgetConfigLicenseXMLInfo_ TWidgetConfigLicenseXMLInfo;

struct TWidgetConfigFeatureXMLInfo_ {
	TString   fName;		/* XPath: /widget/features[n]/@name */
	slim_bool fRequired;	/* XPath: /widget/features[n]/@required */
};
typedef struct TWidgetConfigFeatureXMLInfo_ TWidgetConfigFeatureXMLInfo;

#ifdef SLIM_CONFIG_USE_BONDI
struct TWidgetConfigBONDINetworkAccessXMLInfo_ {
	TString fURI;	/* XPath: /widget/network-access/@host */
	slim_bool fSubdomains;	/* XPath: /widget/network-access/@subdomains */
};
typedef struct TWidgetConfigBONDINetworkAccessXMLInfo_ TWidgetConfigBONDINetworkAccessXMLInfo;
#endif /* SLIM_CONFIG_USE_BONDI */

struct TWidgetConfigNetAccessXMLInfo_ {
	TString fHost;	/* XPath: /widget/xwidget[1]/security[n]/netaccess[m]/@host */
	TString fPort;	/* XPath: /widget/xwidget[1]/security[n]/netaccess[m]/@port */
};
typedef struct TWidgetConfigNetAccessXMLInfo_ TWidgetConfigNetAccessXMLInfo;

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
struct TWidgetConfigDisplayXMLInfo_ {
	TString  fType;				/* XPath: /widget/xwidget/display[n]/@type */
	slim_int fWidth;			/* XPath: /widget/xwidget/display[n]/@width */
	slim_int fHeight;			/* XPath: /widget/xwidget/display[n]/@height */
	slim_int fMaximizedWidth;	/* XPath: /widget/xwidget/display[n]/@maximizedwidth */
	slim_int fMaximizedHeight;	/* XPath: /widget/xwidget/display[n]/@maximizedheight */
};
typedef struct TWidgetConfigDisplayXMLInfo_ TWidgetConfigDisplayXMLInfo;
#endif

struct TWidgetConfigPreferenceXMLInfo_ {
	TString fName;				/* XPath: /widget/preference[n]/@name */
	TString fValue;				/* XPath: /widget/preference[n]/@value */
	slim_bool fReadonly;		/* XPath: /widget/preference[n]/@readonly */
};
typedef struct TWidgetConfigPreferenceXMLInfo_ TWidgetConfigPreferenceXMLInfo;

struct TWidgetConfigContentXMLInfo_ {
	TString fSrc;				/* XPath: /widget/content/@src */
	TString fType;				/* XPath: /widget/content/@type */
	TString fEncoding;			/* XPath: /widget/content/@encoding */
};
typedef struct TWidgetConfigContentXMLInfo_ TWidgetConfigContentXMLInfo;

#ifdef SLIM_CONFIG_USE_JIL_SILVER
struct TWidgetConfigJILMaximumXMLInfo_ {
	slim_int fWidth;			/* XPath: /widget/widget/maximum_display_mode/@width */
	slim_int fHeight;			/* XPath: /widget/widget/maximum_display_mode/@height */
};
typedef struct TWidgetConfigJILMaximumXMLInfo_ TWidgetConfigJILMaximumXMLInfo;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

struct TWidgetConfigXWidgetXMLInfo_ {
	slim_int fMaximizedWidth;		/* XPath: /widget/xwidget/@maximizedwidth */
	slim_int fMaximizedHeight;		/* XPath: /widget/xwidget/@maximizedheight */
	TString fProfile;				/* XPath: /widget/xwidget/@profile */
	TString fDistributeURL;			/* XPath: /widget/xwidget/@distributeurl */
	slim_int fNetAccesses;			/* XPath: count(/widget/xwidget[1]/security/netaccess) */
	slim_vhandle fNetAccessList;	/* XPath: /widget/xwidget[1]/security/netaccess */
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	slim_int fDisplays;			/* XPath: count(/widget/xwidget[1]/display) */
	slim_vhandle fDisplayList;		/* XPath: /widget/xwidget[1]/display */
#endif
};
typedef struct TWidgetConfigXWidgetXMLInfo_ TWidgetConfigXWidgetXMLInfo;


/*
 * widget engine version of a content
 */
enum {
	SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW2X = 0,
	SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30,
	SLIM_WIDGET_CONTENT_ENGINE_VERSIONS
};

#define SLIM_WIDGET_VIEWMODES_SIZE 6

enum {
	SLIM_WIDGET_VIEWMODES_VALUE_NONE = 0,
	SLIM_WIDGET_VIEWMODES_VALUE_FLOATING,
	SLIM_WIDGET_VIEWMODES_VALUE_ALL,
	SLIM_WIDGET_VIEWMODES_VALUE_APPLICATION,
	SLIM_WIDGET_VIEWMODES_VALUE_FULLSCREEN,
	SLIM_WIDGET_VIEWMODES_VALUE_MINI,
	SLIM_WIDGET_VIEWMODES_VALUE_DOCKED,
	SLIM_WIDGET_VIEWMODES_VALUES
};

#ifdef SLIM_CONFIG_USE_BONDI
struct TWidgetConfigBONDIXMLInfo_ {
	slim_int fNetworkAccesses;				/* XPath: count(/widget/network-access) */
	slim_vhandle fNetworkAccessList;		/* XPath: /widget/network-access */
};
typedef struct TWidgetConfigBONDIXMLInfo_ TWidgetConfigBONDIXMLInfo;
#endif /* SLIM_CONFIG_USE_BONDI */

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
struct TWidgetConfigJILXMLInfo_ {
	slim_int fDummy; /* for empty structure */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	TWidgetConfigJILMaximumXMLInfo fJILMaximum;	/* XPath: /widget/maximum_display_mode */
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
};
typedef struct TWidgetConfigJILXMLInfo_ TWidgetConfigJILXMLInfo;
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

/*
 * TWidgetConfigXMLInfo contains information about config.xml of a widget content.
 */
struct TWidgetConfigXMLInfo_ {
	TString fID;							/* XPath: /widget/@id */
	TString fVersion;						/* XPath: /widget/@version */
	slim_int fWidth;						/* XPath: number(/widget/@width) */
	slim_int fHeight;						/* XPath: number(/widget/@height) */
	TString fStart;							/* XPath: /widget/@start */
	TString fTitle;							/* XPath: /widget/title[1]/text() */
	TString fShort;							/* XPath: /widget/name[1]/@short */
	slim_int fViewmodeTokens;						/* token count of /widget/@viewmodes */
	slim_int fViewmode[SLIM_WIDGET_VIEWMODES_SIZE];	/* XPath: /widget/@viewmodes */
	TString fDescription;					/* XPath: /widget/description[1]/text() */
	TWidgetConfigIconXMLInfo fIcon;			/* XPath: /widget/icon[1] */
	TWidgetConfigAccessXMLInfo fAccess;		/* XPath: /widget/access[1] */
	slim_int fAuthors;						/* XPath: count(/widget/author) */
	slim_vhandle fAuthorList;				/* XPath: /widget/author */
	slim_int fLicenses;						/* XPath: count(/widget/license) */
	slim_vhandle fLicenseList;				/* XPath: /widget/license */
	TWidgetConfigContentXMLInfo fContent;	/* XPath: /widget/content[1] */
	slim_int fFeatures;						/* XPath: count(/widget/feature) */
	slim_vhandle fFeatureList;				/* XPath: /widget/feature */
	slim_int fEngineVersion;				/* guessed engine version in config.xml */
	TWidgetConfigXWidgetXMLInfo fXWidget;	/* XPath: /widget/xwidget[1] */
	slim_int fPreferences;					/* XPath: count(/widget/preference) */
	slim_vhandle fPreferenceList;			/* XPath: /widget/preference */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	slim_bool fNocursorFound;						/* XPath: /widget/nocursor */
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#ifdef SLIM_CONFIG_USE_BONDI
	TWidgetConfigBONDIXMLInfo fBondiInfo;	/* config xml info of bondi */
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	TWidgetConfigJILXMLInfo fJilInfo;		/* config xml info of jil */
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
};
typedef struct TWidgetConfigXMLInfo_ TWidgetConfigXMLInfo;

typedef slim_int (*TWidgetConfigNS_StartElementProc)(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname, TXMLAttributes *in_attr);
typedef slim_int (*TWidgetConfigNS_EndElementProc)(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname);
typedef slim_int (*TWidgetConfigNS_CharactersProc)(TXMLContentHandler *in_handler,
	slim_char *in_str, slim_int in_off, slim_int in_len);

struct TWidgetConfigNSMethodInfo_ {
	slim_char *fNameSpaceUri;
	TWidgetConfigNS_StartElementProc fStartElementProc;
	TWidgetConfigNS_EndElementProc fEndElementProc;
	TWidgetConfigNS_CharactersProc fCharactersProc;
};
typedef struct TWidgetConfigNSMethodInfo_ TWidgetConfigNSMethodInfo;

/**
 * Initializes a TWidgetConfigXMLInfo instance
 *
 * @param  self  TWidgetConfigXMLInfo instance
 *
 * @return  None
 *
 * It is necessary to call this API in order to initialize the TWidgetConfigXMLInfo instance before
 * using the instance.
 */
SLIM_API void TWidgetConfigXMLInfo_Initialize(TWidgetConfigXMLInfo *self);

/**
 * Finalizes a TWidgetConfigXMLInfo instance
 *
 * @param  self  TWidgetConfigXMLInfo instance
 *
 * @return  None
 *
 * It is necessary to call this API in order to finalize the TWidgetConfigXMLInfo instance when the
 * instance is useless.
 */
SLIM_API void TWidgetConfigXMLInfo_Finalize(TWidgetConfigXMLInfo *self);

/**
 * Retrieve an information of the author in config.xml
 *
 * @param       self        TWidgetConfigXMLInfo instance
 * @param[in]   in_index    index of the author information to be retrived
 * @param[out]  out_author  TWidgetConfigAuthorXMLInfo instance
 *
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigXMLInfo_GetAuthorXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigAuthorXMLInfo *out_author);

/**
 * Retrieve an information of the license in config.xml
 *
 * @param       self         TWidgetConfigXMLInfo instance
 * @param[in]   in_index     index of the license information to be retrived
 * @param[out]  out_license  TWidgetConfigLicenseXMLInfo instance
 *
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigXMLInfo_GetLicenseXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigLicenseXMLInfo *out_license);

/**
 * Retrieve an information of the feature in config.xml
 *
 * @param       self        TWidgetConfigXMLInfo instance
 * @param[in]   in_index    index of the feature information to be retrived
 * @param[out]  out_author  TWidgetConfigFeatureXMLInfo instance
 *
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigXMLInfo_GetFeatureXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigFeatureXMLInfo *out_feature);

/**
 * Retrieve an information of the netaccess in config.xml
 *
 * @param       self           TWidgetConfigXMLInfo instance
 * @param[in]   in_index       index of the netaccess information to be retrived
 * @param[out]  out_netaccess  TWidgetConfigNetAccessXMLInfo instance
 *
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigXMLInfo_GetNetAccessXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigNetAccessXMLInfo *out_netaccess);

#ifdef SLIM_CONFIG_USE_BONDI
/**
 * Retrieve an information of the network-access in config.xml
 *
 * @param       self               TWidgetConfigXMLInfo instance
 * @param[in]   in_index           index of the netaccess information to be retrived
 * @param[out]  out_networkaccess  TWidgetConfigBONDINetworkAccessXMLInfo instance
 *
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(TWidgetConfigBONDIXMLInfo *self, slim_int in_index,
	TWidgetConfigBONDINetworkAccessXMLInfo *out_networkaccess);
#endif /* SLIM_CONFIG_USE_BONDI */

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
/**
 * Retrieve an information of the display in config.xml
 *
 * @param       self              TWidgetConfigXMLInfo instance
 * @param[in]   in_index          index of the display information to be retrived
 * @param[out]  out_display_info  TWidgetConfigDisplayXMLInfo instance
 *
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigXMLInfo_GetDisplayXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index, TWidgetConfigDisplayXMLInfo *out_display_info);
#endif

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
/**
 * @retval  SLIM_E_OK     Successed
 * @retval  SLIM_E_INVAL  Invalid index
 */
SLIM_API slim_int TWidgetConfigXMLInfo_GetPreferenceXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigPreferenceXMLInfo *out_preference);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

/**
 * Clones a TWidgetConfigXMLInfo instance
 *
 * @param       self      TWidgetConfigXMLInfo instance to be cloned
 * @param[out]  out_info  TWidgetConfigXMLInfo instance
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 */
SLIM_API slim_bool TWidgetConfigXMLInfo_Clone(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info);

/* TWidgetConfigXMLParserClass */

struct TWidgetConfigXMLParserClass_ {
	TXMLTokenizerClass fTokenizerClass;
	TTextXMLReaderClass fReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
};
typedef struct TWidgetConfigXMLParserClass_ TWidgetConfigXMLParserClass;

/* TWidgetConfigXMLParserClass */

enum {
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_NONE = 0,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_TITLE,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_DESCRIPTION,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ICON,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ACCESS,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_AUTHOR,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_LICENSE,
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_CONTENT,
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_FEATURE,
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_DISPLAY,
#endif
#ifdef SLIM_CONFIG_USE_BONDI
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_BONDI_NETWORK_ACCESS,
#endif
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_IGNORE_ELEMENTS,
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL	/* for Opera Widgets */
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_WIDTH,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_HEIGHT,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID_NAME,
#endif
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_PREFERENCE,
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_MAXIMUM,
	SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_NOCURSOR,
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	SLIM_WIDGET_CONFIG_XML_PARSER_STATES
};

enum {
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_TITLE       = 0x00000001,
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_DESCRIPTION = 0x00000002,
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_ICON        = 0x00000004,
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_ACCESS      = 0x00000008,
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_XWIDGET     = 0x00000010,
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_WIDGET      = 0x00000020,
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_CONTENT     = 0x00000040,
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_MAXIMUM     = 0x00000080,
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_NOCURSOR    = 0x00000100,
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_tail		/* Don't use it. It's a dummy symbol. */
};

/**
 * Initializes a TWidgetConfigXMLParserClass instance
 *
 * @param  in_class  TWidgetConfigXMLParserClass instance
 *
 * @return  None
 *
 * This API initializes a TWidgetConfigXMLParserClass instance. This API must be called before
 * TWidgetConfigXMLParser_Initialize() is called. WidgetConfigXMLParser_Finalize() must be called
 * when the TWidgetConfigXMLParserClass instance become useless.
 */
SLIM_API void WidgetConfigXMLParser_Initialize(TWidgetConfigXMLParserClass *in_class);

/**
 * Finalizes a TWidgetConfigXMLParserClass instance
 *
 * @param  in_class  TWidgetConfigXMLParserClass instance
 *
 * @return  None
 */
SLIM_API void WidgetConfigXMLParser_Finalize(TWidgetConfigXMLParserClass *in_class);

/* TWidgetConfigXMLParser */

struct TWidgetConfigXMLParser_ {
	TWidgetConfigXMLParserClass *fClass;
	slim_int fState;
	slim_int fFlag;
	slim_pix fUnknownSubRootPix;
	slim_int fPrevState;
	TFixedString fEmptyNSURI;
	TTextXMLReader fReader;
	TXMLReaderInput fReaderInput;
	TXMLContentHandler fContentHandler;
	TWidgetConfigXMLInfo *fConfigXMLInfo;
	slim_split_ss fCurrentNSURI;
	TWidgetConfigNSMethodInfo *fNSMethodTable;
	slim_int fNSMethodTableSize;
};
typedef struct TWidgetConfigXMLParser_ TWidgetConfigXMLParser;

/**
 * Initializes a TWidgetConfigXMLParser instance
 *
 * @param      self      TWidgetConfigXMLParser instance
 * @param[in]  in_class  TWidgetConfigXMLParserClass instance
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 *
 * This API initializes a TWidgetConfigXMLParser instance. This API must be called before
 * TWidgetConfigXMLParser_Parse() is called.
 *
 * Before calling this API, in_class must be initialized by caller.
 *
 * TWidgetConfigXMLParser_Finalize() must be called when the TWidgetConfigXMLParser instance become
 * useless.
 */
SLIM_API slim_bool TWidgetConfigXMLParser_Initialize(TWidgetConfigXMLParser *self,
	TWidgetConfigXMLParserClass *in_class);

/**
 * Finalizes a TWidgetConfigXMLParser instance
 *
 * @param  self  TWidgetConfigXMLParser instance
 *
 * @return  None
 */
SLIM_API void TWidgetConfigXMLParser_Finalize(TWidgetConfigXMLParser *self);

/**
 * Parses a config.xml text
 *
 * @param       self      TWidgetConfigXMLParser instance
 * @param[in]   in_str    config.xml text
 * @param[in]   in_len    Length of config.xml text (bytes)
 * @param[out]  out_info  TWidgetConfigXMLInfo instance
 *
 * @retval  SLIM_E_OK  Succeeded
 *
 * This API parses a config.xml text.
 */
SLIM_API slim_int TWidgetConfigXMLParser_Parse(TWidgetConfigXMLParser *self, slim_char *in_str,
	slim_int in_len, slim_int in_charset, TWidgetConfigXMLInfo *out_info);

#ifdef SLIM_CONFIG_DEBUG
#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST
SLIM_API void WidgetConfigXMLParser_TEST(void);
#endif
#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_WIDGET_CONFIG_XML_H */
