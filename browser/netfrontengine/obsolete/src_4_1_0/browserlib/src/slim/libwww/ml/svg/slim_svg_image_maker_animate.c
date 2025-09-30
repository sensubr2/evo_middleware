/*
	slim_svg_image_maker_animate.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgimake.h>
#include <slim/private/www/ml/svg/svgat.h>
#include <slim/private/www/ml/svg/svgkw.h>
#include <slim/private/www/ml/svg/svgse.h>
#include <slim/private/www/ml/svg/svgdisp.h>

#ifdef  SLIM_CONFIG_USE_SVG

/*
 *
 *
 *
 */
static slim_int
TSideEffectUpdate_UpdateItem(TSideEffectUpdate* self, slim_pix in_tmng_pix)
{
	slim_bool ok;
	slim_int  err;
	slim_pix  animate_pix;
	TSideEffectClass* secls;
	TSMILTimingItem*  timing_item;
	TAnimateItem*  anim_item;
	TSMILTimingManager* timing;

	secls  = TSVGDocument_SEClass(self->fDocument);
	timing = TSVGDocument_Timing(self->fDocument);

	timing_item  = TSMILTimingManager_LockItem(timing, in_tmng_pix);
	animate_pix  = (slim_pix)TSMILTimingItem_UserData(timing_item);
	if (!animate_pix) {
		/* detached by DOM */
		TSMILTimingManager_UnlockItem(timing, in_tmng_pix);
		return SLIM_E_OK;
	}
	anim_item = SideEffect_LockItem(secls, animate_pix);
	err = SideEffectUpdate_UpdateItem(self->fDocument, timing_item, anim_item);
	if (SLIM_E_OK != err) {
		SideEffect_UnlockItem(secls, animate_pix);
		TSMILTimingManager_UnlockItem(timing, in_tmng_pix);
		SLIM_SVG_TRACE();
		return err;
	}
	ok = TSideEffectUpdate_AppendTarget(self, anim_item->fTarget);

	SideEffect_UnlockItem(secls, animate_pix);
	TSMILTimingManager_UnlockItem(timing, in_tmng_pix);

	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_bool
TSideEffectItem_IsUpdated(TSideEffectItem *self, TFXPCodeClass *in_ccls)
{
	if (!self->uBase.fHasLast)
		return slim_true;
	switch (self->uBase.fType) {
	case SLIM_SVG_SEITEM_TYPE_VALUE:
		return !SVGValue_Equals(in_ccls, slim_svg_value_type(-1, self->uValue.fName), &self->uValue.fCurrent, &self->uValue.fLast);
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
		return slim_memcmp(&self->uRectInfo.fCurrent, &self->uRectInfo.fLast, sizeof(TRectInfo));
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
		return !FXPCode_Equals(in_ccls, &self->uViewbox.fCurrent, in_ccls, &self->uViewbox.fLast, slim_true);
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
		return !TFXPTransform_Equals(&self->uTransform.fCurrent, &self->uTransform.fLast);
	case SLIM_SVG_SEITEM_TYPE_RECT:
		return !TShape_Rect_Equals(&self->uRect.fCurrent, &self->uRect.fLast);
	case SLIM_SVG_SEITEM_TYPE_LINE:
		return slim_memcmp(&self->uLine.fCurrent, &self->uLine.fLast, sizeof(TShape_Line));
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
		return slim_memcmp(&self->uCircle.fCurrent, &self->uCircle.fLast, sizeof(TShape_Circle));
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
		return slim_memcmp(&self->uEllipse.fCurrent, &self->uEllipse.fLast, sizeof(TShape_Ellipse));
	case SLIM_SVG_SEITEM_TYPE_STAR:
		return slim_memcmp(&self->uStar.fCurrent, &self->uStar.fLast, sizeof(TShape_Star));
	case SLIM_SVG_SEITEM_TYPE_PATH:
		return !FXPCode_Equals(in_ccls, &self->uPath.fCurrent, in_ccls, &self->uPath.fLast, slim_true);
	case SLIM_SVG_SEITEM_TYPE_TEXT:
		return !TTextPosition_Equals(&self->uText.fCurrent, in_ccls, &self->uText.fLast, in_ccls);
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		return !TFXPTransform_Equals(&self->uMotion.fCurrent, &self->uMotion.fLast);
	case SLIM_SVG_SEITEM_TYPE_OFFLEN:
		return self->uOfflen.fNeedApply;
	case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
		/* do nothing */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return slim_true;
}

static slim_int
TSideEffectItem_UpdateLast(TSideEffectItem* self, TFXPCodeClass *in_ccls)
{
	slim_int err = SLIM_E_OK;
	TFXPCode old_code;

	self->uBase.fHasLast = slim_true;
	switch (self->uBase.fType) {
	case SLIM_SVG_SEITEM_TYPE_VALUE:
		err = SVGValue_Set(in_ccls, slim_svg_value_type(-1, self->uValue.fName), &self->uValue.fCurrent, &self->uValue.fLast);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
		self->uRectInfo.fLast = self->uRectInfo.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
		err = FXPCode_Assign(in_ccls, &self->uViewbox.fCurrent, in_ccls, &self->uViewbox.fLast);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
		self->uTransform.fLast = self->uTransform.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_RECT:
		self->uRect.fLast = self->uRect.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_LINE:
		self->uLine.fLast = self->uLine.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
		self->uCircle.fLast = self->uCircle.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
		self->uEllipse.fLast = self->uEllipse.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_STAR:
		self->uStar.fLast = self->uStar.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_PATH:
		old_code = self->uPath.fLast;
		err = FXPCode_Copy(in_ccls, &self->uPath.fCurrent, in_ccls, &self->uPath.fLast, slim_true);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		FXPCode_Free(in_ccls, &old_code);
		FXPCode_ReuseFreeList(in_ccls, &(self->uPath.fLast));
		break;
	case SLIM_SVG_SEITEM_TYPE_TEXT:
		err = TTextPosition_Assign(&self->uText.fCurrent, in_ccls, &self->uText.fLast, in_ccls);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		self->uMotion.fLast = self->uMotion.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_OFFLEN:
		self->uOfflen.fLast = self->uOfflen.fCurrent;
		break;
	case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
		/* do nothing */
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
	}

	return err;
}

static slim_int
TSideEffectItem_ResetCurrent(TSideEffectItem* self, TFXPCodeClass *in_ccls)
{
	slim_int err;
	TFXPCode old_code;

	err = SLIM_E_OK;
	switch (self->uBase.fType) {
	case SLIM_SVG_SEITEM_TYPE_VALUE:
		err = SVGValue_Set(in_ccls, slim_svg_value_type(-1, self->uValue.fName), &self->uValue.fOriginal, &self->uValue.fCurrent);
		self->uValue.fUpdateCount = 0;
		break;
	case SLIM_SVG_SEITEM_TYPE_RECTINFO:
		self->uRectInfo.fCurrent = self->uRectInfo.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
		self->uViewbox.fCurrent = self->uViewbox.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
		self->uTransform.fCurrent = self->uTransform.fOriginal;
		TFXPTransform_SetIdentity(&(self->uTransform.fAccumlatedTransform));
		break;
	case SLIM_SVG_SEITEM_TYPE_RECT:
		self->uRect.fCurrent = self->uRect.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_LINE:
		self->uLine.fCurrent = self->uLine.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_CIRCLE:
		self->uCircle.fCurrent = self->uCircle.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
		self->uEllipse.fCurrent = self->uEllipse.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_STAR:
		self->uStar.fCurrent = self->uStar.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_PATH:
		old_code = self->uPath.fCurrent;
		err = FXPCode_Copy(in_ccls, &(self->uPath.fOriginal), in_ccls, &(self->uPath.fCurrent), slim_true);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		FXPCode_Free(in_ccls, &old_code);
		FXPCode_ReuseFreeList(in_ccls, &(self->uPath.fCurrent));
		break;
	case SLIM_SVG_SEITEM_TYPE_TEXT:
		err = TTextPosition_Assign(&self->uText.fOriginal, in_ccls, &self->uText.fCurrent, in_ccls);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_SVG_SEITEM_TYPE_MOTION:
		self->uMotion.fCurrent = self->uMotion.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_OFFLEN:
		self->uOfflen.fCurrent = self->uOfflen.fOriginal;
		break;
	case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
		/* Do nothing */
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
	}

	return err;
}

static slim_int
TSideEffectUpdate_ResetCurrent(TSideEffectUpdate* self, TFXPCodeClass* in_ccls)
{
	slim_int err;
	TSMILTimingManager* timing;
	slim_pix entry, item;

	timing  = TSVGDocument_Timing(self->fDocument);
	entry = TSMILTimingManager_FirstActiveEntry(timing);
	err = SLIM_E_OK;
	while(entry) {
		slim_pix  animate_pix;
		TSMILTimingItem*  timing_item;
		TAnimateItem*  anim_item;
		TSideEffectClass* secls;
		TSideEffectItem* se_item;

		secls  = TSVGDocument_SEClass(self->fDocument);
		timing = TSVGDocument_Timing(self->fDocument);

		item = TSMILTimingManager_PeekActiveItemPix(timing, entry);
		timing_item  = TSMILTimingManager_LockItem(timing, item);
		animate_pix  = (slim_pix)TSMILTimingItem_UserData(timing_item);
		if (!animate_pix) {
			/* detached by DOM */
			TSMILTimingManager_UnlockItem(timing, item);
			entry = TSMILTimingManager_NextActiveEntry(timing, entry);
			continue;
		}
		anim_item = SideEffect_LockItem(secls, animate_pix);
		if (anim_item->fSEItem) {
			se_item = TSideEffect_LockItem(secls, anim_item, anim_item->fSEItem);
			err = TSideEffectItem_ResetCurrent(se_item, &self->fDocument->fCodeClass);
			TSideEffect_UnlockItem(secls, anim_item, anim_item->fSEItem);
		}
		SideEffect_UnlockItem(secls, animate_pix);
		TSMILTimingManager_UnlockItem(timing, item);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		entry = TSMILTimingManager_NextActiveEntry(timing, entry);
	}
	return err;
}

static slim_int
TSideEffectUpdate_UpdateItemList(TSideEffectUpdate* self)
{
	TSMILTimingManager* timing;
	slim_pix entry, item;
	slim_int err;

	err = TSideEffectUpdate_ResetCurrent(self, &self->fDocument->fCodeClass);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	timing  = TSVGDocument_Timing(self->fDocument);
#if 0
	entry = TSMILTimingManager_FirstPostActiveEntry(timing);
	while(entry) {
		item = TSMILTimingManager_PeekPostActiveItemPix(timing, entry);
		err = TSideEffectUpdate_UpdateItem(self, item);
		if (SLIM_E_OK != err) {
			break;
		}
		entry  = TSMILTimingManager_NextPostActiveEntry(timing, entry);
	}
#endif

	entry = TSMILTimingManager_FirstActiveEntry(timing);
	while(entry) {
		item = TSMILTimingManager_PeekActiveItemPix(timing, entry);

		err = TSideEffectUpdate_UpdateItem(self, item);
		if (SLIM_E_OK != err) {
			break;
		}

		entry = TSMILTimingManager_NextActiveEntry(timing, entry);
	}

	return err;
}

static slim_int
TSideEffectUpdate_UpdateTiming(TSideEffectUpdate* self, slim_int in_doc_time)
{
	TSMILTimingManager* timing;
	slim_int sleep;

	timing   = TSVGDocument_Timing(self->fDocument);
	sleep    = TSMILTimingManager_Update(timing, in_doc_time);
	self->fSleep = sleep;

	return SLIM_E_OK;
}

static slim_int
TSVGDocument_UpdateURL(TSVGDocument *self, TSideEffectClass* in_cls, TFXPCodeClass* in_ccls, TAnimateItem* in_anim, TAnimateCursor* in_cursor)
{
	slim_int err;
	TSideEffectItem* item;
	slim_char *s;

	item = TSideEffect_LockItem(in_cls, in_anim, in_anim->fSEItem);
	SLIM_ASSERT(item->uBase.fType == SLIM_SVG_SEITEM_TYPE_OFFLEN);
	err = TAnimateItem_Update(in_cls, in_ccls, in_anim, in_cursor);
	if (err != SLIM_E_OK){
		SLIM_SVG_TRACE();
		TSideEffect_UnlockItem(in_cls, in_anim, in_anim->fSEItem);
		return err;
	}
	if ((0 != slim_memcmp(&item->uOfflen.fLast, &item->uOfflen.fCurrent, sizeof(slim_offlen)))
		|| !item->uOfflen.fCurrentString) {
		s = TSVGDocument_LockContentString(self, item->uOfflen.fCurrent.off);
		err = TSideEffectItem_OfflenSetCurrentStringSS(item, s, item->uOfflen.fCurrent.len);
		TSVGDocument_UnlockContentString(self);
		if (err != SLIM_E_OK) {
			SLIM_SVG_TRACE();
			TSideEffect_UnlockItem(in_cls, in_anim, in_anim->fSEItem);
			return SLIM_E_NOMEM;
		}
	}
	TSideEffect_UnlockItem(in_cls, in_anim, in_anim->fSEItem);
	return err;
}

static slim_int
TSVGDocument_UpdateAnimateItem(TSVGDocument *self, TAnimateItem* in_anim, TAnimateCursor* in_cursor)
{
	TSideEffectItem* item;
	slim_int type;
	TFXPCodeClass*    ccls;
	TSideEffectClass* secls;

	secls = TSVGDocument_SEClass(self);
	ccls  = TSVGDocument_CodeClass(self);

	item = TSideEffect_LocateItem(secls, in_anim, in_anim->fSEItem);
	type = item->uBase.fType;
	TSideEffect_UnlocateItem(secls, in_anim, in_anim->fSEItem);

	if (type == SLIM_SVG_SEITEM_TYPE_OFFLEN) {
		return TSVGDocument_UpdateURL(self, secls, ccls, in_anim, in_cursor);
	}else {
		return TAnimateItem_Update(secls, ccls, in_anim, in_cursor);
	}
}


slim_int
SideEffectUpdate_UpdateItem(TSVGDocument* in_doc, TSMILTimingItem* in_titem, TAnimateItem* in_aniitem)
{
	slim_int err;
	TAnimateCursor    cursor;


	cursor.fProgress = TSMILTimingItem_CurrentDurProgress(in_titem);
	cursor.fDuration = SLIM_SMIL_TIMING_PROG_MAX;
	cursor.fRepeat   = TSMILTimingItem_CurrentRepeat(in_titem);

	if (TSMILTimingItem_IsFillStateFrozen(in_titem)) {
		cursor.fFill = SLIM_SVG_SIDEEFFECT_FILL_FROZEN;
	} else if (TSMILTimingItem_IsFillStateRemoved(in_titem)) {
		cursor.fFill = SLIM_SVG_SIDEEFFECT_FILL_REMOVED;
	} else {
		cursor.fFill = SLIM_SVG_SIDEEFFECT_FILL_UNDEFINED;
	}

	if (TSMILTimingItem_IsStateActive(in_titem)) {
		cursor.fState = SLIM_SVG_SIDEEFFECT_STATE_ACTIVE;
	} else {
		cursor.fState = SLIM_SVG_SIDEEFFECT_STATE_POSTACTIVE;
	}

	err = TSVGDocument_UpdateAnimateItem(in_doc, in_aniitem, &cursor); 

	return err;
}


/*
 *
 *
 *
 */

slim_bool
TSVGApply_Next(TSVGApply* self)
{
	slim_pix bind;

	if (self->fDisplayItem) {
		SLIM_ASSERT(self->fDisplayBind);
		self->fDisplayItem = TSVGDisplay_BindNextItem(self->fDisplay, self->fDisplayBind, self->fDisplayItem);
	} else {
		SLIM_ASSERT(!self->fDisplayBind);
		bind = TSVGBox_EditorElement(self->fBox);
		if (bind && TSVGDisplay_NodeIsBind(self->fDisplay, bind)) {
			self->fDisplayBind = bind;
			self->fDisplayItem = TSVGDisplay_BindFirstItem(self->fDisplay, bind);
		} else {
			self->fDisplayItem = slim_pix_nil;
		}
	}

	return (slim_pix_nil != self->fDisplayItem);
}

static slim_int
TSVGApply_SetupPointerListeners(TSVGApply* self)
{
	slim_pix lpix, bpix;
	TPageOutlineTraverse trav;
	TPageOutline *outline;
	slim_int dir, err;
	TSVGValue val;
	slim_bool ok, given;

	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGDocument_BoxTypeID(self->fDocument, self->fBoxPix));

	outline = TSVGDocument_Outline(self->fDocument);
	TPageOutlineTraverse_Initialize(&trav, self->fBoxPix, SLIM_DOWN);
	while (!TPageOutlineTraverse_Visited(&trav, self->fBoxPix, SLIM_UP)) {
		TPageOutlineTraverse_Next(&trav, outline, &bpix, &dir);
		if (SLIM_UP == dir) {
			continue;
		}
		
		if (SLIM_OUTLINE_TYPEID_ELEMENT != TSVGDocument_BoxTypeID(self->fDocument, bpix)) {
			dir = SLIM_UP;
			continue;
		}

		err = TSVGDocument_BoxCurrentValue(self->fDocument, bpix, SLIM_TKID_SVGAT_display, &val, &given);
		if (SLIM_E_OK == err) {
			if (SLIM_TKID_SVGKW_none == val.uID) {
				dir = SLIM_UP;
				continue;
			}
		}

		ok = TSVGDocument_IsGraphicsElement(self->fDocument, bpix);
		if (!ok) {
			continue;
		}

		ok = TSVGListenerBag_SetupPointerItem(self->fListenerBag, self->fDocument, bpix);
		if (!ok) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}

		lpix = TSVGDocument_BoxListener(self->fDocument, bpix);
		SLIM_ASSERT(slim_pix_nil != lpix);
		TSVGDisplay_ItemSetListener(self->fDisplay, self->fDisplayItem, lpix);
	}

	return SLIM_E_OK;
}

