/*
	plstyle.c
	Copyright(c) 2007-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifdef UNIT_TEST
#define SLIM_CONFIG_USE_PLATE
#include "noslim.h"
#include "plstyle.h"
#else
#include <slim/libplate.h>
#include <slim/private/libplate.h>
#endif


#ifdef SLIM_CONFIG_USE_PLATE


#ifdef UNIT_TEST
#define PLSTYLE_UNITTEST_DP SLIM_DP
#else
#define PLSTYLE_UNITTEST_DP(arg) ((void)0)
#endif


#define TPLStyleManager_Lock(self) ((iTPLStyleManager *)self)
#define TPLStyleManager_Unlock(self) ((void)0)
#define TPLStyleManager_Locate TPLStyleManager_Lock
#define TPLStyleManager_Unlocate TPLStyleManager_Unlock


/* -- style */
struct iTPLStyleManager_ {
	TPLGlobal *fGlobal;
	slim_byte *fBinary;
	slim_int fBinarySize;
	slim_int fImageSegmentDisplacement;
	slim_bool fRegisterSkin;
	
	struct {
		slim_bool fReading;
		slim_int fPosition;
	} fReadHead;
};
typedef struct iTPLStyleManager_ iTPLStyleManager;

static slim_bool TPLStyleManager_Initialize(TPLStyleManager *self, TPLGlobal *in_global);
static void TPLStyleManager_Finalize(TPLStyleManager *self);
static slim_bool TPLStyleManager_CheckHeader(TPLStyleManager *self);
static slim_bool TPLStyleManager_IsValidVersion(TPLStyleManager *self);
static slim_bool TPLStyleManager_ReadImageSegmentDisplacement(TPLStyleManager *self);
static slim_bool TPLStyleManager_SkipReserved(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyles(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Textarea(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Button(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Check(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Radio(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_List(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Choice(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_ScrollBar(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Pane(TPLStyleManager *self);
static slim_bool TPLStyleManager_ApplyStyle_Cursor(TPLStyleManager *self);

static slim_bool TPLStyleManager_ApplySkin(TPLStyleManager *self, slim_int in_class_id, slim_int in_state_flag, slim_int in_id);


static TPWSSkin TPLStyleManager_SetSkin(TPLStyleManager *self, slim_int in_class_id, slim_int in_state_flag, slim_int in_id, slim_int in_size_from, slim_int in_size_to, TWWWPixelMap *in_pixmap);

static slim_bool TPLStyleManager_ConvertToNativePixelMap(TPLStyleManager *self, TWWWPixelMap *in_dest_pixmap, TWWWPixelMap *in_src_pixmap);
static TWWWPixelMap *PLStyleManager_NewWWWPixelMap(TPLStyleManager *self, slim_int in_type, slim_int in_width, slim_int in_height, void *in_pixel, void *in_mask, void *in_palette);
static void PLStyleManager_DeleteWWWPixelMap(TWWWPixelMap *in_pixmap);

static TWWWPixelMap *TPLStyleManager_ImageSegment_NewWWWPixelMap(TPLStyleManager *self, slim_int in_image_segment_index, slim_int *out_width, slim_int *out_height);
static void TPLStyleManager_SetDrawType(TPLStyleManager *self, slim_int in_class_id, slim_int in_drawtype);

static slim_int TPLStyleManager_ImageSegment_GetPixelMapType(TPLStyleManager *self, slim_int in_image_segment_index);
#ifdef UNIT_TEST
static slim_int TPLStyleManager_ImageSegment_GetPaletteType(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetPixelMapFlag(TPLStyleManager *self, slim_int in_image_segment_index);
#endif
static slim_int TPLStyleManager_ImageSegment_GetWidth(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetHeight(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetRowBytes(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetMaskRowBytes(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetMaskDisplacement(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetPaletteDisplacement(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetPixelAlignmentAdjust(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_int TPLStyleManager_ImageSegment_GetMaskAlignmentAdjust(TPLStyleManager *self, slim_int in_image_segment_index);
static slim_byte * TPLStyleManager_ImageSegment_GetPixelMapPixels(TPLStyleManager *self, slim_int in_image_segment_index);

/* read head */
static slim_bool TPLStyleManager_ReadHead_Start(TPLStyleManager *self);
static void TPLStyleManager_ReadHead_End(TPLStyleManager *self);
static slim_bool TPLStyleManager_ReadHead_IsValidIndex(TPLStyleManager *self, slim_int in_index);
static slim_bool TPLStyleManager_ReadHead_Forward(TPLStyleManager *self, slim_int in_nbyte);
static slim_bool TPLStyleManager_ReadHead_ReadBytes(TPLStyleManager *self, slim_int in_nbyte, slim_byte *out_buffer);
static slim_bool TPLStyleManager_ReadHead_ReadByte(TPLStyleManager *self, slim_byte *out_byte);
static slim_bool TPLStyleManager_ReadHead_ReadByteForward(TPLStyleManager *self, slim_byte *out_byte);
static slim_bool TPLStyleManager_ReadHead_ReadWord(TPLStyleManager *self, slim_word *out_word);
static slim_bool TPLStyleManager_ReadHead_ReadWordForward(TPLStyleManager *self, slim_word *out_word);
static slim_int TPLStyleManager_ReadHead_GetCurrentPosition(TPLStyleManager *self);


TPLStyleManager *
PLStyleManager_New(TPLGlobal *in_global)
{
	TPLStyleManager *self;

	SLIM_ASSERT(in_global);

	self = slim_memory_alloc(sizeof(iTPLStyleManager));
	if (!self){
		return slim_nil;
	}
	if (!TPLStyleManager_Initialize(self, in_global)){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

void
TPLStyleManager_Delete(TPLStyleManager *self)
{
	SLIM_ASSERT(self);
	TPLStyleManager_Finalize(self);
	slim_memory_free(self);
}

static slim_bool
TPLStyleManager_Initialize(TPLStyleManager *self, TPLGlobal *in_global)
{
	iTPLStyleManager *iself;

	SLIM_ASSERT(sizeof(slim_byte) == 1);
	SLIM_ASSERT(sizeof(slim_half) == 2);
	SLIM_ASSERT(sizeof(slim_word) == 4);

	iself = TPLStyleManager_Lock(self);
	iself->fGlobal = in_global;
	iself->fBinary = slim_nil;
	iself->fBinarySize= 0;
	iself->fImageSegmentDisplacement= 0;
	iself->fRegisterSkin = slim_true;
	iself->fReadHead.fReading = slim_false;
	iself->fReadHead.fPosition = 0;
	TPLStyleManager_Unlock(self);
	return slim_true;
}

static void
TPLStyleManager_Finalize(TPLStyleManager *self)
{
}

slim_bool
TPLStyleManager_SetResource(TPLStyleManager *self, void *in_resource, slim_int in_resource_size)
{
	iTPLStyleManager *iself;

	if (!SLIM_ADDRESSALIGN(in_resource, sizeof(slim_word))) {
		SLIM_ASSERT_MSG(slim_false, "Resource data must be aligned word size! see .rdata segment alignment option.");
		return slim_false;
	}

	iself = TPLStyleManager_Lock(self);
	iself->fBinary = (slim_byte *)in_resource;
	iself->fBinarySize = in_resource_size;
	TPLStyleManager_Unlock(self);

	return slim_true;
}

void *
TPLStyleManager_UnsetResource(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	void *ret;

	iself = TPLStyleManager_Lock(self);
	TPLGlobal_ClearSkin(iself->fGlobal);
	ret = iself->fBinary;
	iself->fBinary = slim_nil;
	iself->fBinarySize = 0;
	TPLStyleManager_Unlock(self);
	return ret;
}

slim_bool
TPLStyleManager_Apply(TPLStyleManager *self, slim_bool in_skin_regist)
{
	slim_bool ret;

	ret = TPLStyleManager_ReadHead_Start(self);
	if (ret) {
		ret = ret && TPLStyleManager_CheckHeader(self);
		ret = ret && TPLStyleManager_IsValidVersion(self);
		ret = ret && TPLStyleManager_ReadImageSegmentDisplacement(self);
		ret = ret && TPLStyleManager_SkipReserved(self);
		ret = ret && TPLStyleManager_ApplyStyles(self);
		TPLStyleManager_ReadHead_End(self);
	}
	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyles(TPLStyleManager *self)
{
	slim_bool ret;

	ret = slim_true;
	ret = ret && TPLStyleManager_ApplyStyle_Button(self);
	ret = ret && TPLStyleManager_ApplyStyle_Textarea(self);
	ret = ret && TPLStyleManager_ApplyStyle_Check(self);
	ret = ret && TPLStyleManager_ApplyStyle_Radio(self);
	ret = ret && TPLStyleManager_ApplyStyle_List(self);
	ret = ret && TPLStyleManager_ApplyStyle_Choice(self);
	ret = ret && TPLStyleManager_ApplyStyle_ScrollBar(self);
	ret = ret && TPLStyleManager_ApplyStyle_Pane(self);
	ret = ret && TPLStyleManager_ApplyStyle_Cursor(self);
	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_Button(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int drawtype;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Button:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (4*3+9))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	TPLStyleManager_ReadHead_Forward(self, 4); /* color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background-color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */

	TPLStyleManager_ReadHead_Forward(self, 4 * 5); /* skip TPLButtonStyle */

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

	ret = slim_true;
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_NORMAL, PWS_SKIN_BUTTON_ID_NORMAL);
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_FOCUSED, PWS_SKIN_BUTTON_ID_NORMAL);
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_HIT, PWS_SKIN_BUTTON_ID_NORMAL);
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_DISABLED, PWS_SKIN_BUTTON_ID_NORMAL);

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_BUTTON, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_Textarea(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int drawtype;
	TPLClass *cls;
	slim_int scrollbar_width;
	slim_int scrollbar_knob_min_size;
	TPLTextStyle *text_style;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Textarea:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (4*3+16))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	cls = TPLGlobal_Class_GetById(iself->fGlobal, PLATE_CLASSID_TEXT);

	TPLStyleManager_ReadHead_Forward(self, 4); /* color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background-color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */

	SLIM_ASSERT(sizeof(slim_int) == sizeof(slim_word));

	/* scrollbar width/knob-size */
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_width);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_knob_min_size);

	/* TODO: set colors/styles */
	TPLStyleManager_ReadHead_Forward(self, 4 * 10); /* skip */

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

#ifdef UNIT_TEST
	PLSTYLE_UNITTEST_DP(("Textarea: scrollbar_width: %d", scrollbar_width));
	PLSTYLE_UNITTEST_DP(("Textarea: scrollbar_knob_min_size: %d", scrollbar_knob_min_size));
#else
	text_style = &cls->fDefaultStyle->u.fText;
	text_style->fScrollBarWidth = scrollbar_width;
	text_style->fScrollBarKnobMinSize = scrollbar_knob_min_size;
#endif

	ret = slim_true;
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_NORMAL, PWS_SKIN_TEXT_ID_NORMAL);
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_FOCUSED, PWS_SKIN_TEXT_ID_NORMAL);
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_HIT, PWS_SKIN_TEXT_ID_NORMAL);
	ret = ret && TPLStyleManager_ApplySkin(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_DISABLED, PWS_SKIN_TEXT_ID_NORMAL);

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_TEXT, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_Check(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int drawtype;
	slim_int id;
	slim_int class_id;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Check:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (4*3+5))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	TPLStyleManager_ReadHead_Forward(self, 4); /* color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background-color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */

	TPLStyleManager_ReadHead_Forward(self, 4 * 2); /* skip TPLCheckStyle */

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

	id = PWS_SKIN_CHECK_ID_NORMAL;
	class_id = PLATE_CLASSID_CHECK;
	ret = slim_true;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_HIT, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL|PWS_STATEFLAG_CHECKED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_CHECKED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_HIT|PWS_STATEFLAG_CHECKED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_CHECKED, id);
	
	/* TODO: background */

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_CHECK, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_Radio(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int drawtype;
	slim_int id;
	slim_int class_id;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Radio:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (4*3+5))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	TPLStyleManager_ReadHead_Forward(self, 4); /* color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background-color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */

	TPLStyleManager_ReadHead_Forward(self, 4 * 2); /* skip fStyle */

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

	id = PWS_SKIN_RADIO_ID_NORMAL;
	class_id = PLATE_CLASSID_CHECK; /* NOTE: radio's CLASSID is CHECK... */
	ret = slim_true;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_HIT, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL|PWS_STATEFLAG_CHECKED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_CHECKED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_HIT|PWS_STATEFLAG_CHECKED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_CHECKED, id);
	
	/* TODO: background */

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_CHECK, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_List(TPLStyleManager *self)
{
	TPLClass *cls;
	TPLListStyle *list_style;
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int class_id;
	slim_int drawtype;
	slim_int id;
	slim_int scrollbar_knob_min_size;
	slim_int scrollbar_width;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_List:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (4*3+19))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	cls = TPLGlobal_Class_GetById(iself->fGlobal, PLATE_CLASSID_LIST);

	TPLStyleManager_ReadHead_Forward(self, 4); /* color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background-color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */

	/* scrollbar width/knob-size */
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_width);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_knob_min_size);

	/* TODO: set colors/styles */
	TPLStyleManager_ReadHead_Forward(self, 4 * 14); /* skip */

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

#ifdef UNIT_TEST
	PLSTYLE_UNITTEST_DP(("List: scrollbar_width: %d", scrollbar_width));
	PLSTYLE_UNITTEST_DP(("List: scrollbar_knob_min_size: %d", scrollbar_knob_min_size));
#else
	list_style = &cls->fDefaultStyle->u.fList;
	list_style->fScrollBarWidth = scrollbar_width;
	list_style->fScrollBarKnobMinSize = scrollbar_knob_min_size;
#endif

	id = PWS_SKIN_LIST_ID_NORMAL;
	class_id = PLATE_CLASSID_LIST;
	ret = slim_true;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_SELECTED, id);
	
	id = PWS_SKIN_LIST_ID_BACKGROUND;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_LIST, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_Choice(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int drawtype;
	TPLClass *cls;
	slim_int scrollbar_width;
	slim_int scrollbar_knob_min_size;
	slim_int button_width;
	TPLChoiceStyle *choice_style;
	slim_int id;
	slim_int class_id;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Choice:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (4*3+7 + 4*3+20))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	cls = TPLGlobal_Class_GetById(iself->fGlobal, PLATE_CLASSID_CHOICE);

	/* choice style */
	TPLStyleManager_ReadHead_Forward(self, 4); /* color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background-color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&button_width);
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* skip colors*/

	/* dropdown list color/margins*/
	TPLStyleManager_ReadHead_Forward(self, 4); /* foreground color */
	TPLStyleManager_ReadHead_Forward(self, 4); /* background color */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* internal margin */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-width */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* padding */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-style */
	TPLStyleManager_ReadHead_Forward(self, 4 * 4); /* border-color */

	/* dropdown list style */
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_width);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_knob_min_size);
	TPLStyleManager_ReadHead_Forward(self, 4 * 14); /* dropdown styles */

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

#ifdef UNIT_TEST
	PLSTYLE_UNITTEST_DP(("Choice: button_width: %d", button_width));
	PLSTYLE_UNITTEST_DP(("Choice: scrollbar_width: %d", scrollbar_width));
	PLSTYLE_UNITTEST_DP(("Choice: scrollbar_knob_min_size: %d", scrollbar_knob_min_size));
#else
	choice_style = &cls->fDefaultStyle->u.fChoice;
	choice_style->fButtonWidth = button_width;
	choice_style->fDropDownList.fStyle.fScrollBarWidth = scrollbar_width;
	choice_style->fDropDownList.fStyle.fScrollBarKnobMinSize = scrollbar_knob_min_size;
#endif

	ret = slim_true;
	class_id = PLATE_CLASSID_CHOICE;
	id = PWS_SKIN_CHOICE_ID_BOX_SURFACE;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_SELECTED, id);

	id = PWS_SKIN_CHOICE_ID_BUTTON;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_HIT, id);

	id = PWS_SKIN_CHOICE_ID_LIST_ITEM;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_SELECTED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED|PWS_STATEFLAG_FOCUSED|PWS_STATEFLAG_SELECTED, id);

	id = PWS_SKIN_CHOICE_ID_LIST_BACKGROUND;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_NORMAL, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_FOCUSED, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_HIT, id);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, PWS_STATEFLAG_DISABLED, id);

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_CHOICE, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_ScrollBar(TPLStyleManager *self)
{
	TPLClass *cls;
	iTPLStyleManager *iself;
	slim_bool ret;
	slim_int drawtype;
	slim_int scrollbar_knob_min_size;
	slim_int scrollbar_width;
	slim_int state;
	slim_int class_id;
	TPLScrollBarStyle *scrollbar_style;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_ScrollBar:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (16))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	cls = TPLGlobal_Class_GetById(iself->fGlobal, PLATE_CLASSID_SCROLLBAR);

	TPLStyleManager_ReadHead_Forward(self, 4); /* separator width */
	TPLStyleManager_ReadHead_Forward(self, 4); /* button border */
	TPLStyleManager_ReadHead_Forward(self, 4); /* knob border */
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_width);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_knob_min_size);
	TPLStyleManager_ReadHead_Forward(self, 4); /* show button */
	TPLStyleManager_ReadHead_Forward(self, 4 * 11); /* colors */
	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

