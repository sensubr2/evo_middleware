/*
	slim_pmaker_smil_animate.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL

#define TSMILPageMaker_AnimateInterval(self) 10

static slim_bool TSMILPageMaker_AnimateOne(TSMILPageMaker *self, slim_pix in_ctx_pix, TSMILAnimateCtx *in_ctx,  slim_int in_cur_percent);



slim_bool
TSMILBox_IsAnimatable(TSMILBox *self)
{
	slim_bool video_checker;
	if(!TSMILBox_IsSMILElem(self))
		return slim_false;

	switch(TSMILBox_SMIL_TKID(self)){
	case SLIM_TKID_SMILEL_img:
	case SLIM_TKID_SMILEL_text:
	case SLIM_TKID_SMILEL_textstream:
	case SLIM_TKID_SMILEL_audio:
	case SLIM_TKID_SMILEL_animation:
		return slim_true;
		break;
	case SLIM_TKID_SMILEL_video:
		return slim_false;
		break;
	case SLIM_TKID_SMILEL_ref:
		video_checker = self->uRefElement.fMediaToken->fID != SLIM_TKID_SMILEL_video;
		return video_checker;
		break;
	default:
		return slim_false;
		break;
	}
}


slim_bool
TSMILPageMaker_InitAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILBox *parent_box;
	slim_pix parent_pix;

	parent_pix = TSMILPageMaker_ParentItem(self, in_pix);
	parent_box = TSMILPageMaker_LocateItem(self,parent_pix);
	if(!TSMILBox_IsAnimatable(parent_box)) {
		TSMILPageMaker_UnlocateItem(self,parent_pix);
		return slim_false;
	} else{
		TSMILPageMaker_UnlocateItem(self, parent_pix);
		in_box->uAnimateElement.fTargetOutline = parent_pix;
		TSMILBox_SetReady(in_box);
		return slim_true;
	}
}

#define CASE_ATID_TO_STYLE(name, style) \
case SLIM_TKID_SMILAT_ ## name : \
	return SLIM_STYLE_NAME_ ## style ;

static slim_byte
SMILPageMaker_TKIDToStyleNameEnum(slim_short in_id)
{
	switch(in_id){
		CASE_ATID_TO_STYLE(top, TOP);
		CASE_ATID_TO_STYLE(left, LEFT);
		CASE_ATID_TO_STYLE(width, WIDTH);
		CASE_ATID_TO_STYLE(height, HEIGHT);
		CASE_ATID_TO_STYLE(backgroundColor, BACKGROUND_COLOR);
		CASE_ATID_TO_STYLE(background_color, BACKGROUND_COLOR);
	default:
		return SLIM_STYLE_NAME_ANON;
	}
}


slim_bool
TSMILPageMaker_GetTupleByAttrID(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_id, TStyleTuple *out_tuple)
{
	TPageEditor *editor;
	slim_pix pix;

	editor = TSMILPageMaker_Editor(self);

	out_tuple->uObject.fName = SMILPageMaker_TKIDToStyleNameEnum((slim_short)in_id);
	if(out_tuple->uObject.fName != SLIM_STYLE_NAME_ANON){
		pix = TSMILPageMaker_GetEditorElement(self, in_pix);
		if(!pix){
			return slim_false;
		}
		TPageEditor_ReadStyle(editor, pix, out_tuple);
	}
	return (out_tuple->uObject.fEnum != SLIM_STYLE_ENUM_UNDEFINED);
}


static slim_bool
TSMILPageMaker_AnimateStopedByEnd(TSMILPageMaker *self, TSMILAnimateCtx *in_ctx)
{
	slim_int dur;
	slim_int elapsed_tick;
	TSMILBox *box;

	box = TSMILPageMaker_LocateItem(self, in_ctx->fAnimateBox);
	SLIM_ASSERT(TSMILBox_IsAnimate(box));
	if (TSMILBox_IsEndImplicit(box) ||
		TSMILBox_IsEndIndefinite(box) ||
		(TSMILBox_IsEndNeedResolved(box) && !TSMILBox_IsEndResolved(box))) {
		TSMILPageMaker_UnlocateItem(self, in_ctx->fAnimateBox);
		return slim_false;
	}

	TSMILPageMaker_UnlocateItem(self, in_ctx->fAnimateBox);

	dur = in_ctx->fDur;
	dur -= (in_ctx->fStartTick - in_ctx->fBaseTick);
	elapsed_tick = TSMILPageMaker_GetDocTickCount(self) - in_ctx->fStartTick;
	if ((dur - elapsed_tick) > 0) {
		return slim_true;
	}
	return slim_false;
}


slim_bool
TSMILBox_IsVisible(TSMILBox *self, TSMILPageMaker *in_maker)
{
	TStyleTuple tuple;

	if (!self->uMediaElement.fBase.fEditorElement) {
		return slim_false;
	}
	tuple.uScalar.fName = SLIM_STYLE_NAME_VISIBILITY;
	TPageEditor_ReadStyle(TSMILPageMaker_Editor(in_maker), self->uMediaElement.fBase.fEditorElement, &tuple);
	if (tuple.uScalar.fEnum == SLIM_STYLE_ENUM_HIDDEN) {
		return slim_false;
	}

	return slim_true;
}

slim_bool
TSMILPageMaker_ChangeStyle(TSMILPageMaker *self, slim_pix in_outline_pix, TSMILAnimateCtx *in_anim_ctx, TStyleTuple *in_tuple)
{
	slim_pix dummy_elem_pix;
	TSMILBox *box;

	box = TSMILPageMaker_LockItem(self, in_outline_pix);
	SLIM_ASSERT(TSMILBox_IsMedia(box));

	if (TSMILBox_IsTextMedia(box) && TSMILBox_IsTransitioning(box)) {
		dummy_elem_pix = TSMILPageMaker_DummyImageElementPix(self, in_outline_pix);
		if (dummy_elem_pix) {
			TPageEditor_ChangeStyleNoFlush(TSMILPageMaker_Editor(self), dummy_elem_pix, in_tuple);
		}
	}
	TSMILPageMaker_UnlockItem(self, in_outline_pix);

	return TPageEditor_ChangeStyleNoFlush(TSMILPageMaker_Editor(self), in_anim_ctx->fTargetEditorElement, in_tuple);
}


static slim_bool
TSMILPageMaker_AnimateLast(TSMILPageMaker *self, slim_pix in_ctx_pix, TSMILAnimateCtx *in_ctx)
{
	slim_pix box_pix;
	TSMILBox *animate_box;
	slim_pix target_outline;
	slim_pix target_editor_element;

	SLIM_ASSERT(in_ctx->fPrevPercent < 100);
	if (TSMILPageMaker_AnimateStopedByEnd(self, in_ctx)) {
		return slim_true;
	}

	box_pix = in_ctx->fAnimateBox;
	animate_box = TSMILPageMaker_LockItem(self, box_pix);
	target_outline = animate_box->uAnimateElement.fTargetOutline;
	TSMILPageMaker_UnlockItem(self, box_pix);

	target_editor_element = TSMILPageMaker_GetEditorPix(self, target_outline);
	in_ctx->fTargetEditorElement = target_editor_element;

	if (target_editor_element) {
		return TSMILPageMaker_AnimateOne(self, in_ctx_pix, in_ctx, 100);
	}
	return slim_true;
}

static slim_bool
TSMILPageMaker_AnimateCtxFinalize(TSMILPageMaker *self, TSMILAnimateCtx *in_ctx)
{
	SLIM_DP(("AnimateCtxFinalize"));
	SLIM_ASSERT(in_ctx->fTargetEditorElement);
	in_ctx->fTargetEditorElement = slim_pix_nil;
	return slim_true;
}

static void
TSMILPageMaker_AnimateFinalizeAndRemove(TSMILPageMaker *self, TSMILBox *in_box, slim_pix in_ctx_pix)
{
	TSMILAnimateCtx *ctx;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);
	ctx = TSMILPageMaker_LockItem(self, in_ctx_pix);

	SLIM_ASSERT(ctx->fTargetEditorElement);
	if (ctx->fTimerPix) {
		TSMILPageMaker_RemoveTimer(self, ctx->fTimerPix);
		ctx->fTimerPix = slim_pix_nil;
	}

	TSMILPageMaker_AnimateCtxFinalize(self, ctx);
	TSMILPageMaker_UnlockItem(self, in_ctx_pix);
	TSMILPageMaker_RemoveItem(self, in_ctx_pix);
	in_box->uAnimateElement.fCtxPix = slim_pix_nil;
}


void
TSMILPageMaker_AnimateRemoveCtx(TSMILPageMaker *self, slim_pix in_box_pix, slim_pix in_timer_target, slim_pix in_timer_pix)
{
	TSMILAnimateCtx *ctx;
	TSMILBox *animate_box;
	slim_pix pix;

	slim_pix box_pix;
	ctx = TSMILPageMaker_LocateItem(self, in_timer_target);
	box_pix = ctx->fAnimateBox;
	TSMILPageMaker_UnlocateItem(self, in_timer_target);

	animate_box = TSMILPageMaker_LockItem(self, box_pix);
	pix = animate_box->uAnimateElement.fTargetOutline;
	if (pix == in_box_pix) {
		TSMILPageMaker_AnimateFinalizeAndRemove(self, animate_box, in_timer_target);
		TSMILPageMaker_RemoveTimer(self, in_timer_pix);
	}
	TSMILPageMaker_UnlockItem(self, box_pix);
}


static slim_bool
TSMILPageMaker_AnimateCtxInitializeSoundLevel(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, TSMILAnimateCtx *in_ctx, slim_char *contstr)
{
	slim_int val, unit;

	SLIM_ASSERT(in_ctx->fIsSoundLevel);
	if(!TSMILPageMaker_FindLengthAttr(self, in_box, contstr, SLIM_TKID_SMILAT_from , &val, &unit)){
		in_ctx->fSoundLevelFrom = SLIM_SMIL_DEFAULT_SOUND_LEVEL;
	} else {
		in_ctx->fSoundLevelFrom = val;
	}
	if(!TSMILPageMaker_FindLengthAttr(self, in_box, contstr, SLIM_TKID_SMILAT_to , &val, &unit)){
		return slim_false;
	} else {
		in_ctx->fSoundLevelTo = val;
		return slim_true;
	}
}

static TColor
TSMILPageMaker_EditorBoxBGColor(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TEditorItem_Element *element;
	slim_pix box_pix;
	TPageEditor *editor;
	TEditorStyle_BlockDisplayEx *block_style_ex;
	TEditorStyle_InlineDisplayEx *inline_style_ex;
	slim_int type_id;
	TColor res;

	editor = TSMILPageMaker_Editor(self);

	element = TPageEditor_LocateItem(editor, in_box->uElement.fBase.fEditorElement);
	box_pix = element->fBox;
	TPageEditor_UnlocateItem(editor, in_box->uElement.fBase.fEditorElement);

	type_id = TPageEditor_ItemTypeID(editor, box_pix);
	switch (type_id) {
	case SLIM_EDITOR_TYPEID_BLOCK:
		block_style_ex = TPageEditor_LockBlockDisplayStyleEx(editor, box_pix);
		res = block_style_ex->fBackgroundColor;
		TPageEditor_UnlockBlockDisplayStyleEx(editor, box_pix);
		break;
	case SLIM_EDITOR_TYPEID_INLINE:
		inline_style_ex = TPageEditor_LockInlineDisplayStyleEx(editor, box_pix);
		res = inline_style_ex->fBackgroundColor;
		TPageEditor_UnlockInlineDisplayStyleEx(editor, box_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		res = SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR; /* for safe */
	}
	return res;
}

