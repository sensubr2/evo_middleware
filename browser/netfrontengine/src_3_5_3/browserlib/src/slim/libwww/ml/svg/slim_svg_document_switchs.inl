/*
	slim_svg_document_switchs.inl
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/*
 * DO NOT EDIT! This file is generated automatically.
 * see make_switch.rb for more detail.
 */


slim_int
TSVGDocument_SideEffectValue(TSVGDocument *self, TSVGBox* in_box, slim_int in_attr_id, TSVGValue *out_val)
{
	TSideEffectClass *secls;
	TSideEffect *se;
	TSideEffectItem *sitem;
	slim_pix seipix;
	slim_int iret, type;
	secls = TSVGDocument_SEClass(self);
	se = &in_box->uElement.fSideEffect;
	type = SideEffect_ItemType(TSVGBox_ElementID(in_box), in_attr_id);
	seipix = TSideEffect_LookUpSEItem(secls, se, type, in_attr_id);
	if(slim_pix_nil == seipix){
		return SLIM_E_NOTFOUND;
	}
	sitem = TSideEffect_LockItem(secls, se, seipix);
	if(type == SLIM_SVG_SEITEM_TYPE_VALUE){
		*out_val = sitem->uValue.fCurrent;
		TSideEffect_UnlockItem(secls, se, seipix);
		return SLIM_E_OK;
	}
	iret = SLIM_E_NOTFOUND;
	switch(TSVGBox_ElementID(in_box)){
	case SLIM_TKID_SVGEL_rect:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_width:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRect.fCurrent.fWidth;
			break;
		case SLIM_TKID_SVGAT_height:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRect.fCurrent.fHeight;
			break;
		case SLIM_TKID_SVGAT_x:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRect.fCurrent.fX;
			break;
		case SLIM_TKID_SVGAT_y:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRect.fCurrent.fY;
			break;
		case SLIM_TKID_SVGAT_rx:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRect.fCurrent.fRX;
			break;
		case SLIM_TKID_SVGAT_ry:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRect.fCurrent.fRY;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_line:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_x1:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uLine.fCurrent.fBeginX;
			break;
		case SLIM_TKID_SVGAT_y1:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uLine.fCurrent.fBeginY;
			break;
		case SLIM_TKID_SVGAT_x2:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uLine.fCurrent.fEndX;
			break;
		case SLIM_TKID_SVGAT_y2:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uLine.fCurrent.fEndY;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_circle:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_cx:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uCircle.fCurrent.fCX;
			break;
		case SLIM_TKID_SVGAT_cy:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uCircle.fCurrent.fCY;
			break;
		case SLIM_TKID_SVGAT_r:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uCircle.fCurrent.fRadius;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_ellipse:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_cx:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uEllipse.fCurrent.fCX;
			break;
		case SLIM_TKID_SVGAT_cy:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uEllipse.fCurrent.fCY;
			break;
		case SLIM_TKID_SVGAT_rx:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uEllipse.fCurrent.fRX;
			break;
		case SLIM_TKID_SVGAT_ry:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uEllipse.fCurrent.fRY;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_star:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_cx:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uStar.fCurrent.fCX;
			break;
		case SLIM_TKID_SVGAT_cy:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uStar.fCurrent.fCY;
			break;
		case SLIM_TKID_SVGAT_or:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uStar.fCurrent.fOutRadius;
			break;
		case SLIM_TKID_SVGAT_ir:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uStar.fCurrent.fInRadius;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_image:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_x:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRectInfo.fCurrent.fX;
			break;
		case SLIM_TKID_SVGAT_y:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRectInfo.fCurrent.fY;
			break;
		case SLIM_TKID_SVGAT_width:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRectInfo.fCurrent.fWidth;
			break;
		case SLIM_TKID_SVGAT_height:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uRectInfo.fCurrent.fHeight;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_use:
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_x:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uUse.fCurrent.fX;
			break;
		case SLIM_TKID_SVGAT_y:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uUse.fCurrent.fY;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_svg:
		SLIM_ASSERT(TFXPQuantity_IsNil(&(sitem->uSvg.fCurrent.fX))); /* we don't use a member fX of TRectInfo for svg element */
		SLIM_ASSERT(TFXPQuantity_IsNil(&(sitem->uSvg.fCurrent.fY))); /* we don't use a member fY of TRectInfo for svg element */
		switch(in_attr_id){
		case SLIM_TKID_SVGAT_width:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uSvg.fCurrent.fWidth;
			break;
		case SLIM_TKID_SVGAT_height:
			iret = SLIM_E_OK;
			out_val->uQuantity = sitem->uSvg.fCurrent.fHeight;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TSideEffect_UnlockItem(secls, se, seipix);
	return iret;
}

slim_int
TSVGDocument_ReadOriginalRectInfo(TSVGDocument* self, TSVGBox* in_box, TRectInfo* out_val , TSVGIgnoreCount* inout_ign)
{
	return TSVGDocument_GetAttrs_RectInfo(self, in_box, out_val, inout_ign);
}
slim_int
TSVGDocument_ReadCurrentRectInfo(TSVGDocument* self, TSVGBox* in_box, TRectInfo* out_val , TSVGIgnoreCount* inout_ign)
{
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItemByType(self, in_box, SLIM_SVG_SEITEM_TYPE_RECTINFO);

	if (item_pix) {
		secls = TSVGDocument_SEClass(self);
		se = &(in_box->uElement.fSideEffect);

		item = TSideEffect_LocateItem(secls, se, item_pix);
		*out_val = item->uRectInfo.fCurrent;
		TSideEffect_UnlocateItem(secls, se, item_pix);

		return SLIM_E_OK;
	}

	return TSVGDocument_ReadOriginalRectInfo(self, in_box, out_val, inout_ign);
}

slim_int
TSVGDocument_BoxOriginalRectInfo(TSVGDocument* self, slim_pix in_bpix, TRectInfo* out_val , TSVGIgnoreCount* inout_ign)
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadOriginalRectInfo(self, box, out_val , inout_ign);
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}

slim_int
TSVGDocument_BoxCurrentRectInfo(TSVGDocument* self, slim_pix in_bpix, TRectInfo* out_val , TSVGIgnoreCount* inout_ign)
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadCurrentRectInfo(self, box, out_val , inout_ign);
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}
slim_int
TSVGDocument_ReadOriginalPath(TSVGDocument* self, TSVGBox* in_box, TFXPCode* out_val )
{
	return TSVGDocument_GetAttrs_Path(self, in_box, out_val);
}
slim_int
TSVGDocument_ReadCurrentPath(TSVGDocument* self, TSVGBox* in_box, TFXPCode* out_val )
{
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItemByType(self, in_box, SLIM_SVG_SEITEM_TYPE_SHAPE);

	if (item_pix) {
		secls = TSVGDocument_SEClass(self);
		se = &(in_box->uElement.fSideEffect);

		item = TSideEffect_LocateItem(secls, se, item_pix);
		*out_val = item->uShape.fCurrentCode;
		TSideEffect_UnlocateItem(secls, se, item_pix);

		return SLIM_E_OK;
	}

	return TSVGDocument_ReadOriginalPath(self, in_box, out_val);
}