#ifdef UNIT_TEST
	PLSTYLE_UNITTEST_DP(("ScrollBar: scrollbar_width: %d", scrollbar_width));
	PLSTYLE_UNITTEST_DP(("ScrollBar: scrollbar_knob_min_size: %d", scrollbar_knob_min_size));
#else
	scrollbar_style = &cls->fDefaultStyle->u.fScrollBar;
	scrollbar_style->fWidth = scrollbar_width;
	scrollbar_style->fKnobMinSize = scrollbar_knob_min_size;
#endif
	
	ret = slim_true;
	class_id = PLATE_CLASSID_SCROLLBAR;
	state = PWS_STATEFLAG_NORMAL;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_BACK);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_BAR);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_UP);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_DOWN);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_BACK);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_BAR);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_LEFT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_RIGHT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_CROSSAREA);

	state = PWS_STATEFLAG_DISABLED;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_BACK);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_BAR);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_UP);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_V_DOWN);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_BACK);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_BAR);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_LEFT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_H_RIGHT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_SCROLLBAR_ID_CROSSAREA);

	TPLStyleManager_Unlock(self);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_SCROLLBAR, drawtype);
	}

	return ret;
}

static slim_bool
TPLStyleManager_ApplyStyle_Pane(TPLStyleManager *self)
{
	TPLClass *cls;
	iTPLStyleManager *iself;
	slim_int scrollbar_knob_min_size;
	slim_int scrollbar_width;
	TPLPaneStyle *pane_style;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Pane:"));

	iself = TPLStyleManager_Lock(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, iself->fReadHead.fPosition + 4 * (2))) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	cls = TPLGlobal_Class_GetById(iself->fGlobal, PLATE_CLASSID_PANE);

	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_width);
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&scrollbar_knob_min_size)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

