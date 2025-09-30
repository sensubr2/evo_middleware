/*
	svgdoc.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_DOC_H_PRIVATE
#define SLIM_WWW_SVG_DOC_H_PRIVATE

#include <slim/libinet.h>
#include <slim/libcodec.h>
#include <slim/libwww.h> /* just for TPageOutline */
#include <slim/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgse.h>
#include <slim/private/www/ml/svg/svgel.h>
#include <slim/private/www/ml/svg/svgat.h>
#include <slim/private/www/ml/svg/markupc.h>
#include <slim/private/www/ml/svg/outlineb.h>
#include <slim/private/www/ml/svg/svgtypes.h>
#include <slim/private/www/ml/svg/smiltmng.h>
#include <slim/private/www/ml/svg/svglistn.h>
#include <slim/private/www/ml/svg/svgcss.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * wrappers to encapsulate version incompatibility
 */
void TSVGMarkupInfo_Initialize(TMarkupInfo *self, TxxMLSchema* in_def_schema);
void TSVGMarkupInfo_Finalize(TMarkupInfo *self);

/*
 * TSVGIgnoreCount
 */
typedef struct TSVGIgnoreCount_ TSVGIgnoreCount;
struct TSVGIgnoreCount_ {
	slim_int fInvalid;
	slim_int fOverflow;
};

void TSVGIgnoreCount_Clear(TSVGIgnoreCount *self);

/*
 *	TSVGSwitchInfo:
 *	Switch element information.
 */
struct TSVGSwitchInfo_ {
	TString fSystemLanguage;
	/* more will come */
};
typedef struct TSVGSwitchInfo_ TSVGSwitchInfo;

void TSVGSwitchInfo_Initialize(TSVGSwitchInfo *self);
void TSVGSwitchInfo_Finalize(TSVGSwitchInfo *self);
slim_int TSVGSwitchInfo_SetSystemLanguageSS(TSVGSwitchInfo *self, slim_char *in_s, slim_int in_len);
#define TSVGSwitchInfo_SystemLanguage(self)	((self)->fSystemLanguage)
 
/*
 * TSVGDocument API
 * container for objects that is associated with single svg document(file).
 */
typedef struct TSVGDocumentClass_ TSVGDocumentClass;

enum {
	SLIM_SVG_ZOOMANDPAN_UNKNOWN,
	SLIM_SVG_ZOOMANDPAN_DISABLE,
	SLIM_SVG_ZOOMANDPAN_MAGNIFY,
	SLIM_SVG_ZOOMANDPANs
};

slim_svg_document SVGDocument_Handle(TSVGDocument* in_doc);
TSVGDocument*     SVGDocument_Entity(slim_svg_document in_handle);

void       SVGDocument_SetPref(TSVGDocumentClass* in_cls, TSVGPrefSet* in_pref);
void       SVGDocument_Initialize(TSVGDocumentClass* in_cls, TPageOutlineClass* in_outline_cls);
void       SVGDocument_Finalize(TSVGDocumentClass* in_cls);
slim_bool  SVGDocument_TestRequiredFeatures(TSVGDocumentClass* in_cls, slim_char *in_s, slim_int in_len);
slim_bool  SVGDocument_TestRequiredExtensions(TSVGDocumentClass* in_cls, slim_char *in_s, slim_int in_len);
slim_bool  TSVGDocument_TestSystemLanguage(TSVGDocument* self, slim_char *in_s, slim_int in_len);
slim_int SVGDocument_ConvertCodeToRect(TFXPCode* in_code, TFXPCodeClass* in_ccls, TFXPRect* out_rect);


slim_int slim_svg_handle_ignore(TSVGIgnoreCount* in_ign, slim_int in_err, slim_int in_of);

slim_int slim_svg_id_font_style(slim_int in_tkid, slim_byte* out_symbol);
slim_int slim_svg_id_font_variant(slim_int in_tkid, slim_byte* out_symbol);
slim_int slim_svg_id_font_stretch(slim_int in_tkid, slim_byte* out_symbol);
slim_int slim_svg_id_font_weight(slim_int in_tkid, slim_byte* out_symbol);

/* initialize / finalize */
slim_bool TSVGDocument_Initialize(TSVGDocumentClass* in_cls, TSVGDocument* self, slim_pix in_idx, TSVGSwitchInfo *in_switch);
void      TSVGDocument_Finalize(TSVGDocument* self);
slim_bool TSVGDocument_ClearContext(TSVGDocument* self);

/* accessor / mutator */
void      TSVGDocument_SetCharset(TSVGDocument* self, slim_int in_org_charset, slim_int in_contstr_charset);
#define   TSVGDocument_Index(self) ((self)->fIndex)
#define   TSVGDocument_Outline(self) (&((self)->fPageOutline))
#define   TSVGDocument_Timing(self) (&((self)->fTiming))
#define   TSVGDocument_CodeClass(self) (&((self)->fCodeClass))
#define   TSVGDocument_SEClass(self) (&((self)->fSEClass))
#define   TSVGDocument_HasError(self) ((self)->fError)
#define   TSVGDocument_SetError(self, bool) ((self)->fError = (bool))
#define   TSVGDocument_ContentStringCharSet(self) (TPageOutline_ContentStringCharSet(TSVGDocument_Outline(self)))
#define   TSVGDocument_ContentString(self) (TPageOutline_ContentString(TSVGDocument_Outline(self)))
slim_int  TSVGDocument_ZoomAndPan(TSVGDocument *self);
void      TSVGDocument_SetZoomAndPan(TSVGDocument *self, slim_int in_val);
slim_int  TSVGDocument_ImageSize(TSVGDocument *self, TFXPQuantity *out_width, TFXPQuantity *out_height);
slim_int  TSVGDocument_NewElement(TSVGDocument* self, slim_char* in_ns, slim_int in_ns_len, slim_char* in_name, slim_int in_name_len, slim_pix* out_pix);