slim_int
TSVGDocument_BoxOriginalPath(TSVGDocument* self, slim_pix in_bpix, TFXPCode* out_val )
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadOriginalPath(self, box, out_val );
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}

slim_int
TSVGDocument_BoxCurrentPath(TSVGDocument* self, slim_pix in_bpix, TFXPCode* out_val )
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadCurrentPath(self, box, out_val );
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}
slim_int
TSVGDocument_ReadOriginalHRef(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val )
{
	return TSVGDocument_GetAttrs_HRef(self, in_box, out_val);
}
slim_int
TSVGDocument_ReadCurrentHRef(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val )
{
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItem(self, in_box, SLIM_TKID_SVGAT_href);
	if (!item_pix) {
		item_pix = TSVGDocument_LookUpSEItem(self, in_box, SLIM_TKID_SVGAT_xlink_href);
	}

	if (item_pix) {
		secls = TSVGDocument_SEClass(self);
		se = &(in_box->uElement.fSideEffect);

		item = TSideEffect_LocateItem(secls, se, item_pix);
		*out_val = item->uOfflen.fCurrent;
		TSideEffect_UnlocateItem(secls, se, item_pix);

		return SLIM_E_OK;
	}

	return TSVGDocument_ReadOriginalHRef(self, in_box, out_val);
}