#ifdef UNIT_TEST
	PLSTYLE_UNITTEST_DP(("Pane: scrollbar_width: %d", scrollbar_width));
	PLSTYLE_UNITTEST_DP(("Pane: scrollbar_knob_min_size: %d", scrollbar_knob_min_size));
#else
	pane_style = &cls->fDefaultStyle->u.fPane;
	pane_style->fScrollBarWidth = scrollbar_width;
	pane_style->fScrollBarKnobMinSize = scrollbar_knob_min_size;
#endif

	TPLStyleManager_Unlock(self);
	return slim_true;
}


static slim_bool
TPLStyleManager_ApplyStyle_Cursor(TPLStyleManager *self)
{
	slim_int class_id;
	slim_int state;
	slim_bool ret;
	slim_int drawtype;

	PLSTYLE_UNITTEST_DP(("ApplyStyle_Cursor:"));

	/* drawtype */
	/* Checking the last one of reading forward is enough*/
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&drawtype)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}

#ifdef UNIT_TEST
	/*PLSTYLE_UNITTEST_DP(("drawtype: %d", drawtype));*/
#else
#endif

	ret = slim_true;
	class_id = PLATE_CLASSID_CURSOR;
	state = PWS_STATEFLAG_NORMAL;
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_DEFAULT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_CROSSHAIR);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_POINTER);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_MOVE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_E_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NE_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NW_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_N_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_SE_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_SW_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_S_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_W_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_TEXT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_WAIT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_PROGRESS);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_HELP);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NONE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_CONTEXT_MENU);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_CELL);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_VERTICAL_TEXT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_ALIAS);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_COPY);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NO_DROP);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NOT_ALLOWED);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EW_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NS_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NESW_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_NWSE_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_COL_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_ROW_RESIZE);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_ALL_SCROLL);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_HAND);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_GRAB);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_GRABBING);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_ZOOM_IN);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_ZOOM_OUT);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION1);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION2);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION3);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION4);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION5);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION6);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION7);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION8);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION9);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION10);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION11);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION12);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION13);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION14);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION15);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION16);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION17);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION18);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION19);
	ret = ret && TPLStyleManager_ApplySkin(self, class_id, state, PWS_SKIN_CURSOR_ID_EXTENSION20);

	if (ret) {
		TPLStyleManager_SetDrawType(self, PLATE_CLASSID_CURSOR, drawtype);
	}

	return ret;
}