/*
 * animation related
 */
#define   TSVGDocument_IsStarted(self) ((self)->fStarted)
void      TSVGDocument_SetStart(TSVGDocument* self, slim_int in_tick);
#define   TSVGDocument_Start(self) ((self)->fStart)
#define   TSVGDocument_SetDiffTime(self, clk) ((self)->fDiffTime = (clk))
#define   TSVGDocument_DiffTime(self) ((self)->fDiffTime)
#define   TSVGDocument_BeginElementById(self, s, len, time) TSMILTimingManager_ActivateItemByID(TSVGDocument_Timing(self), (s), (len), (time))
#define   TSVGDocument_EndElementById(self, s, len, time) TSMILTimingManager_DectivateItemByID(TSVGDocument_Timing(self), (s), (len), (time))

/* outline wrapper */
#define   TSVGDocument_Root(doc) TPageOutline_Root(TSVGDocument_Outline(doc))
#define   TSVGDocument_LockBox(doc,box) ((TSVGBox*)TPageOutline_LockItem(TSVGDocument_Outline(doc), (box)))
#define   TSVGDocument_UnlockBox(doc,box) TPageOutline_UnlockItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_LocateBox(doc,box) ((TSVGBox*)TPageOutline_LocateItem(TSVGDocument_Outline(doc), (box)))
#define   TSVGDocument_UnlocateBox(doc,box) TPageOutline_UnlocateItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_LockAttrs(doc,box) ((TOutlineAttributes*)TPageOutline_LockItem(TSVGDocument_Outline(doc), (box)))
#define   TSVGDocument_UnlockAttrs(doc,box) TPageOutline_UnlockItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_FirstChild(doc,box) TPageOutline_FirstChild(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_LastChild(doc,box) TPageOutline_LastChild(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_NextItem(doc,box) TPageOutline_NextItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_PrevItem(doc,box) TPageOutline_PrevItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_ParentItem(doc,box) TPageOutline_ParentItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_ChainChildLast(doc, parent, box) TPageOutline_ChainChildLast(TSVGDocument_Outline(doc), (parent), (box))
#define   TSVGDocument_ChainChildBefore(doc, parent, b, box) TPageOutline_ChainChildBefore(TSVGDocument_Outline(doc), (parent), (b), (box))
#define   TSVGDocument_IsChained(doc, box) TPageOutline_IsChained(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_UnchainItem(doc, box) TPageOutline_UnchainItem(TSVGDocument_Outline(doc), (box))
#define   TSVGDocument_FindAttributeByTKID(doc, box, atid, off, len) TPageOutline_FindMarkupAttrByID(TSVGDocument_Outline(doc), &((box)->uElement.fBase), (atid), (off), (len))
#define   TSVGDocument_FindAttribute(doc, attr_pix, in_name, in_name_len, out_off, out_len, out_pix) TPageOutline_FindAttribute(TSVGDocument_Outline(doc), (attr_pix), (in_name), (in_name_len), (out_off), (out_len), (out_pix))
#define   TSVGDocument_LockContentString(doc, off) TPageOutline_LockContentString(TSVGDocument_Outline(doc), (off))
#define   TSVGDocument_UnlockContentString(doc) TPageOutline_UnlockContentString(TSVGDocument_Outline(doc))
#define   TSVGDocument_LocateContentString(doc, off) TPageOutline_LocateContentString(TSVGDocument_Outline(doc), (off))
#define   TSVGDocument_UnlocateContentString(doc) TPageOutline_UnlocateContentString(TSVGDocument_Outline(doc))

slim_bool TSVGDocument_EndOfReadable(TSVGDocument *self, slim_pix in_pix, slim_int in_dir);

#define SVGDocument_ScopeDocument(scope) SVGDocument_Entity((scope)->fDocument)
#define SVGDocument_ScopeBox(scope) ((scope)->fBox)
#define SVGDocument_LockScopeBox(scope) TSVGDocument_LockBox(SVGDocument_Entity((self)->fDocument, (self)->fBox)
#define SVGDocument_UnlockScopeBox(scope) TSVGDocument_UnlockBox(SVGDocument_Entity((self)->fDocument, (self)->fBox)

/* tree query */
slim_pix  TSVGDocument_RootElement(TSVGDocument *self);
slim_bool TSVGDocument_IsRootElement(TSVGDocument* self, slim_pix in_pix);
slim_pix  TSVGDocument_FindElementByID(TSVGDocument* self, slim_char* in_s, slim_int in_len);
#define   TSVGDocument_FindElementByIDCS(self, s) TSVGDocument_FindElementByID((self), (s), slim_strlen(s))
slim_pix  TSVGDocument_FindElementByTagName(TSVGDocument* self, slim_char* in_s, slim_int in_len, TPageOutlineTraverse* inout_trav, slim_pix in_root);
#define   TSVGDocument_FindElementByTagNameCS(self, s, trav, root) TSVGDocument_FindElementByTagName((self), (s), slim_strlen(s), (trav), (root))
slim_bool TSVGDocument_BoxFindAttributeByTKID(TSVGDocument* self, slim_pix in_bpix, slim_int in_atid, slim_int* out_off, slim_int* out_len);
slim_pix TSVGDocument_FindAncesterElementByTKID(TSVGDocument* self, slim_pix in_bpix, slim_int in_elid);
slim_bool TSVGDocument_IsAncestor(TSVGDocument *self, slim_pix in_bpix, slim_pix in_may_parent);