static void 
TSMILPageMaker_GetDefaultStyleTuple(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_id, TStyleTuple *out_tuple)
{
	switch (in_id) {
	case SLIM_TKID_SMILAT_backgroundColor:
	case SLIM_TKID_SMILAT_background_color:
		out_tuple->uScalar.fName = SLIM_STYLE_NAME_BACKGROUND_COLOR;
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
		out_tuple->uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
		out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		/* ugh! we msut get parent's background-color */
		out_tuple->uScalar.u.Color = TSMILPageMaker_EditorBoxBGColor(self, in_pix, in_box);
		if(out_tuple->uScalar.u.Color == SLIM_COLOR_TRANSPARENT) /* ugh! */
			out_tuple->uScalar.u.Color = SLIM_COLOR_WHITE;
		break;
	case SLIM_TKID_SMILAT_top:
		out_tuple->uScalar.fName = SLIM_STYLE_NAME_TOP;
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		out_tuple->uScalar.fFlag = SLIM_FLAG_NONE;
		out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		out_tuple->uScalar.u.Integer = 0;
		break;
	case SLIM_TKID_SMILAT_left:
		out_tuple->uScalar.fName = SLIM_STYLE_NAME_LEFT;
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		out_tuple->uScalar.fFlag = SLIM_FLAG_NONE;
		out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		out_tuple->uScalar.u.Integer = 0;
		break;
	case SLIM_TKID_SMILAT_width:
		out_tuple->uScalar.fName = SLIM_STYLE_NAME_WIDTH;
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		out_tuple->uScalar.fFlag = SLIM_FLAG_NONE;
		out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		out_tuple->uScalar.u.Integer = 0;
		break;
	case SLIM_TKID_SMILAT_height:
		out_tuple->uScalar.fName = SLIM_STYLE_NAME_HEIGHT;
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		out_tuple->uScalar.fFlag = SLIM_FLAG_NONE;
		out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		out_tuple->uScalar.u.Integer = 0;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}



static slim_bool
TSMILPageMaker_GetCurrentStyleTuple(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TStyleTuple *out_tuple)
{
	switch (in_atid) {
	case SLIM_TKID_SMILAT_top:
	case SLIM_TKID_SMILAT_left:
	case SLIM_TKID_SMILAT_width:
	case SLIM_TKID_SMILAT_height:
	case SLIM_TKID_SMILAT_backgroundColor:
	case SLIM_TKID_SMILAT_background_color:
		return TSMILPageMaker_GetTupleByAttrID(self, in_pix, in_box, in_atid, out_tuple);
		break;
	case SLIM_TKID_SMILAT_soundLevel:
		out_tuple->uScalar.fName = SLIM_STYLE_NAME_ANON;
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		out_tuple->uScalar.fFlag = SLIM_STYLE_UNIT_PERCENT;
		out_tuple->uScalar.u.Integer = SLIM_SMIL_DEFAULT_SOUND_LEVEL;
		return slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	SLIM_ASSERT(slim_false);
	return slim_true;
}


#define SMILPageMaker_AnimatableAttribute(in_atid) \
	(((in_atid) == SLIM_TKID_SMILAT_top) || \
     ((in_atid) == SLIM_TKID_SMILAT_left) || \
	 ((in_atid) == SLIM_TKID_SMILAT_width) || \
	 ((in_atid) == SLIM_TKID_SMILAT_height) || \
	 ((in_atid) == SLIM_TKID_SMILAT_soundLevel) || \
     ((in_atid) == SLIM_TKID_SMILAT_backgroundColor) || \
	 ((in_atid) == SLIM_TKID_SMILAT_background_color))
	 

static slim_bool
TSMILPageMaker_GetOrigStyleTuple(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TSMILBox *in_media_box, slim_int in_atid, TStyleTuple *out_tuple)
{
	slim_char *contstr;
	slim_pix region_pix;
	TSMILBox *region_box;
	slim_int value, unit;
	TColor color;
	slim_bool inherit;

	SLIM_ASSERT(TSMILBox_IsAnimate(in_box));
	SLIM_ASSERT(TSMILBox_IsMedia(in_media_box));
	SLIM_ASSERT(SMILPageMaker_AnimatableAttribute(in_atid));

	region_pix = TSMILPageMaker_GetRegionPix(self, in_media_box);
	if (!region_pix) {
		if (!TSMILPageMaker_GetCurrentStyleTuple(self, in_pix, in_media_box, in_atid, out_tuple)) {
			TSMILPageMaker_GetDefaultStyleTuple(self, in_box->uAnimateElement.fTargetOutline, in_media_box, in_atid, out_tuple);			
		}
		return slim_true;
	}


	out_tuple->uObject.fName = SMILPageMaker_TKIDToStyleNameEnum((slim_short)in_atid);

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	region_box = TSMILPageMaker_LocateItem(self, region_pix);

	switch (in_atid) {
	case SLIM_TKID_SMILAT_top:
	case SLIM_TKID_SMILAT_left:
	case SLIM_TKID_SMILAT_width:
	case SLIM_TKID_SMILAT_height:
	case SLIM_TKID_SMILAT_soundLevel:
		if (TSMILPageMaker_FindLengthAttr(self, region_box, contstr, in_atid, &value, &unit)) {
			if (in_atid == SLIM_TKID_SMILAT_soundLevel || unit != SLIM_STYLE_UNIT_PERCENT) {
				out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
				out_tuple->uScalar.fFlag = (slim_byte)unit;
				out_tuple->uScalar.u.Integer = value;
			} else {
				out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_FLOAT;
				out_tuple->uScalar.fFlag = (slim_byte)unit;
				out_tuple->uScalar.u.Float = SLIM_DECIMAL_FIXED_POINT(value, 1);
			}
			out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
			TSMILPageMaker_UnlocateItem(self, region_pix);
			TSMILPageMaker_UnlocateContentString(self);
			return slim_true;
		} else {
			TSMILPageMaker_UnlocateItem(self, region_pix);
			TSMILPageMaker_UnlocateContentString(self);
			out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
			out_tuple->uScalar.fFlag = SLIM_FLAG_NONE;
			out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
			if (in_atid == SLIM_TKID_SMILAT_soundLevel) {
				out_tuple->uScalar.u.Integer = SLIM_SMIL_DEFAULT_SOUND_LEVEL;
			} else {
				out_tuple->uScalar.u.Integer = 0;
			}
			return slim_true;
		}
		break;
	case SLIM_TKID_SMILAT_backgroundColor:
	case SLIM_TKID_SMILAT_background_color:
		if (TSMILPageMaker_AttrValueToColor(self, region_box, contstr, SLIM_TKID_SMILAT_backgroundColor, &color, &inherit) ||
			TSMILPageMaker_AttrValueToColor(self, region_box, contstr, SLIM_TKID_SMILAT_background_color, &color, &inherit)) {
			out_tuple->uScalar.fName = SLIM_STYLE_NAME_BACKGROUND_COLOR;
			out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
			out_tuple->uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
			out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
			out_tuple->uScalar.u.Color = color;
			TSMILPageMaker_UnlocateItem(self, region_pix);
			TSMILPageMaker_UnlocateContentString(self);
			return slim_true;
		} else {
			TSMILPageMaker_UnlocateItem(self, region_pix);
			TSMILPageMaker_UnlocateContentString(self);
			out_tuple->uScalar.fName = SLIM_STYLE_NAME_BACKGROUND_COLOR;
			out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
			out_tuple->uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
			out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
			out_tuple->uScalar.u.Color = SLIM_COLOR_TRANSPARENT;
			return slim_true;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	SLIM_ASSERT(slim_false);
	TSMILPageMaker_UnlocateItem(self, region_pix);
	TSMILPageMaker_UnlocateContentString(self);
	return slim_false;
}


static slim_bool
is_valid_animate(slim_int in_tkid, slim_int in_atid)
{
	if (in_tkid == SLIM_TKID_SMILEL_animateColor) {
		switch (in_atid) {
		case SLIM_TKID_SMILAT_backgroundColor:
		case SLIM_TKID_SMILAT_background_color:
			return slim_true;
		default:
			return slim_false;
		}
	}

	SLIM_ASSERT(in_tkid == SLIM_TKID_SMILEL_animate);
	switch (in_atid) {
	case SLIM_TKID_SMILAT_top:
	case SLIM_TKID_SMILAT_left:
	case SLIM_TKID_SMILAT_width:
	case SLIM_TKID_SMILAT_height:
	case SLIM_TKID_SMILAT_soundLevel:
	case SLIM_TKID_SMILAT_backgroundColor:
	case SLIM_TKID_SMILAT_background_color:
		return slim_true;
	default:
		return slim_false;
	}
}


static slim_bool
TSMILPageMaker_AnimateCtxInitialize(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, TSMILAnimateCtx *in_ctx)
{
	slim_short attrid;
	slim_char *contstr;
	slim_int off, len, unit, val;
	TSMILBox *target_box;
	TStyleTuple tuple;
	TColor from_color, to_color, bgcolor;
	slim_bool inherit;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);
	if(!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_attributeName, &off, &len)){
		return slim_false;
	}
	if (len <= 0) {
		return slim_false;
	}

	if(in_box->uAnimateElement.fTargetOutline == slim_pix_nil){
		return slim_false;
	}

	contstr = TSMILPageMaker_LockContentString(self, 0);
	if(!TSMILPageMaker_FindAttrIDSS(self, (slim_short)in_box->uElement.fBase.fType->fID, contstr+off, len, &attrid)){
		TSMILPageMaker_UnlockContentString(self);
		return slim_false;
	}

	if (!is_valid_animate(TSMILBox_SMIL_TKID(in_box), attrid)) {
		TSMILPageMaker_UnlockContentString(self);
		return slim_false;
	}

	target_box = TSMILPageMaker_LockItem(self, in_box->uAnimateElement.fTargetOutline);
	
	in_ctx->fAnimateBox = in_box_pix;
	in_ctx->fTargetEditorElement = TSMILPageMaker_GetEditorPix(self, in_box->uAnimateElement.fTargetOutline);
	in_ctx->fStartTick = in_ctx->fBaseTick = TSMILPageMaker_GetDocTickCount(self);
	in_ctx->fFirstTime = slim_true;
	in_ctx->fIsSoundLevel = slim_false;
	in_ctx->fSoundLevelFrom = 0;
	in_ctx->fSoundLevelTo = 0;
	in_ctx->fTimerPix = slim_pix_nil;
	in_ctx->fPrevPercent = 0;
	if (TSMILBox_IsDurDefinite(in_box)) {
		in_ctx->fDur = TSMILBox_SimpleDur(in_box);
	} else {
		in_ctx->fDur = SLIM_INT_MAX;
	}

	if (!TSMILPageMaker_GetOrigStyleTuple(self, in_box_pix, in_box, target_box, attrid, &in_ctx->fOrg)) {
		TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
		TSMILPageMaker_UnlockContentString(self);
		return slim_false;
	}

	if (attrid == SLIM_TKID_SMILAT_soundLevel) {
		in_ctx->fIsSoundLevel = slim_true;
		if (!TSMILPageMaker_AnimateCtxInitializeSoundLevel(self, in_box_pix, in_box, in_ctx, contstr)) {
			TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
			TSMILPageMaker_UnlockContentString(self);
			return slim_false;
		}
		TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
		TSMILPageMaker_UnlockContentString(self);
		return slim_true;
	}

	if(!TSMILPageMaker_GetTupleByAttrID(self, in_box->uAnimateElement.fTargetOutline, target_box, attrid, &tuple)){
		TSMILPageMaker_GetDefaultStyleTuple(self, in_box->uAnimateElement.fTargetOutline, target_box, attrid, &tuple);
	}

	if (tuple.uObject.fType != SLIM_STYLE_TUPLE_INTEGER && tuple.uObject.fType != SLIM_STYLE_TUPLE_COLOR) {
		SLIM_DP(("not supporte type %d", tuple.uObject.fType));
		TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
		TSMILPageMaker_UnlockContentString(self);
		return slim_false;
	}
	in_ctx->fFrom = tuple;
	in_ctx->fTo = tuple;

	if (tuple.uObject.fType == SLIM_STYLE_TUPLE_INTEGER) {
		if(!TSMILPageMaker_FindLengthAttr(self, in_box, contstr, SLIM_TKID_SMILAT_to , &val, &unit)){
			TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
			TSMILPageMaker_UnlockContentString(self);
			return slim_false;
		}
		in_ctx->fTo.uObject.fFlag = (slim_byte)unit;
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			in_ctx->fTo.uScalar.u.Float = SLIM_DECIMAL_FIXED_POINT(val, 1);
		} else {
			in_ctx->fTo.uScalar.u.Integer = val;
		}

		if(TSMILPageMaker_FindLengthAttr(self, in_box, contstr, SLIM_TKID_SMILAT_from , &val, &unit)){
			in_ctx->fFrom.uObject.fFlag = (slim_byte)unit;
			if (unit == SLIM_STYLE_UNIT_PERCENT) {
				in_ctx->fFrom.uScalar.u.Float = SLIM_DECIMAL_FIXED_POINT(val, 1);
			} else {
				in_ctx->fFrom.uScalar.u.Integer = val;
			}
		}
	} else if (tuple.uObject.fType == SLIM_STYLE_TUPLE_COLOR) {
		if (TSMILPageMaker_AttrValueToColor(self, in_box, contstr, SLIM_TKID_SMILAT_from, &from_color, &inherit)) {
			in_ctx->fFrom.uScalar.u.Color = from_color;
		} else {
			bgcolor = TSMILPageMaker_EditorBoxBGColor(self, in_box->uAnimateElement.fTargetOutline, target_box);
			if (bgcolor == SLIM_COLOR_TRANSPARENT) {
				in_ctx->fFrom.uScalar.u.Color = TSMILPageMaker_GetRootLayoutBGColor(self);
			} else {
				in_ctx->fFrom.uScalar.u.Color = bgcolor;
			}
		}
		in_ctx->fFrom.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
		in_ctx->fFrom.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		if (!TSMILPageMaker_AttrValueToColor(self, in_box, contstr, SLIM_TKID_SMILAT_to, &to_color, &inherit)) {
			TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
			TSMILPageMaker_UnlockContentString(self);
			return slim_false;
		}
		in_ctx->fTo.uScalar.u.Color = to_color;
		in_ctx->fTo.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
		in_ctx->fTo.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
	} else {
		SLIM_ASSERT(slim_false);
	}

	TSMILPageMaker_UnlockItem(self, in_box->uAnimateElement.fTargetOutline);
	TSMILPageMaker_UnlockContentString(self);
	return slim_true;
}

static slim_pix
TSMILPageMaker_AnimateCtxNew(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix pix;
	TSMILAnimateCtx *ctx;
	pix = TSMILPageMaker_NewItem(self, sizeof(TSMILAnimateCtx));
	if(!pix)
		return slim_pix_nil;

	ctx = TSMILPageMaker_LockItem(self, pix);
	if(!TSMILPageMaker_AnimateCtxInitialize(self, in_pix, in_box, ctx)){
		TSMILPageMaker_UnlockItem(self, pix);
		TSMILPageMaker_RemoveItem(self, pix);
		return slim_pix_nil;
	}
	TSMILPageMaker_UnlockItem(self, pix);
	return pix;
}


void
TSMILPageMaker_StopAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILAnimateCtx *ctx;
	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);
	if (in_box->uAnimateElement.fCtxPix) {
		ctx = TSMILPageMaker_LocateItem(self, in_box->uAnimateElement.fCtxPix);
		ctx->fTargetEditorElement = slim_pix_nil;
		TSMILPageMaker_UnlocateItem(self, in_box->uAnimateElement.fCtxPix);
	}
}