slim_int
TSVGDocument_BoxOriginalHRef(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val )
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadOriginalHRef(self, box, out_val );
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}

slim_int
TSVGDocument_BoxCurrentHRef(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val )
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadCurrentHRef(self, box, out_val );
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}
slim_int
TSVGDocument_ReadOriginalTarget(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val )
{
	return TSVGDocument_GetAttrs_Target(self, in_box, out_val);
}
slim_int
TSVGDocument_ReadCurrentTarget(TSVGDocument* self, TSVGBox* in_box, slim_offlen* out_val )
{
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItem(self, in_box, SLIM_TKID_SVGAT_target);

	if (item_pix) {
		secls = TSVGDocument_SEClass(self);
		se = &(in_box->uElement.fSideEffect);

		item = TSideEffect_LocateItem(secls, se, item_pix);
		*out_val = item->uOfflen.fCurrent;
		TSideEffect_UnlocateItem(secls, se, item_pix);

		return SLIM_E_OK;
	}

	return TSVGDocument_ReadOriginalTarget(self, in_box, out_val);
}

slim_int
TSVGDocument_BoxOriginalTarget(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val )
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadOriginalTarget(self, box, out_val );
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}

slim_int
TSVGDocument_BoxCurrentTarget(TSVGDocument* self, slim_pix in_bpix, slim_offlen* out_val )
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadCurrentTarget(self, box, out_val );
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}
slim_int
TSVGDocument_ReadOriginalTextPosition(TSVGDocument* self, TSVGBox* in_box, TTextPosition* out_val , TSVGIgnoreCount* inout_ign)
{
	return TSVGDocument_GetAttrs_TextPosition(self, in_box, out_val, inout_ign);
}
slim_int
TSVGDocument_ReadCurrentTextPosition(TSVGDocument* self, TSVGBox* in_box, TTextPosition* out_val , TSVGIgnoreCount* inout_ign)
{
	slim_pix item_pix;
	TSideEffectItem* item;
	TSideEffect* se;
	TSideEffectClass* secls;

	item_pix = TSVGDocument_LookUpSEItemByType(self, in_box, SLIM_SVG_SEITEM_TYPE_TEXT);

	if (item_pix) {
		secls = TSVGDocument_SEClass(self);
		se = &(in_box->uElement.fSideEffect);

		item = TSideEffect_LocateItem(secls, se, item_pix);
		*out_val = item->uText.fCurrent;
		TSideEffect_UnlocateItem(secls, se, item_pix);

		return SLIM_E_OK;
	}

	return TSVGDocument_ReadOriginalTextPosition(self, in_box, out_val, inout_ign);
}

slim_int
TSVGDocument_BoxOriginalTextPosition(TSVGDocument* self, slim_pix in_bpix, TTextPosition* out_val , TSVGIgnoreCount* inout_ign)
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadOriginalTextPosition(self, box, out_val , inout_ign);
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}

slim_int
TSVGDocument_BoxCurrentTextPosition(TSVGDocument* self, slim_pix in_bpix, TTextPosition* out_val , TSVGIgnoreCount* inout_ign)
{
	TSVGBox* box;
	slim_int err;
	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGDocument_ReadCurrentTextPosition(self, box, out_val , inout_ign);
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}
#if 0 /* decl template */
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
#endif