static slim_bool
TPLStyleManager_CheckHeader(TPLStyleManager *self)
{
	slim_byte sig0, sig1, sig2, sig3;

	TPLStyleManager_ReadHead_ReadByteForward(self, &sig0);
	TPLStyleManager_ReadHead_ReadByteForward(self, &sig1);
	TPLStyleManager_ReadHead_ReadByteForward(self, &sig2);
	if (!TPLStyleManager_ReadHead_ReadByteForward(self, &sig3)) {
		return slim_false;
	}

	PLSTYLE_UNITTEST_DP(("CheckHeader: %d %d %d %d", sig0, sig1, sig2, sig3));

	if (sig0 == PWSSTYLE_SIGNATURE0 &&
		sig1 == PWSSTYLE_SIGNATURE1 &&
		sig2 == PWSSTYLE_SIGNATURE2 &&
		sig3 == PWSSTYLE_SIGNATURE3) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static slim_bool
TPLStyleManager_IsValidVersion(TPLStyleManager *self)
{
	slim_word version;
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, &version)) {
		return slim_false;
	}
	PLSTYLE_UNITTEST_DP(("Version: %08x", version));
	return (version == PWSSTYLE_VERSION) ? slim_true : slim_false;
}

static slim_bool
TPLStyleManager_ReadImageSegmentDisplacement(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_bool ret;

	iself = TPLStyleManager_Lock(self);
	ret = TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&iself->fImageSegmentDisplacement);
	TPLStyleManager_Unlock(self);

	return ret;
}

static slim_bool
TPLStyleManager_SkipReserved(TPLStyleManager *self)
{
	return TPLStyleManager_ReadHead_Forward(self, 4);
}

#ifdef UNIT_TEST
#else
static void
PLStyleManager_CursorSkinAuxDataFinalize(slim_opaque in_aux_data)
{
	if (in_aux_data){
		TPLCursor_HotSpotInfo_Delete((TPLCursor_HotSpotInfo)in_aux_data);
	}
}
#endif