/* CSS related */
slim_int TSVGDocument_AppendExternalStyleSheetEntry(TSVGDocument *self, TFixedString in_url);
slim_int TSVGDocument_AppendInternalStyleSheetEntry(TSVGDocument *self, slim_offlen in_offlen);
slim_int TSVGDocument_RegisterExternalStyleSheetSource(TSVGDocument *self, TFixedString in_url, TFixedString in_base_url, slim_int in_charset, slim_char *in_src, slim_int in_src_len);
void TSVGDocument_LockStyleSheetSource(TSVGDocument *self, slim_pix in_pix, slim_char **out_char, slim_int *out_len);
void TSVGDocument_UnlockStyleSheetSource(TSVGDocument *self, slim_pix in_pix);
slim_int TSVGDocument_StyleSheetSourceCharset(TSVGDocument *self, slim_pix in_pix);
slim_int TSVGDocument_StyleSheetEntryState(TSVGDocument *self, slim_pix in_pix);
void TSVGDocument_SetStyleSheetEntryState(TSVGDocument *self, slim_pix in_pix, slim_int in_charset);

/*
 * utility
 */
enum {
	SLIM_SVG_SPACE_TYPE_DEFAULT,
	SLIM_SVG_SPACE_TYPE_PRESERVE,
	SLIM_SVG_SPACE_TYPE_CDATA,
	SLIM_SVG_SPACE_TYPE_SKIP,
	SLIM_SVG_SPACE_TYPES
};

slim_int TSVGDocument_SpaceType(TSVGDocument* in_doc, slim_pix in_element);
slim_int TSVGDocument_MakeChildDescString(TSVGDocument* self, slim_pix in_parent_pix, TString* out_desc);
slim_int TSVGDocument_MakeTitle(TSVGDocument* self, TString* out_title);
slim_int TSVGDocument_PostContentError(TSVGDocument *self, TMessageQueue *in_queue);
slim_int TSVGDocument_PostContentErrorType(TSVGDocument *self, TMessageQueue *in_queue, slim_int in_type);
slim_bool TSVGDocument_BoxIsRemovable(TSVGDocument *self, slim_pix in_bpix);
slim_bool TSVGDocument_IsExternalResourcesRequired(TSVGDocument* in_doc, slim_pix in_element);

/* free function */
slim_int  slim_svg_value_type(slim_int in_elem_name, slim_int in_attr_name);
void      slim_svg_default_value(slim_int in_elem_id, slim_int in_attr_id, TSVGValue* out_val);
slim_bool slim_svg_is_attr_animatable(slim_int in_elem_id, slim_int in_attr_id);
slim_bool slim_svg_is_attr_animatable_attr(slim_int in_elem_id, slim_int in_attr_id);
slim_bool slim_svg_is_attr_animatable_prop(slim_int in_elem_id, slim_int in_attr_id);
slim_bool slim_svg_is_attr_property(slim_int in_elem_id, slim_int in_attr_id);
void slim_svg_set_fxprect_code(TFXPRect *in_rect, TFXPCode *out_dst, TFXPCodeClass *in_dst_cls);

/*
 * SVGImage: 
 * WWWImage wrapper for SVG engine.
 * NOTE:
 *   this should independent from SVGDocument and
 *   place here just for saving header-file numbers....
 */
typedef struct TSVGImageClass_ TSVGImageClass;
struct TSVGImageClass_ {
	TWWWImageClass *fWWWImageClass;
};

typedef struct TSVGImage_ TSVGImage;
struct TSVGImage_ {
	slim_pix  fIndex;
	TWWWImage fWWWImage;
};

slim_int SVGImage_Initialize(TSVGImageClass* in_cls, TWWWImageClass *in_www_image_class);
void SVGImage_Finalize(TSVGImageClass *in_class);
slim_int TSVGImage_Initialize(TSVGImage *self, TSVGImageClass *in_class, slim_pix in_index);
void TSVGImage_Finalize(TSVGImage *self);

/*
 * SVGStyleSheetEntry
 */
typedef struct TSVGStyleSheetEntry_ TSVGStyleSheetEntry;

struct TSVGInternalStyleSheet_ {
	slim_offlen fOfflen;
};
typedef struct TSVGInternalStyleSheet_ TSVGInternalStyleSheet;

struct TSVGExternalStyleSheet_ {
	TFixedString fURL;
	TString fSource;
	slim_int fCharset;
};
typedef struct TSVGExternalStyleSheet_ TSVGExternalStyleSheet;

enum {
	SLIM_SVG_STYLE_TYPE_INTERNAL,
	SLIM_SVG_STYLE_TYPE_EXTERNAL,
	SLIM_SVG_STYLE_TYPES
};

enum {
	SLIM_SVG_STYLE_STATE_CREATED,
	SLIM_SVG_STYLE_STATE_REQUESTED,
	SLIM_SVG_STYLE_STATE_READY,
	SLIM_SVG_STYLE_STATE_DONE,
	SLIM_SVG_STYLE_STATES
};

struct TSVGStyleSheetEntry_ {
	slim_int fType;
	slim_int fState;
	union {
		TSVGInternalStyleSheet uInternal;
		TSVGExternalStyleSheet uExternal;
	} fEntity;
};

/*
 * SVGStyleEntryList:
 * List of SVGStyleSheetEntry.
 */
struct TSVGStyleEntryList_ {
	TTree fBase;
	slim_pix fRoot;
};
typedef struct TSVGStyleEntryList_  TSVGStyleEntryList;

