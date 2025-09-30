/*
	nsplugin.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_NSPLUGIN_H
#define SLIM_WWW_NSPLUGIN_H

SLIM_BEGIN_C_LINKAGE

struct TPageEmbedInfo_ {
	slim_split_ss fSrc;
	slim_split_ss fType;
	slim_split_ss fClassID;
	slim_bool fHidden;
	slim_int fWidth;
	slim_int fHeight;
	slim_char *fAttr;
	slim_int fAttrLen;
	slim_int fArgc;
	slim_char **fArgv;
	slim_char **fArgn;
	slim_bool fHaveParam;
	TAWSEmbedWindow fAWSEmbedWindow;
};
typedef struct TPageEmbedInfo_ TPageEmbedInfo;


/*
 * NSPlugin
 */
struct TNSPluginTree_ {
	TTree fBase;
};
typedef struct TNSPluginTree_ TNSPluginTree;

struct TNSPlugin_ {
	TNSPluginTree fTree;
	slim_char *fUserAgent;
	TBrowser *fBrowser;
	slim_opaque fNPNFuncTable;
	slim_opaque fNPNF3FuncTable;
};
typedef struct TNSPlugin_ TNSPlugin;

SLIM_END_C_LINKAGE

#endif