static slim_bool
TPLStyleManager_ApplySkin(TPLStyleManager *self, slim_int in_class_id, slim_int in_state_flag, slim_int in_id)
{
	iTPLStyleManager *iself;
	TWWWPixelMap *pixmap;
	slim_int index;
	slim_int width, height;
	TPWSSkin skin;
	slim_int have_skin;
	slim_int x1, x2, y1, y2;
	slim_int draw_type;
	slim_int center_type;
	TColor center_color;
	slim_int head_position;
	slim_int hotspot_x, hotspot_y;

	head_position = TPLStyleManager_ReadHead_GetCurrentPosition(self);
	if (!TPLStyleManager_ReadHead_IsValidIndex(self, head_position + 4 * 9)) {
		return slim_false;
	}

	iself = TPLStyleManager_Lock(self);

	SLIM_ASSERT(sizeof(slim_int) == sizeof(slim_word));

	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&have_skin);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&x1);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&x2);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&y1);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&y2);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&hotspot_x);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&hotspot_y);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&draw_type);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&center_type);
	TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&center_color);
	if (!TPLStyleManager_ReadHead_ReadWordForward(self, (slim_word *)&index)) {
		TPLStyleManager_Unlock(self);
		return slim_false;
	}
	index += iself->fImageSegmentDisplacement;

	TPLStyleManager_Unlock(self);

#ifdef UNIT_TEST
	PLSTYLE_UNITTEST_DP(("ApplySkin: have_skin: %d", have_skin));
	PLSTYLE_UNITTEST_DP(("ApplySkin: separate x1: %d", x1));
	PLSTYLE_UNITTEST_DP(("ApplySkin: separate x2: %d", x2));
	PLSTYLE_UNITTEST_DP(("ApplySkin: separate y1: %d", y1));
	PLSTYLE_UNITTEST_DP(("ApplySkin: separate y2: %d", y2));
	PLSTYLE_UNITTEST_DP(("ApplySkin: hotspot_x: %d", hotspot_x));
	PLSTYLE_UNITTEST_DP(("ApplySkin: hotspot_y: %d", hotspot_y));
	PLSTYLE_UNITTEST_DP(("ApplySkin: draw_type: %d", draw_type));
	PLSTYLE_UNITTEST_DP(("ApplySkin: center_type: %d", center_type));
	PLSTYLE_UNITTEST_DP(("ApplySkin: center_color: %d", center_color));
	PLSTYLE_UNITTEST_DP(("ApplySkin: image_segment_index: %d", index));
#endif

	if (have_skin) {
		SLIM_ASSERT(have_skin == 1);
		pixmap = TPLStyleManager_ImageSegment_NewWWWPixelMap(self, index, &width, &height);
		
		if (!pixmap) {
			return slim_false;
		}
#ifdef STB_EXT_PIXMAP
		{
			TWWWPixelMap *static_pixmap = slim_nil;
			TWWWPixelMap *external_pixmap;

			external_pixmap = slim_memory_alloc(sizeof(*external_pixmap));
			if (!external_pixmap) {
				PLStyleManager_DeleteWWWPixelMap(pixmap);
				return slim_false;
			}

			/* make a copy into the external VideoRAM for the skin pixmap
			 * this will speed up the blitting later on */
			if (! TWWWPixelMap_InitializePixelMap(external_pixmap, pixmap->fPixelMapType, pixmap->fWidth, pixmap->fHeight, pixmap) ) {
				slim_memory_free(external_pixmap);
				PLStyleManager_DeleteWWWPixelMap(pixmap);
				return slim_false;
			}

			static_pixmap = pixmap;
			pixmap = external_pixmap;
			PLStyleManager_DeleteWWWPixelMap(static_pixmap);
		}
#endif /* STB_EXT_PIXMAP */

		skin = TPLStyleManager_SetSkin(self, in_class_id, in_state_flag, in_id, 0, 0, pixmap);
		if (!skin) {
			PLStyleManager_DeleteWWWPixelMap(pixmap);
			return slim_false;
		}
		TPLSkin_SetPixelMapFinalizeProc(skin, PLStyleManager_DeleteWWWPixelMap);
		TPLSkin_SetType(skin, draw_type);
		switch (draw_type) {
		case PLATE_SKIN_TYPE_SEPARATE:
			TPLSkin_SetSeparate(skin, x1, x2, y1, y2);
			TPLSkin_SetCenterType(skin, center_type, center_color);
			break;
		default:
			if (hotspot_x != 0 || hotspot_y != 0) {
#ifdef UNIT_TEST
				PLSTYLE_UNITTEST_DP(("hotspot: %d %d", hotspot_x, hotspot_y));
#else
				TPLCursor_HotSpotInfo hotspot_info;
				iTPLCursor_HotSpotInfo *ihotspot_info;
				hotspot_info = TPLCursor_HotSpotInfo_New();
				if (!hotspot_info){
					return slim_false;
				}
				ihotspot_info = TPLCursor_HotSpotInfo_Locate(hotspot_info);
				ihotspot_info->fX = hotspot_x;
				ihotspot_info->fY = hotspot_y;
				TPLCursor_HotSpotInfo_Unlocate(hotspot_info);
					
				TPLSkin_SetAuxData(skin, (slim_opaque)hotspot_info);
				TPLSkin_SetAuxDataFinalizeProc(skin, PLStyleManager_CursorSkinAuxDataFinalize);
#endif
			}
			break;
		}
	} else {
		/* no skin */
	}

	return slim_true;
}

static TPWSSkin
TPLStyleManager_SetSkin(TPLStyleManager *self,
						slim_int in_class_id, slim_int in_state_flag, slim_int in_id,
						slim_int in_size_from, slim_int in_size_to,
						TWWWPixelMap *in_pixmap)
{
#ifdef UNIT_TEST
	return (TPWSSkin)1;
#else
	iTPLStyleManager *iself;
	TPLClass *cls;
	TPWSSkin skin;

	iself = TPLStyleManager_Lock(self);
	cls = TPLGlobal_Class_GetById(iself->fGlobal, in_class_id);
	skin = TPLGlobal_Class_GetSkin(iself->fGlobal, cls, in_state_flag, in_id, 0);
	if (skin) {
		TPLGlobal_Class_DeleteSkin(iself->fGlobal, skin);
	}
	skin = TPLGlobal_Class_SetSkinPixelMap(iself->fGlobal, cls, in_state_flag, in_id, in_size_from, in_size_to, in_pixmap);
	TPLStyleManager_Unlock(self);
	return skin;
#endif
}