slim_bool TSVGStyleEntryList_Initialize(TSVGStyleEntryList *self);
void TSVGStyleEntryList_Finalize(TSVGStyleEntryList *self);
slim_pix TSVGStyleEntryList_NewInternalItem(TSVGStyleEntryList *self, slim_offlen in_offlen);
slim_int TSVGStyleEntryList_AppendInternalItem(TSVGStyleEntryList *self, slim_offlen in_offlen);
slim_pix TSVGStyleEntryList_NewExternalItem(TSVGStyleEntryList *self, TFixedString in_url);
slim_int TSVGStyleEntryList_AppendExternalItem(TSVGStyleEntryList *self, TFixedString in_url);
slim_int TSVGStyleEntryList_RegisterExternalSource(TSVGStyleEntryList *self, TFixedString in_url, TFixedString in_base_url, slim_int in_charset, slim_char *in_src, slim_int in_src_len);
#define TSVGStyleEntryList_Root(self) ((self)->fRoot)
#define TSVGStyleEntryList_LockItem(self, pix) (TTree_LockItem(&((self)->fBase), (pix)))
#define TSVGStyleEntryList_UnlockItem(self, pix) (TTree_UnlockItem(&((self)->fBase), (pix)))
#define TSVGStyleEntryList_LocateItem(self, pix) (TTree_LocateItem(&((self)->fBase), (pix)))
#define TSVGStyleEntryList_UnlocateItem(self, pix) (TTree_UnlocateItem(&((self)->fBase), (pix)))
#define TSVGStyleEntryList_FirstItem(self) (TTree_FirstChild(&((self)->fBase), ((self)->fRoot)))
#define TSVGStyleEntryList_NextItem(self, pix) (TTree_Next(&((self)->fBase), (pix)))
#define TSVGStyleEntryList_Items(self) (TTree_Items(&((self)->fBase)))

/*
 * TSVGDocument implementation: 
 */
enum {
	SLIM_SVG_DOCUMENT_INSPECT_INIT,
	SLIM_SVG_DOCUMENT_INSPECT_TIDY,
	SLIM_SVG_DOCUMENT_INSPECT_SET_START,
	SLIM_SVG_DOCUMENT_INSPECT_XML_DOCUMENT_START,
	SLIM_SVG_DOCUMENT_INSPECT_XML_DOCUMENT_END,
	SLIM_SVG_DOCUMENT_INSPECT_XML_ELEMENT_START,
	SLIM_SVG_DOCUMENT_INSPECT_XML_CHARACTER,
	SLIM_SVG_DOCUMENT_INSPECTS
};

typedef void (*TSVGDocument_InspectProc)(TSVGDocument* self, slim_int in_type, void* in_p0, void* in_p1);

struct TSVGDocument_Status_ {
	slim_int    fNumElement;
	slim_int    fNumContainer;
	slim_int    fNumShape;
	slim_int    fNumText;
	slim_int    fNumImage;
	slim_int    fNumString;
	slim_int    fNumAnimate;
	slim_opaque fUserData;
};
typedef struct TSVGDocument_Status_ TSVGDocument_Status;

struct TSVGDocumentClass_ {
	TPageOutlineClass* fOutlineClass;
	TxxMLSchema        fDefaultSchema;
	TMarkupInfo        fMarkupInfo;
	TSVGSwitchInfo	   fSwitchInfo;
	TString			   fSystemLanguage;
#ifdef SLIM_CONFIG_DEBUG
	slim_bool fDebugVerbose;
	TSVGDocument_InspectProc fDebugInspectProc;
#endif
};


struct TSVGDocument_ {
	TSVGDocumentClass* fClass;
	slim_pix           fIndex;
	TPageOutline       fPageOutline;
	TFXPCodeClass      fCodeClass;
	TSMILTimingManager fTiming;
	TSideEffectClass   fSEClass;
	slim_int           fStart; /* SLIM_INT_MAX means not started */
	slim_bool          fStarted;
	slim_int           fDiffTime; /* difference time from actual tick count */
	TRectInfo            fGivenRect;
	TPreserveAspectRatio fGivenPAR;
	slim_int           fZoomAndPan;	/* SLIM_SVG_ZOOMANDPAN_* */
	slim_svg_script    fScript;
	slim_bool          fError;
	TSVGStyleEntryList fStyleEntryList;
#ifdef SLIM_CONFIG_SVG_USE_CSS
	TSVGCSSParser      fCSSParser;
#endif
	TSVGSwitchInfo*    fSwitchInfo;
#ifdef SLIM_CONFIG_DEBUG
	TSVGDocument_Status fDebugStatus;
#endif
};



enum {
	SLIM_SVG_BOX_TYPE_ELEMENT,
	SLIM_SVG_BOX_TYPE_CONTAINER,
	SLIM_SVG_BOX_TYPE_ROOT,
	SLIM_SVG_BOX_TYPE_SHAPE,
	SLIM_SVG_BOX_TYPE_TEXT,
	SLIM_SVG_BOX_TYPE_IMAGE,
	SLIM_SVG_BOX_TYPE_STRING,
	SLIM_SVG_BOX_TYPE_ANIMATE,
	SLIM_SVG_BOX_TYPES
};

#define SLIM_SVGBOX_MEMBER_ELEMENT \
	TOutlineItem_Element fBase;    \
	TSideEffect fSideEffect;       \
	slim_bool   fCondition;         /* test requiredFeatures, requiredExtensions and systemLanguage */ \
	slim_pix fListener;	\
	slim_opaque fBind;

#define SLIM_SVGBOX_MEMBER_CONTAINER \
    SLIM_SVGBOX_MEMBER_ELEMENT       \
    TFXPCode fTransform;
    /* TODO: add side-effect pix */

struct TSVGBox_Container_ {
	SLIM_SVGBOX_MEMBER_CONTAINER
};
typedef struct TSVGBox_Container_ TSVGBox_Container;

struct TSVGBox_Root_ {
	SLIM_SVGBOX_MEMBER_CONTAINER
};
typedef struct TSVGBox_Root_ TSVGBox_Root;

struct TSVGBox_Shape_ {
	SLIM_SVGBOX_MEMBER_CONTAINER
	TFXPCode fPath;
};
typedef struct TSVGBox_Shape_ TSVGBox_Shape;