static void
TSVGApply_RemovePointerListeners(TSVGApply* self)
{
	slim_int dir, type;
	slim_pix ipix, lpix, bpix;
	TPageOutlineTraverse trav;
	TPageOutline *outline;

	outline = TSVGDocument_Outline(self->fDocument);
	TPageOutlineTraverse_Initialize(&trav, self->fBoxPix, SLIM_DOWN);
	while (!TPageOutlineTraverse_Visited(&trav, self->fBoxPix, SLIM_UP)) {
		TPageOutlineTraverse_Next(&trav, outline, &bpix, &dir);
		if (SLIM_UP == dir) {
			continue;
		}
		
		type = TSVGDocument_BoxTypeID(self->fDocument, bpix);
		if (SLIM_OUTLINE_TYPEID_ELEMENT != type) {
			dir = SLIM_UP;
			continue;
		}

		lpix = TSVGDocument_BoxListener(self->fDocument, bpix);
		if (slim_pix_nil == lpix) {
			continue;
		}

		ipix = TSVGListenerBag_FindPointerItem(self->fListenerBag, lpix);
		if (slim_pix_nil == ipix) {
			continue;
		}

		TSVGListenerBag_DeleteItem(self->fListenerBag, ipix);
	}
}

slim_int
TSVGApply_ApplyStyle(TSVGApply* self, slim_int in_name, TSVGValue* in_value, slim_bool in_write, slim_int in_origin)
{
	TDisplayStyleWriter* writer;
	slim_int err;
	slim_bool ok;

	writer = &(self->fStyleWriter);

	if (0 == (self->fWritten & SLIM_DISPLAYITEM_VALID_STYLE)) {
		TSVGDisplay_StartStyleWrite(self->fDisplay, self->fDisplayItem, writer);
		self->fWritten |= SLIM_DISPLAYITEM_VALID_STYLE;
	}

	err = SLIM_E_OK;
	switch (in_name) {
	case SLIM_TKID_SVGAT_visibility:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_hidden:
		case SLIM_TKID_SVGKW_collapse:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_VISIBILITY);
			writer->fPaint.fVisibility = SLIM_SVG_VISIBILITY_HIDDEN;
			break;
		case SLIM_TKID_SVGKW_visible:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_VISIBILITY);
			writer->fPaint.fVisibility = SLIM_SVG_VISIBILITY_VISIBLE;
			break;
		case SLIM_TKID_SVGKW_inherit:
			/* do nothing */
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_display:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_inline:
		case SLIM_TKID_SVGKW_block:
		case SLIM_TKID_SVGKW_list_item:
		case SLIM_TKID_SVGKW_run_in:
		case SLIM_TKID_SVGKW_compact:
		case SLIM_TKID_SVGKW_marker:
		case SLIM_TKID_SVGKW_table:
		case SLIM_TKID_SVGKW_inline_table:
		case SLIM_TKID_SVGKW_table_row_group:
		case SLIM_TKID_SVGKW_table_header_group:
		case SLIM_TKID_SVGKW_table_footer_group:
		case SLIM_TKID_SVGKW_table_row:
		case SLIM_TKID_SVGKW_table_column_group:
		case SLIM_TKID_SVGKW_table_column:
		case SLIM_TKID_SVGKW_table_cell:
		case SLIM_TKID_SVGKW_table_caption:
			TDisplayStyleWriter_SetDisplay(writer, SLIM_SVG_DISPLAY_VISIBLE);
			ok = TSVGDocument_IsDisplayVisible(self->fDocument, self->fBoxPix);
			if (!ok) {
				break;
			}

			err = TSVGApply_SetupPointerListeners(self);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				SLIM_ASSERT(SLIM_E_NOMEM == err);
				return SLIM_E_NOMEM;
			}
			break;
		case SLIM_TKID_SVGKW_none:
			TDisplayStyleWriter_SetDisplay(writer, SLIM_SVG_DISPLAY_NONE);
			TSVGApply_RemovePointerListeners(self);
			break;
		case SLIM_TKID_SVGKW_inherit:
			/* do nothing */
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_fill:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_FILL);
		writer->fPaint.fFill = in_value->uPaint;
		break;
	case SLIM_TKID_SVGAT_stroke:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_STROKE);
		writer->fPaint.fStroke = in_value->uPaint;
		break;
	case SLIM_TKID_SVGAT_fill_rule:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_inherit:
			break;
		case SLIM_TKID_SVGKW_nonzero:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_FILL_RULE);
			writer->fPaint.fFillRule = SLIM_SVG_FILLRULE_NONZERO;
			break;
		case SLIM_TKID_SVGKW_evenodd:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_FILL_RULE);
			writer->fPaint.fFillRule = SLIM_SVG_FILLRULE_EVENODD;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_opacity:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_OPACITY);
		writer->fPaint.fOpacity = in_value->uNumber;
		break;
	case SLIM_TKID_SVGAT_fill_opacity:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_FILL_OPACITY);
		writer->fPaint.fFillOpacity = in_value->uNumber;
		break;
	case SLIM_TKID_SVGAT_stroke_opacity:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_STROKE_OPACITY);
		writer->fPaint.fStrokeOpacity = in_value->uNumber;
		break;
	case SLIM_TKID_SVGAT_stroke_dasharray:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHARRAY);
		writer->fShape.fStrokeDasharray = in_value->uPoints;
		break;
	case SLIM_TKID_SVGAT_stroke_dashoffset:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHOFFSET);
		writer->fShape.fStrokeDashoffset = in_value->uQuantity;
		break;
	case SLIM_TKID_SVGAT_stroke_linecap:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_butt:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP);
			writer->fShape.fStrokeLinecap = SLIM_SVG_STROKE_CAP_BUTT;
			break;
		case SLIM_TKID_SVGKW_square:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP);
			writer->fShape.fStrokeLinecap = SLIM_SVG_STROKE_CAP_SQUARE;
			break;
		case SLIM_TKID_SVGKW_round:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP);
			writer->fShape.fStrokeLinecap = SLIM_SVG_STROKE_CAP_ROUND;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_linejoin:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_miter:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN);
			writer->fShape.fStrokeLinejoin = SLIM_SVG_STROKE_JOIN_MITER;
			break;
		case SLIM_TKID_SVGKW_bevel:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN);
			writer->fShape.fStrokeLinejoin = SLIM_SVG_STROKE_JOIN_BEVEL;
			break;
		case SLIM_TKID_SVGKW_round:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN);
			writer->fShape.fStrokeLinejoin = SLIM_SVG_STROKE_JOIN_ROUND;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_miterlimit:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_MITERLIMIT);
		writer->fShape.fStrokeMiterLimit = in_value->uNumber;
		break;
	case SLIM_TKID_SVGAT_stroke_width:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_SHAPE, SLIM_DISPLAYSTYLE_SHAPE_STROKE_WIDTH);
		writer->fShape.fStrokeWidth = in_value->uQuantity;
		break;
	case SLIM_TKID_SVGAT_color:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_COLOR);
		writer->fPaint.fColor = in_value->uColor;
		break;
	case SLIM_TKID_SVGAT_color_rendering:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_optimizeSpeed:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING);
			writer->fPaint.fColorRendering = SLIM_SVG_COLOR_RENDERING_SPEED;
			break;
		case SLIM_TKID_SVGKW_optimizeQuality:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING);
			writer->fPaint.fColorRendering = SLIM_SVG_COLOR_RENDERING_QUALITY;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_focusable:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_true:
			if (!TSVGListenerBag_SetupFocusItem(self->fListenerBag, self->fDocument, self->fBoxPix)) {
				SLIM_SVG_TRACE();
				return SLIM_E_NOMEM;
			}
			SLIM_ASSERT(TSVGBox_Listener(self->fBox));
			TSVGDisplay_ItemSetListener(self->fDisplay, self->fDisplayItem, TSVGBox_Listener(self->fBox));
			TDisplayStyleWriter_SetFocusable(writer, SLIM_SVG_FOCUSABLE_TRUE);
			break;
		case SLIM_TKID_SVGKW_false:
			TDisplayStyleWriter_SetFocusable(writer, SLIM_SVG_FOCUSABLE_FALSE);
			break;
		case SLIM_TKID_SVGKW_auto:
			/* do nothing */
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_font:
		/* TODO: impl */
		SLIM_SVG_TRACE();
		break;
	case SLIM_TKID_SVGAT_font_family:
	{
		slim_pix   pix;
		slim_char* contstr;

		switch (in_origin) {
		case SLIM_SVG_STYLE_APPLY_ORIGIN_ATTR:
			contstr = TSVGDocument_LockContentString(self->fDocument, 0);
			pix = TSVGDisplay_NewName(self->fDisplay, contstr + in_value->uOfflen.off, in_value->uOfflen.len);
			TSVGDocument_UnlockContentString(self->fDocument);
			break;
		case SLIM_SVG_STYLE_APPLY_ORIGIN_STYLESHEET:
#ifdef SLIM_CONFIG_SVG_USE_CSS
			contstr = TSVGCSSDict_LockStringPool(&(self->fDocument->fCSSParser.fDict), 0);
			pix = TSVGDisplay_NewName(self->fDisplay, contstr + in_value->uOfflen.off, in_value->uOfflen.len);
			TSVGCSSDict_UnlockStringPool(&(self->fDocument->fCSSParser.fDict));
#else
			pix = slim_pix_nil;
#endif
			break;
		default:
			pix = slim_pix_nil;
			SLIM_ASSERT(slim_false);
			break;
		}
		if (!pix) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}

		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_FAMILY);
		writer->fFont.fFontFamily = pix;
		break;
	}
	case SLIM_TKID_SVGAT_font_size:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_SIZE);
		TFXPQuantity_Resolve(&in_value->uQuantity, &writer->fFont.fFontSize);
		break;
	case SLIM_TKID_SVGAT_font_size_adjust:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_SIZE_ADJUST);
		writer->fFont.fFontSizeAdjust = in_value->uNumber;
		break;
	case SLIM_TKID_SVGAT_font_stretch:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_STRETCH);
		err = slim_svg_id_font_stretch(in_value->uID, &(writer->fFont.fFontStretch));
		SLIM_SVG_TRACE_IF(err != SLIM_E_OK);
		break;
	case SLIM_TKID_SVGAT_font_style:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_STYLE);
		err = slim_svg_id_font_style(in_value->uID, &(writer->fFont.fFontStyle));
		SLIM_SVG_TRACE_IF(err != SLIM_E_OK);
		break;
	case SLIM_TKID_SVGAT_font_variant:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_VARIANT);
		err = slim_svg_id_font_variant(in_value->uID, &(writer->fFont.fFontVariant));
		SLIM_SVG_TRACE_IF(err != SLIM_E_OK);
		break;
	case SLIM_TKID_SVGAT_font_weight:
		TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_FONT_WEIGHT);
		err = slim_svg_id_font_weight(in_value->uID, &(writer->fFont.fFontWeight));
		SLIM_SVG_TRACE_IF(err != SLIM_E_OK);
		break;
	case SLIM_TKID_SVGAT_text_anchor:
		switch (in_value->uID) {
		case SLIM_TKID_SVGKW_start:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR);
			writer->fFont.fTextAnchor = SLIM_SVG_TEXT_ANCHOR_START;
			break;
		case SLIM_TKID_SVGKW_middle:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR);
			writer->fFont.fTextAnchor = SLIM_SVG_TEXT_ANCHOR_MIDDLE;
			break;
		case SLIM_TKID_SVGKW_end:
			TDisplayStyleWriter_MarkWrite(writer, SLIM_DISPLAYSTYLE_TYPE_FONT, SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR);
			writer->fFont.fTextAnchor = SLIM_SVG_TEXT_ANCHOR_END;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	default:
		SLIM_SVG_TRACE();
		err = SLIM_E_NOTFOUND;
		break;
	}

	return err;
}