#ifndef UNIT_TEST
static slim_bool
PLStyleManager_PixelMapHasAlpha(slim_int in_type)
{
	switch (in_type) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_RGB16_RE:
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB12:
	case SLIM_WWWPIXMAP_RGB8:
	case SLIM_WWWPIXMAP_RGB8_PAL216:
		return slim_false;
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_RGB32MASK:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_ARGB16_RE:
	case SLIM_WWWPIXMAP_RGB16MASK:
	case SLIM_WWWPIXMAP_RGB16MASK_RE:
	case SLIM_WWWPIXMAP_RGAB16:
	case SLIM_WWWPIXMAP_ARGB12:
	case SLIM_WWWPIXMAP_RGB12MASK:
	case SLIM_WWWPIXMAP_ARGB8:
	case SLIM_WWWPIXMAP_RGB8MASK:
	case SLIM_WWWPIXMAP_ARGB8_PAL216:
	case SLIM_WWWPIXMAP_RGB8MASK_PAL216:
	case SLIM_WWWPIXMAP_CLUTINDEX:
	case SLIM_WWWPIXMAP_INDEX8:
	case SLIM_WWWPIXMAP_INDEX4:
	case SLIM_WWWPIXMAP_INDEX2:
	case SLIM_WWWPIXMAP_INDEX1:
	case SLIM_WWWPIXMAP_SPECIAL32:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
	case SLIM_WWWPIXMAP_SPECIAL16:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
	case SLIM_WWWPIXMAP_SPECIAL8:
	case SLIM_WWWPIXMAP_SPECIAL8MASK:
		return slim_true;
	default:
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
}
#endif

static slim_bool
TPLStyleManager_ConvertToNativePixelMap(TPLStyleManager *self, TWWWPixelMap *in_dest_pixmap, TWWWPixelMap *in_src_pixmap)
{
#ifdef UNIT_TEST
	return slim_true;
#else
	slim_int native_pixmap_type_opaque;
	slim_int native_pixmap_type_transparent;
	slim_int native_pixmap_type;
	iTPLStyleManager *iself;
	slim_bool ret;

	SLIM_ASSERT(in_src_pixmap != slim_nil);
	SLIM_ASSERT(in_dest_pixmap != slim_nil);
	ret = slim_true;

	iself = TPLStyleManager_Lock(self);

	native_pixmap_type_opaque = TPLGlobal_Class_GetNativePixelMapType(iself->fGlobal, SLIM_WWWPIXMAP_RGB32);
	native_pixmap_type_transparent = TPLGlobal_Class_GetNativePixelMapType(iself->fGlobal, SLIM_WWWPIXMAP_ARGB32);
	if (native_pixmap_type_opaque == in_src_pixmap->fPixelMapType ||
		native_pixmap_type_transparent == in_src_pixmap->fPixelMapType) {
		slim_memcpy(in_dest_pixmap, in_src_pixmap, sizeof(*in_src_pixmap));
	} else {
		if (PLStyleManager_PixelMapHasAlpha(in_src_pixmap->fPixelMapType)) {
			native_pixmap_type = native_pixmap_type_transparent;
		} else {
			native_pixmap_type = native_pixmap_type_opaque;
		}
		if (!TWWWPixelMap_InitializePixelMap(in_dest_pixmap, native_pixmap_type,
											 in_src_pixmap->fWidth, in_src_pixmap->fHeight, in_src_pixmap)) {
			ret = slim_false;
		}
	}
	TPLStyleManager_Unlock(self);
	return ret;
#endif
}


static TWWWPixelMap *
PLStyleManager_NewWWWPixelMap(TPLStyleManager *self, slim_int in_type, slim_int in_width, slim_int in_height,
							  void *in_pixel, void *in_mask, void *in_palette)
{
#ifdef UNIT_TEST
	return (TWWWPixelMap *)1;
#else
	iTPLStyleManager *iself;
	TWWWPixelMap *pixmap;
	TWWWPixelMap static_pixmap;

	pixmap = slim_memory_alloc(sizeof(*pixmap));
	if (!pixmap) {
		return slim_nil;
	}

	iself = TPLStyleManager_Lock(self);

	TWWWPixelMap_Initialize(&static_pixmap, TPLGlobal_GetPixelMapClassPool(iself->fGlobal));
	TWWWPixelMap_SetType(&static_pixmap, in_type);
	TWWWPixelMap_SetSize(&static_pixmap, in_width, in_height);
	TWWWPixelMap_SetStaticPixels(&static_pixmap, in_pixel, in_mask, in_palette);
	if (!TPLStyleManager_ConvertToNativePixelMap(self, pixmap, &static_pixmap)) {
		slim_memory_free(pixmap);
		pixmap = slim_nil;
	}
	TWWWPixelMap_Finalize(&static_pixmap);

	TPLStyleManager_Unlock(self);
	return pixmap;
#endif
}

static void
PLStyleManager_DeleteWWWPixelMap(TWWWPixelMap *in_pixmap)
{
#ifdef UNIT_TEST
#else
	if (in_pixmap) {
		TWWWPixelMap_Finalize(in_pixmap);
		slim_memory_free(in_pixmap);
	}
#endif
}


/* image segment */