struct TSVGBox_Text_ {
	SLIM_SVGBOX_MEMBER_CONTAINER
	TTextPosition fPosition;
};
typedef struct TSVGBox_Text_ TSVGBox_Text;

enum {
	SLIM_SVG_BOX_IMAGE_TYPE_UNCERTAIN = 0,
	SLIM_SVG_BOX_IMAGE_TYPE_REQUESTING,
	SLIM_SVG_BOX_IMAGE_TYPE_DOCUMENT,
	SLIM_SVG_BOX_IMAGE_TYPE_PIXELMAP,
	SLIM_SVG_BOX_IMAGE_TYPE_USE,
	SLIM_SVG_BOX_IMAGE_TYPE_INVALID,
	SLIM_SVG_BOX_IMAGE_TYPES
};

struct TSVGBox_Image_ {
	SLIM_SVGBOX_MEMBER_CONTAINER
	slim_int  fType;
	slim_offlen fCurrentURI;
	union {
		slim_opaque   uObject;
		TSVGDocument* uDocument;
		TSVGImage*    uImage;
		slim_pix      uRef;
	} fReference;
};
typedef struct TSVGBox_Image_ TSVGBox_Image;

struct TSVGBox_Animate_ {
	SLIM_SVGBOX_MEMBER_ELEMENT
	slim_pix fTiming;
};
typedef struct TSVGBox_Animate_ TSVGBox_Animate;

struct TSVGBox_Element_ {
	SLIM_SVGBOX_MEMBER_ELEMENT
};
typedef struct TSVGBox_Element_ TSVGBox_Element;

struct TSVGBox_String_ {
	TOutlineItem_Text fBase;
};
typedef struct TSVGBox_String_ TSVGBox_String;

union TSVGBox_ {
	TOutlineItem_Object  uObject;
	TSVGBox_Root         uRoot;
	TSVGBox_Element      uElement;
	TSVGBox_Container    uContainer;
	TSVGBox_Shape        uShape;
	TSVGBox_Text         uText;
	TSVGBox_Image        uImage;
	TSVGBox_String       uString;
	TSVGBox_Animate      uAnimate;
};
typedef union TSVGBox_ TSVGBox;

/*
 * TSVGBox wrappers
 */
#define TSVGBox_ToElementBaseX_Direct(box) (&((box)->uElement.fBase))
#define TSVGBox_ToRootX_Direct(box) (&((box)->uRoot))
#define TSVGBox_ToElementX_Direct(box) (&((box)->uElement))
#define TSVGBox_ToContainerX_Direct(box) (&((box)->uContainer))
#define TSVGBox_ToShapeX_Direct(box) (&((box)->uShape))
#define TSVGBox_ToTextX_Direct(box) (&((box)->uText))
#define TSVGBox_ToImageX_Direct(box) (&((box)->uImage))
#define TSVGBox_ToStringX_Direct(box) (&((box)->uString))
#define TSVGBox_ToAnimateX_Direct(box) (&((box)->uAnimate))

TOutlineItem_Element* TSVGBox_ToElementBaseX_Checked(TSVGBox* in_box);
TSVGBox_Root* TSVGBox_ToRootX_Checked(TSVGBox* in_box);
TSVGBox_Element* TSVGBox_ToElementX_Checked(TSVGBox* in_box);
TSVGBox_Container* TSVGBox_ToContainerX_Checked(TSVGBox* in_box);
TSVGBox_Shape* TSVGBox_ToShapeX_Checked(TSVGBox* in_box);
TSVGBox_Text* TSVGBox_ToTextX_Checked(TSVGBox* in_box);
TSVGBox_Image* TSVGBox_ToImageX_Checked(TSVGBox* in_box);
TSVGBox_String* TSVGBox_ToStringX_Checked(TSVGBox* in_box);
TSVGBox_Animate* TSVGBox_ToAnimateX_Checked(TSVGBox* in_box);

#ifdef SLIM_CONFIG_DEBUG
#define TSVGBox_ToElementBase(box) TSVGBox_ToElementBaseX_Checked(box)
#define TSVGBox_ToRoot(box) TSVGBox_ToRootX_Checked(box)
#define TSVGBox_ToElement(box) TSVGBox_ToElementX_Checked(box)
#define TSVGBox_ToContainer(box) TSVGBox_ToContainerX_Checked(box)
#define TSVGBox_ToShape(box) TSVGBox_ToShapeX_Checked(box)
#define TSVGBox_ToText(box) TSVGBox_ToTextX_Checked(box)
#define TSVGBox_ToImage(box) TSVGBox_ToImageX_Checked(box)
#define TSVGBox_ToString(box) TSVGBox_ToStringX_Checked(box)
#define TSVGBox_ToAnimate(box) TSVGBox_ToAnimateX_Checked(box)
#else
#define TSVGBox_ToElementBase(box) TSVGBox_ToElementBaseX_Direct(box)
#define TSVGBox_ToRoot(box) TSVGBox_ToRootX_Direct(box)
#define TSVGBox_ToElement(box) TSVGBox_ToElementX_Direct(box)
#define TSVGBox_ToContainer(box) TSVGBox_ToContainerX_Direct(box)
#define TSVGBox_ToShape(box) TSVGBox_ToShapeX_Direct(box)
#define TSVGBox_ToText(box) TSVGBox_ToTextX_Direct(box)
#define TSVGBox_ToImage(box) TSVGBox_ToImageX_Direct(box)
#define TSVGBox_ToString(box) TSVGBox_ToStringX_Direct(box)
#define TSVGBox_ToAnimate(box) TSVGBox_ToAnimateX_Direct(box)
#endif