slim_bool
TSMILPageMaker_StartAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix ctx_pix;
	slim_pix timer_pix;
	TSMILAnimateCtx *ctx;

	SLIM_ASSERT(TSMILBox_StateReady(in_box) || TSMILBox_StateWaitActive(in_box));

	ctx_pix = TSMILPageMaker_AnimateCtxNew(self, in_pix, in_box);
	if(!ctx_pix)
			return slim_false;
	in_box->uAnimateElement.fCtxPix = ctx_pix;
	TSMILBox_SetActive(in_box);
	timer_pix = TSMILPageMaker_RegisterTimer(self, ctx_pix, slim_nil, 1, SLIM_SMILTIMER_ANIMATING);
	if(!timer_pix) {
		TSMILPageMaker_RemoveItem(self, ctx_pix);
		return slim_false;
	}
	ctx = TSMILPageMaker_LocateItem(self, ctx_pix);
	SLIM_ASSERT(!ctx->fTimerPix);
	ctx->fTimerPix = timer_pix;
	TSMILPageMaker_UnlocateItem(self, ctx_pix);
	return slim_true;
}

#define SMIL_VALUE_VALID(val) slim_true


TColor
TSMILPageMaker_BlendColorARGB32(TColor in_fg, TColor in_bg, slim_int in_percent)
{
	TColor res;
	SLIM_ASSERT(in_percent >= 0 && in_percent <= 100);

	res = SLIM_COLOR_RGB(
        TSMILPageMaker_BlendColor(SLIM_COLOR_PEEK_RED(in_fg), SLIM_COLOR_PEEK_RED(in_bg), in_percent),
		TSMILPageMaker_BlendColor(SLIM_COLOR_PEEK_GREEN(in_fg), SLIM_COLOR_PEEK_GREEN(in_bg), in_percent),
        TSMILPageMaker_BlendColor(SLIM_COLOR_PEEK_BLUE(in_fg), SLIM_COLOR_PEEK_BLUE(in_bg), in_percent));
	return res;
}