static TWWWPixelMap *
TPLStyleManager_ImageSegment_NewWWWPixelMap(TPLStyleManager *self, slim_int in_image_segment_index, slim_int *out_width, slim_int *out_height)
{
	slim_byte *mask;
	slim_byte *palette;
	slim_byte *pixels;
	slim_int height;
	slim_int index;
	slim_int mask_displacement;
	slim_int mask_row_bytes;
	slim_int mask_alignment_adjust;
	slim_int palette_displacement;
	slim_int pixel_alignment_adjust;
	slim_int pixelmap_type;
	slim_int row_bytes;
	slim_int width;

	index = in_image_segment_index;

	pixelmap_type = TPLStyleManager_ImageSegment_GetPixelMapType(self, index);
	width = TPLStyleManager_ImageSegment_GetWidth(self, index);
	height = TPLStyleManager_ImageSegment_GetHeight(self, index);
	row_bytes = TPLStyleManager_ImageSegment_GetRowBytes(self, index);
	mask_row_bytes = TPLStyleManager_ImageSegment_GetMaskRowBytes(self, index);
	mask_displacement = TPLStyleManager_ImageSegment_GetMaskDisplacement(self, index);
	palette_displacement = TPLStyleManager_ImageSegment_GetPaletteDisplacement(self, index);
	pixel_alignment_adjust = TPLStyleManager_ImageSegment_GetPixelAlignmentAdjust(self, index);
	mask_alignment_adjust = TPLStyleManager_ImageSegment_GetMaskAlignmentAdjust(self, index);
	pixels = TPLStyleManager_ImageSegment_GetPixelMapPixels(self, index);

#ifdef UNIT_TEST
	{
		slim_byte *p;
		slim_int palette_type;
		slim_int pixelmap_flag;
		slim_int x, y;

		palette_type = TPLStyleManager_ImageSegment_GetPaletteType(self, index);
		pixelmap_flag = TPLStyleManager_ImageSegment_GetPixelMapFlag(self, index);
		
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: PixelMapType: %d", pixelmap_type));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: PaletteType: %08x", palette_type));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: PixelMapFlag: %08x", pixelmap_flag));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: Width: %d", width));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: Height: %d", height));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: RowBytes: %d", row_bytes));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: maskRowBytes: %d", mask_row_bytes));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: mask disp: %d", mask_displacement));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: palette disp: %d", palette_displacement));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: pixel alignment adjust: %d", pixel_alignment_adjust));
		PLSTYLE_UNITTEST_DP(("NewWWWPixelMap: mask alignment adjust: %d", mask_alignment_adjust));

		p = pixels + pixel_alignment_adjust;
		PLSTYLE_UNITTEST_DP(("pixels:"));
		for (y = 0; y < height; y++) {
			for (x = 0; x < row_bytes; x++) {
				PLSTYLE_UNITTEST_DP(("%d", *p++));
			}
		}
		if (mask_displacement != 0) {
			PLSTYLE_UNITTEST_DP(("mask:"));
			p = (unsigned char *)pixels + mask_displacement + mask_alignment_adjust;
			for (y = 0; y < height; y++) {
				for (x = 0; x < mask_row_bytes; x++) {
					PLSTYLE_UNITTEST_DP(("%d", *p++));
				}
			}
		}
		if (palette_displacement != 0) {
			PLSTYLE_UNITTEST_DP(("palette::"));
			p = (unsigned char *)pixels + palette_displacement;
			for (y = 0; y < height; y++) {
				for (x = 0; x < row_bytes; x++) {
					PLSTYLE_UNITTEST_DP(("%d", *p++));
				}
			}
		}
	}
#endif

	SLIM_ASSERT_MSG(SLIM_ROUNDUP_P2(row_bytes, SLIM_WWWPIXMAP_SCANLINEALIGN) == row_bytes,
					"PixelMap's row-bytes was not aligned SLIM_WWWPIXMAP_SCANLINEALIGN!");
	SLIM_ASSERT_MSG(SLIM_ROUNDUP_P2(mask_row_bytes, SLIM_WWWPIXMAP_MASKLINEALIGN) == mask_row_bytes,
					"PixelMap's mask-row-bytes was not aligned SLIM_WWWPIXMAP_MASKLINEALIGN!");

	/* adjust for alignment */
	pixels += pixel_alignment_adjust;
	SLIM_ASSERT(SLIM_ADDRESSALIGN(pixels, SLIM_WWWPIXMAP_SCANLINEALIGN));

	if (mask_displacement != 0) {
		mask = (unsigned char *)pixels + mask_displacement + mask_alignment_adjust;
		SLIM_ASSERT(SLIM_ADDRESSALIGN(mask, SLIM_WWWPIXMAP_MASKLINEALIGN));
	} else {
		mask = slim_nil;
	}
	if (palette_displacement != 0) {
		palette = (unsigned char *)pixels + palette_displacement;
	} else {
		palette = slim_nil;
	}

	*out_width = width;
	*out_height = height;
	return PLStyleManager_NewWWWPixelMap(self, pixelmap_type, width, height, pixels, mask, palette);
}

static void
TPLStyleManager_SetDrawType(TPLStyleManager *self, slim_int in_class_id, slim_int in_drawtype)
{
	iTPLStyleManager *iself;
	TPLClass *cls;

	iself = TPLStyleManager_Lock(self);
	cls = TPLGlobal_Class_GetById(iself->fGlobal, in_class_id);

	switch (in_drawtype) {
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLGlobal_Class_SetDrawType(iself->fGlobal, cls, in_drawtype);
		break;
	case PWS_CONTROL_DRAWTYPE_CUSTOM:
	case PWS_CONTROL_DRAWTYPE_DEFAULT:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPLStyleManager_Unlock(self);
}

static slim_int
TPLStyleManager_ImageSegment_GetX(TPLStyleManager *self, slim_int in_image_segment_index, slim_int in_displacement)
{
	iTPLStyleManager *iself;
	slim_int x;

	iself = TPLStyleManager_Lock(self);
	x = SLIM_PEEK_32_NE_UA(&iself->fBinary[in_image_segment_index + in_displacement]);
	TPLStyleManager_Unlock(self);
	return x;
}

static slim_int
TPLStyleManager_ImageSegment_GetPixelMapType(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 0);
}

#ifdef UNIT_TEST
static slim_int
TPLStyleManager_ImageSegment_GetPaletteType(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 1);
}

static slim_int
TPLStyleManager_ImageSegment_GetPixelMapFlag(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 2);
}
#endif

static slim_int
TPLStyleManager_ImageSegment_GetWidth(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 3);
}

static slim_int
TPLStyleManager_ImageSegment_GetHeight(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 4);
}

static slim_int
TPLStyleManager_ImageSegment_GetRowBytes(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 5);
}