slim_int
TSVGApply_ApplyValue(TSVGApply* self, slim_int in_name, TSVGValue* in_value, slim_bool in_write)
{
	slim_int err;

	/* TODO: remove this redundant method */
	err = TSVGApply_ApplyStyle(self, in_name, in_value, in_write, SLIM_SVG_STYLE_APPLY_ORIGIN_ATTR);
	if (SLIM_E_NOTFOUND == err) {
		err = SLIM_E_OK;
	}

	return err;
}


slim_int
TSVGApply_RemoveValue(TSVGApply* self, slim_int in_name, TSVGValue* in_value)
{
	slim_int  err, type;
	slim_word prop;

	err = DisplayStyle_ItemType(in_name, &type, &prop);
	if (SLIM_E_NOTFOUND == err) {
		return SLIM_E_OK;
	}

	if (0 == (self->fWritten & SLIM_DISPLAYITEM_VALID_STYLE)) {
		TSVGDisplay_StartStyleWrite(self->fDisplay, self->fDisplayItem, &self->fStyleWriter);
		self->fWritten |= SLIM_DISPLAYITEM_VALID_STYLE;
	}

	switch (in_name) {
	case SLIM_TKID_SVGAT_display:
		SLIM_ASSERT(SLIM_DISPLAYSTYLE_TYPE_NONINHERIT == type);
		SLIM_ASSERT(SLIM_DISPLAYSTYLE_NONINHERIT_DISPLAY == prop);
		TDisplayStyleWriter_SetDisplay(&self->fStyleWriter, SLIM_SVG_DISPLAY_VISIBLE);

		if (!TSVGDocument_IsDisplayVisible(self->fDocument, self->fBoxPix)) {
			break;
		}

		err = TSVGApply_SetupPointerListeners(self);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			return SLIM_E_NOMEM;
		}
		break;
	default:
		TDisplayStyleWriter_MarkRemove(&(self->fStyleWriter), type, prop);
		break;
	}

	return SLIM_E_OK;
}