static slim_bool
SMILPageMaker_AnimateCalcStyle(TStyleTuple *in_from, TStyleTuple *in_to, slim_int in_percent, TStyleTuple *out_result)
{
	SLIM_ASSERT(in_from->uObject.fType == in_to->uObject.fType);

	if(in_from->uObject.fType == SLIM_STYLE_TUPLE_INTEGER){
		*out_result = *in_from;
		out_result->uScalar.u.Integer = in_from->uScalar.u.Integer + (((in_to->uScalar.u.Integer) - (in_from->uScalar.u.Integer))*in_percent)/100; 
		SLIM_ASSERT(SMIL_VALUE_VALID(out_result->uScalar.u.Integer));
		return slim_true;
	} else if (in_from->uObject.fType == SLIM_STYLE_TUPLE_FLOAT){
		SLIM_ASSERT((in_from->uObject.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT);
		*out_result = *in_from;
		out_result->uScalar.u.Float = in_from->uScalar.u.Float + (((in_to->uScalar.u.Float) - (in_from->uScalar.u.Float))*in_percent)/100; 
		SLIM_ASSERT(SMIL_VALUE_VALID(out_result->uScalar.u.Float));	/* Ugh!: SMIL_VALUE_VALID() for fixed point */
		return slim_true;
	} else if (in_from->uObject.fType == SLIM_STYLE_TUPLE_COLOR){
		*out_result = *in_from;
		out_result->uScalar.u.Color = TSMILPageMaker_BlendColorARGB32(in_from->uScalar.u.Color, in_to->uScalar.u.Color, in_percent);
		out_result->uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
		out_result->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
		return slim_true;
	} else {
		SLIM_DP(("not supported yet"));
		return slim_false;
	}
}


static slim_bool
TSMILPageMaker_AnimateSoundLevel(TSMILPageMaker *self, slim_pix in_ctx_pix, TSMILAnimateCtx *in_ctx,  slim_int in_cur_percent)
{
	TSMILAnimateCtx *ctx;
	slim_int level;
	slim_pix target_outline_pix;

	SLIM_ASSERT(in_cur_percent >= 0 && in_cur_percent <= 100);
	ctx = TSMILPageMaker_LocateItem(self, in_ctx_pix);
	level = (ctx->fSoundLevelTo - ctx->fSoundLevelFrom) * in_cur_percent / 100 + ctx->fSoundLevelFrom;
	TSMILPageMaker_UnlocateItem(self, in_ctx_pix);
	SLIM_DP(("AnimateSoundLevel: %d", level));
	target_outline_pix = TSMILPageMaker_ParentItem(self, in_ctx->fAnimateBox);
	SLIM_ASSERT(target_outline_pix);
	if (!TSMILPageMaker_PluginSetSoundLevel(self, target_outline_pix, &level)) {
		/* ignore */
	}
	return slim_true;
}


static slim_bool
TSMILPageMaker_AnimateOne(TSMILPageMaker *self, slim_pix in_ctx_pix, TSMILAnimateCtx *in_ctx,  slim_int in_cur_percent)
{
	TStyleTuple tuple;
	TSMILBox *animate_box, *target_box;
	slim_pix target_outline_pix;
	slim_bool is_target_embed;

	animate_box = TSMILPageMaker_LocateItem(self, in_ctx->fAnimateBox);
	target_outline_pix = animate_box->uAnimateElement.fTargetOutline;
	target_box = TSMILPageMaker_LocateItem(self, target_outline_pix);
	is_target_embed = TSMILBox_IsEmbed(target_box);
	TSMILPageMaker_UnlocateItem(self, target_outline_pix);
	TSMILPageMaker_UnlocateItem(self, in_ctx->fAnimateBox);

	if (in_ctx->fIsSoundLevel && is_target_embed) {
		return TSMILPageMaker_AnimateSoundLevel(self, in_ctx_pix, in_ctx, in_cur_percent);
	}

	if (!in_ctx->fIsSoundLevel && is_target_embed)
		return slim_true;

	if (in_ctx->fFrom.uObject.fType == SLIM_STYLE_TUPLE_INTEGER || in_ctx->fFrom.uObject.fType == SLIM_STYLE_TUPLE_COLOR) {
		if(!SMILPageMaker_AnimateCalcStyle(&in_ctx->fFrom, &in_ctx->fTo, in_cur_percent, &tuple)){
			return slim_false;
		}
		return TSMILPageMaker_ChangeStyle(self, target_outline_pix, in_ctx, &tuple);
	}

	SLIM_ASSERT(slim_false);
	return slim_false;
}

static slim_bool
TSMILPageMaker_AnimateCtxTargetOutlineIsActive(TSMILPageMaker *self, TSMILAnimateCtx *in_ctx)
{
	TSMILBox *animate_box, *target_box;
	slim_bool is_active;

	animate_box = TSMILPageMaker_LocateItem(self, in_ctx->fAnimateBox);
	target_box = TSMILPageMaker_LocateItem(self, animate_box->uAnimateElement.fTargetOutline);
	is_active = TSMILBox_StateActive(target_box);
	TSMILPageMaker_UnlocateItem(self, animate_box->uAnimateElement.fTargetOutline);
	TSMILPageMaker_UnlocateItem(self, in_ctx->fAnimateBox);

	return is_active;
}

static slim_bool
TSMILPageMaker_AnimateCtxDone(TSMILPageMaker *self, TSMILAnimateCtx *in_ctx)
{
	if(in_ctx->fTargetEditorElement  && TSMILPageMaker_AnimateCtxTargetOutlineIsActive(self, in_ctx))
		return slim_false;
	return slim_true;
}

static slim_int
TSMILPageMaker_AnimateProgress(TSMILPageMaker *self, slim_pix in_ctx_pix, TSMILAnimateCtx *in_ctx)
{
	slim_int now;
	slim_int dur;
	slim_int cur_percent;
	slim_bool res;

	if(TSMILPageMaker_AnimateCtxDone(self, in_ctx)){
		return SLIM_POLL_DONE;
	}

	if (!TPageEditor_ParentItem(TSMILPageMaker_Editor(self), in_ctx->fTargetEditorElement)) {
		return SLIM_POLL_DONE;
	}

	if(in_ctx->fFirstTime){
		in_ctx->fStartTick = TSMILPageMaker_GetDocTickCount(self);
	}

	now = TSMILPageMaker_GetDocTickCount(self);
	dur = in_ctx->fDur;
	if (in_ctx->fFirstTime) {
		dur -= (in_ctx->fStartTick - in_ctx->fBaseTick);
	}
	if(dur <= 0){
		cur_percent = 100;
	}else {
		cur_percent = ((now - in_ctx->fStartTick)*100) / dur;
		if(cur_percent > 100)
			cur_percent = 100;
	}

	res = TSMILPageMaker_AnimateOne(self, in_ctx_pix, in_ctx, cur_percent);

	in_ctx->fPrevPercent = cur_percent;

	if (in_ctx->fFirstTime) {
		in_ctx->fFirstTime = slim_false;
	}

	if(!res)
		return SLIM_POLL_ERROR;
	if(cur_percent != 100)
		return SLIM_POLL_CONTINUE;
	return SLIM_POLL_DONE;
}


static int
TSMILPageMaker_PeekAnimateBoxFill(TSMILPageMaker *self, TSMILAnimateCtx *in_ctx)
{
	TSMILBox *animate_box;
	slim_int res;

	animate_box = TSMILPageMaker_LocateItem(self, in_ctx->fAnimateBox);
	res = TSMILBox_Fill(animate_box);
	TSMILPageMaker_UnlocateItem(self, in_ctx->fAnimateBox);
	return res;
}


static slim_bool
TSMILPageMaker_ExpireAnimatingX(TSMILPageMaker *self, slim_pix in_ctx_pix, TSMILAnimateCtx *in_ctx)
{
	slim_int res;
	slim_pix timer_pix;

	SLIM_LOG_FUNCENTER(TSMILPageMaker, AnimateProgress, self, (""));
	res = TSMILPageMaker_AnimateProgress(self, in_ctx_pix, in_ctx);
	SLIM_LOG_FUNCEXIT(("ret=%d", res));
	switch(res){
	case SLIM_POLL_CONTINUE:
		SLIM_ASSERT(!in_ctx->fTimerPix);
		timer_pix = TSMILPageMaker_RegisterTimer(self, in_ctx_pix, slim_nil, TSMILPageMaker_AnimateInterval(self) , SLIM_SMILTIMER_ANIMATING);
		if (!timer_pix) {
			TSMILPageMaker_AnimateCtxFinalize(self, in_ctx);
			return slim_false;
		}
		in_ctx->fTimerPix = timer_pix;
		return slim_true;
		break;
	case SLIM_POLL_DONE:
		if (TSMILPageMaker_PeekAnimateBoxFill(self, in_ctx) == SLIM_E_SMIL_FILL_FREEZE) {
			if (in_ctx->fPrevPercent < 100) {
				if (!TSMILPageMaker_AnimateLast(self, in_ctx_pix, in_ctx)) {
					return slim_false;
				}
			}
		}
		/* CtxFinalize will be called from RemoveAnimate or FreezeAnimate */
		return slim_true;
		break;
	case SLIM_POLL_ERROR:
		TSMILPageMaker_AnimateCtxFinalize(self, in_ctx);
		return slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

slim_bool
TSMILPageMaker_ExpireAnimating(TSMILPageMaker *self, slim_pix in_ctx_pix)
{
	slim_bool res;
	TSMILAnimateCtx *ctx;

	ctx = TSMILPageMaker_LockItem(self, in_ctx_pix);
	SLIM_ASSERT(ctx->fTimerPix);
	ctx->fTimerPix = slim_pix_nil;
	res = TSMILPageMaker_ExpireAnimatingX(self, in_ctx_pix, ctx);
	TSMILPageMaker_UnlockItem(self, in_ctx_pix);
	return res;
}


static slim_int
TSMILPageMaker_PeekBegin(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_char *in_contstr)
{
	slim_int off, len;
	slim_int value;
	slim_int res;

	res = 0;
	if(TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_begin, &off, &len)){	
		if (slim_ss_timing_value(in_contstr + off, len, &value)) {
			res = value;
		}
	}
	return res;
}


static slim_bool
TSMILPageMaker_GetAnimateAttributeNameID(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int *out_id)
{
	slim_offlen attr_name;
	slim_char *str;

	if (!TSMILPageMaker_FindAttribute(self, in_box, SLIM_TKID_SMILAT_attributeName, &attr_name.off, &attr_name.len)) {
		return slim_false;
	}
	if (attr_name.len <= 0) {
		return slim_false;
	}

	str = TSMILPageMaker_LocateContentString(self, attr_name.off);

	if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("soundLevel"), 10)) {
		*out_id = SLIM_TKID_SMILAT_soundLevel;
	} else if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("backgroundColor"), 15)) {
		*out_id = SLIM_TKID_SMILAT_backgroundColor;
	} else if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("background-color"), 16)) {
		*out_id = SLIM_TKID_SMILAT_background_color;
	} else if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("top"), 3)) {
		*out_id = SLIM_TKID_SMILAT_top;
	} else if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("left"), 4)) {
		*out_id = SLIM_TKID_SMILAT_left;
	} else if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("width"), 5)) {
		*out_id = SLIM_TKID_SMILAT_width;
	} else if (slim_ss_streq_ss(str, attr_name.len, SLIM_T("height"), 6)) {
		*out_id = SLIM_TKID_SMILAT_height;
	} else {
		SLIM_DP(("invalid attribute name"));
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}

	TSMILPageMaker_UnlocateContentString(self);
	return slim_true;
}


