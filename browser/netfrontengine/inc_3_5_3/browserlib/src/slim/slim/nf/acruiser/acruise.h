/*
	acruise.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_BROWSER_CRUISE_H
#define SLIM_NF_BROWSER_CRUISE_H

SLIM_BEGIN_C_LINKAGE

/* config */

#ifndef SLIM_CONFIG_CRUISE_ACL_HASHSIZE
#define SLIM_CONFIG_CRUISE_ACL_HASHSIZE 256
#endif

#ifndef SLIM_CONFIG_CRUISE_COL_HASHSIZE
#define SLIM_CONFIG_CRUISE_COL_HASHSIZE 256
#endif

#ifndef SLIM_CONFIG_CRUISE_ROBOTS_TXT_UA
#define SLIM_CONFIG_CRUISE_ROBOTS_TXT_UA	SLIM_T("NetFront")
#endif 

/*
 * entry flags
 */

/* inclusion */
#define SLIM_NF_CRUISE_FLAG_NO_IMAGE				0x00000001
#define SLIM_NF_CRUISE_FLAG_NO_EXT_CSS				0x00000002
#define SLIM_NF_CRUISE_FLAG_NO_EXT_SCRIPT			0x00000004
#define SLIM_NF_CRUISE_FLAG_NO_NSP_STREAM			0x00000008

/* anchor following */
#define SLIM_NF_CRUISE_FLAG_IGNORE_EXTERNAL_LINK	0x00000010
#define SLIM_NF_CRUISE_FLAG_IGNORE_UPPER_LINK		0x00000020
#define SLIM_NF_CRUISE_FLAG_IGNORE_DESCENDANT_LINK	0x00000040

#define SLIM_NF_CRUISE_FLAG_IGNORE_META_ROBOTS		0x00000100
#define SLIM_NF_CRUISE_FLAG_IGNORE_TEXT_ROBOTS		0x00000200

/* iteration order */
#define SLIM_NF_CRUISE_FLAG_DEPTH_FIRST_TRAV		0x00001000

/*
 * path flags
 */

/* robots.txt */
#define	SLIM_NF_CRUISE_PATH_DISALLOWED				0x00000001
#define	SLIM_NF_CRUISE_PATH_ALLOWED					0x00000002

/*
 * collected URL flags
 */

#define SLIM_NF_CRUISE_IMAGE_LACKED					0x00000001
#define SLIM_NF_CRUISE_EXTCSS_LACKED				0x00000002
#define SLIM_NF_CRUISE_EXTSCRIPT_LACKED				0x00000004
#define SLIM_NF_CRUISE_NSPSTREAM_LACKED				0x00000008

#define SLIM_NF_CRUISE_IMAGE_REQUESTED				0x00000010
#define SLIM_NF_CRUISE_EXTCSS_REQUESTED				0x00000020
#define SLIM_NF_CRUISE_EXTSCRIPT_REQUESTED			0x00000040
#define SLIM_NF_CRUISE_NSPSTREAM_REQUESTED			0x00000080

#define SLIM_NF_CRUISE_LACKED_MASK					0x0000000F
#define SLIM_NF_CRUISE_REQUESTED_MASK				0x000000F0

/* entry */
struct TWWWCruiserEntry_ {
	TURLString fURL;
	slim_int fDepth;
	slim_int fFlag;
};
typedef struct TWWWCruiserEntry_ TWWWCruiserEntry;

/* entry spec */
struct TWWWCruiserEntrySpec_ {
	TWWWCruiserEntry fBase;
	TURLString fReferer;
};
typedef struct TWWWCruiserEntrySpec_ TWWWCruiserEntrySpec;

/* item */
struct TWWWCruiserItem_ {
	slim_pix fEntryPix;
	TURLString fURL;
	TURLString fReferer;
	slim_int fDepth;
};
typedef struct TWWWCruiserItem_ TWWWCruiserItem;

/* access control */
struct TWWWCruiserHost_ {
	slim_opaque fHashNext;
	TString fHost;
};
typedef struct TWWWCruiserHost_ TWWWCruiserHost;

struct TWWWCruiserPath_ {
	TFixedString fPath;
	slim_bool fFlag;
};
typedef struct TWWWCruiserPath_ TWWWCruiserPath;

/* collected URL */
/* (in the case PageSaveCache is disabled) */
struct TWWWCruiserURL_ {
	slim_opaque fHashNext;
	TURLString fURL;
	slim_int fFlag;
};
typedef struct TWWWCruiserURL_ TWWWCruiserURL;

/* cruiser progress context */
struct TWWWCruiserCookie_ {
	slim_bool fTraversing;
	TBrowserPaneTraverse fPaneTrav;
	slim_pix fEventTargetPix;
	slim_pix fListenerPix;
	slim_pix fInclusionPix;
	slim_bool fLinkAnalysisIsAbort;
	TContent fRobotsTxtContent;
};
typedef struct TWWWCruiserCookie_ TWWWCruiserCookie;

/* cruiser instance */
#ifdef SLIM_CONFIG_POINTER_MEMNODE
typedef TPtrTree TCruiserTree;
#else
typedef TTree TCruiserTree;
#endif

struct TWWWCruiser_ {
	TWWWAutoCrawler fCrawler;	/* base */
	TCruiserTree fTree;
	THash fACLHash;
	slim_opaque fACLHashTable[SLIM_CONFIG_CRUISE_ACL_HASHSIZE];
	THash fURLHash;
	slim_opaque fURLHashTable[SLIM_CONFIG_CRUISE_COL_HASHSIZE];
	TBrowser *fBrowser;
	slim_pix fEntryRoot;
	slim_pix fItemQueue;
	slim_pix fURLAccessControlList;
	slim_pix fCollectedURLList;
	slim_pix fCurrentItem;
	slim_int fPrefImageEnabled, fPrefImageDisabled;
	slim_int fPrefCSSEnabled, fPrefCSSDisabled;
	slim_int fPrefScriptEnabled, fPrefScriptDisabled;
	slim_int fClientPullSave;
	slim_int fPSCacheModeSave;
	TBrowserCommandHandler *fDownloadCmdHandler;
	TBrowserCommandHandler fDefDownloadCmdHandler;
	TBrowserCommandHandler fDefCruiseCmdHandler;

	TWWWCruiserCookie fCookie;
};
typedef struct TWWWCruiser_ TWWWCruiser;

SLIM_END_C_LINKAGE

#endif