slim_int
TSVGApply_Flush(TSVGApply* self)
{
	slim_bool ok;
	slim_int  err;

	err = SLIM_E_OK;

	if (self->fWritten & SLIM_DISPLAYITEM_VALID_STYLE) {
		ok = TSVGDisplay_EndStyleWrite(self->fDisplay, self->fDisplayItem, &(self->fStyleWriter));
		if (!ok) {
			err = SLIM_E_NOMEM;
		}
	}

	if (self->fWritten & SLIM_DISPLAYITEM_VALID_COORD) {
		/*  TODO: impl */
	}

	if (self->fWritten & SLIM_DISPLAYITEM_VALID_ATTRIBUTE) {
		/*  TODO: impl */
	}

	TSVGDisplay_ItemSetInvalid(self->fDisplay, self->fDisplayItem, self->fWritten);
	TSVGDisplay_PropagateChange(self->fDisplay, self->fDisplayItem);
	self->fWritten = 0;

	return err;
}

void
TSVGImageMaker_StartApply(TSVGImageMaker* self, TSVGApply* in_apply, TSVGDocument* in_doc, slim_pix in_bpix, TSVGBox* in_box)
{
	slim_memset(in_apply, 0, sizeof(TSVGApply));
	in_apply->fDocument = in_doc;
	in_apply->fBox      = in_box;
	in_apply->fDisplay  = &(self->fDisplay);
	in_apply->fDisplayItem = slim_pix_nil;
	in_apply->fDisplayBind = slim_pix_nil;
	in_apply->fBoxPix   = in_bpix;
	in_apply->fListenerBag = TSVGImageMaker_ListenerBag(self);
}