static slim_bool
TSMILPageMaker_GetAnimateFrom_Color(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TStyleTuple *out_tuple)
{
	slim_char *contstr;
	TColor color;
	slim_bool inherit;

	SLIM_ASSERT(in_atid == SLIM_TKID_SMILAT_backgroundColor || in_atid == SLIM_TKID_SMILAT_background_color);

	contstr = TSMILPageMaker_LocateContentString(self, 0);

	if (!TSMILPageMaker_AttrValueToColor(self, in_box, contstr, SLIM_TKID_SMILAT_from, &color, &inherit)) {
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}
	out_tuple->uScalar.fName = SLIM_STYLE_NAME_BACKGROUND_COLOR;
	out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
	out_tuple->uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
	out_tuple->uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
	out_tuple->uScalar.u.Color = color;

	TSMILPageMaker_UnlocateContentString(self);
	return slim_true;
}


static slim_bool
TSMILPageMaker_GetAnimateFrom_Length(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TStyleTuple *out_tuple)
{
	slim_char *contstr;
	slim_int value, unit;

	SLIM_ASSERT(in_atid == SLIM_TKID_SMILAT_top || in_atid == SLIM_TKID_SMILAT_left || in_atid == SLIM_TKID_SMILAT_width || in_atid == SLIM_TKID_SMILAT_height || in_atid == SLIM_TKID_SMILAT_soundLevel);

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if (!TSMILPageMaker_FindLengthAttr(self, in_box, contstr, SLIM_TKID_SMILAT_from, &value, &unit)) {
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}
	out_tuple->uScalar.fName = SMILPageMaker_TKIDToStyleNameEnum((slim_short)in_atid);
	if (in_atid == SLIM_TKID_SMILAT_soundLevel || unit != SLIM_STYLE_UNIT_PERCENT) {
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_INTEGER;
		out_tuple->uScalar.fFlag = (slim_byte)unit;
		out_tuple->uScalar.u.Integer = value;
	} else {
		out_tuple->uScalar.fType = SLIM_STYLE_TUPLE_FLOAT;
		out_tuple->uScalar.fFlag = (slim_byte)unit;
		out_tuple->uScalar.u.Float = SLIM_DECIMAL_FIXED_POINT(value, 1);
	}

	TSMILPageMaker_UnlocateContentString(self);
	return slim_true;
}