#define TSVGBox_TypeID(box) ((box)->uObject.fType->fID)
#define TSVGBox_ElementNameID(box) (&(TSVGBox_ToElementBase(box)->fNameID))
#define TSVGBox_ElementTK(box) TOutlineNameID_TK(TSVGBox_ElementNameID(box))
#define TSVGBox_ElementID(box) TOutlineNameID_TKID(TSVGBox_ElementNameID(box))
#define TSVGBox_BoxType(box) SVGDocument_BoxType(TSVGBox_TypeID(box), TSVGBox_ElementNameID(box))

/* for element base */
#define TSVGBox_AttrPix(box) (TSVGBox_ToElementBase(box)->fAttrPix)
#define TSVGBox_EditorElement(box) (TSVGBox_ToElementBase(box)->fEditorElement)
#define TSVGBox_SetEditorElement(box, elm) (TSVGBox_ToElementBase(box)->fEditorElement = (elm))
/* for element */
#define TSVGBox_SideEffect(box) (&(TSVGBox_ToElement(box)->fSideEffect))
#define TSVGBox_Listener(box) (TSVGBox_ToElement(box)->fListener)
#define TSVGBox_Condition(box) (TSVGBox_ToElement(box)->fCondition)
#define TSVGBox_SetListener(box, lsn) (TSVGBox_ToElement(box)->fListener = (lsn))
/* for container */
#define TSVGBox_Transform(box) (&(TSVGBox_ToContainer(box)->fTransform))
/* for shape */
#define TSVGBox_Path(box) (&(TSVGBox_ToShape(box)->fPath))
/* for image */
#define TSVGBox_ImageType(box) (TSVGBox_ToImage(box)->fType)
#define TSVGBox_SetImageType(box, type) (TSVGBox_ToImage(box)->fType = (type))
TSVGDocument* TSVGBox_ImageDocument(TSVGBox* self);
TSVGImage*    TSVGBox_ImagePixelMap(TSVGBox* self);
/* for text */
#define TSVGBox_TextPosition(box) (&(TSVGBox_ToText(box)->fPosition))
/* for string */
#define TSVGBox_StringOffset(box) (TSVGBox_ToString(box)->fBase.fOffset)
#define TSVGBox_StringLength(box) (TSVGBox_ToString(box)->fBase.fLength)

/*
 * API with TSVGBox
 */
slim_int TSVGDocument_BoxSVGInit_Build(TSVGDocument* self, TSVGBox *in_box, TSVGIgnoreCount* inout_ign);
slim_pix TSVGDocument_BoxEditorElement(TSVGDocument *self, slim_pix in_bpix);
void TSVGDocument_BoxRemoveSideEffect(TSVGDocument *self, slim_pix in_bpix);
void     TSVGDocument_BoxSetListener(TSVGDocument* in_doc, slim_pix in_box, slim_pix in_listener);
slim_pix TSVGDocument_BoxListener(TSVGDocument* in_doc, slim_pix in_box);

typedef void (*SVGListenerBag_TidyItemProc)(TSVGListenerBag *in_bag, slim_pix in_pix, TSVGListenerItem *in_item, slim_opaque in_ctx);
void TSVGDocument_BoxRemoveListener(TSVGDocument *self, TSVGListenerBag *in_bag, SVGListenerBag_TidyItemProc in_proc, slim_pix in_bpix, slim_opaque in_ctx);
slim_pix TSVGListenerBag_AppendItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box);
slim_pix TSVGListenerBag_AppendFocusItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box);
slim_pix TSVGListenerBag_AppendAItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box);
slim_pix TSVGListenerBag_AppendPointerItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_bpix);
slim_bool TSVGListenerBag_SetupFocusItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_box);
slim_bool TSVGListenerBag_SetupPointerItem(TSVGListenerBag *self, TSVGDocument* in_doc, slim_pix in_bpix);
slim_pix TSVGListenerBag_FindAItem(TSVGListenerBag *self, slim_pix in_listener);
slim_pix TSVGListenerBag_FindFocusItem(TSVGListenerBag *self, slim_pix in_listener);
slim_pix TSVGListenerBag_FindPointerItem(TSVGListenerBag *self, slim_pix in_listener);

/* to determine box type */
slim_int SVGDocument_BoxType(slim_int in_type, TOutlineNameID *in_nameid);
slim_int TSVGDocument_BoxTypeID(TSVGDocument *self, slim_pix in_bpix);
slim_int TSVGDocument_BoxElementID(TSVGDocument *self, slim_pix in_bpix);
slim_bool TSVGDocument_IsElemFocusable(TSVGDocument *doc, slim_pix in_bpix);
slim_pix TSVGDocument_LookUpSEItem(TSVGDocument* in_doc, TSVGBox* in_box, slim_int in_attr_id);
#define  TSVGDocument_LookUpSEItemByType(self, box, type) TSideEffect_LookUpSEItemByType(TSVGDocument_SEClass(self), &((box)->uElement.fSideEffect), (type))
slim_bool TSVGBox_IsTransformable(TSVGBox *in_box);
#define   TSVGBox_IsContainer(box) TSVGBox_IsTransformable(box)
slim_bool TSVGDocument_IsGraphicsElement(TSVGDocument *doc, slim_pix in_bpix);
slim_bool TSVGDocument_IsDisplayVisible(TSVGDocument *self, slim_pix in_bpix);
 