slim_int
TSVGImageMaker_EndApply(TSVGImageMaker* self, TSVGApply* in_apply)
{
	if (in_apply->fWritten) {
		slim_int err;
		err = TSVGApply_Flush(in_apply);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		return err;
	}
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplySE_RemoveValue(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix,TSVGBox* in_box, TSideEffectItem* in_item, TSVGApply* in_apply)
{
	slim_int err;

	if (in_item->uValue.fIsOrigSpecified) {
		err = TSVGApply_ApplyValue(in_apply, in_item->uValue.fName, &(in_item->uValue.fCurrent), slim_true);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	} else {
		err = TSVGApply_RemoveValue(in_apply, in_item->uValue.fName, &(in_item->uValue.fCurrent));
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		if (TSVGPrefSet_Flag(self->fClass->fPref, fAnchorTextColor) && SLIM_TKID_SVGEL_text == TSVGBox_ElementID(in_box) && SLIM_TKID_SVGAT_fill == in_item->uValue.fName) {
			SVGImageMaker_SetAnchorTextColor(in_doc, in_box, in_box_pix, in_apply, TSVGPrefSet_Pref(self->fClass->fPref, fAnchorTextColor));
		}
	}
	return err;
}

static slim_int
TSVGImageMaker_ApplySE_Value_Display(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix,TSVGBox* in_box, TSideEffectItem* in_item, TSVGApply* in_apply)
{
	slim_int err;
	TViewportInfo viewport;
	slim_bool ok;

	if (SLIM_TKID_SVGAT_preserveAspectRatio == in_item->uValue.fName) {
		in_apply->fWritten |= SLIM_DISPLAYITEM_VALID_COORD;
		TSVGDisplay_ItemViewport(&(self->fDisplay), in_apply->fDisplayItem, &viewport);
		viewport.fPreserveAspectRatio = in_item->uValue.fCurrent.uPar;
		TSVGDisplay_SetItemViewport(&(self->fDisplay), in_apply->fDisplayItem, &viewport);
		return SLIM_E_OK;
	}

	ok = slim_svg_is_attr_animatable_prop(TSVGBox_ElementID(in_box), in_item->uValue.fName);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
	err = SLIM_E_INVAL;
	if (0 < in_item->uValue.fUpdateCount) {
		err = TSVGApply_ApplyValue(in_apply, in_item->uValue.fName, &(in_item->uValue.fCurrent), slim_true);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	} else {
		err = TSVGImageMaker_ApplySE_RemoveValue(self, in_doc, in_box_pix, in_box, in_item, in_apply);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	}

	return err;
}

static slim_int
TSVGImageMaker_ApplySE_LinearGradient(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int elem_id, attr_id;
	TSVGDisplay *display;
	TGradientInfo grad_info;

	display = &self->fDisplay;
	elem_id = TSVGBox_ElementID(in_box);
	attr_id = in_item->uValue.fName;

	SLIM_ASSERT(SLIM_TKID_SVGEL_linearGradient == elem_id);

	TSVGDisplay_GradInfo(display, TSVGBox_EditorElement(in_box), &grad_info);
	switch (attr_id) {
	case SLIM_TKID_SVGAT_x1:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_X1] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_y1:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y1] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_x2:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_X2] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_y2:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y2] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_spreadMethod:
		switch (in_item->uValue.fCurrent.uID) {
		case SLIM_TKID_SVGKW_pad:
			grad_info.fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_PAD;
			break;
		case SLIM_TKID_SVGKW_repeat:
			grad_info.fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_REPEAT;
			break;
		case SLIM_TKID_SVGKW_reflect:
			grad_info.fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_REFLECT;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_gradientTransform:
	case SLIM_TKID_SVGAT_gradientUnits:
		SLIM_SVG_TRACE(); /* not supported yet */
		return SLIM_E_OK;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
	TSVGDisplay_SetGradInfo(display, TSVGBox_EditorElement(in_box), &grad_info);
	TSVGImageMaker_MarkWholeAreaInvalid(self);

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplySE_RadialGradient(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int elem_id, attr_id;
	TSVGDisplay *display;
	TGradientInfo grad_info;

	display = &self->fDisplay;
	elem_id = TSVGBox_ElementID(in_box);
	attr_id = in_item->uValue.fName;

	SLIM_ASSERT(SLIM_TKID_SVGEL_radialGradient == elem_id);

	TSVGDisplay_GradInfo(display, TSVGBox_EditorElement(in_box), &grad_info);
	switch (attr_id) {
	case SLIM_TKID_SVGAT_cx:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_CX] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_cy:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_CY] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_r:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_R] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_fx:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_fy:
		grad_info.fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY] = in_item->uValue.fCurrent.uQuantity;
		break;
	case SLIM_TKID_SVGAT_spreadMethod:
		switch (in_item->uValue.fCurrent.uID) {
		case SLIM_TKID_SVGKW_pad:
			grad_info.fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_PAD;
			break;
		case SLIM_TKID_SVGKW_repeat:
			grad_info.fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_REPEAT;
			break;
		case SLIM_TKID_SVGKW_reflect:
			grad_info.fSpreadMethod = SLIM_SVG_GRADIENT_SPREAD_METHOD_REFLECT;
			break;
		default:
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGAT_gradientTransform:
	case SLIM_TKID_SVGAT_gradientUnits:
		SLIM_SVG_TRACE(); /* not supported yet */
		return SLIM_E_OK;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}
	TSVGDisplay_SetGradInfo(display, TSVGBox_EditorElement(in_box), &grad_info);
	TSVGImageMaker_MarkWholeAreaInvalid(self);

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplySE_Stop(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	TSVGDisplay *display;
	slim_int elem_id, attr_id;
	slim_pix par_box_pix;
	TSVGBox* par_box;
	slim_int index;
	TColor color;
	slim_opacity opacity;
	slim_fxp opac_fxp;
	slim_fxp_h offset;
	slim_fxp offs_fxp;

	display = &self->fDisplay;
	elem_id = TSVGBox_ElementID(in_box);
	attr_id = in_item->uValue.fName;

	SLIM_ASSERT(SLIM_TKID_SVGEL_stop == elem_id);

	err = TSVGDocument_StopIndex(in_doc, in_box_pix, &index);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	par_box_pix = TSVGDocument_ParentItem(in_doc, in_box_pix);
	SLIM_ASSERT(slim_pix_nil != par_box_pix);
	par_box = TSVGDocument_LockBox(in_doc, par_box_pix);
	SLIM_ASSERT(SLIM_TKID_SVGEL_linearGradient == TSVGBox_ElementID(par_box) || SLIM_TKID_SVGEL_radialGradient == TSVGBox_ElementID(par_box));
	TSVGDisplay_GradStop(display, TSVGBox_EditorElement(par_box), index, &color, &opacity, &offset);

	switch (attr_id) {
	case SLIM_TKID_SVGAT_offset:
		TFXPQuantity_ResolveWithNorm(&in_item->uValue.fCurrent.uQuantity, cSlim_fxp_one, &offs_fxp);
		SLIM_FXP_H_SET_FXP(offset, offs_fxp);
		break;
	case SLIM_TKID_SVGAT_stop_color:
		color = in_item->uValue.fCurrent.uColor;
		break;
	case SLIM_TKID_SVGAT_stop_opacity:
		SLIM_FXP_IMUL(opac_fxp, in_item->uValue.fCurrent.uNumber, SLIM_SVG_OPACITY_OPAQUE);
		opacity = SLIM_CLAMP(SLIM_FXP_INT(opac_fxp), SLIM_SVG_OPACITY_TRANSP, SLIM_SVG_OPACITY_OPAQUE);
		break;
	default:
		SLIM_SVG_TRACE();
	}

	TSVGDocument_UnlockBox(in_doc, par_box_pix);

	TSVGDisplay_SetGradStop(display, TSVGBox_EditorElement(par_box), index, color, opacity, offset);

	TSVGImageMaker_MarkWholeAreaInvalid(self);

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplySE_SVG(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int elem_id, attr_id;
	slim_int err;

	elem_id = TSVGBox_ElementID(in_box);
	attr_id = in_item->uValue.fName;

	SLIM_ASSERT(SLIM_TKID_SVGEL_svg == elem_id);

	err = SLIM_E_OK;

	switch(attr_id){
	case SLIM_TKID_SVGAT_zoomAndPan:
		if (in_item->uValue.fCurrent.uID == SLIM_TKID_SVGKW_magnify){
			TSVGDocument_SetZoomAndPan(in_doc, SLIM_SVG_ZOOMANDPAN_MAGNIFY);
		}else if (in_item->uValue.fCurrent.uID == SLIM_TKID_SVGKW_disable){
			TSVGDocument_SetZoomAndPan(in_doc, SLIM_SVG_ZOOMANDPAN_DISABLE);
		}else{
			err = SLIM_E_GENERIC;
		}
		break;
	case SLIM_TKID_SVGAT_viewport_fill:
	case SLIM_TKID_SVGAT_viewport_fill_opacity:
		if (TSVGDocument_IsRootElement(in_doc, in_box_pix)) {
			err = TSVGImageMaker_ApplyViewportFill(self, in_doc);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
			}
		}
		break;
	case SLIM_TKID_SVGAT_preserveAspectRatio:
		break;
	default:
		/* other value, e.g. properties are ignord */
		SLIM_SVG_TRACE();
		break;
	}

	return err;
}