static slim_bool
TSMILPageMaker_GetAnimateFrom(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TStyleTuple *out_tuple)
{
	slim_int attr_id;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);

	if (!TSMILPageMaker_GetAnimateAttributeNameID(self, in_pix, in_box, &attr_id)) {
		return slim_false;
	}

	if (!is_valid_animate(TSMILBox_SMIL_TKID(in_box), attr_id)) {
		return slim_false;
	}

	switch (attr_id) {
	case SLIM_TKID_SMILAT_top:
	case SLIM_TKID_SMILAT_left:
	case SLIM_TKID_SMILAT_width:
	case SLIM_TKID_SMILAT_height:
	case SLIM_TKID_SMILAT_soundLevel:
		return TSMILPageMaker_GetAnimateFrom_Length(self, in_pix, in_box, attr_id, out_tuple);
		break;
	case SLIM_TKID_SMILAT_backgroundColor:
	case SLIM_TKID_SMILAT_background_color:
		return TSMILPageMaker_GetAnimateFrom_Color(self, in_pix, in_box, attr_id, out_tuple);
		break;
	default:
		SLIM_DP(("unsupported attribute"));
		return slim_false;
		break;
	}
	SLIM_ASSERT(slim_false);
}


slim_bool
TSMILPageMaker_FindImmediateAnimateFrom(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid, TStyleTuple *out_tuple)
{
	slim_pix child_pix;
	TSMILBox *child_box;
	slim_char *contstr;
	slim_int begin;
	slim_int attr_id;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	child_pix = TSMILPageMaker_FirstChild(self, in_pix);
	if (child_pix == slim_pix_nil) {
		TSMILPageMaker_UnlocateContentString(self);
		return slim_false;
	}
	while (child_pix) {
		child_box = TSMILPageMaker_LocateItem(self, child_pix);
		if (TSMILBox_IsAnimate(child_box)) {
			begin = TSMILPageMaker_PeekBegin(self, child_pix, child_box, contstr);
			if (!TSMILPageMaker_GetAnimateAttributeNameID(self, child_pix, child_box, &attr_id)) {
				TSMILPageMaker_UnlocateItem(self, child_pix);
				TSMILPageMaker_UnlocateContentString(self);
				return slim_false;
			}

			if (!is_valid_animate(TSMILBox_SMIL_TKID(child_box), attr_id)) {
					TSMILPageMaker_UnlocateItem(self, child_pix);
					TSMILPageMaker_UnlocateContentString(self);
					return slim_false;
			}

			if (begin == 0 && attr_id == in_atid) {
				if (TSMILPageMaker_GetAnimateFrom(self, child_pix, child_box, out_tuple)) {
					TSMILPageMaker_UnlocateItem(self, child_pix);
					TSMILPageMaker_UnlocateContentString(self);
					return slim_true;
				}
			}
		}
		TSMILPageMaker_UnlocateItem(self, child_pix);
		child_pix = TSMILPageMaker_NextItem(self, child_pix);
	}
	TSMILPageMaker_UnlocateContentString(self);
	return slim_false;
}


