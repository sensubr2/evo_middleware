/*
	smil.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SMIL_H
#define SLIM_WWW_SMIL_H

#include <slim/www/ml/smil/smildecl.h>
#include <slim/www/ml/smil/smiltpsr.h>
#include <slim/www/ml/smil/smilctrl.h>

SLIM_BEGIN_C_LINKAGE

/*
 * SMILParser
 */
typedef struct {
	slim_pix fCurrentElement;
	slim_int fIgnoreDepth;
} TSMILParserContext;

typedef struct TSMILParser_ TSMILParser;

typedef void (*SMILParser_CallbackProc)(slim_opaque in_arg, TSMILParser *in_parser, slim_opaque in_data);
typedef slim_int (*SMILParser_ReviseProc)(TSMILParser *self);
typedef struct TSMILParserClass_ TSMILParserClass;
struct TSMILParserClass_ {
	TContentParserClass fBase;
	TXMLErrorHandlerClass fErrorHandlerClass;
	TXMLContentHandlerClass fContentHandlerClass;
	TXMLLexicalHandlerClass fLexicalHandlerClass;
	TTextXMLReaderClass *fXMLReaderClass;
	TSMILTextParserClass fTextParserClass;
	SMILParser_ReviseProc fReviseProc;
	XMLTokenizeModule_HandleTokenProc fTextXMLHandleTokenProc;

	slim_bool fCheckNameSpace;
};

struct TSMILParser_ {
	TContentParser fBase;
	slim_int fFlag;
	TTextXMLReader fXMLReader;
	TXMLReaderInput fInput;
	TXMLContentHandler fContentHandler;
	TXMLErrorHandler fErrorHandler;
	TXMLLexicalHandler fLexicalHandler;
	TSMILParserContext fContext;
	TxxMLSchema *fDefaultSchema;
	TxxToken *fToken;

	TString fDummySMIL;
};

/*
 * SMILPageMaker
 */
typedef struct TSMILPageMaker_ TSMILPageMaker;
typedef union TSMILBox_ TSMILBox;


/*
 * PageMake Command
 */
enum {
	SLIM_SMIL_PMAKE_CMD_TYPE_APPEND = 0,
	SLIM_SMIL_PMAKE_CMD_TYPE_REMOVE,
	SLIM_SMIL_PMAKE_CMD_TYPE_FREEZE,
	SLIM_SMIL_PMAKE_CMD_TYPE_PAUSE,
	SLIM_SMIL_PMAKE_CMD_TYPE_RESUME,
	SLIM_SMIL_PMAKE_CMD_TYPE_ACTUATE,
	SLIM_SMIL_PMAKE_CMD_TYPE_ACTIVATE,
	SLIM_SMIL_PMAKE_CMD_TYPE_DEACTIVATE,
	SLIM_SMIL_PMAKE_CMD_TYPES
};

struct TSMILPMakeCmd_ {
	slim_int    fType;			/* SLIM_SMIL_PMAKE_CMD_TYPE_* */
	slim_pix    fTargetBoxPix;
};
typedef struct TSMILPMakeCmd_ TSMILPMakeCmd;

struct TSMILPMakeCmdQueue_ {
	TDataArena fArena;
	slim_pix   fRoot;
};
typedef struct TSMILPMakeCmdQueue_ TSMILPMakeCmdQueue;




#define TIMING_VALUE_DB_TABLE_SIZE 32

typedef TTree TValueTree;
typedef struct TTimingValueDB_ TTimingValueDB;
struct TTimingValueDB_ {
	THash fHash;
	TValueTree fTree;
	TSMILPageMaker *fMaker;
	slim_opaque fHashTable[TIMING_VALUE_DB_TABLE_SIZE];
};

struct TSMILContext_ {
	slim_int fSeqID;
	slim_int fMaxSeqID;
	slim_int fTargetID;
	slim_int fScrollLeft;
	slim_int fScrollTop;
};
typedef struct TSMILContext_ TSMILContext;

struct TSMILControl_ {
	slim_int fAction;
	union {
		TSMILContext uContext;
        slim_int uSeqIndex;
	} fArg;
};
typedef struct TSMILControl_ TSMILControl;