static slim_int
TSVGImageMaker_ApplySE_Value_Box(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	slim_int elem_id;

	elem_id = TSVGBox_ElementID(in_box);
	err = SLIM_E_INVAL;
	switch (elem_id) {
	case SLIM_TKID_SVGEL_linearGradient:
		err = TSVGImageMaker_ApplySE_LinearGradient(self, in_doc, in_box, in_item);
		break;
	case SLIM_TKID_SVGEL_radialGradient:
		err = TSVGImageMaker_ApplySE_RadialGradient(self, in_doc, in_box, in_item);
		break;
	case SLIM_TKID_SVGEL_stop:
		err = TSVGImageMaker_ApplySE_Stop(self, in_doc, in_box_pix, in_box, in_item);
		break;
	case SLIM_TKID_SVGEL_svg:
		err = TSVGImageMaker_ApplySE_SVG(self, in_doc, in_box_pix, in_box, in_item);
		break;
	default:
		err = SLIM_E_OK;
	}

	return err;
}

static slim_int
TSVGImageMaker_ApplySE_Viewbox(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item, slim_pix in_ditem)
{
	slim_int err;
	TFXPRect rect;
	TViewportInfo viewport;
	TFXPCodeClass* ccls;

	ccls  = TSVGDocument_CodeClass(in_doc);
	err = SVGDocument_ConvertCodeToRect(&(in_item->uViewbox.fCurrent), ccls, &rect);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	TSVGDisplay_ItemViewport(&(self->fDisplay), in_ditem, &viewport);
	viewport.fViewBox = rect;
	TSVGDisplay_SetItemViewport(&(self->fDisplay), in_ditem, &viewport);
	return SLIM_E_OK;
}