static void
TSMILPageMaker_CheckAnimateFromX(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_atid)
{
	TStyleTuple tuple;

	SLIM_ASSERT(TSMILBox_IsMedia(in_box));

	if (TSMILPageMaker_FindImmediateAnimateFrom(self, in_pix, in_box, in_atid, &tuple)) {
		if (!TPageEditor_ChangeStyleNoFlush(TSMILPageMaker_Editor(self), in_box->uMediaElement.fBase.fEditorElement, &tuple)) {
			/* ignore */
		}
	}
}


void
TSMILPageMaker_CheckAnimFromExceptSound(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	if (TSMILBox_IsEmbed(in_box))
		return;

	TSMILPageMaker_CheckAnimateFromX(self, in_pix, in_box, SLIM_TKID_SMILAT_top);
	TSMILPageMaker_CheckAnimateFromX(self, in_pix, in_box, SLIM_TKID_SMILAT_left);
	TSMILPageMaker_CheckAnimateFromX(self, in_pix, in_box, SLIM_TKID_SMILAT_width);
	TSMILPageMaker_CheckAnimateFromX(self, in_pix, in_box, SLIM_TKID_SMILAT_height);
	TSMILPageMaker_CheckAnimateFromX(self, in_pix, in_box, SLIM_TKID_SMILAT_backgroundColor);
}