typedef slim_bool (*SMILAppendMediaProc)(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box, slim_pix *inout_element_pix);
typedef slim_pix (*SMILTransitionCtxNewProc)(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix);
typedef slim_bool (*SMILAppendMediaWithTransitionProc)(TSMILPageMaker *self, slim_pix in_element_pix, slim_pix in_outline_pix, TSMILBox *in_box, slim_pix in_trans_pix, slim_pix *inout_element_pix);
typedef slim_bool (*SMILPlayTextProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
typedef slim_bool (*SMILPlayAudioProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
typedef slim_bool (*SMILPlayTextWithTransitionProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style, slim_pix in_trans_pix, slim_bool in_restart);
typedef slim_bool (*SMILPlayRefProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_style);
typedef slim_bool (*SMILDefaultStyleProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap);
typedef slim_bool (*SMILAttrStyleProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyleInitializer *in_style_init, slim_bool in_mediap );
typedef slim_bool (*SMILRegisterRegionBoxProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
typedef slim_bool (*SMILSetSoundLevelProc)(TSMILPageMaker *self, slim_pix in_outline_pix, slim_int *in_value);
typedef slim_bool (*SMILStartTransOutProc)(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box);
typedef slim_bool (*SMILHandleContentDoneProc)(TSMILPageMaker *self);
typedef slim_bool (*SMILNotifyChangeScrollInfoProc)(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane);
typedef void (*SMILNotifyBeginTopLevelElemProc)(TBrowserPane *in_pane, slim_int in_index);
typedef slim_bool (*SMILAWSDumpScreenToPixelMapProc)(TAWSPane in_pane, TWWWPixelMap *out_pixmap, TRect *in_rect);
typedef slim_bool (*SMILAWSDrawTextToPixelMapProc)(TAWSPane in_pane, TWWWPixelMap *out_pixmap, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color);

typedef struct TSMILPageMakerClass_ TSMILPageMakerClass;
struct TSMILPageMakerClass_ {
	TPageMakerClass fBase;
	SMILAppendMediaProc fAppendMediaProc;
	SMILPlayTextProc fPlayTextProc;
	SMILPlayAudioProc fPlayAudioProc;
	SMILPlayRefProc fPlayRefProc;
	SMILDefaultStyleProc fDefaultStyleProc;
	SMILAttrStyleProc fAttrStyleProc;
	SMILRegisterRegionBoxProc fRegisterRegionBoxProc;
	SMILSetSoundLevelProc fSetSoundLevelProc;
	SMILHandleContentDoneProc fHandleContentDoneProc;
	SMILNotifyChangeScrollInfoProc fNotifyChangeScrollInfoProc;
	SMILNotifyBeginTopLevelElemProc fNotifyBeginTopLevelElemProc;
	TSMILControl fControl;
	slim_bool fImmediate;

	/* configuration */
	slim_bool fPluginNoIncl;
	slim_int fExpireTimerMaxStay;
	slim_int fAnimateDefaultDur;
	slim_int fMaxTextSize;
	slim_bool fEnableLineFeed;
	slim_bool fEnableTextAnchorStyle;

	/* transition related */
	SMILAppendMediaProc fAppendMediaProcSuper;
	SMILTransitionCtxNewProc fTransitionCtxNewProc;
	SMILAppendMediaWithTransitionProc fAppendMediaWithTransitionProc;
	SMILPlayTextWithTransitionProc fPlayTextWithTransitionProc;
	SMILStartTransOutProc fStartTransOutProc;

	SMILAWSDumpScreenToPixelMapProc fAWSDumpScreenToPixelMapProc;
	SMILAWSDrawTextToPixelMapProc fAWSDrawTextToPixelMapProc;

	/* for plug-in control */
	slim_int fSoundVolume;
};

struct TSMILPageMaker_ {
	TPageMaker fBase;
	slim_int fFlag;
	slim_int fState;
	slim_pix fLastActivatedPix;
	slim_pix fNullPageImage;
	TTimingValueDB fTimingValueDB;
	TSMILTestValueDB fTestValueDB;
	slim_pix fActivePluginRoot;
	slim_pix fActiveTransitions;
	slim_pix fActiveAnimations;
	slim_pix fPluginPollingTimerPix;
	TSMILControl fControl;
	slim_pix fTimerRoot;
	slim_pix fDepotTimerPix;
	slim_int fMinTimerCount;
	slim_bool fContinueOne;
	slim_int fLastDocumentHeight;
	TSpecFastArray fDeletedPageImageList;
	TSpecFastArray fRemovingParList;
	TRect fRootLayout;
	TSMILPMakeCmdQueue fPMakeCmdQueue;

	/* pause/resume */
	slim_int fSuspendedTime;
	slim_int fSuspendedDur;

	/* for plug-in control */
	TRect fNoDrawArea;
};


/*
 * TSMILMediaInfo
 */
struct TSMILMediaInfoIterator_ {
	TSMILPageMaker *fPageMaker;
	TPageOutlineTraverse fOutlineTrav;
	slim_pix fTopLevelSeqBoxPix;
};
typedef struct TSMILMediaInfoIterator_ TSMILMediaInfoIterator;

struct TSMILMediaInfo_ {
	slim_int fType;   /* SLIM_SMIL_MEDIA_TYPE_*  */
	slim_int fState;  /* SLIM_SMIL_MEDIA_STATE_* */

	TURLString fSrc;

	/* MediaAccessibility Module */
	TString fAlt;
	TString fLongdesc;

	/* MediaDescription Module */
	TString fAbstract;
	TString fAuthor;
	TString fCopyright;
};
typedef struct TSMILMediaInfo_ TSMILMediaInfo;

/* type */
enum {
	SLIM_SMIL_MEDIA_TYPE_UNKNOWN = 0,
	SLIM_SMIL_MEDIA_TYPE_IMAGE,
	SLIM_SMIL_MEDIA_TYPE_ANIMATION,
	SLIM_SMIL_MEDIA_TYPE_TEXT,
	SLIM_SMIL_MEDIA_TYPE_VIDEO,
	SLIM_SMIL_MEDIA_TYPE_AUDIO,
	SLIM_SMIL_MEDIA_TYPES
};

/* state */
enum {
	SLIM_SMIL_MEDIA_STATE_READY = 0,
	SLIM_SMIL_MEDIA_STATE_PLAYING,
	SLIM_SMIL_MEDIA_STATE_FROZEN,
	SLIM_SMIL_MEDIA_STATE_REMOVED,
	SLIM_SMIL_MEDIA_STATES
};

#define TSMILMediaInfo_Type(self) ((self)->fType)
#define TSMILMediaInfo_State(self) ((self)->fState)
#define TSMILMediaInfo_Src(self) ((self)->fSrc)
#define TSMILMediaInfo_Alt(self) ((self)->fAlt)
#define TSMILMediaInfo_LongDesc(self) ((self)->fLongdesc)
#define TSMILMediaInfo_Abstract(self) ((self)->fAbstract)
#define TSMILMediaInfo_Author(self) ((self)->fAuthor)
#define TSMILMediaInfo_Copyright(self) ((self)->fCopyright)


/*
 * TSMILPref
 */
typedef struct TSMILPref_ TSMILPref;
typedef struct TSMILPrefFlag_ TSMILPrefFlag;
typedef struct TSMILPrefSet_ TSMILPrefSet;

struct TSMILPref_ {
	slim_bool fCheckNameSpace;
	slim_int fExpireTimerMaxStay;
	slim_bool fPluginNoIncl;
	slim_int fAnimateDefaultDur;
	slim_int fMaxTextSize;
	slim_bool fEnableLineFeed;
};

struct TSMILPrefFlag_ {
	slim_bool fCheckNameSpace;
	slim_bool fExpireTimerMaxStay;
	slim_bool fPluginNoIncl;
	slim_bool fAnimateDefaultDur;
	slim_bool fMaxTextSize;
	slim_bool fEnableLineFeed;
};

struct TSMILPrefSet_ {
	TSMILPref fPref;
	TSMILPrefFlag fFlag;
};

/* soundAlign */
enum {
	SLIM_SMIL_SOUNDALIGN_BOTH,
	SLIM_SMIL_SOUNDALIGN_LEFT,
	SLIM_SMIL_SOUNDALIGN_RIGHT
};


/*
 * plug-in
 */
/* ugh ! this value should be defined in nsplugin.h */
#define NPNVNF3_SMIL_NUM 0
enum {
	NPNVNF3_SMIL_FINISH = NPNVNF3_SMIL_NUM + 1,
	NPNVNF3_SMIL_FREEZE,
	NPNVNF3_SMIL_PAUSE,
	NPNVNF3_SMIL_RESUME,
	NPNVNF3_SMIL_SCROLL,
	NPNVNF3_SMIL_CLIPBEGIN,
	NPNVNF3_SMIL_CLIPEND,
	NPNVNF3_SMIL_NODRAWAREA,
	NPNVNF3_SMIL_SYSTEM_SOUND_VOLUME,
	NPNVNF3_SMIL_SOUND_LEVEL
};

/* argn */
#define SMIL_SRC_NAME SLIM_T("SMIL_SRC")
#define SMIL_CLIPBEGIN_NAME SLIM_T("SMIL_CLIPBEGIN")
#define SMIL_CLIPEND_NAME SLIM_T("SMIL_CLIPEND")
#define SMIL_SYSTEM_SOUND_VOLUME_NAME SLIM_T("SMIL_SYSTEM_SOUND_VOLUME")
#define SMIL_SOUND_LEVEL_NAME SLIM_T("SMIL_SOUND_LEVEL")
#define SMIL_SOUND_ALIGN_NAME SLIM_T("SMIL_SOUND_ALIGN")
#define SMIL_ROOT_LAYOUT_NAME SLIM_T("SMIL_ROOT_LAYOUT")
#define SMIL_NO_DRAW_AERA_NAME SLIM_T("SMIL_NO_DRAW_AERA")


/* API */
#define TSMILPrefSet_Set(self, name, val) ((self)->fPref.name = (val), (self)->fFlag.name = slim_true)


/* TBrowser API */
#define TBrowser_IsStop(self) ((self)->fBrowserStop != slim_false)
#define TBrowser_SMILSetDumpScreenToPixelMapProc(self, proc) ((self)->fSMILPageMakerClass.fAWSDumpScreenToPixelMapProc = proc);
#define TBrowser_SMILSetDrawTextToPixelMapProc(self, proc) ((self)->fSMILPageMakerClass.fAWSDrawTextToPixelMapProc = proc);


SLIM_END_C_LINKAGE
#endif