static slim_int
TPLStyleManager_ImageSegment_GetMaskRowBytes(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 6);
}

static slim_int
TPLStyleManager_ImageSegment_GetMaskDisplacement(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 7);
}

static slim_int
TPLStyleManager_ImageSegment_GetPaletteDisplacement(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 8);
}

static slim_int
TPLStyleManager_ImageSegment_GetPixelAlignmentAdjust(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 9);
}

static slim_int
TPLStyleManager_ImageSegment_GetMaskAlignmentAdjust(TPLStyleManager *self, slim_int in_image_segment_index)
{
	return TPLStyleManager_ImageSegment_GetX(self, in_image_segment_index, 4 * 10);
}

static slim_byte *
TPLStyleManager_ImageSegment_GetPixelMapPixels(TPLStyleManager *self, slim_int in_image_segment_index)
{
	iTPLStyleManager *iself;
	slim_byte *pixels;

	iself = TPLStyleManager_Lock(self);
	pixels = (slim_byte *)&iself->fBinary[in_image_segment_index + 4 * 11];
	TPLStyleManager_Unlock(self);
	return pixels;
}


/* read head */

static slim_bool
TPLStyleManager_ReadHead_Start(TPLStyleManager *self)
{
	iTPLStyleManager *iself;

	iself = TPLStyleManager_Lock(self);
	SLIM_ASSERT(!iself->fReadHead.fReading);
	iself->fReadHead.fPosition = 0;
	iself->fReadHead.fReading = slim_true;
	TPLStyleManager_Unlock(self);
	return slim_true;
}

static void
TPLStyleManager_ReadHead_End(TPLStyleManager *self)
{
	iTPLStyleManager *iself;

	iself = TPLStyleManager_Lock(self);
	SLIM_ASSERT(iself->fReadHead.fReading);
	iself->fReadHead.fReading = slim_false;
	TPLStyleManager_Unlock(self);
}

static slim_bool
TPLStyleManager_ReadHead_IsValidIndex(TPLStyleManager *self, slim_int in_index)
{
	iTPLStyleManager *iself;
	slim_bool ret;

	iself = TPLStyleManager_Lock(self);
	ret = (in_index < iself->fBinarySize) ? slim_true : slim_false;
	TPLStyleManager_Unlock(self);
	return ret;
}

static slim_bool
TPLStyleManager_ReadHead_ReadBytes(TPLStyleManager *self, slim_int in_nbyte, slim_byte *out_buffer)
{
	slim_int i;
	iTPLStyleManager *iself;

	iself = TPLStyleManager_Lock(self);
	SLIM_ASSERT(iself->fReadHead.fReading);
	SLIM_ASSERT(out_buffer);

	if (iself->fBinarySize != -1){
		if ((iself->fReadHead.fPosition + in_nbyte) >= iself->fBinarySize){
			TPLStyleManager_Unlock(self);
			return slim_false;
		}
	}

	for (i = 0; i < in_nbyte; i++){
		out_buffer[i] = iself->fBinary[iself->fReadHead.fPosition + i];
	}
	TPLStyleManager_Unlock(self);
	return slim_true;
}

static slim_bool
TPLStyleManager_ReadHead_ReadByte(TPLStyleManager *self, slim_byte *out_byte)
{
	return TPLStyleManager_ReadHead_ReadBytes(self, 1, out_byte);
}

static slim_bool
TPLStyleManager_ReadHead_Forward(TPLStyleManager *self, slim_int in_nbyte)
{
	iTPLStyleManager *iself;

	iself = TPLStyleManager_Lock(self);
	SLIM_ASSERT(iself->fReadHead.fReading);

	iself->fReadHead.fPosition += in_nbyte;

	if (iself->fBinarySize != -1){
		if (iself->fReadHead.fPosition >= iself->fBinarySize){
			TPLStyleManager_Unlock(self);
			return slim_false;
		}
	}
	TPLStyleManager_Unlock(self);
	return slim_true;
}

static slim_bool
TPLStyleManager_ReadHead_ReadWord(TPLStyleManager *self, slim_word *out_word)
{
	iTPLStyleManager *iself;
	void *addr;

	iself = TPLStyleManager_Lock(self);
	SLIM_ASSERT(iself->fReadHead.fReading);
	SLIM_ASSERT(out_word);

	if (iself->fBinarySize != -1) {
		if ((iself->fReadHead.fPosition + sizeof(*out_word)) >= iself->fBinarySize) {
			TPLStyleManager_Unlock(self);
			return slim_false;
		}
	}

	addr = (void *)&iself->fBinary[iself->fReadHead.fPosition];
	if (SLIM_ADDRESSALIGN(addr, sizeof(*out_word))) {
		*out_word = SLIM_PEEK_32_NE_AL(addr);
	} else {
		*out_word = SLIM_PEEK_32_NE_UA(addr);
	}
	TPLStyleManager_Unlock(self);
	return slim_true;
}

static slim_bool
TPLStyleManager_ReadHead_ReadByteForward(TPLStyleManager *self, slim_byte *out_byte)
{
	if (!TPLStyleManager_ReadHead_ReadByte(self, out_byte)){
		return slim_false;
	}
	if (!TPLStyleManager_ReadHead_Forward(self, sizeof(*out_byte))){
		return slim_false;
	}
	return slim_true;
}

static slim_bool
TPLStyleManager_ReadHead_ReadWordForward(TPLStyleManager *self, slim_word *out_word)
{
	if (!TPLStyleManager_ReadHead_ReadWord(self, out_word)){
		return slim_false;
	}
	if (!TPLStyleManager_ReadHead_Forward(self, sizeof(*out_word))){
		return slim_false;
	}
	return slim_true;
}

static slim_int
TPLStyleManager_ReadHead_GetCurrentPosition(TPLStyleManager *self)
{
	iTPLStyleManager *iself;
	slim_int position;

	iself = TPLStyleManager_Lock(self);
	position = iself->fReadHead.fPosition;
	TPLStyleManager_Unlock(self);
	return position;
}

#endif	/* SLIM_CONFIG_USE_PLATE */