static slim_int 
TSVGImageMaker_ApplySE_RectInfo(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item, slim_pix in_ditem)
{
	TSVGDisplay *display;
	slim_pix child_pix;
	TViewportInfo viewport;
	slim_int err;

	display = &(self->fDisplay);
	switch (TSVGBox_ElementID(in_box)) {
	case SLIM_TKID_SVGEL_svg:
		TSVGDisplay_ItemViewport(&(self->fDisplay), in_ditem, &viewport);
		viewport.fPort = in_item->uRectInfo.fCurrent;
		TSVGDisplay_SetItemViewport(&(self->fDisplay), in_ditem, &viewport);
		break;
	case SLIM_TKID_SVGEL_image:
		switch (TSVGBox_ImageType(in_box)) {
		case SLIM_SVG_BOX_IMAGE_TYPE_PIXELMAP:
			child_pix = TSVGDisplay_FirstChildItem(display, in_ditem);
			err = TSVGDocument_ReadCurrentViewportInfo(in_doc, in_box, &viewport, slim_nil);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				return err;
			}
			TFXPQuantity_Copy(&viewport.fPort.fX,&in_item->uRectInfo.fCurrent.fX);
			TFXPQuantity_Copy(&viewport.fPort.fY,&in_item->uRectInfo.fCurrent.fY);
			SVGImageMaker_Image_SetViweportAndPixelMapSize(in_box->uImage.fReference.uImage->fWWWImage, &viewport, &(in_item->uRectInfo.fCurrent));
			TSVGDisplay_SetItemViewport(display, child_pix, &viewport);

			child_pix = TSVGDisplay_FirstChildItem(display, child_pix);
			if (child_pix) 
				TSVGDisplay_SetGraphicsImage(display, child_pix, slim_nil, &in_item->uRectInfo.fCurrent, &(viewport.fPort));
			break;
		case SLIM_SVG_BOX_IMAGE_TYPE_DOCUMENT:
			child_pix = TSVGDisplay_FirstViewportItem(display, in_ditem);
			if (child_pix) {
				TSVGDocument* doc;
				doc = TSVGBox_ImageDocument(in_box);
				/* ugh! this is per box */
				doc->fGivenRect = in_item->uRectInfo.fCurrent; 
				TSVGImageMaker_ApplyDocumentViewport(self, doc, child_pix);
			}
			break;
		case SLIM_SVG_BOX_IMAGE_TYPE_UNCERTAIN:
		case SLIM_SVG_BOX_IMAGE_TYPE_REQUESTING:
		case SLIM_SVG_BOX_IMAGE_TYPE_INVALID:
			/* do nothing */
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_E_INVAL;
		}
		break;
	case SLIM_TKID_SVGEL_use:
		{
			TViewportInfo viewport;
			slim_pix child;
			TRectInfo rect;

			TSVGDisplay_SetItemTranslateXY(&(self->fDisplay), in_ditem, &in_item->uRectInfo.fCurrent.fX, &in_item->uRectInfo.fCurrent.fY);

			/* resemble to TSVGImageMaker_Use_TranslateUp */
			rect = in_item->uRectInfo.fCurrent;
			child = TSVGDisplay_FirstChildItem(&self->fDisplay, in_ditem);
			if (slim_pix_nil == child)
				return SLIM_E_OK;
			if (SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT != TSVGDisplay_ItemType(&self->fDisplay, child))
				return SLIM_E_OK;

			TSVGDisplay_ItemViewport(&self->fDisplay, child, &viewport);
			
			if (!TFXPQuantity_IsNil(&rect.fWidth))
				viewport.fPort.fWidth = rect.fWidth;
			if (!TFXPQuantity_IsNil(&rect.fHeight))
				viewport.fPort.fHeight = rect.fHeight;

			TSVGDisplay_SetItemViewport(&self->fDisplay, child, &viewport);
		}
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

static slim_int 
TSVGImageMaker_ApplySE_Transform(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TFXPTransform *in_tm, slim_pix in_ditem)
{
	slim_bool ok;

	TSVGDisplay_SetItemTransform(&(self->fDisplay), in_ditem, in_tm);

	ok = TSVGDisplay_SetItemCoord(&(self->fDisplay), in_ditem, in_tm);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

static slim_int 
TSVGImageMaker_ApplySE_Rect(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TFXPCode *target;

	ccls  = TSVGDocument_CodeClass(in_doc);
	target = &(in_item->uRect.fCurrentCode);
	err = slim_svg_set_rect_path(&(in_item->uRect.fCurrent), ccls, target);

	return err;
}

static slim_int 
TSVGImageMaker_ApplySE_Line(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TFXPCode *target;

	ccls  = TSVGDocument_CodeClass(in_doc);
	target = &(in_item->uLine.fCurrentCode);
	err = slim_svg_set_line_path(&(in_item->uLine.fCurrent), ccls, target);

	return err;
}

static slim_int 
TSVGImageMaker_ApplySE_Circle(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TFXPCode *target;

	ccls  = TSVGDocument_CodeClass(in_doc);
	target = &(in_item->uCircle.fCurrentCode);
	err = slim_svg_set_circle_path(&(in_item->uCircle.fCurrent), ccls, target);

	return err;
}

static slim_int 
TSVGImageMaker_ApplySE_Ellipse(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TFXPCode *target;

	ccls  = TSVGDocument_CodeClass(in_doc);
	target = &(in_item->uEllipse.fCurrentCode);
	err = slim_svg_set_ellipse_path(&(in_item->uEllipse.fCurrent), ccls, target);

	return err;
}

static slim_int 
TSVGImageMaker_ApplySE_Star(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TFXPCode *target;

	ccls  = TSVGDocument_CodeClass(in_doc);
	target = &(in_item->uStar.fCurrentCode);
	err = slim_svg_set_star_path(&(in_item->uStar.fCurrent), ccls, target);

	return err;
}

static slim_int 
TSVGImageMaker_ApplySE_Path(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item)
{
	in_item->uShape.fCurrentCode = in_item->uPath.fCurrent;
	return SLIM_E_OK;
}

static slim_int 
TSVGImageMaker_ApplySE_Shape(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item, slim_pix in_ditem)
{
	TFXPCode *target;

	target = &(in_item->uShape.fCurrentCode);
	TSVGDisplay_SetGraphicsShape(&(self->fDisplay), in_ditem, target);

	return SLIM_E_OK;
}

static slim_int 
TSVGImageMaker_ApplySE_Text(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem* in_item, slim_pix in_ditem)
{
	TSVGDisplay_SetItemText(&(self->fDisplay), in_ditem, &(in_item->uText.fCurrent));
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplyString(TSVGImageMaker *self, TSVGDocument *in_doc, TSVGBox *in_box, slim_pix in_box_pix, TSideEffectItem *in_item, slim_pix in_ditem)
{
	slim_pix ditem;

	ditem = TSVGDisplay_FirstChildItem(&self->fDisplay, in_ditem);
	while (ditem) {
		if (SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == TSVGDisplay_ItemType(&self->fDisplay, ditem)) {
			TSVGDisplay_SetGraphicsText(&self->fDisplay, ditem, &in_item->uOfflen.fCurrent);
			return SLIM_E_OK;
		}
		ditem = TSVGDisplay_NextItem(&self->fDisplay, ditem);
	}
	return TSVGImageMaker_String_AppendTextGraphics(self, in_doc, in_ditem, in_item->uOfflen.fCurrent.off, in_item->uOfflen.fCurrent.len);
}

static slim_int 
TSVGImageMaker_ApplySE_Offlen_Box(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box, TSideEffectItem* in_item)
{
	slim_int err;

	SLIM_ASSERT(in_item->uOfflen.fNeedApply);
	in_item->uOfflen.fNeedApply = slim_false;

	switch (TSVGBox_ElementID(in_box)) {
	case SLIM_TKID_SVGEL_a:
		/* do nothing */
		err = SLIM_E_OK;
		break;
	case SLIM_TKID_SVGEL_use:
		err = TSVGImageMaker_RequestUse(self, in_doc, in_box_pix);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_TKID_SVGEL_image:
		err = TSVGImageMaker_RequestImage(self, in_doc, in_box, in_box_pix);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	case SLIM_TKID_SVGEL_text:
		/* this will apply in TSVGImageMaker_ApplySE_OfflenDItem */
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	return err;
}

static slim_int 
TSVGImageMaker_ApplySE_Offlen_DItem(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box, TSideEffectItem* in_item, slim_pix in_ditem)
{
	slim_int err;

	switch (TSVGBox_ElementID(in_box)) {
	case SLIM_TKID_SVGEL_a:
	case SLIM_TKID_SVGEL_use:
	case SLIM_TKID_SVGEL_image:
		/* already applied in TSVGImageMaker_ApplySE_Offlen */
		err = SLIM_E_OK;
		break;
	case SLIM_TKID_SVGEL_text:
		err = TSVGImageMaker_ApplyString(self, in_doc, in_box, in_box_pix, in_item, in_ditem);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	return err;
}


slim_int
TSVGImageMaker_ApplySideEffect(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix)
{
	slim_int err = SLIM_E_OK;
	slim_int local_err;
	TSideEffectClass* cls;
	TSVGBox* box;
	TSideEffect* se;
	TSVGApply apply;
	slim_pix mp_se_pix = slim_pix_nil, tm_se_pix = slim_pix_nil;
	slim_pix se_pix;
	TSideEffectItem* item;

	cls = TSVGDocument_SEClass(in_doc);
	box = TSVGDocument_LockBox(in_doc, in_box_pix);
	se  = TSVGBox_SideEffect(box);

	se_pix = TSideEffect_FirstItem(cls, se);
	while (se_pix) {
		item = TSideEffect_LockItem(cls, se, se_pix);

		switch (item->uBase.fType) {
		case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
			tm_se_pix = se_pix;
			break;
		case SLIM_SVG_SEITEM_TYPE_MOTION:
			mp_se_pix = se_pix;
			break;
		case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
			err = SLIM_E_OK;
			break;
		default:
			if (TSideEffectItem_IsUpdated(item, TSVGDocument_CodeClass(in_doc))) {
				err = TSideEffectItem_UpdateLast(item, TSVGDocument_CodeClass(in_doc));
				/* TODO: check err */

				switch (item->uBase.fType) { /* per-box update */
				case SLIM_SVG_SEITEM_TYPE_VALUE:
					err = TSVGImageMaker_ApplySE_Value_Box(self, in_doc, in_box_pix, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_RECT:
					err = TSVGImageMaker_ApplySE_Rect(self, in_doc, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_LINE:
					err = TSVGImageMaker_ApplySE_Line(self, in_doc, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_CIRCLE:
					err = TSVGImageMaker_ApplySE_Circle(self, in_doc, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
					err = TSVGImageMaker_ApplySE_Ellipse(self, in_doc, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_STAR:
					err = TSVGImageMaker_ApplySE_Star(self, in_doc, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_PATH:
					err = TSVGImageMaker_ApplySE_Path(self, in_doc, box, item);
					break;
				case SLIM_SVG_SEITEM_TYPE_OFFLEN:
					err = TSVGImageMaker_ApplySE_Offlen_Box(self, in_doc, in_box_pix, box, item);
				default:
					break;
				}

				TSVGImageMaker_StartApply(self, &apply, in_doc, in_box_pix, box);
				while (TSVGApply_Next(&apply)) { /* per-ditem update */
					switch (item->uBase.fType) {
					case SLIM_SVG_SEITEM_TYPE_VALUE:
						err = TSVGImageMaker_ApplySE_Value_Display(self, in_doc, in_box_pix, box, item, &apply);
						break;
					case SLIM_SVG_SEITEM_TYPE_RECTINFO:
						apply.fWritten |= SLIM_DISPLAYITEM_VALID_COORD; /* for <svg> */
						apply.fWritten |= SLIM_DISPLAYITEM_VALID_ATTRIBUTE; /* for <image> */ 
						err = TSVGImageMaker_ApplySE_RectInfo(self, in_doc, box, item, apply.fDisplayItem);
						break;
					case SLIM_SVG_SEITEM_TYPE_VIEWBOX:
						apply.fWritten |= SLIM_DISPLAYITEM_VALID_COORD;
						err = TSVGImageMaker_ApplySE_Viewbox(self, in_doc, box, item, apply.fDisplayItem);
						break;
					case SLIM_SVG_SEITEM_TYPE_RECT:
					case SLIM_SVG_SEITEM_TYPE_LINE:
					case SLIM_SVG_SEITEM_TYPE_CIRCLE:
					case SLIM_SVG_SEITEM_TYPE_ELLIPSE:
					case SLIM_SVG_SEITEM_TYPE_STAR:
					case SLIM_SVG_SEITEM_TYPE_PATH:
						apply.fWritten |= SLIM_DISPLAYITEM_VALID_ATTRIBUTE;
						err = TSVGImageMaker_ApplySE_Shape(self, in_doc, box, item, apply.fDisplayItem);
						break;
					case SLIM_SVG_SEITEM_TYPE_TEXT:
						apply.fWritten |= SLIM_DISPLAYITEM_VALID_ATTRIBUTE;
						err = TSVGImageMaker_ApplySE_Text(self, in_doc, box, item, apply.fDisplayItem);
						break;
					case SLIM_SVG_SEITEM_TYPE_OFFLEN:
						err = TSVGImageMaker_ApplySE_Offlen_DItem(self, in_doc, in_box_pix, box, item, apply.fDisplayItem);
						break;
					case SLIM_SVG_SEITEM_TYPE_TRANSFORM:
					case SLIM_SVG_SEITEM_TYPE_MOTION:
						SLIM_ASSERT(slim_false);
						break;
					case SLIM_SVG_SEITEM_TYPE_UNKNOWN:
						SLIM_ASSERT(slim_false);
						break;
					default:
						SLIM_ASSERT(slim_false);
						break;
					}
					if (SLIM_E_OK != err) {
						/* TODO: handle error */
						break;
					}
					TSVGApply_Flush(&apply);
				}
				local_err = TSVGImageMaker_EndApply(self, &apply);
				if (SLIM_E_OK != local_err) {
					SLIM_SVG_TRACE();
					err = local_err;
				}
			}
			break;
		}
		TSideEffect_UnlockItem(cls, se, se_pix);
		if (SLIM_E_OK != err) {
			break;
		}
		se_pix = TSideEffect_NextItem(cls, se, se_pix);
	} /* while (se_pix) */

	/* animateTransfom and animateMotion */
	if (slim_pix_nil != mp_se_pix || slim_pix_nil != tm_se_pix) {
		TFXPTransform tm, tmt, tmm;

		if (slim_pix_nil != mp_se_pix && slim_pix_nil != tm_se_pix) {
			item = TSideEffect_LocateItem(cls, se, tm_se_pix);
			tmt = item->uTransform.fAccumlatedTransform;
			TSideEffect_UnlocateItem(cls, se, tm_se_pix);
			item = TSideEffect_LocateItem(cls, se, mp_se_pix);
			TFXPTransform_SetAccumulate(&tmm, &item->uMotion.fTransform, &item->uMotion.fCurrent);
			TSideEffect_UnlocateItem(cls, se, mp_se_pix);
			TFXPTransform_SetAccumulate(&tm, &tmm, &tmt);
		} else if (slim_pix_nil != tm_se_pix) {
			item = TSideEffect_LocateItem(cls, se, tm_se_pix);
			tm = item->uTransform.fCurrent;
			TSideEffect_UnlocateItem(cls, se, tm_se_pix);
		} else {
			item = TSideEffect_LocateItem(cls, se, mp_se_pix);
			TFXPTransform_SetAccumulate(&tm, &item->uMotion.fTransform, &item->uMotion.fCurrent);
			TSideEffect_UnlocateItem(cls, se, mp_se_pix);
		}

		TSVGImageMaker_StartApply(self, &apply, in_doc, in_box_pix, box);
		apply.fWritten |= SLIM_DISPLAYITEM_VALID_COORD;
		while (TSVGApply_Next(&apply)) {
			err = TSVGImageMaker_ApplySE_Transform(self, in_doc, box, &tm, apply.fDisplayItem);
			TSVGApply_Flush(&apply);
		}
		local_err = TSVGImageMaker_EndApply(self, &apply);
		if (SLIM_E_OK != local_err) {
			SLIM_SVG_TRACE();
			err = local_err;
		}
	}

	TSVGDocument_UnlockBox(in_doc, in_box_pix);

	return err;
}


slim_int
TSVGImageMaker_UpdateTargetList(TSVGImageMaker* self, TSVGDocument* in_doc, TLinearArray* in_list)
{
	slim_int  err;
	slim_pix* list;
	slim_int  len, i;

	err    = SLIM_E_OK;

	/*
	 * update modified boxes
	 */
	len  = TLinearArray_Length(in_list);
	list = TLinearArray_LockBuffer(in_list);
	for (i=0; i<len; ++i) {
		err = TSVGImageMaker_ApplySideEffect(self, in_doc, list[i]);
		if (SLIM_E_OK != err) {
			/* TODO: handle error */
		}
	}
	TLinearArray_UnlockBuffer(in_list);

	return SLIM_E_OK;
}

static slim_int
SVGImageMaker_HandleTimingEvent(TSVGDocument* in_doc)
{
	slim_int err;
	TSMILTimingManager* timing;
	TSideEffectClass* secls;
	slim_pix entry, item_pix;
	TSMILTimingItem* timing_item;
	slim_pix anim_pix;
	TAnimateItem* anim_item;
	slim_pix box_pix;
	TSVGScript* script;
	slim_int flag;
	TSVGUIEvent nilevt;

	SLIM_ASSERT(in_doc->fScript);
	timing  = TSVGDocument_Timing(in_doc);
	secls = TSVGDocument_SEClass(in_doc);
	entry = TSMILTimingManager_FirstActiveEntry(timing);
	script = SVGScript_Entity(in_doc->fScript);
	TSVGUIEvent_SetNil(&nilevt);

	while (entry) {
		item_pix = TSMILTimingManager_PeekActiveItemPix(timing, entry);
		timing_item  = TSMILTimingManager_LockItem(timing, item_pix);
		flag = timing_item->fTransFlag;
		anim_pix  = (slim_pix)TSMILTimingItem_UserData(timing_item);
		TSMILTimingManager_UnlockItem(timing, item_pix);
		if (anim_pix) {
			anim_item = SideEffect_LocateItem(secls, anim_pix);
			box_pix = anim_item->fAnimateBox;
			SideEffect_UnlocateItem(secls, anim_pix);
			SLIM_ASSERT(slim_pix_nil != box_pix);
			if (flag & SLIM_SMIL_TIMING_FLAG_TRANS_ACTIVATED) {
				err = TSVGScript_PostDOMEvent(script, box_pix, SLIM_SVG_DOMEVENT_BEGINEVENT, &nilevt);
				if (err == SLIM_E_NOMEM) {
					SLIM_SVG_TRACE();
					return SLIM_E_NOMEM;
				}
			}
			if (flag & SLIM_SMIL_TIMING_FLAG_TRANS_DEACTIVATED) {
				err = TSVGScript_PostDOMEvent(script, box_pix, SLIM_SVG_DOMEVENT_ENDEVENT, &nilevt);
				if (err == SLIM_E_NOMEM) {
					SLIM_SVG_TRACE();
					return SLIM_E_NOMEM;
				}
			}
			if (flag & SLIM_SMIL_TIMING_FLAG_TRANS_REPEATED) {
				err = TSVGScript_PostDOMEvent(script, box_pix, SLIM_SVG_DOMEVENT_REPEAT, &nilevt);
				if (err == SLIM_E_NOMEM) {
					SLIM_SVG_TRACE();
					return SLIM_E_NOMEM;
				}
			}
		}
		entry = TSMILTimingManager_NextActiveEntry(timing, entry);
	}

	return SLIM_E_OK;
}

slim_int
TSVGImageMaker_Animate(TSVGImageMaker* self, TStayCookie* in_stay, TSVGDocument* in_doc, slim_int* out_sleep)
{
	slim_bool ok;
	slim_int  err;
	slim_int  curr_doc_time;
	TSideEffectUpdate update;

	*out_sleep = SLIM_INT_MAX;
	curr_doc_time = TSVGImageMaker_GetCurrentDocTime(self, in_doc);

	ok = TSideEffectUpdate_Initialize(&update, in_doc);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	err = TSideEffectUpdate_UpdateTiming(&update, curr_doc_time);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	err = TSideEffectUpdate_UpdateItemList(&update);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	err = TSVGImageMaker_UpdateTargetList(self, in_doc, &(update.fBoxList));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	if (in_doc->fScript) {
		err = SVGImageMaker_HandleTimingEvent(in_doc);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto finish;
		}
	}

 finish:
	if (SLIM_E_OK == err) {
		*out_sleep = update.fSleep;
	} else {
		SLIM_SVG_TRACE();
	}

	TSideEffectUpdate_Finalize(&update);

	if (SLIM_E_INVAL == err) {
		err = TSVGImageMaker_PostContentError(self, in_doc);
	}

	return err;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
