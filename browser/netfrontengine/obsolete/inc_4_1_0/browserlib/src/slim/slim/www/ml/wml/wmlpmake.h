/*
	wmlpmake.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WML_PMAKER_H
#define SLIM_WWW_WML_PMAKER_H

SLIM_BEGIN_C_LINKAGE

/*
 * event linstener
 */

#define SLIM_WMLTRANSIT_FLAG_NOREFERER	(0x00000001)
#define SLIM_WMLTRANSIT_FLAG_POST	(0x00000002)
#define SLIM_WMLTRANSIT_FLAG_MULTIPART	(0x00000004)
#define SLIM_WMLTRANSIT_FLAG_NOCACHE	(0x00000008)
#define SLIM_WMLTRANSIT_FLAG_IGNOREVALIDITY	(0x00000010)

typedef struct TWMLTransitInfo_ TWMLTransitInfo;
struct TWMLTransitInfo_ {
	slim_int fTrigger;
	slim_pix fTriggerPix;
	slim_int fAction;
	slim_pix fActionPix;
	slim_int fFlag;
	TString fAcceptCharset;
};

typedef struct TWMLPageEventListener_Transit_ TWMLPageEventListener_Transit;
struct TWMLPageEventListener_Transit_ {
	TPageEventListener_CallBack fBase;
	TWMLTransitInfo fInfo;
};

/*
 * TWMLTimer
 */
typedef struct TWMLTimer_ TWMLTimer;
struct TWMLTimer_ {
	TPageTimer_Object fBase;
	TPageEditor *fEditor;
	slim_pix fTarget;
};

/*
 * TWMLOnPickInfo
 */
typedef struct TWMLOnPickInfoItem_ TWMLOnPickInfoItem;
struct TWMLOnPickInfoItem_ {
	slim_pix fPix;
	slim_bool fSelected;
};

typedef struct TWMLOnPickInfo_ TWMLOnPickInfo;
struct TWMLOnPickInfo_ {
	slim_bool fIsMulti;
	slim_int fItems;
	TWMLOnPickInfoItem fItem[1];
};

typedef struct TPageEventListener_WMLOnPick_ TPageEventListener_WMLOnPick;
struct TPageEventListener_WMLOnPick_ {
	TPageEventListener_CallBack fBase;
	TWMLOnPickInfo fInfo;
};

/*
 * variable
 */
enum {
	SLIM_WMLVARINFO_MODE_NOESC,
	SLIM_WMLVARINFO_MODE_ESCAPE,
	SLIM_WMLVARINFO_MODE_UNESC,
	SLIM_WMLVARINFO_MODES
};

typedef struct TWMLVarInfoItem_ TWMLVarInfoItem;
struct TWMLVarInfoItem_ {
	slim_offlen fName;
	slim_int fMode;
	slim_offlen fWhole;
};

/*
 * Do element
 */
enum WMLDoElementType {
	SLIM_WMLDOELEM_TYPE_UNKNOWN = 0,
	SLIM_WMLDOELEM_TYPE_ACCEPT,
	SLIM_WMLDOELEM_TYPE_PREV,
	SLIM_WMLDOELEM_TYPE_HELP,
	SLIM_WMLDOELEM_TYPE_RESET,
	SLIM_WMLDOELEM_TYPE_OPTIONS,
	SLIM_WMLDOELEM_TYPE_DELETE,
	SLIM_WMLDOELEM_TYPE_VENDOR,
	SLIM_WMLDOELEM_TYPE_EXPERIM,
	SLIM_WMLDOELEM_TYPES
};

typedef struct TWMLDoElementInfo_ {
	slim_pix fPix;
	slim_int fType;
	slim_bool fOptional;
	slim_offlen fLabel;
	slim_offlen fName;
}TWMLDoElementInfo;


/**********************
 * pagemaker tree item *
 **********************/

typedef TOutlineItem_Object TWMLBoxItem_Object;

typedef struct TWMLBoxItem_Root_ TWMLBoxItem_Root;
struct TWMLBoxItem_Root_{
	TOutlineItem_Root fBase;
	slim_pix fEditorPix;
};

typedef struct TWMLBoxItem_Text_ {
	TOutlineItem_Text fBase;
	slim_bool fVariable;
	slim_offlen fRawText;
	slim_pix fEditorPix;
}TWMLBoxItem_Text;

typedef struct TWMLBoxItem_Element_ {
	TOutlineItem_Element fBase;
	slim_bool fVariable;
	slim_pix fRawAttr;
	slim_pix fDepotPix;
}TWMLBoxItem_Element;

typedef union TWMLBoxItem_ TWMLBoxItem;
union TWMLBoxItem_{
	TWMLBoxItem_Object uObject;
	TWMLBoxItem_Root uRoot;
	TWMLBoxItem_Element uElement;
	TWMLBoxItem_Text uText;
};

/*
 * PageMaker
 */
typedef struct TWMLCardInfo_ {
	slim_pix fOnEnterForward;
	slim_pix fOnEnterBackward;
	slim_pix fOnTimer;
	slim_pix fTimer;
	slim_int fTimerExpire;
	slim_pix fExitTriggerPix;
	slim_int fExitTriggerType;
	slim_int fLastExitTriggerType;
	slim_int fExitTriggerFlag;
	slim_int fRadioSelItems;
}TWMLCardInfo;

typedef struct TWMLPageMakerClass_ TWMLPageMakerClass;
struct TWMLPageMakerClass_ {
	TPageMakerClass fBase;
};

typedef struct TWMLPageMaker_ TWMLPageMaker;
struct TWMLPageMaker_ {
	TPageMaker fBase;
	slim_int fFlag;
	slim_int fMode;
	slim_int fLastAction;
	slim_int fLastTrigger;
	slim_pix fSelectedCard;
	TWMLContext *fWMLCtx;
	TWMLCardInfo fSelectedCardInfo;
	slim_int fCurrentPMode;
};

SLIM_END_C_LINKAGE
#endif


