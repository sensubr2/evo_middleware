/*
	slim_svg_side_effect_switchs.inl
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/*
 * DO NOT EDIT! This file is generated automatically.
 * see make_setquantity.rb for more detail.
 */
void
TSideEffect_ItemSetQuantity(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, slim_int in_elm_id, slim_int in_attr_id, TFXPQuantity *in_qval)
{
	TSideEffectItem *sitem;

	sitem = TSideEffect_LockItem(in_cls, self, in_ipix);
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_stroke_dashoffset:
	case SLIM_TKID_SVGAT_stroke_miterlimit:
	case SLIM_TKID_SVGAT_stroke_width:
	case SLIM_TKID_SVGAT_font_size:
		sitem->uValue.fCurrent.uQuantity = *in_qval;
		sitem->uValue.fUpdateCount++;
		TSideEffect_UnlockItem(in_cls, self, in_ipix);
		return;
	}

	switch (in_elm_id) {
	case SLIM_TKID_SVGEL_rect:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_width:
			sitem->uRect.fCurrent.fWidth = *in_qval;
			break;
		case SLIM_TKID_SVGAT_height:
			sitem->uRect.fCurrent.fHeight = *in_qval;
			break;
		case SLIM_TKID_SVGAT_x:
			sitem->uRect.fCurrent.fX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_y:
			sitem->uRect.fCurrent.fY = *in_qval;
			break;
		case SLIM_TKID_SVGAT_rx:
			sitem->uRect.fCurrent.fRX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_ry:
			sitem->uRect.fCurrent.fRY = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_line:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x1:
			sitem->uLine.fCurrent.fBeginX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_y1:
			sitem->uLine.fCurrent.fBeginY = *in_qval;
			break;
		case SLIM_TKID_SVGAT_x2:
			sitem->uLine.fCurrent.fEndX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_y2:
			sitem->uLine.fCurrent.fEndY = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_circle:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_cx:
			sitem->uCircle.fCurrent.fCX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_cy:
			sitem->uCircle.fCurrent.fCY = *in_qval;
			break;
		case SLIM_TKID_SVGAT_r:
			sitem->uCircle.fCurrent.fRadius = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_ellipse:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_cx:
			sitem->uEllipse.fCurrent.fCX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_cy:
			sitem->uEllipse.fCurrent.fCY = *in_qval;
			break;
		case SLIM_TKID_SVGAT_rx:
			sitem->uEllipse.fCurrent.fRX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_ry:
			sitem->uEllipse.fCurrent.fRY = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_star:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_cx:
			sitem->uStar.fCurrent.fCX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_cy:
			sitem->uStar.fCurrent.fCY = *in_qval;
			break;
		case SLIM_TKID_SVGAT_or:
			sitem->uStar.fCurrent.fOutRadius = *in_qval;
			break;
		case SLIM_TKID_SVGAT_ir:
			sitem->uStar.fCurrent.fInRadius = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_image:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x:
			sitem->uRectInfo.fCurrent.fX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_y:
			sitem->uRectInfo.fCurrent.fY = *in_qval;
			break;
		case SLIM_TKID_SVGAT_width:
			sitem->uRectInfo.fCurrent.fWidth = *in_qval;
			break;
		case SLIM_TKID_SVGAT_height:
			sitem->uRectInfo.fCurrent.fHeight = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_use:
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_x:
			sitem->uUse.fCurrent.fX = *in_qval;
			break;
		case SLIM_TKID_SVGAT_y:
			sitem->uUse.fCurrent.fY = *in_qval;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_SVGEL_svg:
		TFXPQuantity_SetNil(&(sitem->uSvg.fCurrent.fX)); /* we don't use a member fX of TRectInfo for svg element */
		TFXPQuantity_SetNil(&(sitem->uSvg.fCurrent.fY)); /* we don't use a member fY of TRectInfo for svg element */
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_width:
			sitem->uSvg.fCurrent.fWidth = *in_qval;
			break;
		case SLIM_TKID_SVGAT_height:
			sitem->uSvg.fCurrent.fHeight = *in_qval;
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
	TSideEffect_UnlockItem(in_cls, self, in_ipix);
}