slim_bool
TSMILPageMaker_RewindAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILAnimateCtx *ctx;
	slim_pix ctx_pix;
	slim_bool res;
	slim_pix timer_pix;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);
	SLIM_DP(("RewindAnimate"));

	if (!in_box->uAnimateElement.fCtxPix) {
		SLIM_ASSERT(TSMILBox_Appearance(in_box) == SLIM_E_SMIL_APPEARANCE_FROZEN);
		return TSMILPageMaker_StartAnimate(self, in_pix, in_box);		
	}

	SLIM_ASSERT(TSMILBox_StateActive(in_box));
	ctx_pix = in_box->uAnimateElement.fCtxPix;

	ctx = TSMILPageMaker_LockItem(self, ctx_pix);
	SLIM_ASSERT(ctx->fTargetEditorElement);
	ctx->fPrevPercent = 0;
	ctx->fStartTick = TSMILPageMaker_GetDocTickCount(self);
	ctx->fFirstTime = slim_false;
	res = TSMILPageMaker_AnimateOne(self, ctx_pix, ctx,  0);
	TSMILPageMaker_UnlockItem(self, ctx_pix);

	if (!res) {
		return slim_false;
	}

	ctx = TSMILPageMaker_LockItem(self, ctx_pix);
	if (ctx->fTimerPix) {
		TSMILPageMaker_RemoveTimer(self, ctx->fTimerPix);
		ctx->fTimerPix = slim_pix_nil;
	}
	timer_pix = TSMILPageMaker_RegisterTimer(self, ctx_pix, slim_nil, 1, SLIM_SMILTIMER_ANIMATING);
	if (!timer_pix) {
		TSMILPageMaker_UnlockItem(self, ctx_pix);
		TSMILPageMaker_RemoveItem(self, ctx_pix);
		return slim_false;
	}
	ctx->fTimerPix = timer_pix;
	TSMILPageMaker_UnlockItem(self, ctx_pix);
	
	return slim_true;
}


slim_bool
TSMILPageMaker_RemoveAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TSMILAnimateCtx *ctx;
	slim_pix ctx_pix;
	slim_bool res;
	slim_pix target_outline_pix;
	slim_int snd_level;
	TSMILBox *media_box;
	slim_bool is_embed_media;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);

	SLIM_DP(("RemoveAnimate"));
	ctx_pix = in_box->uAnimateElement.fCtxPix;
	if (!ctx_pix) {
		return slim_true;
	}
	ctx = TSMILPageMaker_LockItem(self, ctx_pix);

	if (ctx->fTargetEditorElement == slim_pix_nil) {
		TSMILPageMaker_UnlockItem(self, ctx_pix);
		return slim_true;
	}

	if (ctx->fIsSoundLevel) {
		target_outline_pix = TSMILPageMaker_ParentItem(self, ctx->fAnimateBox);
		SLIM_ASSERT(target_outline_pix);
		SLIM_ASSERT(ctx->fOrg.uScalar.fName == SLIM_STYLE_NAME_ANON);
		snd_level = ctx->fOrg.uScalar.u.Integer;
		if (!TSMILPageMaker_PluginSetSoundLevel(self, target_outline_pix, &snd_level)) {
			/* ignore */
		}
		res = slim_true;
	} else {
		target_outline_pix = TSMILPageMaker_ParentItem(self, ctx->fAnimateBox);
		media_box = TSMILPageMaker_LocateItem(self, target_outline_pix);
		is_embed_media = TSMILBox_IsEmbed(media_box);
		TSMILPageMaker_UnlocateItem(self, target_outline_pix);
		if (!is_embed_media)
			res = TPageEditor_ChangeStyleNoFlush(TSMILPageMaker_Editor(self), ctx->fTargetEditorElement, &ctx->fOrg);
		else
			res = slim_true;
	}
	TSMILPageMaker_UnlockItem(self, ctx_pix);
	TSMILPageMaker_AnimateFinalizeAndRemove(self, in_box, ctx_pix);

	return res;
}


slim_bool
TSMILPageMaker_FreezeAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_pix ctx_pix;
	TSMILAnimateCtx *ctx;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animate || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_animateColor);

	SLIM_DP(("FreezeAnimate"));
	ctx_pix = in_box->uAnimateElement.fCtxPix;

	if (!ctx_pix) {
		return slim_true;
	}

	if (TSMILBox_DurTimerPix(in_box) == slim_pix_nil) {
		if (TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_FREEZE) {
			ctx = TSMILPageMaker_LockItem(self, ctx_pix);
			if (ctx->fPrevPercent < 100) {
				if (!TSMILPageMaker_AnimateLast(self, ctx_pix, ctx)) {
					/* ignore */
				}
			}
			TSMILPageMaker_UnlockItem(self, ctx_pix);
		}
	}

	TSMILPageMaker_AnimateFinalizeAndRemove(self, in_box, ctx_pix);

	return slim_true;
}


void
TSMILPageMaker_RemoveChildAnimates(TSMILPageMaker *self, slim_pix in_media_pix, TSMILBox *in_media_box)
{
	TSMILBox *box;
	slim_pix child_pix;
	slim_pix ctx_pix;

	SLIM_ASSERT(TSMILBox_IsMedia(in_media_box));

	child_pix = TSMILPageMaker_FirstChild(self, in_media_pix);
	if (!child_pix) {
		return;
	}

	while (child_pix) {
		box = TSMILPageMaker_LockItem(self, child_pix);
		if (TSMILBox_IsAnimate(box)) {
			ctx_pix = box->uAnimateElement.fCtxPix;
			if (ctx_pix) {
				TSMILPageMaker_AnimateFinalizeAndRemove(self, box, ctx_pix);
			}
		}
		TSMILPageMaker_UnlockItem(self, child_pix);
		child_pix = TSMILPageMaker_NextItem(self, child_pix);
	}
}


slim_bool
TSMILPageMaker_RestartAnimate(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	slim_int val, unit;
	slim_char *contstr;

	SLIM_ASSERT(TSMILBox_IsAnimate(in_box));

	contstr = TSMILPageMaker_LocateContentString(self, 0);
	if (!TSMILPageMaker_FindLengthAttr(self, in_box, contstr, SLIM_TKID_SMILAT_from , &val, &unit)) {
		if (TSMILBox_Fill(in_box) == SLIM_E_SMIL_FILL_FREEZE) {
			if (!TSMILPageMaker_FreezeAnimate(self, in_pix, in_box)) {
				TSMILPageMaker_UnlocateContentString(self);
				return slim_false;
			}
		}
	}
	TSMILPageMaker_UnlocateContentString(self);

	if (!TSMILPageMaker_RemoveElement(self, in_pix, in_box)) {
		return slim_false;
	}
	TSMILBox_SetWaitActive(in_box);
	return TSMILPageMaker_StartElement(self, in_pix, in_box);
}


#endif /* SLIM_CONFIG_USE_SMIL */