/* parsing utility */
slim_int TSVGDocument_GetAttrs_RectInfo(TSVGDocument* self, TSVGBox* in_box, TRectInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_ViewportInfo(TSVGDocument* self, TSVGBox* in_box, TViewportInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_TextPosition(TSVGDocument* self, TSVGBox* in_box, TTextPosition* out_pos, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_NumStopElements(TSVGDocument* self, slim_pix in_grad);
slim_int TSVGDocument_StopIndex(TSVGDocument* self, slim_pix in_box_pix, slim_int* out_index);
slim_int TSVGDocument_GetAttrs_Grad(TSVGDocument* self, TSVGBox_Element* in_box, TGradientInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_LGrad(TSVGDocument* self, TSVGBox_Element* in_box, TGradientInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_RGrad(TSVGDocument* self, TSVGBox_Element* in_box, TGradientInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_Stop(TSVGDocument* self, TSVGBox_Element* in_box, TColor* out_color, slim_fxp_h* out_offset, slim_fxp* out_opacity, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_ReadAttrs_Stop(TSVGDocument* self, TSVGBox_Element* in_box, TColor* out_color, slim_fxp_h* out_offset, slim_fxp* out_opacity, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_Rect(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Rect* out_rect, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_Line(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Line *out_line, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_Circle(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Circle* out_circle, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_Ellipse(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Ellipse* out_ellipse, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_X_Y(TSVGDocument* self, TSVGBox* in_box, TFXPQuantity *out_x, TFXPQuantity *out_y, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_FontInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_FontFaceInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontFaceInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_FontGlyphInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontGlyphInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_FontKernInfo(TSVGDocument* self, TSVGBox* in_box, TSVGFontKernInfo* out_info, TSVGIgnoreCount *inout_ignore);
slim_int TSVGDocument_GetAttrs_Path(TSVGDocument* self, TSVGBox* in_box, TFXPCode* out_path);
slim_int TSVGDocument_GetAttrs_SnapshotTime(TSVGDocument* self, TSVGBox* in_box, slim_int *out_sstime);
slim_int TSVGDocument_SetAttrs_Path(TSVGDocument* self, TSVGBox* in_box, TFXPCode in_path);
slim_int TSVGDocument_GetAttrs_Star(TSVGDocument* self, TSVGBox_Shape* in_box, TShape_Star* out_star, TSVGIgnoreCount *inout_ignore);


/*
 * outline build cookie subclass
 */
struct TSVGOutlineBuildCookie_ {
	TXMLOutlineBuildCookie fBase;
	slim_int      fSpaceType; /* SLIM_SVG_SPACE_TYPE_* */
	TMarkupInfo*  fMarkupInfo;
	TSVGDocument* fDocument;
	TMessageQueue *fQueue;
	slim_bool fSVGElemStarted;
	slim_bool fFirstElemEnded;
};
typedef struct TSVGOutlineBuildCookie_ TSVGOutlineBuildCookie;

void TSVGOutlineBuildCookie_Init(TSVGOutlineBuildCookie* self, TSVGDocument* in_doc, TXMLReader* in_reader, TMarkupInfo* in_mlinfo, TMessageQueue *fQueue);
void TSVGOutlineBuildCookie_Tidy(TSVGOutlineBuildCookie* self);

void SVGOutlineBuilder_Initialize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class);
void SVGOutlineBuilder_Finalize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class);
void SVGOutlineBuilder_Readable(TPageOutline *in_outline, slim_pix *out_pix, slim_int *out_dir);

slim_int PageOutline_SVG_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size);

/* Side Effect Update */
struct TSideEffectUpdate_ {
	/* assoc */
	TSVGDocument*     fDocument;
	TLinearArray      fBoxList; /* TLinearArray<slim_pix<TSVGBox>> */
	/* state */
	slim_int fSleep;
};
typedef struct TSideEffectUpdate_ TSideEffectUpdate;

slim_bool TSideEffectUpdate_Initialize(TSideEffectUpdate* self, TSVGDocument* in_doc);
void TSideEffectUpdate_Finalize(TSideEffectUpdate* self);
slim_bool TSideEffectUpdate_AppendTarget(TSideEffectUpdate* self, slim_pix in_pix);

#define TSideEffectUpdate_Length(self) TLinearArray_Length( &(self)->fBoxList )
#define TSideEffectUpdate_LockBoxList(self) ((slim_pix*)TLinearArray_LockBuffer( &(self)->fBoxList ))
#define TSideEffectUpdate_UnlockBoxList(self) TLinearArray_UnlockBuffer( &(self)->fBoxList )
#define TSideEffectUpdate_MakeEmpty(self) TLinearArray_MakeEmpty( &(self)->fBoxList )

slim_int TSVGDocument_BoxNewSEItem(TSVGDocument* self, slim_pix in_bpix, slim_int in_attr_id, slim_pix *out_pix);
slim_int TSVGDocument_BoxNewSEItemAnimate(TSVGDocument *self, slim_pix in_bpix, TAnimateItem *in_item, slim_pix *out_spix);

slim_bool TSVGDocument_IsInherit(TSVGDocument* self, TSVGBox *in_box, slim_int in_attr_id);
void TSVGDocument_ProcessBolder(TSVGDocument* self, slim_pix in_bpix, TSVGValue *out_val);
void TSVGDocument_ProcessLighter(TSVGDocument* self, slim_pix in_bpix, TSVGValue *out_val);
slim_int TSVGDocument_ReadViewportInfo(TSVGDocument* in_doc, TSVGBox* in_box, TViewportInfo* out_info);
slim_int TSVGDocument_ReadValue(TSVGDocument* self, slim_int in_attr_id, slim_int in_elem_id, slim_int in_off, slim_int in_len, TSVGValue* out_val, slim_int *out_of);
slim_int TSVGDocument_ReadValueSS(TSVGDocument *self, slim_int in_attr_id, slim_int in_elem_id, slim_char *in_s, slim_int in_len,  TSVGValue* out_val, slim_int *out_of);
slim_int TSVGDocument_ReadCurrentViewportInfo(TSVGDocument* self, TSVGBox* in_box, TViewportInfo* out_info, TSVGIgnoreCount* inout_ignore);
slim_int TSVGDocument_ReadOriginalViewbox(TSVGDocument *self, TSVGBox *in_box, TFXPRect *out_rect, TSVGIgnoreCount *inout_ign);
slim_int TSVGDocument_ReadCurrentViewbox(TSVGDocument *self, TSVGBox *in_box, TFXPRect *out_rect, TSVGIgnoreCount* inout_ignore);
slim_int TSVGDocument_ReadOriginalTransform(TSVGDocument *self, TSVGBox *in_box, TFXPTransform *out_trans);
slim_int TSVGDocument_ReadCurrentTransform(TSVGDocument *self, TSVGBox *in_box, TFXPTransform *out_trans);

slim_int TSVGDocument_OriginalValue(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id, TSVGValue *out_val, slim_bool* out_given);
slim_int TSVGDocument_SideEffectValue(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id, TSVGValue *out_val);
slim_int TSVGDocument_CurrentValue(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id, TSVGValue *out_val, slim_bool *out_given);
slim_int TSVGDocument_GetOriginalTextTS(TSVGDocument *self, slim_pix in_bpix, TString *out_str);
slim_int TSVGDocument_GetCurrentTextTS(TSVGDocument *self, slim_pix in_bpix, TString *out_str);
slim_int TSVGDocument_GetCurrentHRefFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs);
slim_int TSVGDocument_BoxGetOriginalHRefFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs);
slim_int TSVGDocument_BoxGetCurrentHRefFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs);
slim_int TSVGDocument_GetOriginalTargetFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs);
slim_int TSVGDocument_BoxGetOriginalTargetFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs);
slim_int TSVGDocument_GetCurrentTargetFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs);
slim_int TSVGDocument_BoxGetCurrentTargetFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs);
slim_int TSVGDocument_GetOriginalObserverFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs);
slim_int TSVGDocument_GetOriginalHandlerFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs);
slim_int TSVGDocument_GetCurrentIdFS(TSVGDocument *self, TSVGBox *in_box, TFixedString *out_fs);
slim_int TSVGDocument_BoxGetCurrentIdFS(TSVGDocument *self, slim_pix in_bpix, TFixedString *out_fs);
slim_int TSVGDocument_BoxCurrentValue(TSVGDocument *self, slim_pix in_pix, slim_int in_attr_id, TSVGValue *out_val, slim_bool *out_given);
slim_int TSVGDocument_BoxOriginalValue(TSVGDocument *self, slim_pix in_pix, slim_int in_attr_id, TSVGValue *out_val);
slim_int TSVGDocument_BoxSideEffectValue(TSVGDocument *self, slim_pix in_pix, slim_int in_attr_id, TSVGValue *out_val);

slim_int TSVGDocument_ViewportFill_Attr(TSVGDocument* self, slim_bool* out_transparent, TColor* out_color, slim_bool *out_given);
slim_int TSVGDocument_ViewportFillOpacity_Attr(TSVGDocument* self, slim_int* out_opacity, slim_bool *out_given);

slim_int TSVGDocument_ViewportFill_StyleProp(TSVGDocument* self, slim_bool* out_fill, TColor* out_color);
slim_int TSVGDocument_ViewportFillOpacity_StyleProp(TSVGDocument* self, slim_int *out_opacity);

/*
 * code is generated automaticaly. 
 * copy from slim_svg_document_switchs.inl to update
 */
slim_int TSVGDocument_ReadOriginalRectInfo(TSVGDocument* self, TSVGBox* in_box, TRectInfo* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_ReadCurrentRectInfo(TSVGDocument* self, TSVGBox* in_box, TRectInfo* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_BoxOriginalRectInfo(TSVGDocument* self, slim_pix in_bpix, TRectInfo* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_BoxCurrentRectInfo(TSVGDocument* self, slim_pix in_bpix, TRectInfo* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_ReadOriginalPath(TSVGDocument* self, TSVGBox* in_box, TFXPCode* out_val );
slim_int TSVGDocument_ReadCurrentPath(TSVGDocument* self, TSVGBox* in_box, TFXPCode* out_val );
slim_int TSVGDocument_BoxOriginalPath(TSVGDocument* self, slim_pix in_bpix, TFXPCode* out_val );
slim_int TSVGDocument_BoxCurrentPath(TSVGDocument* self, slim_pix in_bpix, TFXPCode* out_val );
slim_int TSVGDocument_ReadOriginalHRef(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val );
slim_int TSVGDocument_ReadCurrentHRef(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val );
slim_int TSVGDocument_BoxOriginalHRef(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val );
slim_int TSVGDocument_BoxCurrentHRef(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val );
slim_int TSVGDocument_ReadOriginalTarget(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val );
slim_int TSVGDocument_ReadCurrentTarget(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val );
slim_int TSVGDocument_BoxOriginalTarget(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val );
slim_int TSVGDocument_BoxCurrentTarget(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val );
slim_int TSVGDocument_ReadOriginalTextPosition(TSVGDocument* self, TSVGBox* in_box, TTextPosition* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_ReadCurrentTextPosition(TSVGDocument* self, TSVGBox* in_box, TTextPosition* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_BoxOriginalTextPosition(TSVGDocument* self, slim_pix in_bpix, TTextPosition* out_val , TSVGIgnoreCount* inout_ign);
slim_int TSVGDocument_BoxCurrentTextPosition(TSVGDocument* self, slim_pix in_bpix, TTextPosition* out_val , TSVGIgnoreCount* inout_ign);

slim_bool TSVGDocument_IsAttrsSpecified(TSVGDocument *self, slim_pix in_bpix);
slim_bool TSVGDocument_IsAttrsValid(TSVGDocument *self, slim_pix in_bpix);
slim_bool TSVGDocument_IsURLValid(TSVGDocument *self, slim_pix in_bpix);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_DOC_H_PRIVATE*/
