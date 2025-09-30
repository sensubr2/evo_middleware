/*
	slim_svg_display.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgdisp.h>
#include <slim/private/www/ml/svg/svgat.h>

#ifdef  SLIM_CONFIG_USE_SVG

/*
 * 
 * TDisplayTree operation
 *
 */
#ifdef SLIM_CONFIG_DEBUG

static void
TDisplayTree_DebugStatus_Clear(TDisplayTree_Status* self)
{
	slim_memset(self, 0, sizeof(TDisplayTree_Status));
}

static void
TDisplayTree_DebugCountItem(TDisplayTree* self, slim_pix in_item, slim_int in_cnt)
{
	TDisplayItem* item;

	item = TDisplayTree_LocateItem(self, in_item);
	switch (item->uBase.fType->fID) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
		self->fDebugStatus.fNumScopes += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
		self->fDebugStatus.fNumGroups += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
		self->fDebugStatus.fNumImages += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
		self->fDebugStatus.fNumTranslate += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
		self->fDebugStatus.fNumViewports += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
		self->fDebugStatus.fNumGraphics += in_cnt;
		break;
	default:
		break;
	}
	TDisplayTree_UnlocateItem(self, in_item);
}

static void
TDisplayTree_DebugCountGraphics(TDisplayTree* self, slim_pix in_item, slim_int in_cnt)
{
	TDisplayGraphics* g;

	g = TDisplayTree_LocateGraphics(self, in_item);
	switch (g->uBase.fType->fID) {
	case SLIM_SVG_DISPLAY_GR_TYPE_SHAPE:
		self->fDebugStatus.fNumShapes += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_GR_TYPE_IMAGE:
		self->fDebugStatus.fNumRasterImages += in_cnt;
		break;
	case SLIM_SVG_DISPLAY_GR_TYPE_TEXT:
		self->fDebugStatus.fNumTexts += in_cnt;
		break;
	default:
		break;
	}
	TDisplayTree_UnlocateGraphics(self, in_item);
}

static void
TDisplayTree_DebugInspect(TDisplayTree* self, slim_int in_type, void* in_p0, void* in_p1)
{
	switch (in_type) {
	case SLIM_SVG_DISPLAYTREE_INSPECT_INIT:
		TDisplayTree_DebugStatus_Clear(&(self->fDebugStatus));
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_TIDY:
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_NEW:
		TDisplayTree_DebugCountItem(self, (slim_pix)in_p0,  1);
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_REMOVE:
		TDisplayTree_DebugCountItem(self, (slim_pix)in_p0, -1);
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_GRAPH_NEW:
		TDisplayTree_DebugCountGraphics(self, (slim_pix)in_p0,  1);
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_GRAPH_REMOVE:
		TDisplayTree_DebugCountGraphics(self, (slim_pix)in_p0, -1);
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_STYLEITEM_NEW:
	{
		switch ((slim_int)in_p0) {
		case SLIM_DISPLAYSTYLE_TYPE_PAINT:
			self->fDebugStatus.fNumPaintStyles++;
			break;
		case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
			self->fDebugStatus.fNumShapeStyles++;
			break;
		case SLIM_DISPLAYSTYLE_TYPE_FONT:
			self->fDebugStatus.fNumFontStyles++;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	}
	case SLIM_SVG_DISPLAYTREE_INSPECT_STYLEITEM_REMOVE:
	{
		switch ((slim_int)in_p0) {
		case SLIM_DISPLAYSTYLE_TYPE_PAINT:
			self->fDebugStatus.fNumPaintStyles--;
			break;
		case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
			self->fDebugStatus.fNumShapeStyles--;
			break;
		case SLIM_DISPLAYSTYLE_TYPE_FONT:
			self->fDebugStatus.fNumFontStyles--;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	}
	case SLIM_SVG_DISPLAYTREE_INSPECT_COORD_NEW:
		self->fDebugStatus.fNumCoords++;
		break;
	case SLIM_SVG_DISPLAYTREE_INSPECT_COORD_REMOVE:
		self->fDebugStatus.fNumCoords--;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

#else
#define TDisplayTree_DebugInspect(self, type, p0, p1)
#endif



void
TDisplayCoord_UpdateTransform(TDisplayCoord* self, TFXPTransform* in_parent)
{
	TFXPTransform_SetAccumulate(&(self->fView), in_parent, &(self->fLocal));
}


static slim_int
DisplayStyle_ItemSize(slim_int in_type)
{
	switch (in_type) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		return sizeof(TDisplayStyleItem_Paint);
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		return sizeof(TDisplayStyleItem_Shape);
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		return sizeof(TDisplayStyleItem_Font);
	default:
		SLIM_ASSERT(slim_false);
		return 0;
	}
}

slim_int
DisplayStyle_ItemType(slim_int in_attr_id, slim_int* out_type, slim_word* out_prop)
{
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_color:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_COLOR;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_color_rendering:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_display:
		*out_prop = SLIM_DISPLAYSTYLE_NONINHERIT_DISPLAY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_NONINHERIT;
		break;
	case SLIM_TKID_SVGAT_fill:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_FILL;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_fill_opacity:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_FILL_OPACITY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_fill_rule:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_FILL_RULE;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_stroke:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_STROKE;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_stroke_opacity:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_STROKE_OPACITY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_visibility:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_VISIBILITY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;
	case SLIM_TKID_SVGAT_opacity:
		*out_prop = SLIM_DISPLAYSTYLE_PAINT_OPACITY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_PAINT;
		break;

	case SLIM_TKID_SVGAT_stroke_dasharray:
		*out_prop = SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHARRAY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_SHAPE;
		break;
	case SLIM_TKID_SVGAT_stroke_dashoffset:
		*out_prop = SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHOFFSET;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_SHAPE;
		break;
	case SLIM_TKID_SVGAT_stroke_linecap:
		*out_prop = SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_SHAPE;
		break;
	case SLIM_TKID_SVGAT_stroke_linejoin:
		*out_prop = SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_SHAPE;
		break;
	case SLIM_TKID_SVGAT_stroke_miterlimit:
		*out_prop = SLIM_DISPLAYSTYLE_SHAPE_STROKE_MITERLIMIT;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_SHAPE;
		break;
	case SLIM_TKID_SVGAT_stroke_width:
		*out_prop = SLIM_DISPLAYSTYLE_SHAPE_STROKE_WIDTH;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_SHAPE;
		break;

	case SLIM_TKID_SVGAT_text_anchor:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_family:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_FAMILY;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_size:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_SIZE;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_size_adjust:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_SIZE_ADJUST;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_stretch:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_STRETCH;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_style:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_STYLE;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_variant:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_VARIANT;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	case SLIM_TKID_SVGAT_font_weight:
		*out_prop = SLIM_DISPLAYSTYLE_FONT_FONT_WEIGHT;
		*out_type = SLIM_DISPLAYSTYLE_TYPE_FONT;
		break;
	default:
		SLIM_SVG_TRACE();
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
DisplayStyle_ItemMatchProp(slim_int in_item, slim_int in_prop)
{
	switch (in_item) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		switch (in_prop) {
		case SLIM_DISPLAYSTYLE_PAINT_FILL:
		case SLIM_DISPLAYSTYLE_PAINT_STROKE:
		case SLIM_DISPLAYSTYLE_PAINT_COLOR:
		case SLIM_DISPLAYSTYLE_PAINT_FILL_OPACITY:
		case SLIM_DISPLAYSTYLE_PAINT_STROKE_OPACITY:
		case SLIM_DISPLAYSTYLE_PAINT_FILL_RULE:
		case SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING:
		case SLIM_DISPLAYSTYLE_PAINT_VISIBILITY:
		case SLIM_DISPLAYSTYLE_PAINT_OPACITY:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		switch (in_prop) {
		case SLIM_DISPLAYSTYLE_SHAPE_STROKE_WIDTH:
		case SLIM_DISPLAYSTYLE_SHAPE_STROKE_MITERLIMIT:
		case SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHOFFSET:
		case SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHARRAY:
		case SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP:
		case SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		switch (in_prop) {
		case SLIM_DISPLAYSTYLE_FONT_FONT_FAMILY:
		case SLIM_DISPLAYSTYLE_FONT_FONT_SIZE:
		case SLIM_DISPLAYSTYLE_FONT_FONT_SIZE_ADJUST:
		case SLIM_DISPLAYSTYLE_FONT_FONT_STRETCH:
		case SLIM_DISPLAYSTYLE_FONT_FONT_STYLE:
		case SLIM_DISPLAYSTYLE_FONT_FONT_VARIANT:
		case SLIM_DISPLAYSTYLE_FONT_FONT_WEIGHT:
		case SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR:
			return slim_true;
		default:
			return slim_false;
		}
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}
#endif



static void
DisplayStyle_ReadDefaultItem(slim_word in_type, TDisplayStyleItem* out_dst)
{

	out_dst->uBase.fOwnProp = 0;

	switch (in_type) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		TPaintInfo_SetColor(&(out_dst->uPaint.fFill), SLIM_COLOR_BLACK);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_FILL;
		TPaintInfo_SetNone(&(out_dst->uPaint.fStroke));
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_STROKE;
		out_dst->uPaint.fColor = SLIM_COLOR_BLACK; 
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_COLOR;
		SLIM_FXP_SET_INT(out_dst->uPaint.fFillOpacity, 1);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_FILL_OPACITY;
		SLIM_FXP_SET_INT(out_dst->uPaint.fStrokeOpacity, 1);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_STROKE_OPACITY;
		out_dst->uPaint.fFillRule       = SLIM_SVG_FILLRULE_NONZERO;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_FILL_RULE;
		out_dst->uPaint.fColorRendering = SLIM_SVG_COLOR_RENDERING_QUALITY;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING;
		out_dst->uPaint.fVisibility     = SLIM_SVG_VISIBILITY_VISIBLE;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_VISIBILITY;
		SLIM_FXP_SET_INT(out_dst->uPaint.fOpacity, 1);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_PAINT_OPACITY;
		break;
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		TFXPQuantity_SetFrac(&(out_dst->uShape.fStrokeWidth), 1, 1, SLIM_FXP_Q_UNIT_NONE);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_SHAPE_STROKE_WIDTH;
		SLIM_FXP_SET_INT(out_dst->uShape.fStrokeMiterLimit, 4);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_SHAPE_STROKE_MITERLIMIT;
		TFXPQuantity_SetFrac(&(out_dst->uShape.fStrokeDashoffset), 0, 1, SLIM_FXP_Q_UNIT_NONE);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHOFFSET;
		TFXPCode_SetEmpty(&(out_dst->uShape.fStrokeDasharray));
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHARRAY;
		out_dst->uShape.fStrokeLinecap  = SLIM_SVG_STROKE_CAP_BUTT;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP;
		out_dst->uShape.fStrokeLinejoin = SLIM_SVG_STROKE_JOIN_MITER;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN;
	    break;
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		out_dst->uFont.fFontFamily = slim_pix_nil;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_FAMILY;
		SLIM_FXP_SET_INT(out_dst->uFont.fFontSize, SLIM_SVG_FONT_SIZE_DEFAULT);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_SIZE;
		SLIM_FXP_SET_INT(out_dst->uFont.fFontSizeAdjust, 0);
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_SIZE_ADJUST;
		out_dst->uFont.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_STRETCH;
		out_dst->uFont.fFontStyle = SLIM_FONT_STYLE_NORMAL;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_STYLE;
		out_dst->uFont.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_VARIANT;
		out_dst->uFont.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_FONT_WEIGHT;
		out_dst->uFont.fTextAnchor = SLIM_SVG_TEXT_ANCHOR_START;
		out_dst->uBase.fOwnProp |= SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_pix
TDisplayStyle_Item(TDisplayStyle* self, slim_word in_type)
{
	switch (in_type) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		return self->fPaint;
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		return self->fShape;
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		return self->fFont;
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}
}


static slim_pix
TDisplayStyle_NewItem(TDisplayStyle* self, TDisplayTree* in_tree, slim_word in_type)
{
	slim_pix pix;

	/* overwrite own item is not allowed */
	SLIM_ASSERT(0 == (self->fOwnItem & in_type));
	TDisplayTree_DebugInspect(in_tree, SLIM_SVG_DISPLAYTREE_INSPECT_STYLEITEM_NEW, (void*)in_type, self);

	pix = TDisplayTree_BagNewItem(in_tree, DisplayStyle_ItemSize(in_type));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	switch (in_type) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		self->fPaint = pix;
		break;
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		self->fShape = pix;
		break;
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		self->fFont  = pix;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	self->fOwnItem |= in_type;

	return pix;
}


static void
TDisplayStyle_RemoveItem(TDisplayStyle* self, TDisplayTree* in_tree, slim_word in_type)
{

	/* only own item can be removed */
	SLIM_ASSERT(self->fOwnItem & in_type);
	TDisplayTree_DebugInspect(in_tree, SLIM_SVG_DISPLAYTREE_INSPECT_STYLEITEM_REMOVE, (void*)in_type, self);

	switch (in_type) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		TDisplayTree_BagRemove(in_tree, self->fPaint);
		self->fPaint = slim_pix_nil;
		break;
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		TDisplayTree_BagRemove(in_tree, self->fShape);
		self->fShape = slim_pix_nil;
		break;
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		TDisplayTree_BagRemove(in_tree, self->fFont);
		self->fFont  = slim_pix_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	self->fOwnItem &= ~in_type;
}

slim_bool
TDisplayStyle_InitAsChild(TDisplayStyle* self, TDisplayTree* in_tree, TDisplayStyle* in_parent)
{
	*self = *in_parent;
	self->fOwnItem = self->fSetItem = 0;
	self->fDisplay = SLIM_SVG_DISPLAY_VISIBLE;
	self->fFocusable = SLIM_SVG_FOCUSABLE_FALSE;
	return slim_true;
}

slim_bool
TDisplayStyle_InitAsRoot(TDisplayStyle* self, TDisplayTree* in_tree)
{
	slim_pix pix;
	TDisplayStyleItem* item;

	self->fOwnItem = 0;
	self->fDisplay = SLIM_SVG_DISPLAY_VISIBLE;
	self->fFocusable = SLIM_SVG_FOCUSABLE_FALSE;

	pix = TDisplayStyle_NewItem(self, in_tree, SLIM_DISPLAYSTYLE_TYPE_PAINT);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SLIM_ASSERT(self->fPaint == pix);
	item = TDisplayTree_LocateStyleItem(in_tree, pix);
	DisplayStyle_ReadDefaultItem(SLIM_DISPLAYSTYLE_TYPE_PAINT, item);
	TDisplayTree_UnlocateStyleItem(in_tree, pix);

	pix = TDisplayStyle_NewItem(self, in_tree, SLIM_DISPLAYSTYLE_TYPE_SHAPE);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SLIM_ASSERT(self->fShape == pix);
	item = TDisplayTree_LocateStyleItem(in_tree, pix);
	DisplayStyle_ReadDefaultItem(SLIM_DISPLAYSTYLE_TYPE_SHAPE, item);
	TDisplayTree_UnlocateStyleItem(in_tree, pix);

	pix = TDisplayStyle_NewItem(self, in_tree, SLIM_DISPLAYSTYLE_TYPE_FONT);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SLIM_ASSERT(self->fFont == pix);
	item = TDisplayTree_LocateStyleItem(in_tree, pix);
	DisplayStyle_ReadDefaultItem(SLIM_DISPLAYSTYLE_TYPE_FONT, item);
	TDisplayTree_UnlocateStyleItem(in_tree, pix);

	SLIM_ASSERT(self->fOwnItem == SLIM_DISPLAYSTYLE_TYPE_ALL);
	self->fSetItem = SLIM_DISPLAYSTYLE_TYPE_ALL;

	return slim_true;
}

void
TDisplayStyle_Finalize(TDisplayStyle* self, TDisplayTree* in_tree)
{

	if (self->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		TDisplayStyle_RemoveItem(self, in_tree, SLIM_DISPLAYSTYLE_TYPE_PAINT);
	}

	if (self->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		TDisplayStyle_RemoveItem(self, in_tree, SLIM_DISPLAYSTYLE_TYPE_SHAPE);
	}

	if (self->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		TDisplayStyle_RemoveItem(self, in_tree, SLIM_DISPLAYSTYLE_TYPE_FONT);
	}

	slim_memset(self, 0, sizeof(TDisplayStyle)); /* for safe */
}

#define SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(pr, cr, iname, sname, own) \
        if (0 == ((cr)->iname->fOwnProp & (own))) { (cr)->iname->sname = (pr)->iname->sname; }

void
DisplayStyle_ComputeDeriv(TDisplayStyle* in_parent, TDisplayStyle* in_child, TDisplayTree* in_tree)
{
	slim_bool share_paint, share_shape, share_font;
	slim_word cond;

	TDisplayStyleReader preader;
	TDisplayStyleReader creader;

	share_paint = !(in_child->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_PAINT);
	share_shape = !(in_child->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_SHAPE);
	share_font  = !(in_child->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_FONT);

	cond = (in_parent->fSetItem & in_child->fOwnItem | in_child->fSetItem);
	TDisplayStyleReader_Start(&preader, in_tree, in_parent, cond);
	TDisplayStyleReader_Start(&creader, in_tree, in_child, cond);

	/*
	 * derive properties:
	 * we need property-based derivation if
	 * {parent is written and child own self}
	 * 
	 *
	 * NOTE: creader is used illegally here;
	 *       although creader is "reader" properties are "written" !
	 *       we assume that the value is locked pointer, not copied entity.
	 */
	if (cond & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fFill, SLIM_DISPLAYSTYLE_PAINT_FILL);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fStroke, SLIM_DISPLAYSTYLE_PAINT_STROKE);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fColor, SLIM_DISPLAYSTYLE_PAINT_COLOR);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fFillOpacity, SLIM_DISPLAYSTYLE_PAINT_FILL_OPACITY);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fStrokeOpacity, SLIM_DISPLAYSTYLE_PAINT_STROKE_OPACITY);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fFillRule, SLIM_DISPLAYSTYLE_PAINT_FILL_RULE);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fColorRendering, SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fVisibility, SLIM_DISPLAYSTYLE_PAINT_VISIBILITY);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fPaint, fOpacity, SLIM_DISPLAYSTYLE_PAINT_OPACITY);
	}

	if (cond & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fShape, fStrokeWidth, SLIM_DISPLAYSTYLE_SHAPE_STROKE_WIDTH);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fShape, fStrokeMiterLimit, SLIM_DISPLAYSTYLE_SHAPE_STROKE_MITERLIMIT);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fShape, fStrokeDashoffset, SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHOFFSET);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fShape, fStrokeDasharray, SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHARRAY);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fShape, fStrokeLinecap, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fShape, fStrokeLinejoin, SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN);

	}

	if (cond & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontFamily, SLIM_DISPLAYSTYLE_FONT_FONT_FAMILY);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontSize, SLIM_DISPLAYSTYLE_FONT_FONT_SIZE);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontSizeAdjust, SLIM_DISPLAYSTYLE_FONT_FONT_SIZE_ADJUST);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontStretch, SLIM_DISPLAYSTYLE_FONT_FONT_STRETCH);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontStyle, SLIM_DISPLAYSTYLE_FONT_FONT_STYLE);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontVariant, SLIM_DISPLAYSTYLE_FONT_FONT_VARIANT);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fFontWeight, SLIM_DISPLAYSTYLE_FONT_FONT_WEIGHT);
		SLIM_DISPLAYREAD_DERIV_UNLESS_OWN(&preader, &creader, fFont, fTextAnchor, SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR);
	}

	TDisplayStyleReader_End(&preader);
	TDisplayStyleReader_End(&creader);

	/* derive validity */
	in_child->fSetItem |= in_parent->fSetItem;

	/*
	 * share items
	 */
	 SLIM_ASSERT((slim_true == share_paint) ==
				 (0 == (in_child->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_PAINT)));
	 SLIM_ASSERT((slim_true == share_shape) ==
				 (0 == (in_child->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_SHAPE)));
	 SLIM_ASSERT((slim_true == share_font) ==
				 (0 == (in_child->fOwnItem & SLIM_DISPLAYSTYLE_TYPE_FONT)));

	if (share_paint) {
		in_child->fPaint = in_parent->fPaint;
	}

	if (share_shape) {
		in_child->fShape = in_parent->fShape;
	}

	if (share_font) {
		in_child->fFont  = in_parent->fFont;
	}
}

void
TDisplayStyle_SetValid(TDisplayStyle* self)
{
	self->fSetItem = 0;
}


slim_bool
TDisplayStyle_WriteItem(TDisplayStyle* self, TDisplayTree* in_tree, slim_word in_type, TDisplayStyleItem* in_src)
{
	slim_pix dst_pix;
	TDisplayStyleItem *dst;

	if (self->fOwnItem & in_type) {
		/* use held if own */ 
		dst_pix = TDisplayStyle_Item(self, in_type);
	} else {
		/* crete new */
		dst_pix = TDisplayStyle_NewItem(self, in_tree, in_type);
		if (!dst_pix) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}
	
	dst = TDisplayTree_LocateStyleItem(in_tree, dst_pix);
	slim_memcpy(dst, in_src, DisplayStyle_ItemSize(in_type));
	TDisplayTree_UnlocateStyleItem(in_tree, dst_pix);

	self->fSetItem |= in_type;

	return slim_true;
}

void
TDisplayStyle_ReadItem(TDisplayStyle* self, TDisplayTree* in_tree, slim_word in_type, TDisplayStyleItem* out_dst)
{
	slim_pix src_pix;
	TDisplayStyleItem* src;

	src_pix = TDisplayStyle_Item(self, in_type);
	src     = TDisplayTree_LocateStyleItem(in_tree, src_pix);
	slim_memcpy(out_dst, src, DisplayStyle_ItemSize(in_type));
	TDisplayTree_UnlocateStyleItem(in_tree, src_pix);
}

/* 
 * @param in_style style to be written, should be already initialized.
 */
static TDisplayStyleItem*
TDisplayStyleWriter_Item(TDisplayStyleWriter* self, slim_word in_type)
{
	switch (in_type) {
	case SLIM_DISPLAYSTYLE_TYPE_PAINT:
		return (TDisplayStyleItem*)&(self->fPaint);
	case SLIM_DISPLAYSTYLE_TYPE_SHAPE:
		return (TDisplayStyleItem*)&(self->fShape);
	case SLIM_DISPLAYSTYLE_TYPE_FONT:
		return  (TDisplayStyleItem*)&(self->fFont);
	default:
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
}

void
TDisplayStyleWriter_Start(TDisplayStyleWriter* self, TDisplayTree* in_tree, TDisplayStyle* in_style)
{
	self->fTree  = in_tree;
	self->fStyle = in_style;
	self->fWrite = 0;
}


slim_bool
TDisplayStyleWriter_End(TDisplayStyleWriter* self)
{
	slim_bool ret;

	/* TODO: 
	 * - clone if written but not owned
	 * - write back if written
	 */
	if (self->fWrite & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		ret = TDisplayStyle_WriteItem(self->fStyle, self->fTree, SLIM_DISPLAYSTYLE_TYPE_PAINT, TDisplayStyleWriter_Item(self, SLIM_DISPLAYSTYLE_TYPE_PAINT));
		if (!ret) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}

	if (self->fWrite & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		ret = TDisplayStyle_WriteItem(self->fStyle, self->fTree, SLIM_DISPLAYSTYLE_TYPE_SHAPE, TDisplayStyleWriter_Item(self, SLIM_DISPLAYSTYLE_TYPE_SHAPE));
		if (!ret) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}

	if (self->fWrite & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		ret = TDisplayStyle_WriteItem(self->fStyle, self->fTree, SLIM_DISPLAYSTYLE_TYPE_FONT, TDisplayStyleWriter_Item(self, SLIM_DISPLAYSTYLE_TYPE_FONT));
		if (!ret) {
			SLIM_SVG_TRACE();
			return slim_false;
		}
	}

	return slim_true;
}


static TDisplayStyleItem*
TDisplayStyleWriter_LoadItem(TDisplayStyleWriter* self, slim_word in_type)
{
	TDisplayStyleItem* item;

	item = TDisplayStyleWriter_Item(self, in_type);

	if (0 == (self->fWrite & in_type)) {/* read on demand */
		self->fWrite |= in_type;
		TDisplayStyle_ReadItem(self->fStyle, self->fTree, in_type, item);
		if (0 == (self->fStyle->fOwnItem & in_type)) {
			/* the object is owend by the style of its ascents' */
			item->uBase.fOwnProp = 0;
		}
	}

	return item;
}

void
TDisplayStyleWriter_MarkWrite(TDisplayStyleWriter* self, slim_word in_item, slim_word in_prop)
{
	TDisplayStyleItem* item;

	SLIM_ASSERT(DisplayStyle_ItemMatchProp(in_item, in_prop));

	item = TDisplayStyleWriter_LoadItem(self, in_item);
	item->uBase.fOwnProp |= in_prop;
}

void
TDisplayStyleWriter_MarkRemove(TDisplayStyleWriter* self, slim_word in_item, slim_word in_prop)
{
	TDisplayStyleItem* item;

	SLIM_ASSERT(DisplayStyle_ItemMatchProp(in_item, in_prop));

	item = TDisplayStyleWriter_LoadItem(self, in_item);
	item->uBase.fOwnProp &= ~in_prop;
}

/* similar to TDisplayStyleWriter_MarkRemove() */
static void
TDisplayStyleWriter_MarkRemoveAllOne(TDisplayStyleWriter* self, slim_word in_item)
{
	TDisplayStyleItem* item;

	item = TDisplayStyleWriter_LoadItem(self, in_item);
	item->uBase.fOwnProp = 0;
}

void
TDisplayStyleWriter_MarkRemoveAll(TDisplayStyleWriter* self)
{
	/* note: all items are force to read : may cause over allocate */
	TDisplayStyleWriter_MarkRemoveAllOne(self, SLIM_DISPLAYSTYLE_TYPE_PAINT);
	TDisplayStyleWriter_MarkRemoveAllOne(self, SLIM_DISPLAYSTYLE_TYPE_SHAPE);
	TDisplayStyleWriter_MarkRemoveAllOne(self, SLIM_DISPLAYSTYLE_TYPE_FONT);
}

void
TDisplayStyleReader_Start(TDisplayStyleReader* self, TDisplayTree* in_tree, TDisplayStyle* in_style, slim_word in_type)
{
	TDisplayStyleItem* item;

	self->fTree  = in_tree;
	self->fStyle = in_style;
	self->fType  = in_type;

	if (in_type & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		item = TDisplayTree_LockStyleItem(in_tree, in_style->fPaint);
		self->fPaint = &(item->uPaint);
	} else {
		self->fPaint = slim_nil;
	}

	if (in_type & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		item = TDisplayTree_LockStyleItem(in_tree, in_style->fShape);
		self->fShape = &(item->uShape);
	} else {
		self->fShape = slim_nil;
	}

	if (in_type & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		item = TDisplayTree_LockStyleItem(in_tree, in_style->fFont);
		self->fFont = &(item->uFont);
	} else {
		self->fFont  = slim_nil;
	}
}

void
TDisplayStyleReader_End(TDisplayStyleReader* self)
{
	if (self->fType & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		TDisplayTree_UnlockStyleItem(self->fTree, self->fStyle->fPaint);
		self->fPaint = slim_nil; /* for safe */
	}

	if (self->fType & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		TDisplayTree_UnlockStyleItem(self->fTree, self->fStyle->fShape);
		self->fShape = slim_nil; /* for safe */
	}

	if (self->fType & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		TDisplayTree_UnlockStyleItem(self->fTree, self->fStyle->fFont);
		self->fFont = slim_nil; /* for safe */
	}

	self->fStyle = 0;
}


static void
DisplayStyle_Copy(TDisplayStyle* in_parent, TDisplayStyle* in_child, TDisplayTree* in_tree)
{
	TDisplayStyleWriter writer;

	TDisplayStyleWriter_Start(&writer, in_tree, in_child);
	TDisplayStyleWriter_MarkRemoveAll(&writer);
	TDisplayStyleWriter_End(&writer);
	SLIM_ASSERT(in_child->fOwnItem == SLIM_DISPLAYSTYLE_TYPE_ALL);
	DisplayStyle_ComputeDeriv(in_parent, in_child, in_tree);
}


struct TDisplayDrawCookie_ {
	TRect*           fBound;
	TFXPTransform*   fTransform;
	TFXPTuple*       fViewportSize;
	TFXPCodeClass*   fCodeClass;
	TFXPCodeIterator fDashIter;
};
typedef struct TDisplayDrawCookie_ TDisplayDrawCookie;

/*
 * see SVG-1.1-7.10 Units
 * http://www.w3.org/TR/SVG11/coords.html#Units
 */
SLIM_ROM slim_fxp cSlim_fxp_sqrt2 = { 362 }; /* sqrt(2)*256 */

static slim_int
slim_svg_compute_viewport_size(TFXPTuple* in_viewport, slim_fxp* out_val)
{
	slim_fxp ret, len;

	TFXPTuple_Length(in_viewport, &len);
	SLIM_FXP_DIV_SAFE(ret, len, cSlim_fxp_sqrt2);
	*out_val = ret;

	return SLIM_E_OK;
}

static void
SVGDisplay_SetupDrawPaint_GradBase(TGradientInfo* in_info, TDisplayDrawCookie* in_cookie, slim_int *out_spread, TFXPTransform* out_tm)
{
	TFXPTransform tm;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&tm, 0, sizeof(tm));
#endif
	switch (in_info->fSpreadMethod) {
	case SLIM_SVG_GRADIENT_SPREAD_METHOD_PAD:
		*out_spread = SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD;
		break;
	case SLIM_SVG_GRADIENT_SPREAD_METHOD_REPEAT:
		*out_spread = SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT;
		break;
	case SLIM_SVG_GRADIENT_SPREAD_METHOD_REFLECT:
		*out_spread = SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	switch (in_info->fUnitType) {
	case SLIM_SVG_UNIT_TYPE_USERSPACE:
		tm = *(in_cookie->fTransform);
		break;
	case SLIM_SVG_UNIT_TYPE_BOUNDINGBOX:
		if (in_cookie->fBound) {
			TFXPTransform_SetIdentity(&tm);
			TFXPTransform_SetInt(&tm, 0,0, in_cookie->fBound->fWidth);
			TFXPTransform_SetInt(&tm, 1,1, in_cookie->fBound->fHeight);
			TFXPTransform_SetInt(&tm, 0,2, in_cookie->fBound->fX);
			TFXPTransform_SetInt(&tm, 1,2, in_cookie->fBound->fY);
			TFXPTransform_SetAccumulate(&tm, in_cookie->fTransform, &tm);
		} else {
			/* note: in_cookie->fBound is null 
			 * when the invocation is for computing bound */
			tm = *(in_cookie->fTransform);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	TFXPTransform_SetAccumulate(out_tm, &tm, &(in_info->fTransform));
}

static void
SVGDisplay_SetupDrawPaint_LGrad(TSVGDraw* in_draw, TDisplayStyleReader* in_reader, slim_int in_target, TDisplayGrad* in_grad, TDisplayDrawCookie* in_cookie)
{
	TGradientInfo* info;
	slim_int spread;
	TFXPTransform tm;
	slim_fxp x1, y1, x2, y2;
	TFXPTuple origin, dir;

	info = &(in_grad->fGradient);
	SVGDisplay_SetupDrawPaint_GradBase(info, in_cookie, &spread, &tm); 

	switch (info->fUnitType) {
	case SLIM_SVG_UNIT_TYPE_USERSPACE:
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X1]), in_cookie->fViewportSize->fX, &x1);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X2]), in_cookie->fViewportSize->fX, &x2);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y1]), in_cookie->fViewportSize->fY, &y1);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y2]), in_cookie->fViewportSize->fY, &y2);
		break;
	case SLIM_SVG_UNIT_TYPE_BOUNDINGBOX:
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X1]), cSlim_fxp_one, &x1);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_X2]), cSlim_fxp_one, &x2);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y1]), cSlim_fxp_one, &y1);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_Y2]), cSlim_fxp_one, &y2);
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_FXP_SET(x1, cSlim_fxp_zero);
		SLIM_FXP_SET(x2, cSlim_fxp_zero);
		SLIM_FXP_SET(y1, cSlim_fxp_zero);
		SLIM_FXP_SET(y2, cSlim_fxp_zero);
		break;
	}

	SLIM_FXP_SUB(dir.fX, x2, x1);
	SLIM_FXP_SUB(dir.fY, y2, y1);
	TFXPTuple_Set(&origin, x1, y1);

	if (TFXPTuple_EqualsInt(&dir, 0, 0)) {
		/* unsatisfiable : falldown */
		SLIM_SVG_TRACE();
		SLIM_ASSERT(0 < in_grad->fStopLen-1);
		TSVGDraw_SetPaint_Solid(in_draw, in_target, in_grad->fStops[in_grad->fStopLen-1].fColor);
		return;
	}

	TSVGDraw_SetPaint_LGrad(in_draw, in_target, spread, in_grad->fStops, in_grad->fStopLen, &origin, &dir, &tm);
}

static void
SVGDisplay_SetupDrawPaint_RGrad(TSVGDraw* in_draw, TDisplayStyleReader* in_reader, slim_int in_target, TDisplayGrad* in_grad, TDisplayDrawCookie* in_cookie)
{
	TGradientInfo* info;
	slim_int spread;
	slim_fxp cx, cy, r, fx, fy;
	TFXPTuple origin, focal;
	TFXPTransform tm;

	info = &(in_grad->fGradient);
	SVGDisplay_SetupDrawPaint_GradBase(info, in_cookie, &spread, &tm); 

	switch (info->fUnitType) {
	case SLIM_SVG_UNIT_TYPE_USERSPACE:
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CX]), in_cookie->fViewportSize->fX, &cx);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CY]), in_cookie->fViewportSize->fY, &cy);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_R ]), in_cookie->fViewportSize->fX, &r); /* TODO: use correct scale */

		if (TFXPQuantity_IsNil(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX]))) {
			fx = cx;
		} else {
			TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX]), in_cookie->fViewportSize->fX, &fx);
		}

		if (TFXPQuantity_IsNil(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY]))) {
			fy = cy;
		} else {
			TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY]), in_cookie->fViewportSize->fY, &fy);
		}

		break;
	case SLIM_SVG_UNIT_TYPE_BOUNDINGBOX:
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CX]), cSlim_fxp_one, &cx);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_CY]), cSlim_fxp_one, &cy);
		TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_R ]), cSlim_fxp_one, &r); /* TODO: use correct scale */

		if (TFXPQuantity_IsNil(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX]))) {
			fx = cx;
		} else {
			TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FX]), cSlim_fxp_one, &fx);
		}

		if (TFXPQuantity_IsNil(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY]))) {
			fy = cy;
		} else {
			TFXPQuantity_ResolveWithNorm(&(info->fVector[SLIM_SVG_GRADIENTINFO_INDEX_FY]), cSlim_fxp_one, &fy);
		}

		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_FXP_SET(cx, cSlim_fxp_zero);
		SLIM_FXP_SET(cy, cSlim_fxp_zero);
		SLIM_FXP_SET(r, cSlim_fxp_zero);
		SLIM_FXP_SET(fx, cSlim_fxp_zero);
		SLIM_FXP_SET(fy, cSlim_fxp_zero);
		break;
	}

	TFXPTuple_Set(&origin, cx, cy);
	TFXPTuple_Set(&focal, fx, fy);

	if (SLIM_FXP_LE(r, cSlim_fxp_zero)) {
		/* unsatisfiable : falldown */
		SLIM_SVG_TRACE();
		SLIM_ASSERT(0 < in_grad->fStopLen-1);
		TSVGDraw_SetPaint_Solid(in_draw, in_target, in_grad->fStops[in_grad->fStopLen-1].fColor);
		return;
	}

	TSVGDraw_SetPaint_RGrad(in_draw, in_target, spread, in_grad->fStops, in_grad->fStopLen, &origin, r, &focal, &tm);
}

static void
SVGDisplay_SetupDrawPaint(TSVGDraw* in_draw, TDisplayStyleReader* in_reader, slim_int in_target, TPaintInfo* in_paint, TDisplayDrawCookie* in_cookie)
{
	slim_pix ref;

	switch (in_paint->fType) {
	case SLIM_SVG_PAINT_TYPE_NONE:
		TSVGDraw_SetPaint_None(in_draw, in_target);
		break;
	case SLIM_SVG_PAINT_TYPE_COLOR:
		TSVGDraw_SetPaint_Solid(in_draw, in_target, in_paint->fVal.uColor);
		break;
	case SLIM_SVG_PAINT_TYPE_CONTEXT:
		TSVGDraw_SetPaint_Solid(in_draw, in_target, in_reader->fPaint->fColor);
		break;
	case SLIM_SVG_PAINT_TYPE_REF:
		ref  = in_paint->fVal.uRef;
		if (ref) {
			TDisplayGrad*  grad;

			grad = TDisplayTree_LockGrad(in_reader->fTree, ref); /* unlocked on teardown */
			if (0 == grad->fStopLen) {
				/* falldown */
				TSVGDraw_SetPaint_None(in_draw, in_target);
				return;
			}

			if (1 == grad->fStopLen) {
				/* falldown */
				TSVGDraw_SetPaint_Solid(in_draw, in_target, grad->fStops[0].fColor);
				return;
			}

			switch (grad->fGradient.fType) {
			case SLIM_SVG_GRADIENT_TYPE_LINEAR:
				SVGDisplay_SetupDrawPaint_LGrad(in_draw, in_reader, in_target, grad, in_cookie);
				break;
			case SLIM_SVG_GRADIENT_TYPE_RADIAL:
				SVGDisplay_SetupDrawPaint_RGrad(in_draw, in_reader, in_target, grad, in_cookie);
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static void
SVGDisplay_TeardownDrawPaint(TSVGDraw* in_draw, TDisplayStyleReader* in_reader, slim_int in_target, TPaintInfo* in_paint, TDisplayDrawCookie* in_cookie)
{
	slim_pix      ref;

	switch (in_paint->fType) {
	case SLIM_SVG_PAINT_TYPE_REF:
		ref  = in_paint->fVal.uRef;
		if (ref) {
			TDisplayTree_UnlockGrad(in_reader->fTree, ref);
		}
		break;
	}
}

static slim_int
SVGDisplay_SetupDraw(TSVGDraw* in_draw, TDisplayStyleReader* in_reader, TDisplayDrawCookie* in_cookie, TFXPCodeClass* in_ccls, TFXPTransform* in_tm, TFXPTuple* in_viewport, TRect* in_bound)
{
	slim_fxp viewmet;
	slim_word a;
	slim_int  err;

	TSVGDraw_SetTransform(in_draw, in_tm);

	err = slim_svg_compute_viewport_size(in_viewport, &viewmet);
	if (SLIM_E_OK != err) {
		return err;
	}

	in_cookie->fViewportSize = in_viewport;
	in_cookie->fBound        = in_bound;
	in_cookie->fTransform    = in_tm;
	in_cookie->fCodeClass    = in_ccls;

	if (in_reader->fType & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		TDisplayStyleItem_Paint* paint;

		paint = in_reader->fPaint;

		SVGDisplay_SetupDrawPaint(in_draw, in_reader, SLIM_DRAW_PAINT_TARGET_FILL, &(paint->fFill), in_cookie);
		SVGDisplay_SetupDrawPaint(in_draw, in_reader, SLIM_DRAW_PAINT_TARGET_STRK, &(paint->fStroke), in_cookie);

		a = SLIM_CLAMP(SLIM_FXP_FRAC(paint->fOpacity), SLIM_SVG_OPACITY_TRANSP, SLIM_SVG_OPACITY_OPAQUE);
		TSVGDraw_SetOpacity(in_draw, a);
		a = SLIM_CLAMP(SLIM_FXP_FRAC(paint->fFillOpacity), SLIM_SVG_OPACITY_TRANSP, SLIM_SVG_OPACITY_OPAQUE);
		TSVGDraw_SetFillOpacity(in_draw, a);
		a = SLIM_CLAMP(SLIM_FXP_FRAC(paint->fStrokeOpacity), SLIM_SVG_OPACITY_TRANSP, SLIM_SVG_OPACITY_OPAQUE);
		TSVGDraw_SetStrkOpacity(in_draw, a);

		switch (paint->fFillRule) {
		case SLIM_SVG_FILLRULE_EVENODD:
			TSVGDraw_SetWindMask(in_draw, SLIM_DRAW_WINDMASK_EVENODD);
			break;
		case SLIM_SVG_FILLRULE_NONZERO:
			TSVGDraw_SetWindMask(in_draw, SLIM_DRAW_WINDMASK_NONZERO);
			break;
		default:
			SLIM_ASSERT(slim_false);
			/* for safe */
			TSVGDraw_SetWindMask(in_draw, SLIM_DRAW_WINDMASK_NONZERO); 
			break;
		}

	}

	if (in_reader->fType & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		TDisplayStyleItem_Shape* shape;
		slim_fxp offset, val;

		shape = in_reader->fShape;

		TFXPQuantity_ResolveWithNorm(&(shape->fStrokeWidth), viewmet, &val);
		TSVGDraw_SetLineWidth(in_draw, val);
		TSVGDraw_SetLineMiterLimit(in_draw, shape->fStrokeMiterLimit);
		TSVGDraw_SetLineJoin(in_draw, shape->fStrokeLinejoin);
		TSVGDraw_SetLineCap(in_draw, shape->fStrokeLinecap);

		/* TODO: handle dash */
		TFXPQuantity_Resolve(&(shape->fStrokeDashoffset), &offset);
		TSVGDraw_SetLineDashOffset(in_draw, offset);
		if (!TFXPCode_IsEmpty(&(shape->fStrokeDasharray))) {
			TFXPCodeIterator_Initialize(&(in_cookie->fDashIter), in_cookie->fCodeClass, &(shape->fStrokeDasharray));
			TFXPCodeIterator_Next(&(in_cookie->fDashIter));
			TSVGDraw_SetLineDashArray(in_draw, TFXPCodeIterator_Param(&(in_cookie->fDashIter)), TFXPCodeIterator_ParamLength(&(in_cookie->fDashIter)));
		}

	}

	if (in_reader->fType & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		TDisplayStyleItem_Font* font;

		font = in_reader->fFont;
		/* TODO: setup font family */
		if (font->fFontFamily) {
			TDisplayName* name;
			name = TDisplayTree_LockName(in_reader->fTree, font->fFontFamily);
			TSVGDraw_SetFontFamily(in_draw, name->fName);
		} else {
			TSVGDraw_SetFontFamily(in_draw, SLIM_T(""));
		}

		TSVGDraw_SetFontStyle_Size(in_draw, SLIM_FXP_INT(font->fFontSize));
		TSVGDraw_SetFontStyle_SizeAdjust(in_draw, SLIM_FXP_INT(font->fFontSizeAdjust));
		TSVGDraw_SetFontStyle_Stretch(in_draw, font->fFontStretch);
		TSVGDraw_SetFontStyle_Style(in_draw, font->fFontStyle);
		TSVGDraw_SetFontStyle_Variant(in_draw, font->fFontVariant);
		TSVGDraw_SetFontStyle_Weight(in_draw, font->fFontWeight);
	}

	return SLIM_E_OK;
}

static void
SVGDisplay_TeardownDraw(TSVGDraw* in_draw, TDisplayStyleReader* in_reader, TDisplayDrawCookie* in_cookie)
{

	if (in_reader->fType & SLIM_DISPLAYSTYLE_TYPE_PAINT) {
		TDisplayStyleItem_Paint* paint;
		paint = in_reader->fPaint;

		SVGDisplay_TeardownDrawPaint(in_draw, in_reader, SLIM_DRAW_PAINT_TARGET_FILL, &(paint->fFill), in_cookie);
		SVGDisplay_TeardownDrawPaint(in_draw, in_reader, SLIM_DRAW_PAINT_TARGET_STRK, &(paint->fStroke), in_cookie);

	}

	if (in_reader->fType & SLIM_DISPLAYSTYLE_TYPE_SHAPE) {
		TDisplayStyleItem_Shape* shape;
		shape = in_reader->fShape;

		if (!TFXPCode_IsEmpty(&(shape->fStrokeDasharray))) {
			TFXPCodeIterator_Finalize(&(in_cookie->fDashIter));
		}

	}

	if (in_reader->fType & SLIM_DISPLAYSTYLE_TYPE_FONT) {
		TDisplayStyleItem_Font* font;
		font = in_reader->fFont;

		if (font->fFontFamily) {
			TDisplayTree_UnlockName(in_reader->fTree, font->fFontFamily);
		}

		TSVGDraw_SetFontFamily(in_draw, slim_nil); /* for safe */
	}
}

/*
 *
 * TDisplayTree implementation
 *
 */

/*
 * TDisplayItem
 */
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_SVG_DEF_DISPITEM(type, dname) {(type), (dname)}
#else
#define SLIM_SVG_DEF_DISPITEM(type, dname) {(type)}
#endif

SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Root
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT, SLIM_T("root"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Scope
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE, SLIM_T("scope"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Group
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP, SLIM_T("group"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Image
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE, SLIM_T("image"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Translate
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE, SLIM_T("translate"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Viewport
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT, SLIM_T("viewport"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Text
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT, SLIM_T("text"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Graphics
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS, SLIM_T("graphics"));
SLIM_PRIVATE SLIM_ROM TDisplayItemType cSlim_DisplayItemType_Bind
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_ITEM_TYPE_BIND, SLIM_T("bind"));



/*
 * TDisplayGraphics 
 */
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_SVG_DEF_DISPGRAPH(type, dname) {(type), (dname)}
#else
#define SLIM_SVG_DEF_DISPGRAPH(type, dname) {(type)}
#endif

SLIM_PRIVATE SLIM_ROM TDisplayGraphicsType cSlim_DisplayGraphicsType_Shape
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_GR_TYPE_SHAPE, SLIM_T("Shape"));
SLIM_PRIVATE SLIM_ROM TDisplayGraphicsType cSlim_DisplayGraphicsType_Image
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_GR_TYPE_IMAGE, SLIM_T("Image"));
SLIM_PRIVATE SLIM_ROM TDisplayGraphicsType cSlim_DisplayGraphicsType_Text
= SLIM_SVG_DEF_DISPITEM(SLIM_SVG_DISPLAY_GR_TYPE_TEXT, SLIM_T("Text"));

/*
 * other node type
 */
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_SVG_DEF_DISPNODE(type, dname) {(type), (dname)}
#else
#define SLIM_SVG_DEF_DISPNODE(type, dname) {(type)}
#endif

SLIM_PRIVATE SLIM_ROM TDisplayNodeType cSlim_DisplayNodeType_Grad
= SLIM_SVG_DEF_DISPNODE(SLIM_SVG_DISPLAY_NODE_TYPE_GRAD, SLIM_T("Grad"));
SLIM_PRIVATE SLIM_ROM TDisplayNodeType cSlim_DisplayNodeType_Font
= SLIM_SVG_DEF_DISPNODE(SLIM_SVG_DISPLAY_NODE_TYPE_FONT, SLIM_T("Font"));
SLIM_PRIVATE SLIM_ROM TDisplayNodeType cSlim_DisplayNodeType_Glyph
= SLIM_SVG_DEF_DISPNODE(SLIM_SVG_DISPLAY_NODE_TYPE_GLYPH, SLIM_T("Glyph"));
SLIM_PRIVATE SLIM_ROM TDisplayNodeType cSlim_DisplayNodeType_Kern
= SLIM_SVG_DEF_DISPNODE(SLIM_SVG_DISPLAY_NODE_TYPE_KERN, SLIM_T("Kern"));


slim_bool
TDisplayItem_IsContainer(TDisplayItem* in_item)
{
	switch (in_item->uBase.fType->fID)
	{
	case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
		return slim_true;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
		return slim_false;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

static slim_bool
TDisplayItem_IsValidated(TDisplayItem* self)
{
	return (TDisplayItem_IsSubtreeValidated(self) && 
			TDisplayItem_IsAllValid(self));
}

slim_bool
TDisplayTree_Initialize(TDisplayTree* self)
{
	slim_bool ret;

	ret = TTree_Initialize(&(self->fTree));
	if (!ret) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	TDisplayTree_DebugInspect(self, SLIM_SVG_DISPLAYTREE_INSPECT_INIT, slim_nil, slim_nil);
	return slim_true;
}


void
TDisplayTree_Finalize(TDisplayTree* self)
{
	TDisplayTree_DebugInspect(self, SLIM_SVG_DISPLAYTREE_INSPECT_TIDY, slim_nil, slim_nil);
	TTree_Finalize(&(self->fTree));
}


void
TDisplayTree_TidyRemove(TDisplayTree* self, slim_pix in_pix, DisplayTree_TidyItemProc in_proc, slim_opaque in_ctx)
{
	SLIM_ASSERT(in_proc);
	TTree_TidyRemove(&(self->fTree), in_pix, in_proc, in_ctx);
}

void
TDisplayTree_Remove(TDisplayTree* self, slim_pix in_pix)
{
	TTree_Remove(&(self->fTree), in_pix);
}


/*
 *
 * TSVGDisplay implementation
 *
 */
slim_pix
TSVGDisplay_NewRootItem(TSVGDisplay* self)
{
	slim_pix pix;
	TDisplayItem_Root* item;

	pix = TDisplayTree_NewItem(&(self->fTree), sizeof(TDisplayItem_Root));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateItem(&(self->fTree), pix);
	item->fType = (TDisplayItemType*)&cSlim_DisplayItemType_Root;
	TDisplayTree_UnlocateItem(&(self->fTree), pix);

	TDisplayTree_DebugInspect(&(self->fTree), SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_NEW, pix, slim_nil);

	return pix;
}

slim_pix
TSVGDisplay_NewBind(TSVGDisplay* self)
{
	slim_pix pix;
	TDisplayItem_Bind* item;

	pix = TDisplayTree_NewItem(&(self->fTree), sizeof(TDisplayItem_Bind));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateItem(&(self->fTree), pix);
	item->fType = (TDisplayItemType*)&cSlim_DisplayItemType_Bind;
	item->fHead = slim_pix_nil;
	item->fListener = slim_pix_nil;
	TDisplayTree_UnlocateItem(&(self->fTree), pix);

	return pix;
}

slim_pix
TSVGDisplay_NewChildItem(TSVGDisplay* self, slim_pix in_parent, slim_pix in_before, slim_int in_item_type)
{
	slim_int size;
	TDisplayItemType* type;
	TDisplayItem* item;
	slim_pix pix;

	SLIM_ASSERT(in_parent || SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT == in_item_type);

	switch (in_item_type) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
		size = sizeof(TDisplayItem_Scope);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Scope;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
		size = sizeof(TDisplayItem_Group);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Group;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
		size = sizeof(TDisplayItem_Image);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Image;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
		size = sizeof(TDisplayItem_Translate);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Translate;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
		size = sizeof(TDisplayItem_Viewport);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Viewport;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
		size = sizeof(TDisplayItem_Text);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Text;
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
		size = sizeof(TDisplayItem_Graphics);
		type = (TDisplayItemType*)&cSlim_DisplayItemType_Graphics;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}

	SLIM_ASSERT(type->fID == in_item_type);

	pix = TDisplayTree_NewItem(&(self->fTree), size);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateItem(&(self->fTree), pix);
	item->uBase.fType  = type;
	item->uBase.fValid = 0;
	item->uBase.fSubtreeState = SLIM_DISPLAYITEM_SUBTREE_STATE_CHANGED;
	item->uBase.fAnchorState  = SLIM_DISPLAYITEM_ANCHOR_STATE_ANCHORED;
	if (SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == item->uBase.fType->fID) {
		TScreenBoundPixelMap_Initialize(&(item->uGraphics.fCache), self->fDrawClass.fPixelMapClasses, 0, 0);
	}
	TDisplayTree_UnlocateItem(&(self->fTree), pix);

	if (in_parent) {
		TDisplayTree_ChainChildBefore(&(self->fTree), in_parent, in_before, pix);
	}

	TDisplayTree_DebugInspect(&(self->fTree), SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_NEW, pix, slim_nil);

	return pix;
}

slim_pix
TSVGDisplay_NewGraphics(TSVGDisplay* self, slim_pix in_item, slim_int in_graph_type)
{
	slim_int size;
	slim_pix pix;
	TDisplayGraphics* g;
	TDisplayGraphicsType* type;
	TDisplayItem* item;

	switch (in_graph_type) {
	case SLIM_SVG_DISPLAY_GR_TYPE_IMAGE:
		size = sizeof(TDisplayGraphics_Image);
		type = (TDisplayGraphicsType*)&cSlim_DisplayGraphicsType_Image;
		break;
	case SLIM_SVG_DISPLAY_GR_TYPE_SHAPE:
		size = sizeof(TDisplayGraphics_Shape);
		type = (TDisplayGraphicsType*)&cSlim_DisplayGraphicsType_Shape;
		break;
	case SLIM_SVG_DISPLAY_GR_TYPE_TEXT:
		size = sizeof(TDisplayGraphics_Text);
		type = (TDisplayGraphicsType*)&cSlim_DisplayGraphicsType_Text;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_pix_nil;
	}

	SLIM_ASSERT(type->fID == in_graph_type);

	pix = TDisplayTree_NewItem(&(self->fTree), size);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	g = TDisplayTree_LocateItem(&(self->fTree), pix);
	g->uBase.fType = type;
	TDisplayTree_UnlocateItem(&(self->fTree), pix);

	item = TDisplayTree_LocateItem(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == item->uBase.fType->fID);
	item->uGraphics.fGraphics = pix;
	TDisplayTree_UnlocateItem(&(self->fTree), in_item);

	TDisplayTree_DebugInspect(&(self->fTree), SLIM_SVG_DISPLAYTREE_INSPECT_GRAPH_NEW, pix, slim_nil);

	return pix;
}

static slim_pix
TSVGDisplay_FindName(TSVGDisplay* self, slim_char* in_s, slim_int in_len)
{
	slim_pix  pix;

	pix   = TDisplayTree_FirstChild(&(self->fTree), self->fNameList);
	while (pix) {
		TDisplayName* name;
		slim_bool found;
		name  = TDisplayTree_LocateName(&(self->fTree), pix);
		found = slim_ss_streq_ss(name->fName, name->fLen, in_s, in_len);
		TDisplayTree_UnlocateName(&(self->fTree), pix);
		if (found) { 
			return pix;
		}
		
		pix = TDisplayTree_Next(&(self->fTree), self->fNameList);
	}

	return slim_false;
}

slim_pix
TSVGDisplay_NewName(TSVGDisplay* self, slim_char* in_s, slim_int in_len)
{
	slim_int size;
	slim_pix pix;
	TDisplayName* name;

	SLIM_ASSERT(0 <= in_len);

	pix  = TSVGDisplay_FindName(self, in_s, in_len);
	if (pix) {
		return pix;
	}

	size = SLIM_OFFSETOF(TDisplayName, fName) + in_len + 1;
	pix  = TDisplayTree_NewItem(&(self->fTree), size);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	name = TDisplayTree_LocateName(&(self->fTree), pix);
	name->fLen = in_len;
	slim_memcpy(name->fName, in_s, in_len);
	name->fName[in_len] = SLIM_C('\0');
	TDisplayTree_UnlocateName(&(self->fTree), pix);

	TDisplayTree_ChainChildLast(&(self->fTree), self->fNameList, pix); 
	return pix;
}

void
TSVGDisplay_RemoveName(TSVGDisplay* self, slim_pix in_pix)
{
	/* TODO: unchain */
}

slim_pix
TSVGDisplay_NewGrad(TSVGDisplay* self, TGradientInfo* in_info, slim_int in_stop_len)
{
	slim_int size;
	slim_pix pix;
	TDisplayGrad* item;

	SLIM_ASSERT(0 <= in_stop_len);

	size = SLIM_OFFSETOF(TDisplayGrad, fStops) + in_stop_len*sizeof(TGradientStop);
	pix  = TDisplayTree_NewItem(&(self->fTree), size);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateGrad(&(self->fTree), pix);
	item->fType      = (TDisplayNodeType*)&cSlim_DisplayNodeType_Grad;
	item->fGradient  = *(in_info);
	item->fStopLen   = in_stop_len;
	TDisplayTree_UnlocateGrad(&(self->fTree), pix);
	
	return pix;
}

void
TSVGDisplay_RemoveGrad(TSVGDisplay* self, slim_pix in_pix)
{
	TDisplayTree_Remove(&(self->fTree), in_pix);
}

void
TSVGDisplay_SetGradInfo(TSVGDisplay* self, slim_pix in_item, TGradientInfo* in_info)
{
	TDisplayGrad* item;

	item = TDisplayTree_LocateGrad(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_GRAD == item->fType->fID);
	item->fGradient = *(in_info);
	TDisplayTree_UnlocateGrad(&(self->fTree), in_item);
}

void
TSVGDisplay_GradInfo(TSVGDisplay* self, slim_pix in_item, TGradientInfo* out_info)
{
	TDisplayGrad* item;

	item = TDisplayTree_LocateGrad(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_GRAD == item->fType->fID);
	(*out_info) = item->fGradient;
	TDisplayTree_UnlocateGrad(&(self->fTree), in_item);
}

slim_int
TSVGDisplay_GradStopLen(TSVGDisplay* self, slim_pix in_item)
{
	TDisplayGrad* item;
	slim_int len;

	item = TDisplayTree_LocateGrad(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_GRAD == item->fType->fID);
	len = item->fStopLen;
	TDisplayTree_UnlocateGrad(&(self->fTree), in_item);

	return len;
}

void
TSVGDisplay_GradStop(TSVGDisplay* self, slim_pix in_item, slim_int in_index, TColor* out_color, slim_opacity *out_opacity, slim_fxp_h *out_offset)
{
	TDisplayGrad* item;
	TColor color;
	slim_word a, r, g, b;

	item = TDisplayTree_LocateGrad(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_GRAD == item->fType->fID);
	SLIM_ASSERT(0 <= in_index && in_index < item->fStopLen);
	color       = item->fStops[in_index].fColor;
	*out_offset = item->fStops[in_index].fOffset;
	TDisplayTree_UnlocateGrad(&(self->fTree), in_item);

	r = SLIM_COLOR_PEEK_RED(color);
	g = SLIM_COLOR_PEEK_GREEN(color);
	b = SLIM_COLOR_PEEK_BLUE(color);
	a = SLIM_COLOR_PEEK_ALPHA(color);

	*out_opacity = SLIM_COLOR_ALPHA_TO_OPAQUE(a); 
	*out_color = SLIM_COLOR_RGB(r, g, b);
}

void
TSVGDisplay_SetGradStop(TSVGDisplay* self, slim_pix in_item, slim_int in_index, TColor in_color, slim_opacity in_opacity, slim_fxp_h in_offset)
{
	TDisplayGrad* item;
	slim_word a, r, g, b;
	slim_opacity o;
	slim_fxp_h offset;
	TColor color;

	SLIM_FXP_H_CLAMP(offset, in_offset, cSlim_fxp_h_zero, cSlim_fxp_h_one);
	o = SLIM_CLAMP(in_opacity, SLIM_SVG_OPACITY_TRANSP, SLIM_SVG_OPACITY_OPAQUE);
	a = SLIM_COLOR_OPAQUE_TO_ALPHA(o);
	r = SLIM_COLOR_PEEK_RED(in_color);
	g = SLIM_COLOR_PEEK_GREEN(in_color);
	b = SLIM_COLOR_PEEK_BLUE(in_color);

	item = TDisplayTree_LocateGrad(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_GRAD == item->fType->fID);
	SLIM_ASSERT(0 <= in_index && in_index < item->fStopLen);
	color = SLIM_COLOR_ARGB(a, r, g, b);
	item->fStops[in_index].fColor  = color;
	item->fStops[in_index].fOffset = offset;
	TDisplayTree_UnlocateGrad(&(self->fTree), in_item);

	/*
	 * gradient chagned : clear gradient table
	 *
	 * NOTE:
	 * seems tedious and slow....
	 * enhancement idea: purge specified TGradientTableItem,
	 * that break encapsulation of TSVGDraw and i wish not to so.
	 * fortunately, gradient animation seems to little to appear and
	 * we should do speedup only if we ACTUALLY need it: profile first!
	 *
	 */
	SVGDraw_ClearGradientTable(&(self->fDrawClass));
}

slim_pix
TSVGDisplay_NewFont(TSVGDisplay* self, TSVGFontInfo* in_info, TSVGFontFaceInfo* in_face, TFXPCodeClass* in_ccls, slim_vhandle in_contstr)
{
	slim_pix pix;
	TDisplayFont* item;

	pix  = TDisplayTree_NewItem(&(self->fTree), sizeof(TDisplayFont));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateFont(&(self->fTree), pix);
	item->fType      = (TDisplayNodeType*)&cSlim_DisplayNodeType_Font;
	item->fInfo      = *(in_info);
	item->fFaceInfo  = *(in_face);
	item->fGlyphList = slim_pix_nil;
	item->fKernList  = slim_pix_nil;
	TDisplayScope_Set(&(item->fScope), in_contstr, in_ccls);
	TDisplayTree_UnlocateFont(&(self->fTree), pix);
	
	return pix;
}

slim_pix
TSVGDisplay_AppendFont(TSVGDisplay* self, TSVGFontInfo* in_info, TSVGFontFaceInfo* in_face, TFXPCodeClass* in_ccls, slim_vhandle in_contstr)
{
	slim_pix pix;

	pix = TSVGDisplay_NewFont(self, in_info, in_face, in_ccls, in_contstr);
	if (!pix) {
		return slim_pix_nil;
	}

	TDisplayTree_ChainChildLast(&(self->fTree), self->fFontList, pix);

	return pix;
}

slim_pix
TSVGDisplay_NewGlyph(TSVGDisplay* self, TSVGFontGlyphInfo* in_info, slim_pix in_root)
{
	slim_pix pix;
	TDisplayGlyph* item;

	SLIM_ASSERT(in_root);

	pix  = TDisplayTree_NewItem(&(self->fTree), sizeof(TDisplayGlyph));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateGlyph(&(self->fTree), pix);
	item->fType      = (TDisplayNodeType*)&cSlim_DisplayNodeType_Glyph;
	item->fInfo      = *(in_info);
	item->fRoot      = in_root;
	TDisplayTree_UnlocateGlyph(&(self->fTree), pix);
	
	return pix;
}

slim_pix
TSVGDisplay_AppendGlyph(TSVGDisplay* self, slim_pix in_parent, TSVGFontGlyphInfo* in_info, slim_pix in_root)
{
	slim_pix pix, list;
	TDisplayFont* font;

	SLIM_ASSERT(in_root);

	font = TDisplayTree_LockFont(&(self->fTree), in_parent);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_FONT == TSVGDisplay_NodeType(self, in_parent));
	if (!font->fGlyphList) {
		font->fGlyphList = TDisplayTree_NewItem(&(self->fTree), 1);
	}
	list = font->fGlyphList;
	TDisplayTree_UnlockFont(&(self->fTree), in_parent);

	if (!list) {
		return slim_pix_nil;
	}

	pix = TSVGDisplay_NewGlyph(self, in_info, in_root);
	if (!pix) {
		return slim_pix_nil;
	}

	TDisplayTree_ChainChildLast(&(self->fTree), list, pix);

	return pix;
}

slim_pix
TSVGDisplay_NewKern(TSVGDisplay* self, TSVGFontKernInfo* in_info)
{
	slim_pix pix;
	TDisplayKern* item;

	pix  = TDisplayTree_NewItem(&(self->fTree), sizeof(TDisplayKern));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LocateKern(&(self->fTree), pix);
	item->fType      = (TDisplayNodeType*)&cSlim_DisplayNodeType_Kern;
	item->fInfo      = *(in_info);
	TDisplayTree_UnlocateKern(&(self->fTree), pix);
	
	return pix;
}

slim_pix
TSVGDisplay_AppendKern(TSVGDisplay* self, slim_pix in_parent, TSVGFontKernInfo* in_info)
{
	slim_pix pix, list;
	TDisplayFont* font;

	font = TDisplayTree_LockFont(&(self->fTree), in_parent);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_FONT == TSVGDisplay_NodeType(self, in_parent));
	if (!font->fKernList) {
		font->fKernList = TDisplayTree_NewItem(&(self->fTree), 1);
	}
	list = font->fKernList;
	TDisplayTree_UnlockFont(&(self->fTree), in_parent);

	if (!list) {
		return slim_pix_nil;
	}

	pix = TSVGDisplay_NewKern(self, in_info);
	if (!pix) {
		return slim_pix_nil;
	}

	TDisplayTree_ChainChildLast(&(self->fTree), list, pix);

	return pix;
}

static void
slim_svg_ss_zap_white_quote(slim_char **inout_s, slim_int *inout_len)
{
	slim_char *s;
	slim_int len;

	s = *inout_s; 
	len = *inout_len;

	while (0 < len && (slim_iswhite(s[0]) || SLIM_C('\'') == s[0] || SLIM_C('"')== s[0])) {
		SLIM_SS_INC(s, len);
	}

	while (0 < len && (slim_iswhite(s[len-1]) || SLIM_C('\'') == s[len-1] || SLIM_C('"')== s[len-1])) {
		len--;
	}

	*inout_s = s;
	*inout_len = len;
}

static slim_bool
slim_svg_font_name_match_one(slim_char* in_s, slim_int in_len, slim_char* in_key, slim_int in_key_len)
{
	slim_split_ss ss[2];

	ss[0].s   = in_s;
	ss[0].len = in_len;

	do {
		slim_splboth_char(ss, SLIM_C(','));
		slim_svg_ss_zap_white_quote(&ss[1].s, &ss[1].len);
		if (slim_ss_streq_ss(ss[1].s, ss[1].len, in_key, in_key_len)) {
			return slim_true;
		}
	} while (0 < ss[0].len);

	return slim_false;
}

static slim_bool
slim_svg_font_name_match(slim_char* in_s, slim_int in_len, slim_char* in_key, slim_int in_key_len)
{
	slim_split_ss ss[2];

	ss[0].s   = in_key;
	ss[0].len = in_key_len;

	do {
		slim_splboth_char(ss, SLIM_C(','));
		slim_svg_ss_zap_white_quote(&ss[1].s, &ss[1].len);
		if (slim_svg_font_name_match_one(in_s, in_len, ss[1].s, ss[1].len)) {
			return slim_true;
		}
	} while (0 < ss[0].len);

	return slim_false;
}

/* give score base with priority order */
#define SLIM_SVG_FONT_SCORE_BASE_STYLE    (1 << 4)
#define SLIM_SVG_FONT_SCORE_BASE_VARIANT  (1 << 3)
#define SLIM_SVG_FONT_SCORE_BASE_WEIGHT   (1 << 2)
#define SLIM_SVG_FONT_SCORE_BASE_STRETCH  (1 << 1)
#define SLIM_SVG_FONT_SCORE_BASE_SIZE     (1 << 0)


static slim_bool
TSVGDisplay_FontMatch(TSVGDisplay* self, slim_pix in_font, TDisplayScope* in_scope, slim_char* in_family, slim_int in_family_len, slim_fxp in_size, slim_fxp in_size_adjust, slim_byte in_stretch, slim_int in_style, slim_int in_variant, slim_int in_weight, slim_int* out_score)
{
	TDisplayFont* font;
	slim_char *s;
	slim_int  slen;
	slim_bool match;

	*out_score = 0;
	match = slim_false;

	font = TDisplayTree_LockFont(&(self->fTree), in_font);
	s   = TDisplayScope_LockContentString(&(font->fScope));

	s   += font->fFaceInfo.fFontFamily.off;
	slen = font->fFaceInfo.fFontFamily.len;

	match = TDisplayScope_Equals(in_scope, &(font->fScope));
	if (!match) {
		goto finish;
	}

	match = slim_svg_font_name_match(s, slen, in_family, in_family_len);
	if (!match) {
		goto finish;
	}
	
	if (font->fFaceInfo.fFontStyle   == in_style) {
		*out_score += SLIM_SVG_FONT_SCORE_BASE_STYLE;
	}

	if (font->fFaceInfo.fFontVariant == in_variant) {
		*out_score += SLIM_SVG_FONT_SCORE_BASE_VARIANT;
	}

	if (font->fFaceInfo.fFontWeight == in_weight) {
		*out_score += SLIM_SVG_FONT_SCORE_BASE_WEIGHT;
	}

	if (font->fFaceInfo.fFontStretch == in_stretch) {
		*out_score += SLIM_SVG_FONT_SCORE_BASE_STRETCH;
	}

	if (SLIM_FXP_EQL(font->fFaceInfo.fFontSize, in_size)) {
		*out_score += SLIM_SVG_FONT_SCORE_BASE_SIZE;
	}

 finish:
	TDisplayScope_UnlockContentString(&(font->fScope));
	TDisplayTree_UnlockFont(&(self->fTree), in_font);

	return match;
}

slim_pix
TSVGDisplay_FindFont(TSVGDisplay* self, TDisplayScope* in_scope, slim_char* in_family, slim_int in_family_len, slim_fxp in_size, slim_fxp in_size_adjust, slim_byte in_stretch, slim_int in_style, slim_int in_variant, slim_int in_weight)
{
	slim_pix pix;
	slim_int found_score, score;
	slim_pix found;

	score = 0;
	found_score = -1; /* worse than worst(0) */ 
	found = slim_pix_nil;

	pix = TDisplayTree_FirstChild(&(self->fTree), self->fFontList);
	while (pix) {
		if (TSVGDisplay_FontMatch(self, pix, in_scope, in_family, in_family_len, in_size, in_size_adjust, in_stretch, in_style, in_variant, in_weight, &score)) {
			if (found_score < score) {
				found_score = score;
				found = pix;
			}
		}
		pix = TDisplayTree_Next(&(self->fTree), pix);
	}

	return found;
}

static slim_bool
TSVGDisplay_GlyphIsMissingGlyph(TSVGDisplay* self, slim_pix in_glyph)
{
	TDisplayGlyph* glyph;
	slim_bool match;

	glyph = TDisplayTree_LockGlyph(&(self->fTree), in_glyph);
	/* treat empty string glyph as missing glyph */
	match = (0 == glyph->fInfo.fString.len);
	TDisplayTree_UnlockGlyph(&(self->fTree), in_glyph);

	return match;
}

static slim_pix
TSVGDisplay_FontFindMissingGlyph(TSVGDisplay* self, slim_pix in_font)
{
	slim_pix pix;
	TDisplayFont* font;

	pix  = slim_pix_nil;
	font = TDisplayTree_LockFont(&(self->fTree), in_font);
	if (font->fGlyphList) {
		pix  = TDisplayTree_FirstChild(&(self->fTree), font->fGlyphList);
		while (pix) {
			if (TSVGDisplay_GlyphIsMissingGlyph(self, pix)) {
				break;
			}
			pix = TDisplayTree_Next(&(self->fTree), pix);
		}
	}
	TDisplayTree_UnlockFont(&(self->fTree), in_font);

	return pix;
}

static slim_bool
TSVGDisplay_GlyphMatch(TSVGDisplay* self, TDisplayScope* in_gscope, slim_pix in_glyph, slim_char* in_s, slim_int in_len)
{
	TDisplayGlyph* glyph;
	slim_bool match;
	slim_char *g;
	slim_int glen;

	glyph = TDisplayTree_LockGlyph(&(self->fTree), in_glyph);
	g     = TDisplayScope_LockContentString(in_gscope);
	g    += glyph->fInfo.fString.off;
	glen  = glyph->fInfo.fString.len;
	match = slim_ss_streq_ss(in_s, in_len, g, glen);
	TDisplayScope_UnlockContentString(in_gscope);
	TDisplayTree_UnlockGlyph(&(self->fTree), in_glyph);

	return match;
}

slim_pix
TSVGDisplay_FontFindGlyph(TSVGDisplay* self, slim_pix in_font, slim_char* in_s, slim_int in_len)
{
	slim_pix pix;
	TDisplayFont* font;
	
	pix  = slim_pix_nil;
	font = TDisplayTree_LockFont(&(self->fTree), in_font);
	if (font->fGlyphList) {
		pix = TDisplayTree_FirstChild(&(self->fTree), font->fGlyphList);
		while (pix) {
			if (TSVGDisplay_GlyphMatch(self, &(font->fScope), pix, in_s, in_len)) {
				break;
			}
			pix = TDisplayTree_Next(&(self->fTree), pix);
		}
	}
	TDisplayTree_UnlockFont(&(self->fTree), in_font);

	if (pix) {
		return pix;
	} else {
		return TSVGDisplay_FontFindMissingGlyph(self, in_font);
	}
}

static slim_pix 
TSVGDisplay_KernFindGlyph(TSVGDisplay* self, TDisplayFont* in_font, TDisplayScope* in_scope, slim_pix in_glyph_ref_list_pix, slim_offlen* in_char)
{
	slim_pix ref_pix;
	TDisplayGlyphRef* ref;
	TDisplayGlyph* glyph;
	slim_bool found;
	slim_char *sf, *sd;

	if (!in_glyph_ref_list_pix) {
		return slim_pix_nil;
	}

	sd = TDisplayScope_LockContentString(in_scope);
	sf = TDisplayScope_LockContentString(&(in_font->fScope));

	ref_pix = TDisplayTree_FirstChild(&(self->fTree), in_glyph_ref_list_pix);
	while (ref_pix) {
		ref = TDisplayTree_LockDisplayGlyphRef(&(self->fTree), ref_pix);
		glyph = TDisplayTree_LockGlyph(&(self->fTree), ref->fPix);

		found = (slim_ss_streq_ss(sd + in_char->off, in_char->len,
					sf + glyph->fInfo.fString.off, glyph->fInfo.fString.len));

		TDisplayTree_UnlockGlyph(&(self->fTree), ref->fPix);
		TDisplayTree_UnlockDisplayGlyphRef(&(self->fTree), ref_pix);

		if (found) {
			break;
		}

		ref_pix = TDisplayTree_Next(&(self->fTree), ref_pix);
	}

	TDisplayScope_UnlockContentString(&(in_font->fScope));
	TDisplayScope_UnlockContentString(in_scope);

	return ref_pix;
}

static slim_pix
TSVGDisplay_FontFindKern(TSVGDisplay* self,  slim_pix in_font, TDisplayScope* in_scope, slim_offlen* in_char1, slim_offlen* in_char2)
{
	TDisplayFont* font;
	TDisplayKern* kern;
	slim_pix  kern_pix;
	slim_bool match1, match2;
	slim_char *sf, *sd;

	font = TDisplayTree_LockFont(&(self->fTree), in_font);

	if (!(font->fKernList)) {
		TDisplayTree_UnlockFont(&(self->fTree), in_font);
		return slim_pix_nil;
	}

	sd = TDisplayScope_LockContentString(in_scope);
	sf = TDisplayScope_LockContentString(&(font->fScope));

	kern_pix = TDisplayTree_FirstChild(&(self->fTree), font->fKernList);
	while (kern_pix) {
		kern = TDisplayTree_LockKern(&(self->fTree), kern_pix);

		match1 = slim_false;
		match2 = slim_false;
		if (((kern->fInfo.fU1.len > 0) || (kern->fInfo.fG1.len > 0))
			&& ((kern->fInfo.fU2.len > 0) || (kern->fInfo.fG2.len > 0))) {
			match1 = (slim_ss_streq_ss(sd + in_char1->off, in_char1->len, sf + kern->fInfo.fU1.off, kern->fInfo.fU1.len))
					|| (slim_pix_nil != TSVGDisplay_KernFindGlyph(self, font, in_scope, kern->fInfo.fG1GlyphRefList, in_char1));

			if (match1) {
				match2 = (slim_ss_streq_ss(sd + in_char2->off, in_char2->len, sf + kern->fInfo.fU2.off, kern->fInfo.fU2.len))
					|| (slim_pix_nil != TSVGDisplay_KernFindGlyph(self, font, in_scope, kern->fInfo.fG2GlyphRefList, in_char2));
			}
		}

		TDisplayTree_UnlockKern(&(self->fTree), kern_pix);

		if (match1 && match2) {
			break;
		}

		kern_pix = TDisplayTree_Next(&(self->fTree), kern_pix);
	}

	TDisplayScope_UnlockContentString(&(font->fScope));
	TDisplayScope_UnlockContentString(in_scope);
	TDisplayTree_UnlockFont(&(self->fTree), in_font);

	return kern_pix;
}

static void
TDisplayFont_GlyphTransform(TDisplayFont* self, TDisplayGlyph* in_glyph, slim_fxp in_size, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r, TFXPTransform* out_tm)
{
	TFXPTransform tm;
	slim_fxp x, y;

	TFXPTransform_SetIdentity(out_tm);

	/*
	 * rotate
	 */
	if (!SLIM_FXP_EQL_INT(in_r, 0)) {
		TFXPTransform_SetCenterRotate(&tm, in_r, in_x, in_y);
		TFXPTransform_SetAccumulate(out_tm, out_tm, &tm);
	}

	/*
	 * position 
	 */
	TFXPTransform_SetTranslate(&tm, in_x, in_y);
	TFXPTransform_SetAccumulate(out_tm, out_tm, &tm);

	/*
	 * scaling and y-axis inversion.
	 * use fxp_h to keep accuracy
	 */
#if 1
	if (!SLIM_FXP_EQL(self->fFaceInfo.fUnits, cSlim_fxp_zero)) {
		SLIM_FXP_DIV(x, in_size, self->fFaceInfo.fUnits);
		SLIM_FXP_NEG(y, x);
	} else {
		x = y = cSlim_fxp_zero;
	}

	TFXPTransform_SetScale(&tm, x, y);
	TFXPTransform_SetAccumulate(out_tm, out_tm, &tm);

#else
	{ 
		/*
		 * this code seems contribute accuuracy at a glance,
		 * but actualy not. because point map is done by 8-bit accuracy
		 */
			 
		slim_fxp_h s, u, sx, sy;

		SLIM_FXP_H_SET_FXP(u, self->fFaceInfo.fUnits);
		SLIM_FXP_H_SET_FXP(s, in_size);

		if (!SLIM_FXP_EQL(self->fFaceInfo.fUnits, cSlim_fxp_zero)) {
			SLIM_FXP_H_DIV(sx, s, u);
			SLIM_FXP_H_NEG(sy, sx);
		} else {
			SLIM_FXP_H_SET_FXP(sx, in_size);
			SLIM_FXP_H_SET_FRAC(sx, 0, 1);
			SLIM_FXP_H_SET_FRAC(sy, 0, 1);
		}

		TFXPTransform_SetScaleFXPH(&tm, sx, sy);
		TFXPTransform_SetAccumulate(out_tm, out_tm, &tm);
	}
#endif


	/*
	 * origin offsetting 
	 */
	x = self->fInfo.fHorizOriginX;
	y = self->fInfo.fHorizOriginY;
	SLIM_FXP_NEG(x, x);
	SLIM_FXP_NEG(y, y);
	TFXPTransform_SetTranslate(&tm, x, y);
	TFXPTransform_SetAccumulate(out_tm, out_tm, &tm);
}

static void
TDisplayFont_GlyphWidth(TDisplayFont* self, TDisplayGlyph* in_glyph, slim_fxp in_size, slim_fxp* out_width)
{
	slim_fxp adv;

	if (in_glyph && SLIM_FXP_LE(cSlim_fxp_zero, in_glyph->fInfo.fHorizAdv)) {
		adv = in_glyph->fInfo.fHorizAdv; /* prefer glyph value if avail */
	} else if (SLIM_FXP_LE(cSlim_fxp_zero, self->fInfo.fHorizAdv)){
		adv = self->fInfo.fHorizAdv;
	} else {
		/* default is same as @units-per-em, non-negative : ASV compatible */
		SLIM_FXP_MAX(adv, cSlim_fxp_zero, self->fFaceInfo.fUnits);
	}

	if (SLIM_FXP_LT(cSlim_fxp_zero, self->fFaceInfo.fUnits)) {
		SLIM_FXP_MULDIV_SAFE(*out_width, in_size, adv, self->fFaceInfo.fUnits);
	} else {
		*out_width = in_size;
	}

	SLIM_ASSERT(SLIM_FXP_LE(cSlim_fxp_zero, *out_width));
}

static void
TDisplayFont_KernWidth(TDisplayFont* self, TDisplayKern* in_kern, slim_fxp in_size, slim_fxp* out_width)
{
	if (SLIM_FXP_LT(cSlim_fxp_zero, self->fFaceInfo.fUnits)) {
		SLIM_FXP_MULDIV_SAFE(*out_width, in_size, in_kern->fInfo.fKern, self->fFaceInfo.fUnits);
	} else {
		SLIM_FXP_SET_INT(*out_width, 0);
	}
}

static slim_bool
TSVGDisplay_ItemSetSmooth(TSVGDisplay* self, slim_pix in_item, slim_int in_smooth)
{
	TDisplayStyleWriter writer;
	slim_byte style_val;
	slim_bool ok;

	switch (in_smooth) {
	case SLIM_SVG_DISPLAY_SMOOTH_NONE:
		style_val = SLIM_SVG_COLOR_RENDERING_SPEED;
		break;
	case SLIM_SVG_DISPLAY_SMOOTH_MIDDLE:
		style_val = SLIM_SVG_COLOR_RENDERING_MIDDLE;
		break;
	case SLIM_SVG_DISPLAY_SMOOTH_ECC:
		style_val = SLIM_SVG_COLOR_RENDERING_QUALITY;
		break;
	default:
		SLIM_ASSERT(slim_false);
		style_val = SLIM_SVG_COLOR_RENDERING_QUALITY; /* for safe */
		break;
	}

	TSVGDisplay_StartStyleWrite(self, in_item, &writer);
	TDisplayStyleWriter_MarkWrite(&writer, SLIM_DISPLAYSTYLE_TYPE_PAINT, SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING);
	writer.fPaint.fColorRendering = style_val;
	ok = TSVGDisplay_EndStyleWrite(self, in_item, &writer);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	TSVGDisplay_ItemSetInvalid(self, in_item, SLIM_DISPLAYITEM_VALID_STYLE);

	return slim_true;
}

static slim_bool
TSVGDisplay_SetSmoothTraverse(TSVGDisplay* self, slim_pix in_root, slim_int in_smooth)
{
	TDisplayTreeTraverse trav;
	TDisplayTree* tree;
	slim_pix pix;
	slim_int dir;
	slim_int  item_type;
	slim_bool ok;

	self->fSmooth = in_smooth;

	tree = &(self->fTree);
	TDisplayTreeTraverse_Initialize(&trav, in_root, SLIM_DOWN);
	
	for (;;) {

		TDisplayTreeTraverse_Next(&trav, tree, &pix, &dir);
		
		if (in_root == pix && SLIM_UP == dir) {
			break;
		}

		item_type = TSVGDisplay_ItemType(self, pix);
		if (item_type == SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE) {
			ok = TSVGDisplay_ItemSetSmooth(self, pix, in_smooth);
			if (!ok) {
				SLIM_SVG_TRACE();
				return slim_false;
			}

			TSVGDisplay_PropagateChange(self, pix);
		}

	}

	return slim_true;
}


slim_bool
TSVGDisplay_SetSmooth(TSVGDisplay* self, slim_int in_smooth)
{
	self->fSmooth = in_smooth;
	return TSVGDisplay_SetSmoothTraverse(self, TSVGDisplay_RootItem(self), self->fSmooth);
}


static slim_bool
TSVGDisplay_ItemInitAsRoot(TSVGDisplay* self, slim_pix in_ditem)
{
	TDisplayItem* item;
	slim_bool ok;

	item = TDisplayTree_LockItem(&(self->fTree), in_ditem);
	ok = TDisplayStyle_InitAsRoot(&(item->uBase.fStyle), &(self->fTree));
	TDisplayTree_UnlockItem(&(self->fTree), in_ditem);

	return ok;
}


slim_bool
TSVGDisplay_SetDefaultStyle(TSVGDisplay* self, slim_pix in_ditem)
{
	slim_bool ok;

	ok = TSVGDisplay_ItemInitAsRoot(self, in_ditem);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TSVGDisplay_ItemSetSmooth(self, in_ditem, self->fSmooth);
	return ok;
}

slim_pix
TSVGDisplay_AppendRootItem(TSVGDisplay* self)
{
	slim_bool ok;
	slim_pix  root;
	TFXPTransform ti;

	root = TSVGDisplay_NewRootItem(self);
	if (!root) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	TFXPTransform_SetIdentity(&ti);
	TSVGDisplay_SetItemTransform(self, root, &ti);

	ok = TSVGDisplay_SetItemCoord(self, root, &ti);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_pix_nil; 
	}

	ok = TSVGDisplay_SetDefaultStyle(self, root);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	return root;
}

slim_pix
TSVGDisplay_AppendItem(TSVGDisplay* self, slim_pix in_parent, slim_pix in_before, slim_int in_type)
{
	slim_bool ok;
	slim_pix  pix;
	TDisplayItem *item, *parent;

	pix = TSVGDisplay_NewChildItem(self, in_parent, in_before, in_type);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item   = TDisplayTree_LockItem(&(self->fTree), pix);
	parent = TDisplayTree_LockItem(&(self->fTree), in_parent);

	TSVGBBoxRect_SetNull(&(item->uBase.fBBox));
	TSVGBBoxRect_SetNull(&(item->uBase.fTrfmBBox));

	TFXPTransform_SetIdentity(&(item->uBase.fTransform));
	SLIM_ASSERT(TDisplayItem_IsContainer(parent));

	ok = TDisplayStyle_InitAsChild(&(item->uBase.fStyle), &(self->fTree), &(parent->uBase.fStyle));
	TDisplayTree_UnlockItem(&(self->fTree), in_parent);
	TDisplayTree_UnlockItem(&(self->fTree), pix);

	if (!ok) {
		TSVGDisplay_ItemRemove(self, pix);
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	return pix;
}

void
TSVGDisplay_ClearItem(TSVGDisplay* self, slim_pix in_item, slim_pix in_parent)
{
	slim_bool ok;
	TDisplayItem *item, *parent;

	item   = TDisplayTree_LockItem(&(self->fTree), in_item);
	parent = TDisplayTree_LockItem(&(self->fTree), in_parent);
	SLIM_ASSERT(TDisplayItem_IsContainer(parent));
	ok = TDisplayStyle_InitAsChild(&(item->uBase.fStyle), &(self->fTree), &(parent->uBase.fStyle));
	SLIM_ASSERT(ok);
	TDisplayTree_UnlockItem(&(self->fTree), in_parent);
	TDisplayTree_UnlockItem(&(self->fTree), in_item);
}

slim_pix
TSVGDisplay_AppendTranslateItem(TSVGDisplay *self, slim_pix in_parent, slim_pix in_before)
{
	TFXPTransform tmi;
	slim_pix pix;

	pix = TSVGDisplay_AppendItem(self, in_parent, in_before, SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	TFXPTransform_SetIdentity(&tmi);
	if (!TSVGDisplay_SetItemCoord(self, pix, &tmi)){
		SLIM_SVG_TRACE();
		TSVGDisplay_ItemRemove(self, pix);
		return slim_pix_nil;
	}
	return pix;
}

slim_pix
TSVGDisplay_AppendViewportItem(TSVGDisplay *self, slim_pix in_parent, slim_pix in_before)
{
	TFXPTransform tmi;
	slim_pix pix;

	pix = TSVGDisplay_AppendItem(self, in_parent, in_before, SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT);

	TFXPTransform_SetIdentity(&tmi);
	if (!TSVGDisplay_SetItemCoord(self, pix, &tmi)){
		TSVGDisplay_ItemRemove(self, pix);
		return slim_pix_nil;
	}
	return pix;
}



#ifdef  SLIM_CONFIG_DEBUG

static void
TSVGDisplay_DebugStatus_Clear(TSVGDisplay_Status* self)
{
	slim_memset(self, 0, sizeof(TSVGDisplay_Status));
}

static void
TSVGDisplay_DebugInspect(TSVGDisplay* self, slim_int in_type, void* in_p0, void* in_p1)
{
	TSVGDisplay_Status* status;

	status = &(self->fDebugStatus);
	switch (in_type)
	{
	case SLIM_SVG_DISPLAY_INSPECT_INIT:
		TSVGDisplay_DebugStatus_Clear(status);
		break;
	case SLIM_SVG_DISPLAY_INSPECT_TIDY:
		break;
	case SLIM_SVG_DISPLAY_INSPECT_VALIDATING:
		status->fNumValidate++;
		if (self->fClass->fDebugVerbose) {
			SLIM_DP(("[SVG Debug] Display Validating (%d) : Visit: %d, Skip: %d", status->fNumValidate, status->fNumValidateVisit, status->fNumValidateSkip));
		}
		break;
	case SLIM_SVG_DISPLAY_INSPECT_VALIDATE_START:
		status->fNumValidate      = 0;
		status->fNumValidateSkip  = 0;
		status->fNumValidateVisit = 0;
		status->fValidateStart = slimGetTickCount();
		break;
	case SLIM_SVG_DISPLAY_INSPECT_VALIDATE_END:
		if (self->fClass->fDebugVerbose) {
			slim_int dur;
			dur = slimGetTickCount() - status->fValidateStart;
			SLIM_DP(("[SVG Debug] Display Validated (%d) : Visit: %d, Skip: %d, Time: %d", status->fNumValidate, status->fNumValidateVisit, status->fNumValidateSkip, dur));
		}
		break;
	case SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_DOWN:
		status->fNumValidateVisit++;
		break;
	case SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_SKIP:
		status->fNumValidateSkip++;
		break;
	case SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_UP:
		break;
	case SLIM_SVG_DISPLAY_INSPECT_RENDERING:
		if (0 == status->fNumRender) {
			/* first render : start count wrap! */
			status->fRenderStart = slimGetTickCount();
		}
		status->fNumRender++;
		if (self->fClass->fDebugVerbose) {
			SLIM_DP(("[SVG Debug] Display Rendering (%d) : Visit: %d, Skip: %d, Draw: %d", status->fNumRender, status->fNumRenderVisit, status->fNumRenderSkip, status->fNumRenderDraw));
		}
		break;
	case SLIM_SVG_DISPLAY_INSPECT_RENDER_START:
		status->fNumRender      = 0;
		status->fNumRenderSkip  = 0;
		status->fNumRenderVisit = 0;
		status->fNumRenderDraw  = 0;
		break;
	case SLIM_SVG_DISPLAY_INSPECT_RENDER_END:
		if (self->fClass->fDebugVerbose) {
			slim_int dur, avg;
			dur = slimGetTickCount() - status->fRenderStart;
			status->fTotalRenderTime += dur;
			status->fTotalRenderCount++;
			avg = (status->fTotalRenderTime)/(status->fTotalRenderCount);
			SLIM_DP(("[SVG Debug] Display Rendered (%d) : Visit: %d, Skip: %d, Draw: %d, Time: %d(Average: %d)", status->fNumRender, status->fNumRenderVisit, status->fNumRenderSkip, status->fNumRenderDraw, dur, avg));

		}
		break;
	case SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_VISIT:
		status->fNumRenderVisit++;
		break;
	case SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_DRAW:
		status->fNumRenderDraw++;
		break;
	case SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_SKIP:
		status->fNumRenderSkip++;
		break;
	default:
		break;
	}

	if (self->fClass->fDebugInspectProc) {
		(self->fClass->fDebugInspectProc)(self, in_type, in_p0, in_p1);
	}

}

#else
#define TSVGDisplay_DebugInspect(self, in_type, in_p0, in_p1)
#endif/*SLIM_CONFIG_DEBUG*/

void
SVGDisplay_Initialize(TSVGDisplayClass* in_cls)
{
	in_cls->fCharset = SLIM_CHARSET_UNKNOWN;
	in_cls->fPixelMapClasses = slim_nil; /* should be given later */
	in_cls->fTextDraw = slim_nil;
#ifdef SLIM_CONFIG_DEBUG
	in_cls->fDebugVerbose     = slim_true;
	in_cls->fDebugInspectProc = slim_nil;
#endif
}

void
SVGDisplay_Finalize(TSVGDisplayClass* in_cls)
{
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
SVGDisplay_IsValid(TSVGDisplayClass* in_cls)
{
	return (slim_nil != in_cls->fPixelMapClasses);
}
#endif


static slim_pix
TSVGDisplay_InitNameList(TSVGDisplay* self)
{
	return TDisplayTree_NewItem(&(self->fTree), 1);
}

static void
TSVGDisplay_TidyNameList(TSVGDisplay* self, slim_pix in_pix)
{
	TDisplayTree_Remove(&(self->fTree), in_pix);
}

static slim_pix
TSVGDisplay_InitFontList(TSVGDisplay* self)
{
	return TDisplayTree_NewItem(&(self->fTree), 1);
}

static void
TSVGDisplay_TidyGlyph(TSVGDisplay* self, TDisplayGlyph* in_glyph)
{
	TSVGDisplay_ItemRemove(self, in_glyph->fRoot);
}

static void
TSVGDisplay_TidyFont(TSVGDisplay* self, TDisplayFont* in_font)
{
	slim_pix gpix;
	TDisplayGlyph* glyph;
	
	if (in_font->fGlyphList) {
		gpix = TDisplayTree_FirstChild(&(self->fTree), in_font->fGlyphList);
		while (gpix) {
			/*
			 * manually call tidy and remove instead of using callback 
			 * to make code clear
			 */
			glyph = TDisplayTree_LockGlyph(&(self->fTree), gpix);
			SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_GLYPH == glyph->fType->fID);
			TSVGDisplay_TidyGlyph(self, glyph);
			TDisplayTree_UnlockGlyph(&(self->fTree), gpix);
			TDisplayTree_Remove(&(self->fTree), gpix);
			gpix = TDisplayTree_FirstChild(&(self->fTree), in_font->fGlyphList);
		}
		TDisplayTree_Remove(&(self->fTree), in_font->fGlyphList);
	}

	if (in_font->fKernList) {
		/* kern need no tidy-proc */
		TDisplayTree_Remove(&(self->fTree), in_font->fKernList);
	}

}

static void
TSVGDisplay_TidyFontList(TSVGDisplay* self, slim_pix in_root)
{
	slim_pix child;
	TDisplayFont* font;

	child = TDisplayTree_FirstChild(&(self->fTree), in_root);
	while (child) {
		/* need tidy proc */
		font = TDisplayTree_LockFont(&(self->fTree), child);
		SLIM_ASSERT(SLIM_SVG_DISPLAY_NODE_TYPE_FONT == font->fType->fID);
		TSVGDisplay_TidyFont(self, font);
		TDisplayTree_UnlockFont(&(self->fTree), child);
		TDisplayTree_Remove(&(self->fTree), child);
		child = TDisplayTree_FirstChild(&(self->fTree), in_root);
	}
}


static slim_bool
TSVGDisplay_InitLists(TSVGDisplay* self)
{
	self->fNameList = TSVGDisplay_InitNameList(self);
	if (!self->fNameList) {
		return slim_false;
	}

	self->fFontList = TSVGDisplay_InitFontList(self);
	if (!self->fFontList) {
		TSVGDisplay_TidyNameList(self, self->fNameList);
		return slim_false;
	}

	return slim_true;
}

static void
TSVGDisplay_TidyLists(TSVGDisplay* self)
{
	TSVGDisplay_TidyFontList(self, self->fFontList);
	self->fFontList = slim_pix_nil; /* for safe */
	TSVGDisplay_TidyNameList(self, self->fNameList);
	self->fNameList = slim_pix_nil; /* for safe */
}


slim_bool
TSVGDisplay_Initialize(TSVGDisplayClass* in_cls, TSVGDisplay* self)
{
	slim_bool ret;
	slim_pix  pix;
	TFXPTransform ti;

	SLIM_ASSERT(SVGDisplay_IsValid(in_cls));
	self->fClass  = in_cls;
	self->fTextDC = slim_nil;
	self->fSmooth = SLIM_SVG_DISPLAY_SMOOTH_ECC;
	self->fCurrentFocus = slim_pix_nil;

	ret = SVGDraw_Initialize(&(self->fDrawClass));
	if (!ret) {
		SLIM_SVG_TRACE();
		return slim_false; 
	}
	SLIM_ASSERT((self->fClass->fTextDraw));
	SVGDraw_SetTextDraw(&(self->fDrawClass), (self->fClass->fTextDraw));
	SVGDraw_SetPixelMapClasses(&(self->fDrawClass), in_cls->fPixelMapClasses);

	ret = TDisplayTree_Initialize(&(self->fTree));
	if (!ret) {
		SVGDraw_Finalize(&(self->fDrawClass));
		SLIM_SVG_TRACE();
		return slim_false; 
	}

	ret = TSVGDisplay_InitLists(self);
	if (!ret) {
		TDisplayTree_Finalize(&(self->fTree));
		SVGDraw_Finalize(&(self->fDrawClass));
		SLIM_SVG_TRACE();
		return slim_false; 
	}

	pix = TSVGDisplay_AppendRootItem(self);
	if (!pix) {
		TSVGDisplay_TidyLists(self);
		TDisplayTree_Finalize(&(self->fTree));
		SVGDraw_Finalize(&(self->fDrawClass));
		SLIM_SVG_TRACE();
		return slim_false; 
	}

	TDisplayTree_SetRoot(&(self->fTree), pix);
	
	TFXPTransform_SetIdentity(&ti);
	TSVGDisplay_SetUserTransform(self, &ti);

	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_INIT, slim_nil, slim_nil);

	return slim_true;
}

void
TSVGDisplay_Finalize(TSVGDisplay* self)
{

	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_TIDY, slim_nil, slim_nil);

	TSVGDisplay_ItemRemove(self, TDisplayTree_Root(&(self->fTree)));
	TSVGDisplay_TidyLists(self);
	TDisplayTree_Finalize(&(self->fTree));
	SVGDraw_Finalize(&(self->fDrawClass));
}

slim_pix
TSVGDisplay_FindAscent(TSVGDisplay* self, slim_pix in_item, slim_int in_type)
{
	slim_pix pix;
	
	pix = in_item;

	while (pix) {
		TDisplayItem* item;
		slim_bool found;
		
		item = TDisplayTree_LocateItem(&(self->fTree), pix);
		found = (item->uBase.fType->fID == in_type);
		TDisplayTree_UnlocateItem(&(self->fTree), pix);
		
		if (found) {
			return pix;
		}

		pix = TDisplayTree_Parent(&(self->fTree), pix);
	}

	return slim_pix_nil;
}


slim_pix
TSVGDisplay_AppendScopeItem(TSVGDisplay* self, slim_pix in_parent, slim_pix in_before, TFXPCodeClass* in_ccls, slim_vhandle in_contstr)
{
	slim_pix ret;
	TDisplayItem_Scope* item;

	ret = TSVGDisplay_AppendItem(self, in_parent, in_before, SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE);
	if (!ret) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TDisplayTree_LockItem(&(self->fTree), ret);
	TDisplayScope_Set(&(item->fScope), in_contstr, in_ccls);
	TDisplayItem_SetAttributeValid((TDisplayItem*)item, slim_false);
	TDisplayTree_UnlockItem(&(self->fTree), ret);

	return ret;
}

void
TSVGDisplay_SetItemTranslateXY(TSVGDisplay* self, slim_pix in_item, TFXPQuantity *in_x, TFXPQuantity *in_y)
{
	TDisplayItem_Translate* item;

	item = TDisplayTree_LocateItem(&self->fTree, in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE == item->fType->fID);
	TDisplayItem_SetAttributeValid((TDisplayItem*)item, slim_false);
	item->fX = *in_x;
	item->fY = *in_y;
	TDisplayTree_UnlocateItem(&self->fTree, in_item);
}

slim_int
TSVGDisplay_RootViewport(TSVGDisplay* self, TViewportInfo *out_info)
{
	slim_pix pix;
	slim_int type;

	pix = TSVGDisplay_RootItem(self);
	while (pix) {
		type = TSVGDisplay_ItemType(self, pix);
		if (SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT == type) {
			TSVGDisplay_ItemViewport(self, pix, out_info);
			return SLIM_E_OK;
		}
		pix = TSVGDisplay_FirstChildItem(self, pix);
	}

	return SLIM_E_NOTFOUND;
}

void
TSVGDisplay_ItemViewport(TSVGDisplay* self, slim_pix in_item, TViewportInfo *out_info)
{
	TDisplayItem_Viewport* item;

	item = TDisplayTree_LocateItem(&self->fTree, in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT == item->fType->fID);
	*out_info = item->fViewportInfo;
	TDisplayTree_UnlocateItem(&self->fTree, in_item);
}

void
TSVGDisplay_SetItemViewport(TSVGDisplay* self, slim_pix in_item, TViewportInfo *in_viewport_info)
{
	TDisplayItem_Viewport* item;

	item = TDisplayTree_LocateItem(&self->fTree, in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT == item->fType->fID);
	TDisplayItem_SetAttributeValid((TDisplayItem*)item, slim_false);
	TDisplayItem_SetCoordValid((TDisplayItem*)item, slim_false);
	item->fViewportInfo = *in_viewport_info;
	TDisplayTree_UnlocateItem(&self->fTree, in_item);
}

void
TSVGDisplay_SetItemPAR(TSVGDisplay *self, slim_pix in_dpix, TPreserveAspectRatio* in_par)
{
	TViewportInfo info;

	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT == TSVGDisplay_ItemType(self, in_dpix));

	if (TPreserveAspectRatio_IsNil(in_par)) {
		return;
	}

	TSVGDisplay_ItemViewport(self, in_dpix, &info);
	info.fPreserveAspectRatio = *in_par;
	TSVGDisplay_SetItemViewport(self, in_dpix, &info);
	TSVGDisplay_PropagateChange(self, in_dpix);
}


void
TSVGDisplay_SetItemPort(TSVGDisplay *self, slim_pix in_dpix, TRectInfo* in_port)
{
	TViewportInfo info;

	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT == TSVGDisplay_ItemType(self, in_dpix));

	TSVGDisplay_ItemViewport(self, in_dpix, &info);
	if (!TFXPQuantity_IsNil(&in_port->fX))
		info.fPort.fX = in_port->fX;
	if (!TFXPQuantity_IsNil(&in_port->fY))
		info.fPort.fY = in_port->fY;
	if (!TFXPQuantity_IsNil(&in_port->fWidth))
		info.fPort.fWidth = in_port->fWidth;
	if (!TFXPQuantity_IsNil(&in_port->fHeight))
		info.fPort.fHeight = in_port->fHeight;
	TSVGDisplay_SetItemViewport(self, in_dpix, &info);
	TSVGDisplay_PropagateChange(self, in_dpix);
}

slim_pix
TSVGDisplay_FirstViewportItem(TSVGDisplay *self, slim_pix in_dpix)
{
	slim_pix pix;

	pix = in_dpix;
	while (pix) {
		if (SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT == TSVGDisplay_ItemType(self, pix)) {
			return pix;
		}
		pix = TSVGDisplay_FirstChildItem(self, pix);
	}

	return slim_pix_nil;
}

void
TSVGDisplay_SetItemText(TSVGDisplay* self, slim_pix in_item, TTextPosition* in_pos)
{
	TDisplayItem_Text* item;

	item = TDisplayTree_LocateItem(&self->fTree, in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT == item->fType->fID);
	TDisplayItem_SetAttributeValid((TDisplayItem*)item, slim_false);
	item->fPosition = *in_pos;
	TDisplayTree_UnlocateItem(&self->fTree, in_item);
}

static void
TSVGDisplay_GraphicsShapeX(TSVGDisplay* self, slim_pix in_item, slim_bool in_set, TFXPCode* in_code, TFXPCode* out_code)
{
	TDisplayItem*  item;
	TDisplayGraphics* gr;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == item->uBase.fType->fID);
	TDisplayItem_SetAttributeValid(item, slim_false);
	gr   = TDisplayTree_LocateGraphics(&(self->fTree), item->uGraphics.fGraphics);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_GR_TYPE_SHAPE == gr->uBase.fType->fID);
	if (in_set) {
		/* set */
		gr->uShape.fPath = (*in_code);
	} else {
		/* get */
		(*out_code) = gr->uShape.fPath;
	}
	TDisplayTree_UnlocateGraphics(&(self->fTree), item->uGraphics.fGraphics);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);
}


void
TSVGDisplay_SetGraphicsShape(TSVGDisplay* self, slim_pix in_item, TFXPCode* in_code)
{
	TSVGDisplay_GraphicsShapeX(self, in_item, slim_true, in_code, slim_nil);
}

void
TSVGDisplay_GraphicsShape(TSVGDisplay* self, slim_pix in_item, TFXPCode* in_code)
{
	TSVGDisplay_GraphicsShapeX(self, in_item, slim_false, slim_nil, in_code);
}


void
TSVGDisplay_SetGraphicsImage(TSVGDisplay* self, slim_pix in_item, TWWWImage in_image, TRectInfo* in_rect, TRectInfo* in_viewport)
{
	TDisplayItem*  item;
	TDisplayGraphics* gr;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == item->uBase.fType->fID);
	TDisplayItem_SetAttributeValid(item, slim_false);

	gr   = TDisplayTree_LocateGraphics(&(self->fTree), item->uGraphics.fGraphics);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_GR_TYPE_IMAGE == gr->uBase.fType->fID);

	if (in_image) {
		gr->uImage.fImage = in_image;
	}

	if (in_rect) {
		gr->uImage.fInfo = *in_rect;
	} else {
		TRectInfo_Clear(&(gr->uImage.fInfo));
	}

	SLIM_ASSERT(in_viewport);
	gr->uImage.fViewport = *in_viewport;

	TDisplayTree_UnlocateGraphics(&(self->fTree), item->uGraphics.fGraphics);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);
}

void
TSVGDisplay_SetGraphicsText(TSVGDisplay* self, slim_pix in_item, slim_offlen* in_offlen)
{
	TDisplayItem*  item;
	TDisplayGraphics* gr;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == item->uBase.fType->fID);
	TDisplayItem_SetAttributeValid(item, slim_false);
	gr   = TDisplayTree_LocateGraphics(&(self->fTree), item->uGraphics.fGraphics);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_GR_TYPE_TEXT == gr->uBase.fType->fID);
	if (in_offlen)
		gr->uText.fOfflen   = *in_offlen;

	TDisplayTree_UnlocateGraphics(&(self->fTree), item->uGraphics.fGraphics);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);
}

static void
SVGDisplay_Tree_TidyDisplayItem(TTree* in_tree, slim_pix in_pix, slim_opaque in_ctx)
{
	TSVGDisplay*  self;
	TDisplayItem* item;


	self = (TSVGDisplay*)in_ctx;
	TDisplayTree_DebugInspect(&(self->fTree), SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_REMOVE, in_pix, slim_nil);

	SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, in_pix));

	/* disable focus */
	if (in_pix == TSVGDisplay_CurrentFocus(self)) {
		TSVGDisplay_SetCurrentFocus(self, slim_pix_nil);
	}

	item = TDisplayTree_LockItem(&(self->fTree), in_pix);
	TSVGDisplay_BindUnchainItem(self, in_pix);
	TDisplayStyle_Finalize(&(item->uBase.fStyle), &(self->fTree));
	switch (item->uBase.fType->fID) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
		if (item->uGraphics.fGraphics) {
			TDisplayTree_DebugInspect(&(self->fTree), SLIM_SVG_DISPLAYTREE_INSPECT_GRAPH_REMOVE, in_pix, slim_nil);
			TDisplayTree_Remove(&(self->fTree), item->uGraphics.fGraphics);
		}
		TScreenBoundPixelMap_Finalize(&(item->uGraphics.fCache));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TDisplayTree_UnlockItem(&(self->fTree), in_pix);
}

void
TSVGDisplay_ItemRemove(TSVGDisplay* self, slim_pix in_item)
{
	TDisplayTree_TidyRemove(&(self->fTree), in_item, SVGDisplay_Tree_TidyDisplayItem, (slim_opaque)self);	
}

void
TSVGDisplay_BindRemove(TSVGDisplay *self, slim_pix in_ditem)
{
	SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, in_ditem));
	SLIM_ASSERT(!TDisplayTree_IsChained(&(self->fTree), in_ditem));
	SLIM_ASSERT(!TSVGDisplay_BindFirstItem(self, in_ditem));
	TDisplayTree_Remove(&(self->fTree), in_ditem);
}

void
TSVGDisplay_TidyRemoveAllGlyphRefLists(TSVGDisplay* self, slim_pix in_kern_list)
{
	slim_pix kern_pix;
	TDisplayKern *kern;

	if (slim_pix_nil == in_kern_list) {
		return;
	}

	kern_pix = TDisplayTree_FirstChild(&(self->fTree), in_kern_list);
	while (kern_pix) {
		kern = TDisplayTree_LockKern(&(self->fTree), kern_pix);
		
		if (slim_pix_nil != kern->fInfo.fG1GlyphRefList) {
			TDisplayTree_Remove(&(self->fTree), kern->fInfo.fG1GlyphRefList);
			kern->fInfo.fG1GlyphRefList = slim_pix_nil;
		}
		if (slim_pix_nil != kern->fInfo.fG2GlyphRefList) {
			TDisplayTree_Remove(&(self->fTree), kern->fInfo.fG2GlyphRefList);
			kern->fInfo.fG2GlyphRefList = slim_pix_nil;
		}
		
		TDisplayTree_UnlockKern(&(self->fTree), kern_pix);

		kern_pix = TDisplayTree_Next(&(self->fTree), kern_pix);
	}
}

slim_int
TSVGDisplay_NodeType(TSVGDisplay *self, slim_pix in_item)
{
	TDisplayItem *item;
	slim_int type;

	item = TDisplayTree_LocateItem(&(self->fTree), in_item);
	type = item->uBase.fType->fID;
	TDisplayTree_UnlocateItem(&(self->fTree), in_item);

	return type;
}

slim_bool
TSVGDisplay_NodeIsItem(TSVGDisplay *self, slim_pix in_item)
{
	switch (TSVGDisplay_NodeType(self, in_item)) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
	case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
		return slim_true;
	default:
		return slim_false;
	}
}

slim_bool
TSVGDisplay_NodeIsBind(TSVGDisplay *self, slim_pix in_item)
{
	switch (TSVGDisplay_NodeType(self, in_item)) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_BIND:
		return slim_true;
	default:
		return slim_false;
	}
}

slim_bool
TSVGDisplay_NodeIsGraphics(TSVGDisplay *self, slim_pix in_item)
{
	switch (TSVGDisplay_NodeType(self, in_item)) {
	case SLIM_SVG_DISPLAY_GR_TYPE_SHAPE:
	case SLIM_SVG_DISPLAY_GR_TYPE_IMAGE:
	case SLIM_SVG_DISPLAY_GR_TYPE_TEXT:
		return slim_true;
	default:
		return slim_false;
	}
}

#define TFXPTransform_Copy(self, other) slim_memcpy((self), (other), sizeof(TFXPTransform))

void
TSVGDisplay_SetItemTransform(TSVGDisplay *self, slim_pix in_item, TFXPTransform *in_trfm)
{
	TDisplayItem *item;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	TFXPTransform_Copy(&(item->uBase.fTransform), in_trfm);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);
}

slim_pix
TSVGDisplay_Coord(TSVGDisplay* self, slim_pix in_item)
{
	slim_pix ret;
	TDisplayItem* item;

	item = TDisplayTree_LocateItem(&(self->fTree), in_item);
	ret = item->uBase.fCoord;
	TDisplayTree_UnlocateItem(&(self->fTree), in_item);

	return ret;
}

static slim_pix
TSVGDisplay_CoordOwner(TSVGDisplay* self, slim_pix in_coord)
{
	slim_pix ret;
	TDisplayCoord* coord; 

	coord = TDisplayTree_LocateCoord(&(self->fTree), in_coord);
	ret = coord->fOwner;
	TDisplayTree_UnlocateCoord(&(self->fTree), in_coord);

	return ret;
}

slim_bool
TSVGDisplay_SetItemCoord(TSVGDisplay* self, slim_pix in_item, TFXPTransform* in_trfm)
{
	slim_bool ok;
	TDisplayItem* item;
	TDisplayCoord* coord;

	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_item);
	if (!item->uBase.fCoord ||
		in_item != TSVGDisplay_CoordOwner(self, item->uBase.fCoord)) {
		slim_pix pix;

		pix = TDisplayTree_BagNewItem(&(self->fTree), sizeof(TDisplayCoord));
		if (!pix) {
			ok = slim_false;
			goto finish;
		}

		coord = TDisplayTree_LocateCoord(&(self->fTree), pix);
		coord->fOwner = in_item;
		TDisplayTree_UnlocateCoord(&(self->fTree), pix);

		item->uBase.fCoord = pix;
	}

	SLIM_ASSERT(item->uBase.fCoord);
	coord = TDisplayTree_LocateCoord(&(self->fTree), item->uBase.fCoord);
	SLIM_ASSERT(coord->fOwner == in_item);
	coord->fLocal = (*in_trfm);
	TDisplayTree_UnlocateCoord(&(self->fTree), item->uBase.fCoord);
	TDisplayItem_SetCoordValid(item, slim_false);
	ok = slim_true;

 finish:
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_item);
	return ok;
}

#ifdef SLIM_CONFIG_DEBUG
void
TSVGDisplay_SetDebugBoundName(TSVGDisplay* self, slim_pix in_ditem, slim_split_ss* in_name)
{
	TDisplayItem* item;

	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_ditem);
	item->uBase.fDebugBoundName = *in_name;
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_ditem);
}

void
TSVGDisplay_DebugBoundName(TSVGDisplay* self, slim_pix in_ditem, slim_split_ss* out_name)
{
	TDisplayItem* item;

	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_ditem);
	*out_name = item->uBase.fDebugBoundName;
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_ditem);
}
#endif

void
TSVGDisplay_StartStyleRead(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleReader* out_reader)
{
	TDisplayItem* item;

	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_ditem);
	TDisplayStyleReader_Start(out_reader, &(self->fTree), &(item->uBase.fStyle), SLIM_DISPLAYSTYLE_TYPE_ALL);
}

void
TSVGDisplay_EndStyleRead(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleReader* in_reader)
{
	TDisplayStyleReader_End(in_reader);
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_ditem);
}

void
TSVGDisplay_StartStyleWrite(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleWriter* out_writer)
{
	TDisplayItem* item;

	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_ditem);
	TDisplayStyleWriter_Start(out_writer, &(self->fTree), &(item->uBase.fStyle));
}

slim_bool
TSVGDisplay_EndStyleWrite(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleWriter* in_writer)
{
	slim_bool ok;

	ok = TDisplayStyleWriter_End(in_writer);
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_ditem);

	return ok;
}

void
TSVGDisplay_PropagateChange(TSVGDisplay* self, slim_pix in_ditem)
{
	slim_pix pix, parent;
	pix = in_ditem;

	while (pix) {
#if 0 /* ugh! keep original style as subsequent 'NOTICE' comment */
		slim_bool     found_changed;
#endif
		TDisplayItem* item;

		item = TDisplayTree_LocateDisplayItem(&(self->fTree), pix);
#if 0
		if (TDisplayItem_IsSubtreeChanged(item)) {
			found_changed = (pix != in_ditem); 
		} else {
			TDisplayItem_SetSubtreeChanged(item);
			found_changed = slim_false; 
		}
#else
		if (!TDisplayItem_IsSubtreeChanged(item)) {
			TDisplayItem_SetSubtreeChanged(item);
		}
#endif
		TDisplayTree_UnlocateDisplayItem(&(self->fTree), pix);

#if 0 /* NOTICE: disable this statement may have performance problem */
		if (found_changed) {
			break;
		}
#endif

		parent = TDisplayTree_Parent(&(self->fTree), pix);
		if (!parent) {
			if (pix != TSVGDisplay_RootItem(self)) {
				/* other than main trunk is changed (including glyph).
				 * validate all node ...
				 */
				TSVGDisplay_ItemSetInvalid(self, TSVGDisplay_RootItem(self), SLIM_DISPLAYITEM_VALID_ALL);
			}
		}

		pix = parent;
	}
}

slim_pix
TSVGDisplay_RootScope(TSVGDisplay* self)
{
	slim_pix  pix;
	pix = TDisplayTree_Root(&(self->fTree)); /* ground-root */
	pix = TDisplayTree_FirstChild(&(self->fTree), pix); /* root scope */
	return pix;														 
}

void
TSVGDisplay_SetRootTransform(TSVGDisplay* self, slim_pix in_root, TFXPTransform* in_tm)
{
	slim_pix cpix;
	TDisplayCoord* coord;
	TDisplayItem*  item;
	
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT == TSVGDisplay_ItemType(self, in_root));
	SLIM_ASSERT(slim_pix_nil == TDisplayTree_Parent(&(self->fTree), in_root));

	/*
	 * root coordinate must be updated by hand, 
	 * because root has no parent and should keep clean.
	 */	
	cpix = TSVGDisplay_Coord(self, in_root);

	coord = TDisplayTree_LocateCoord(&(self->fTree), cpix);
	TDisplayCoord_UpdateTransform(coord, in_tm);
	TDisplayTree_UnlocateCoord(&(self->fTree), cpix);

	item  = TDisplayTree_LocateDisplayItem(&(self->fTree), in_root);
	TDisplayItem_SetCoordValid(item, slim_false);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_root);
}


void
TSVGDisplay_SetUserTransform(TSVGDisplay* self, TFXPTransform* in_user_trfm)
{
	TSVGDisplay_SetRootTransform(self, TSVGDisplay_RootItem(self), in_user_trfm);
	self->fUserTransform = *in_user_trfm;
}

slim_bool
TSVGDisplay_HasContent(TSVGDisplay* self)
{
	return (slim_pix_nil != TSVGDisplay_RootScope(self));
}

void
TSVGDisplay_ItemSetInvalid(TSVGDisplay* self, slim_pix in_ditem, slim_word in_flg)
{
	TDisplayItem* item;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_ditem);
	TDisplayItem_SetValidX(item, slim_false, in_flg);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_ditem);
}


static slim_bool
TSVGDisplay_IsItemValidated(TSVGDisplay* self, slim_pix in_dpix)
{
	slim_bool ok;
	TDisplayItem* item;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_dpix);
	ok = TDisplayItem_IsValidated(item);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_dpix);

	return ok;
}

static void
TSVGDisplay_ItemSetValid(TSVGDisplay* self, slim_pix in_pix)
{
	TDisplayItem *item;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_pix);
	TDisplayItem_SetAllValid(item, slim_true);
	TDisplayItem_SetSubtreeValidated(item);
	TDisplayStyle_SetValid(&(item->uBase.fStyle));
	SLIM_ASSERT(TDisplayItem_IsValidated(item));
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_pix);
}


slim_bool
TSVGDisplay_IsValidated(TSVGDisplay* self)
{
	return TSVGDisplay_IsItemValidated(self, TSVGDisplay_RootItem(self));
}

static slim_pix
TSVGDisplay_BindListener(TSVGDisplay* self, slim_pix in_bind)
{
	TDisplayItem* item;
	slim_pix pix;

	SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, in_bind));
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_bind);
	pix = item->uBind.fListener;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_bind);
	
	return pix;
}

static void
TSVGDisplay_BindSetListener(TSVGDisplay* self, slim_pix in_bind, slim_pix in_lsn)
{
	TDisplayItem* item;

	SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, in_bind));
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_bind);
	item->uBind.fListener = in_lsn;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_bind);
}

void
TSVGDisplay_BindChainItem(TSVGDisplay* self, slim_pix in_bind, slim_pix in_item)
{
	slim_pix head;
	TDisplayItem* item;

	SLIM_ASSERT(in_bind);

	SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, in_bind));
	SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, in_item));

	/* replace head of bind-list */
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_bind);
	head = item->uBind.fHead;
	item->uBind.fHead = in_item;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_bind);

	/* new item is inserted head of the list */
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	SLIM_ASSERT(!item->uBase.fBind);
	SLIM_ASSERT(!item->uBase.fBindNext);
	SLIM_ASSERT(!item->uBase.fBindPrev);
	item->uBase.fBind     = in_bind;
	item->uBase.fBindPrev = slim_pix_nil;
	item->uBase.fBindNext = head;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);

	/* old head is follow after in_item */
	if (head) {
		SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, head));
		item = TDisplayTree_LocateDisplayItem(&(self->fTree), head);
		SLIM_ASSERT(item->uBase.fBind == in_bind);
		SLIM_ASSERT(!item->uBase.fBindPrev);
		item->uBase.fBindPrev = in_item;
		TDisplayTree_UnlocateDisplayItem(&(self->fTree), head);
	}
}


void
TSVGDisplay_BindUnchainItem(TSVGDisplay* self, slim_pix in_item)
{
	slim_pix prev, next, bind;
	TDisplayItem* item;

	SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, in_item));
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	bind = item->uBase.fBind;
	prev = item->uBase.fBindPrev;
	next = item->uBase.fBindNext;
	item->uBase.fBind     = slim_pix_nil;
	item->uBase.fBindPrev = slim_pix_nil;
	item->uBase.fBindNext = slim_pix_nil;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);

	if (!bind) {
		/* unbound item : root, scope, etc. */
		SLIM_ASSERT(!prev);
		SLIM_ASSERT(!next);
		return;
	}

	SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, bind));
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), bind);
	if (item->uBind.fHead == in_item) {
		SLIM_ASSERT(!prev);
		item->uBind.fHead = next;
	}
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), bind);

	if (next) {
		SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, next));
		item = TDisplayTree_LocateDisplayItem(&(self->fTree), next);
		SLIM_ASSERT(item->uBase.fBind     == bind);
		SLIM_ASSERT(item->uBase.fBindPrev == in_item);
		item->uBase.fBindPrev = prev;
		TDisplayTree_UnlocateDisplayItem(&(self->fTree), next);
	}

	if (prev) {
		SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, prev));
		item = TDisplayTree_LocateDisplayItem(&(self->fTree), prev);
		SLIM_ASSERT(item->uBase.fBind     == bind);
		SLIM_ASSERT(item->uBase.fBindNext == in_item);
		item->uBase.fBindNext = next;
		TDisplayTree_UnlocateDisplayItem(&(self->fTree), prev);
	}
}

void
TSVGDisplay_BindRemoveItems(TSVGDisplay* self, slim_pix in_list, TRect *out_dirty)
{
	slim_pix item, parent;
	TRect bound;

	TRect_SetXYWH(out_dirty, 0,0,0,0);
	item = TSVGDisplay_BindFirstItem(self, in_list);
	while (item) {
		TSVGDisplay_ItemScreenBound(self, item, &bound);
		TRect_UnionRect(out_dirty, &bound, out_dirty);
		parent = TSVGDisplay_ParentItem(self, item);
		TSVGDisplay_ItemSetInvalid(self, parent, SLIM_DISPLAYITEM_VALID_ALL);
		TSVGDisplay_PropagateChange(self, parent);
		TSVGDisplay_ItemRemove(self, item);
		item = TSVGDisplay_BindFirstItem(self, in_list);
	}
}

slim_pix
TSVGDisplay_ItemBind(TSVGDisplay* self, slim_pix in_item)
{
	slim_pix bind;
	TDisplayItem* item;

	SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, in_item));
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	bind = item->uBase.fBind;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);

	return bind;
}

slim_pix
TSVGDisplay_BindFirstItem(TSVGDisplay* self, slim_pix in_bind)
{
	TDisplayItem* item;
	slim_pix ret;
	/* note that this method allow nil for convenience. special case ! */
	if (in_bind) {
		SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, in_bind));
		item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_bind);
		ret  = item->uBind.fHead;
		TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_bind);
		return ret;
	} else {
		return slim_pix_nil;
	}
}

slim_pix
TSVGDisplay_BindNextItem(TSVGDisplay* self, slim_pix in_bind, slim_pix in_item)
{
	slim_pix next;
	TDisplayItem* item;

	SLIM_ASSERT(TSVGDisplay_NodeIsItem(self, in_item));
	SLIM_ASSERT(TSVGDisplay_NodeIsBind(self, in_bind));
	SLIM_ASSERT(in_bind == TSVGDisplay_ItemBind(self, in_item));

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item);
	next = item->uBase.fBindNext;
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item);

	SLIM_ASSERT(slim_pix_nil == next || TSVGDisplay_NodeIsItem(self, next));

	return next;
}

/*
 * text cursor
 */
void
TDisplayTextCursor_Set(TDisplayTextCursor* self, TTextPosition* in_pos)
{
	SLIM_FXP_SET_INT(self->fStartX, 0);
	SLIM_FXP_SET_INT(self->fStartY, 0);
	SLIM_FXP_SET_INT(self->fPositionX, 0);
	SLIM_FXP_SET_INT(self->fPositionY, 0);

	self->fState = SLIM_SVG_DISPLAY_TEXT_CURSOR_END;
	self->fPosList  = *in_pos; /* shallow copy to avoid keep item locked */
	self->fCharset = SLIM_CHARSET_UNKNOWN; /* given later */
	self->fOneByOne = slim_false; /* default */
	self->fIndex = 0; /* need one MoveNext() to ready */
	SLIM_SVG_OFFLEN_SET(self->fContentRange, 0, 0);
}

void
TDisplayTextCursor_SetText(TDisplayTextCursor* self, slim_int in_charset, slim_offlen* in_offlen)
{
	/* text can be set only at starting */
	SLIM_ASSERT(!TDisplayTextCursor_IsProgress(self));
	self->fCharset = in_charset;
	self->fContentRange = *in_offlen;
}

static slim_bool
TDisplayTextCursor_RequireOne(TDisplayTextCursor* self, TFXPCodeClass* in_ccls)
{
	slim_int err, i;
	slim_fxp val;

	i = self->fIndex;

	err = TTextPosition_XAt(&(self->fPosList), in_ccls, i + 1, &val);
	if (SLIM_E_OK == err) {
		return slim_true;
	}

	err = TTextPosition_YAt(&(self->fPosList), in_ccls, i + 1, &val);
	if (SLIM_E_OK == err) {
		return slim_true;
	}

	err = TTextPosition_DXAt(&(self->fPosList), in_ccls, i + 1, &val);
	if (SLIM_E_OK == err) {
		return slim_true;
	}

	err = TTextPosition_DYAt(&(self->fPosList), in_ccls, i + 1, &val);
	if (SLIM_E_OK == err) {
		return slim_true;
	}

	err = TTextPosition_RotateAt(&(self->fPosList), in_ccls, i, &val);
	if (SLIM_E_OK == err) {
		return slim_true;
	}

	return slim_false;
}

static void
TDisplayTextCursor_PositionAt(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_int in_i, slim_fxp* out_x, slim_fxp* out_y, slim_fxp* out_r)
{
	slim_int err;
	slim_fxp x, y, dx, dy, rotate, val;

	err = TTextPosition_XAt(&(self->fPosList), in_ccls, in_i, &val);
	if (SLIM_E_OK == err) {
		x = val;
	} else {
		x = self->fPositionX;
	}

	err = TTextPosition_YAt(&(self->fPosList), in_ccls, in_i, &val);
	if (SLIM_E_OK == err) {
		y = val;
	} else {
		y = self->fPositionY;
	}

	err = TTextPosition_DXAt(&(self->fPosList), in_ccls, in_i, &val);
	if (SLIM_E_OK == err) {
		dx = val;
	} else {
		SLIM_FXP_SET_INT(dx, 0);
	}

	err = TTextPosition_DYAt(&(self->fPosList), in_ccls, in_i, &val);
	if (SLIM_E_OK == err) {
		dy = val;
	} else {
		SLIM_FXP_SET_INT(dy, 0);
	}

	err = TTextPosition_RotateAt(&(self->fPosList), in_ccls, in_i, &val);
	if (SLIM_E_OK == err) {
		rotate = val;
	} else {
		SLIM_FXP_SET_INT(rotate, 0);
	}

	SLIM_FXP_ADD(*out_x, x, dx);
	SLIM_FXP_ADD(*out_y, y, dy);
	*out_r = rotate;
}

static slim_int
TDisplayTextCursor_XAt(TDisplayTextCursor *self, TFXPCodeClass *in_ccls)
{
	slim_fxp val;

	SLIM_ASSERT(0 <= self->fIndex);
	return TTextPosition_XAt(&(self->fPosList), in_ccls, self->fIndex, &val);
}

void
TDisplayTextCursor_CurrentPosition(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_fxp* out_x, slim_fxp* out_y, slim_fxp* out_r)
{
	SLIM_ASSERT(0 <= self->fIndex);
	TDisplayTextCursor_PositionAt(self, in_ccls, self->fIndex, out_x, out_y, out_r);
}

static slim_int
DisplayTextCursor_FirstCharBytes(slim_vhandle in_content, slim_offlen* in_offlen, slim_int in_chset)
{
	slim_int err;
	slim_int len;
	TI18NString str;
	TI18NStringIterator itr;
	slim_char* s;
	
	SLIM_ASSERT(0 < in_offlen->len);

	s = slim_vhandle_lock(in_content);
	TI18NString_Init(&str, s + in_offlen->off, in_offlen->len, in_chset);
	TI18NString_Head(&str, &itr);
	err = TI18NStringIterator_Next(&itr);
	len = TI18NStringIterator_Offset(&itr);
	slim_vhandle_unlock(in_content);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE(); /* how care ? */
		return 1;
	}

	SLIM_ASSERT(0 < len && len <= in_offlen->len);

	return len;
}

void
TDisplayTextCursor_CurrentContent(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_vhandle in_content, slim_offlen* out_offlen)
{
	slim_int bytes;

	SLIM_ASSERT(!TDisplayTextCursor_IsEOL(self));

	if (self->fOneByOne || TDisplayTextCursor_RequireOne(self, in_ccls)) {
		bytes = DisplayTextCursor_FirstCharBytes(in_content, &(self->fContentRange), self->fCharset);
		out_offlen->off = self->fContentRange.off;
		out_offlen->len = bytes;
	} else {
		*out_offlen = self->fContentRange;
	}
}

/* peek for kerning lookup */
void
TDisplayTextCursor_NextContent(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_vhandle in_content, slim_offlen* out_offlen)
{
	slim_int    next_bytes;
	slim_offlen curr, left;

	SLIM_ASSERT(!TDisplayTextCursor_IsEOL(self));
	SLIM_ASSERT(self->fOneByOne);

	TDisplayTextCursor_CurrentContent(self, in_ccls, in_content, &curr);
	left.off = curr.off + curr.len;
	left.len = self->fContentRange.len - curr.len;
	if (left.len <= 0) {
		SLIM_SVG_OFFLEN_SET(*out_offlen, 0, 0);
		return;
	}

	next_bytes = DisplayTextCursor_FirstCharBytes(in_content, &left, self->fCharset);
	SLIM_SVG_OFFLEN_SET(*out_offlen, left.off, next_bytes);
}

void
TDisplayTextCursor_MoveNext(TDisplayTextCursor* self, slim_int in_consumed_len, slim_fxp in_last_x, slim_fxp in_last_y, slim_fxp in_width)
{
	SLIM_ASSERT(!TDisplayTextCursor_IsEOL(self));

	if (0 == self->fIndex) {
		/* store first position for anchoring */
		self->fStartX = in_last_x;
		self->fStartY = in_last_y;
	}

	/* consume range */
	SLIM_ASSERT(in_consumed_len <= self->fContentRange.len);
	self->fContentRange.off += in_consumed_len;
	self->fContentRange.len -= in_consumed_len;
	/* forward position */
	SLIM_FXP_ADD(self->fPositionX, in_last_x, in_width);
	self->fPositionY = in_last_y;
	self->fIndex++;
}

void
TDisplayTextRender_Clear(TDisplayTextRender* self)
{
	self->fState = SLIM_SVG_DISPLAY_TEXT_RENDER_END;
	self->fText  = slim_pix_nil;
}

void
TDisplayTextRender_Start(TDisplayTextRender* self, TDisplayTree* in_tree, slim_pix in_graphics)
{
	self->fState = SLIM_SVG_DISPLAY_TEXT_RENDER_PROGRESS;
	self->fText  = TDisplayTree_FirstChild(in_tree, in_graphics);
}

void
TDisplayTextRender_End(TDisplayTextRender* self)
{
	TDisplayTextRender_Clear(self);
}

void
TDisplayTextRender_Next(TDisplayTextRender* self, TDisplayTree* in_tree)
{
	self->fText  = TDisplayTree_Next(in_tree, self->fText);
}

/*
 * state
 */
static slim_bool
TDisplayState_WholeVisited(TDisplayState* self)
{
	if (!self->fRoot) {
		return slim_true; /* has no content */
	} else {
		return TDisplayTreeTraverse_Visited(&(self->fTrav), self->fRoot, SLIM_UP);
	}
}

static void
TDisplayState_InvalidateArea(TDisplayState* self, TRect* in_area)
{
	TRect_UnionRect(&(self->fInvalArea), in_area, &(self->fInvalArea));
}

static void
TDisplayState_Clear(TDisplayState* self)
{
	slim_memset(self, 0, sizeof(TDisplayState));
	self->fState  = SLIM_DISPLAY_STATE_NONE;
}

static void
TDisplayState_Start(TDisplayState* self, slim_int in_state, slim_word in_attr, slim_pix in_root, slim_int in_width, slim_int in_height)
{
	SLIM_ASSERT(SLIM_DISPLAY_STATE_NONE == self->fState);

	self->fState = in_state;
	self->fAttr  = in_attr;
	self->fRoot = in_root;
	TDisplayTreeTraverse_Initialize(&(self->fTrav), self->fRoot, SLIM_DOWN);
	TRect_SetXYWH(&(self->fInvalArea), 0,0,0,0);
	self->fWidth  = in_width;
	self->fHeight = in_height;
	self->fTextDepth = 0;
}

#define TDisplayState_End(self) TDisplayState_Clear(self)
#define TDisplayState_IsNone(self) (SLIM_DISPLAY_STATE_NONE == (self)->fState)
#define TDisplayState_IsValidating(self) (SLIM_DISPLAY_STATE_VALIDATING == (self)->fState)
#define TDisplayState_IsRendering(self) (SLIM_DISPLAY_STATE_RENDERING == (self)->fState)

slim_bool
TSVGDisplay_StateWholeVisited(TSVGDisplay* self, TDisplayState* in_state)
{
	return TDisplayState_WholeVisited(in_state);
}


void
TSVGDisplay_StateInvalidateArea(TSVGDisplay* self, TDisplayState* in_state, TRect* in_area)
{
	TDisplayState_InvalidateArea(in_state, in_area);
}

void
TSVGDisplay_StateInvalidArea(TSVGDisplay* self, TDisplayState* in_state, TRect* out_area)
{
	(*out_area) = in_state->fInvalArea;
}

void
TSVGDisplay_StateClear(TSVGDisplay* self, TDisplayState* in_state)
{
	TDisplayState_Clear(in_state);
}


void
TSVGDisplay_StartValidate(TSVGDisplay* self, TDisplayState* in_state, slim_int in_width, slim_int in_height)
{
	TDisplayItem *item;
	slim_pix root;

	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_VALIDATE_START, in_state, slim_nil);
	TDisplayState_Start(in_state, SLIM_DISPLAY_STATE_VALIDATING, SLIM_DISPLAY_STATE_ATTR_NONE, TSVGDisplay_RootScope(self), in_width, in_height);

	root = TSVGDisplay_RootItem(self);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT == TSVGDisplay_ItemType(self, root));
	item = TDisplayTree_LocateDisplayItem(&(self->fTree), root);
	TRect_SetXYWH(&(item->uRoot.fScreenBound), 0,0,0,0);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), root);
}

void
TSVGDisplay_EndValidate(TSVGDisplay* self, TDisplayState* in_state)
{
	slim_pix tree_root;

	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_VALIDATE_END, in_state, slim_nil);
	SLIM_ASSERT(TDisplayState_IsValidating(in_state));

	if (in_state->fRoot && TDisplayTreeTraverse_Visited(&(in_state->fTrav), in_state->fRoot, SLIM_UP)) {
		tree_root = TDisplayTree_Parent(&(self->fTree), in_state->fRoot);
		SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT == TSVGDisplay_ItemType(self, tree_root));
		SLIM_ASSERT(slim_pix_nil == TDisplayTree_Parent(&(self->fTree), tree_root));
		TSVGDisplay_ItemSetValid(self, tree_root);
	}

	TDisplayState_End(in_state);
}

void
TSVGDisplay_StartRender(TSVGDisplay* self, TDisplayState* in_state, slim_int in_width, slim_int in_height)
{
	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_RENDER_START, in_state, slim_nil);
	SLIM_ASSERT(TDisplayState_IsNone(in_state));
	TDisplayState_Start(in_state, SLIM_DISPLAY_STATE_RENDERING, SLIM_DISPLAY_STATE_ATTR_NONE, TSVGDisplay_RootScope(self), in_width, in_height);
}

void
TSVGDisplay_EndRender(TSVGDisplay* self, TDisplayState* in_state)
{
	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_RENDER_END, in_state, slim_nil);
	SLIM_ASSERT(TDisplayState_IsRendering(in_state));
	TDisplayState_End(in_state);
}

/*
 * context
 */
static void
TSVGDisplay_ContextSetScope(TSVGDisplay* self,	TDisplayContext* in_ctx, slim_pix in_scope_pix)
{
	TDisplayItem* item;

	in_ctx->fScopeItem = in_scope_pix;
	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_scope_pix);
	SLIM_ASSERT(item->uBase.fType->fID == SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE);
	in_ctx->fScope = item->uScope.fScope;
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_scope_pix);

}

static void
TSVGDisplay_ContextClearScope(TSVGDisplay* self, TDisplayContext* in_ctx)
{
	in_ctx->fScopeItem     = slim_pix_nil;
	TDisplayScope_Set(&(in_ctx->fScope), slim_nil, slim_nil);
}

static void
TSVGDisplay_ContextUpdateScope(TSVGDisplay* self, TDisplayContext* in_ctx, slim_pix in_scope_pix)
{
	if (in_scope_pix) {
		TSVGDisplay_ContextSetScope(self,	in_ctx, in_scope_pix);
	} else {
		TSVGDisplay_ContextClearScope(self, in_ctx);
	}
}

static void
TSVGDisplay_ContextSetViewport(TSVGDisplay* self, TDisplayContext* in_ctx, slim_pix in_viewport_pix)
{
	TDisplayItem* item;

	in_ctx->fViewportItem = in_viewport_pix;
	item = TDisplayTree_LockDisplayItem(&(self->fTree), in_viewport_pix);
	SLIM_ASSERT(item->uBase.fType->fID == SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT);
	/* TODO: consider rounding scheme */
	in_ctx->fViewportSize.fX = item->uViewport.fActual.fWidth;
	in_ctx->fViewportSize.fY = item->uViewport.fActual.fHeight;
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_viewport_pix);
}

static void
TSVGDisplay_ContextClearViewport(TSVGDisplay* self, TDisplayContext* in_ctx)
{
	in_ctx->fViewportItem = slim_pix_nil;
	TFXPTuple_SetInt(&in_ctx->fViewportSize, in_ctx->fState->fWidth, in_ctx->fState->fHeight);
}

static void
TSVGDisplay_ContextUpdateViewport(TSVGDisplay* self, TDisplayContext* in_ctx, slim_pix in_viewport_pix)
{
	if (in_viewport_pix) {
		TSVGDisplay_ContextSetViewport(self, in_ctx, in_viewport_pix);

	} else {
		TSVGDisplay_ContextClearViewport(self, in_ctx);
	}
}

static slim_pix
TSVGDisplay_FindFontStyle(TSVGDisplay* self, TDisplayScope* in_scope, TDisplayStyle* in_style)
{
	slim_pix ret;
	TDisplayName* name;
	TDisplayStyleReader reader;

	TDisplayStyleReader_Start(&reader, &(self->fTree), in_style, SLIM_DISPLAYSTYLE_TYPE_FONT);
	if (reader.fFont->fFontFamily) {
		name = TDisplayTree_LockName(&(self->fTree), reader.fFont->fFontFamily);
		ret = TSVGDisplay_FindFont(self, in_scope, name->fName, name->fLen, reader.fFont->fFontSize, reader.fFont->fFontSizeAdjust, reader.fFont->fFontStretch, reader.fFont->fFontStyle, reader.fFont->fFontVariant, reader.fFont->fFontWeight); 
		TDisplayTree_UnlockName(&(self->fTree), reader.fFont->fFontFamily);
	} else {
		ret = slim_pix_nil;
	}
	TDisplayStyleReader_End(&reader);

	return ret;
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TSVGDisplay_ContextIsValid(TSVGDisplay* self, TDisplayContext* in_context, slim_pix in_dpix)
{
	slim_pix  start, scope, viewport;
	slim_bool incl_self;

	incl_self = (SLIM_DOWN == in_context->fState->fTrav.fDirection);
	if (incl_self) {
		start = in_dpix;
	} else {
		start = TDisplayTree_Parent(&(self->fTree), in_dpix);
	}

	scope    = TSVGDisplay_FindAscent(self, start, SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE);
	viewport = TSVGDisplay_FindAscent(self, start, SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT);

	return (in_context->fViewportItem == viewport &&
			in_context->fScopeItem    == scope);
}
#endif


static void
TSVGDisplay_ContextResume(TSVGDisplay* self, TDisplayContext* out_ctx, TDisplayState* in_state, TPixelMapView* in_target, slim_int in_target_sz)
{
	slim_pix  pix, find_start;
	slim_bool incl_self;

	SLIM_ASSERT(in_state->fTrav.fPix);

	out_ctx->fViewList = in_target;
	out_ctx->fNumViews = in_target_sz;
	out_ctx->fState = in_state;

	incl_self = (((in_state->fTrav.fDirection == SLIM_DOWN)  
				  && (in_state->fTrav.fVisited))
				 || ((in_state->fTrav.fDirection == SLIM_UP) 
					 && (!in_state->fTrav.fVisited)));
		
	if (incl_self) {
		find_start = in_state->fTrav.fPix;
	} else {
		find_start = TSVGDisplay_ParentItem(self, in_state->fTrav.fPix);
	}

	pix = TSVGDisplay_FindAscent(self, find_start, SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE);
	TSVGDisplay_ContextUpdateScope(self, out_ctx, pix);
	pix = TSVGDisplay_FindAscent(self, find_start, SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT);
	TSVGDisplay_ContextUpdateViewport(self, out_ctx, pix);
}

static void
TSVGDisplay_ContextSuspend(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayState* in_state)
{
	slim_pix pix;

	SLIM_ASSERT(in_ctx->fState == in_state);

	pix = in_ctx->fState->fTrav.fPix;
	while (pix) {
		/* TODO: keep state consistent */
		pix = TDisplayTree_Parent(&(self->fTree), pix);
	}

	in_ctx->fState = slim_nil; /* for safe */
}

/*
 * per-item cookie
 */
struct TDisplayItemContext_ {
	TDisplayItem*       fItem;
	TDisplayStyleReader fStyleReader;
};
typedef struct TDisplayItemContext_ TDisplayItemContext;

#define TDisplayItemContext_Clear(self) slim_memset((self), 0, sizeof(TDisplayItemContext));
#define TDisplayItemContext_TypeID(self) ((self)->fItem->uBase.fType->fID)

static void
TSVGDisplay_LockItemContext(TSVGDisplay* self, slim_pix in_pix, TDisplayItemContext* out_ctx)
{
	out_ctx->fItem  = TDisplayTree_LockDisplayItem(&(self->fTree), in_pix);
	TDisplayStyleReader_Start(&(out_ctx->fStyleReader), &(self->fTree), &(out_ctx->fItem->uBase.fStyle), SLIM_DISPLAYSTYLE_TYPE_ALL);
}

static void
TSVGDisplay_UnlockItemContext(TSVGDisplay* self, slim_pix in_pix, TDisplayItemContext* in_ctx)
{
	TDisplayStyleReader_End(&(in_ctx->fStyleReader));
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_pix);
	TDisplayItemContext_Clear(in_ctx);
}


/*
 * property derive
 */
void
TSVGDisplay_Validate_DeriveInvalid(TSVGDisplay* self, TDisplayItem* in_item, TDisplayItem* in_parent)
{
	/* invalidate all but parent's */
	TDisplayItem_SetValidX(in_item, slim_false, ~(in_parent->uBase.fValid));
}

void
TSVGDisplay_ItemViewTransform(TSVGDisplay *self, slim_pix in_item_pix, TFXPTransform *out_trfm)
{
	TDisplayItem *item;
	TDisplayCoord *crd;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item_pix);
	crd = TDisplayTree_LocateCoord(&self->fTree, item->uBase.fCoord);
	*out_trfm = crd->fView;
	TDisplayTree_UnlocateCoord(&self->fTree, item->uBase.fCoord);
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item_pix);
}

void
TSVGDisplay_ItemLocalTransform(TSVGDisplay *self, slim_pix in_item_pix, TFXPTransform *out_trfm)
{
	TDisplayItem *item;
	TDisplayCoord *crd;

	TFXPTransform_SetIdentity(out_trfm);

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), in_item_pix);
	switch (item->uBase.fType->fID) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
		ViewportInfo_Transform(&item->uViewport.fResolved, &item->uViewport.fActual, out_trfm);
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE: 
		TFXPTransform_SetTranslate(out_trfm, item->uTranslate.fActual.fX, item->uTranslate.fActual.fY);
		crd = TDisplayTree_LocateCoord(&self->fTree, item->uBase.fCoord);
		TFXPTransform_SetAccumulate(out_trfm, &crd->fLocal, out_trfm);
		TDisplayTree_UnlocateCoord(&self->fTree, item->uBase.fCoord);
		break;
	default:
		SLIM_ASSERT(slim_pix_nil != item->uBase.fCoord);
		crd = TDisplayTree_LocateCoord(&self->fTree, item->uBase.fCoord);
		SLIM_ASSERT(in_item_pix == crd->fOwner);
		*out_trfm = crd->fLocal;
		TDisplayTree_UnlocateCoord(&self->fTree, item->uBase.fCoord);
		break;
	}
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), in_item_pix);
}


void
TSVGDisplay_Validate_DeriveCoord(TSVGDisplay* self, slim_pix in_item_pix, TDisplayItem* in_item, TDisplayItem* in_parent, TFXPTuple *in_viewport)
{
	TDisplayCoord* icrd;
	TDisplayCoord* pcrd;
	TFXPTransform tm;
	slim_bool own;
	slim_pix ipix, ppix;
	slim_fxp x, y;

	SLIM_ASSERT(TDisplayItem_IsContainer(in_parent));
	SLIM_ASSERT(in_parent->uBase.fCoord);

	if (TDisplayItem_IsCoordValid(in_item)) {
		/* already updated */
		return;
	}

	if (SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE == in_parent->uBase.fType->fID) {
		TFXPQuantity_ResolveWithNorm(&in_parent->uTranslate.fX, in_viewport->fX, &x);
		TFXPQuantity_ResolveWithNorm(&in_parent->uTranslate.fY, in_viewport->fY, &y);
		TFXPTransform_SetTranslate(&tm, x, y);
		TFXPTransform_SetAccumulate(&in_item->uBase.fTransform, &tm, &in_item->uBase.fTransform);
	}

	switch (in_item->uBase.fType->fID) {
	case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
		/* translate viewbox to transform */
		TViewportInfo_Compute(&in_item->uViewport.fViewportInfo, in_viewport, &in_item->uViewport.fResolved, &in_item->uViewport.fActual);
		break;
	case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
		TFXPQuantity_ResolveWithNorm(&in_item->uTranslate.fX, in_viewport->fX, &x);
		TFXPQuantity_ResolveWithNorm(&in_item->uTranslate.fY, in_viewport->fY, &y);
		in_item->uTranslate.fActual.fX = x;
		in_item->uTranslate.fActual.fY = y;
		break;
	default:
		break;
	}

	/* inherit parent coord */
	if (slim_pix_nil == in_item->uBase.fCoord)
		in_item->uBase.fCoord = in_parent->uBase.fCoord;
	if (in_item->uBase.fCoord == in_parent->uBase.fCoord)
		return ;

	ipix = in_parent->uBase.fCoord;
	ppix = in_item->uBase.fCoord;
	pcrd = TDisplayTree_LocateCoord(&self->fTree, ipix);
	icrd = TDisplayTree_LocateCoord(&self->fTree, ppix);
	own = (in_item_pix == icrd->fOwner);
	if (own) {
		TSVGDisplay_ItemLocalTransform(self, in_item_pix, &tm);
		TFXPTransform_SetAccumulate(&icrd->fView, &pcrd->fView, &tm);
	} else {
		in_item->uBase.fCoord = in_parent->uBase.fCoord;
	}
	TDisplayTree_UnlocateCoord(&self->fTree, ppix);
	TDisplayTree_UnlocateCoord(&self->fTree, ipix);
}

void
TSVGDisplay_Validate_DeriveStyle(TSVGDisplay* self, TDisplayItem* in_item, TDisplayItem* in_parent)
{
	DisplayStyle_ComputeDeriv(&(in_parent->uBase.fStyle), &(in_item->uBase.fStyle), &(self->fTree));
}

void
TSVGDisplay_Validate_PropagateScreen(TSVGDisplay* self, TDisplayItem* in_item, TDisplayItem* in_parent)
{
	TRect_UnionRect(&(in_parent->uBase.fScreenBound), &(in_item->uBase.fScreenBound), &(in_parent->uBase.fScreenBound)); 
}

static slim_bool
SVGDisplay_ShouldStrokeBoundWhich(TDisplayItemContext* in_ictx)
{
	return ((SLIM_SVG_PAINT_TYPE_NONE != in_ictx->fStyleReader.fPaint->fStroke.fType)
			&& SLIM_FXP_GT(in_ictx->fStyleReader.fShape->fStrokeWidth.fNum, cSlim_fxp_zero));
}

SLIM_PROTECTED slim_int
TSVGDisplay_Validate_ShapeBound(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, TDisplayGraphics_Shape* in_shape)
{
	TDisplayDrawCookie cookie;
	TSVGDraw  draw;
	slim_bool ok;
	slim_int  err;
	TRect fill_bound, strk_bound, trfm_fill_bound, trfm_strk_bound;

	TRect_SetXYWH(&(in_ictx->fItem->uGraphics.fLocalBound), 0, 0, 0, 0);
	TSVGBBoxRect_SetNull(&(in_ictx->fItem->uGraphics.fBBox));
	TSVGBBoxRect_SetNull(&(in_ictx->fItem->uGraphics.fTrfmBBox));

	ok = TFXPCode_IsEmpty(&(in_shape->fPath));
	if (ok) {
		return SLIM_E_OK;
	}

	ok = TSVGDraw_Initialize(&(self->fDrawClass), &draw);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	err = SVGDisplay_SetupDraw(&draw, &(in_ictx->fStyleReader), &cookie, TDisplayContext_CodeClass(in_ctx), in_tm, &(in_ctx->fViewportSize), slim_nil);
	if (SLIM_E_OK != err) {
		goto finish;
	}

	err = TSVGDraw_PathLocalBound(&draw, TDisplayContext_CodeClass(in_ctx), &(in_shape->fPath), &(in_ictx->fItem->uBase.fTransform), &fill_bound, &strk_bound, &trfm_fill_bound, &trfm_strk_bound);
	SVGDisplay_TeardownDraw(&draw, &(in_ictx->fStyleReader), &cookie);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	if (SVGDisplay_ShouldStrokeBoundWhich(in_ictx)) {
		TRect_SetRect(&(in_ictx->fItem->uGraphics.fLocalBound), &strk_bound);
	} else {
		TRect_SetRect(&(in_ictx->fItem->uGraphics.fLocalBound), &fill_bound);
	}

	TSVGBBoxRect_SetRect(&(in_ictx->fItem->uGraphics.fBBox), &fill_bound);
	TSVGBBoxRect_SetRect(&(in_ictx->fItem->uGraphics.fTrfmBBox), &trfm_fill_bound);

 finish:
	TSVGDraw_Finalize(&draw);
	return err;	
}

SLIM_PROTECTED slim_int
TSVGDisplay_Validate_ImageBound(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, TDisplayGraphics_Image* in_image)
{
	slim_fxp x, y, w, h;

	TFXPQuantity_ResolveWithNorm(&(in_image->fInfo.fX), in_ctx->fViewportSize.fX, &(in_image->fRect.fX));
	TFXPQuantity_ResolveWithNorm(&(in_image->fInfo.fY), in_ctx->fViewportSize.fY, &(in_image->fRect.fY));
	TFXPQuantity_ResolveWithNorm(&(in_image->fInfo.fWidth), in_ctx->fViewportSize.fX, &(in_image->fRect.fWidth));
	TFXPQuantity_ResolveWithNorm(&(in_image->fInfo.fHeight), in_ctx->fViewportSize.fY, &(in_image->fRect.fHeight));
	TFXPRect_Rect(&(in_image->fRect), &(in_ictx->fItem->uGraphics.fLocalBound));

	TFXPQuantity_ResolveWithNorm(&(in_image->fViewport.fX), in_ctx->fViewportSize.fX, &x);
	TFXPQuantity_ResolveWithNorm(&(in_image->fViewport.fY), in_ctx->fViewportSize.fY, &y);
	TFXPQuantity_ResolveWithNorm(&(in_image->fViewport.fWidth), in_ctx->fViewportSize.fX, &w);
	TFXPQuantity_ResolveWithNorm(&(in_image->fViewport.fHeight), in_ctx->fViewportSize.fY, &h);
	TSVGBBoxRect_SetXYWHFxp(&(in_ictx->fItem->uGraphics.fBBox), x, y, w, h);

	return SLIM_E_OK;
}

static void
TSVGDisplay_ItemCopyStyle(TSVGDisplay* self, slim_pix in_dst, slim_pix in_src)
{
	TDisplayItem *dst, *src;

	dst  = TDisplayTree_LockItem(&(self->fTree), in_dst);
	src = TDisplayTree_LockItem(&(self->fTree), in_src);
	DisplayStyle_Copy(&(src->uBase.fStyle), &(dst->uBase.fStyle), &(self->fTree));
	TDisplayTree_UnlockItem(&(self->fTree), in_dst);
	TDisplayTree_UnlockItem(&(self->fTree), in_src);
}


static slim_int
TSVGDisplay_GlyphTextBound(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, slim_pix in_font, TFXPTransform* in_tm, slim_offlen* in_offlen, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r, TRect* out_bound, slim_fxp* out_width)
{
	slim_int err;
	slim_char* s;
	slim_int   len;
	slim_fxp   size;
	slim_pix   glyph_pix;
	TDisplayGlyph* glyph;
	TDisplayFont* font;
	TFXPTransform tm;

	SLIM_ASSERT(!TDisplayState_IsGlyph(in_ctx->fState));

	err  = SLIM_E_OK;
	size = in_ictx->fStyleReader.fFont->fFontSize;

	s   = TDisplayScope_LockContentString(&(in_ctx->fScope));
	s  += in_offlen->off;
	len = in_offlen->len;
	glyph_pix = TSVGDisplay_FontFindGlyph(self, in_font, s, len);
	TDisplayScope_UnlockContentString(&(in_ctx->fScope));

	if (!glyph_pix) {
		/* no glyph given : use default adv as width and size as height */
		font = TDisplayTree_LockFont(&(self->fTree), in_font);
		TDisplayFont_GlyphWidth(font, slim_nil, size, out_width);
		TDisplayTree_UnlockFont(&(self->fTree), in_font);
		TRect_SVG_SetXYWHFxp(out_bound, in_x, in_y, *out_width, size);

		return SLIM_E_OK;
	}

	font  = TDisplayTree_LockFont(&(self->fTree), in_font);
	glyph = TDisplayTree_LockGlyph(&(self->fTree), glyph_pix);
	TDisplayFont_GlyphWidth(font, glyph, size, out_width);

	TDisplayFont_GlyphTransform(font, glyph, size, in_x, in_y, in_r, &tm);
	TSVGDisplay_SetRootTransform(self, glyph->fRoot, &tm);
	TSVGDisplay_ItemCopyStyle(self, glyph->fRoot, in_ctx->fState->fTrav.fPix);

	err = TSVGDisplay_ValidateGlyph(self, TDisplayTree_FirstChild(&(self->fTree), glyph->fRoot), SLIM_FXP_INT(in_ctx->fViewportSize.fX), SLIM_FXP_INT(in_ctx->fViewportSize.fY));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	TSVGDisplay_ItemScreenBound(self, glyph->fRoot, out_bound);

 finish:
	TDisplayTree_UnlockGlyph(&(self->fTree), glyph_pix);
	TDisplayTree_UnlockFont(&(self->fTree), in_font);

	return err;
}

static void
TSVGDisplay_FontKernWidth(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, slim_pix in_font, slim_offlen* in_char1, slim_offlen* in_char2, slim_fxp* out_kern)
{
	slim_pix pix;
	TDisplayFont* font;
	TDisplayKern* kern;

	pix = TSVGDisplay_FontFindKern(self, in_font, &(in_ctx->fScope), in_char1, in_char2);
	if (!pix) {
		SLIM_FXP_SET_INT(*out_kern, 0);
		return;
	}

	font = TDisplayTree_LockFont(&(self->fTree), in_font);
	kern = TDisplayTree_LockKern(&(self->fTree), pix);
	TDisplayFont_KernWidth(font, kern, in_ictx->fStyleReader.fFont->fFontSize, out_kern);
	TDisplayTree_UnlockKern(&(self->fTree), pix);
	TDisplayTree_UnlockFont(&(self->fTree), in_font);
}

static slim_int
TSVGDisplay_SystemTextBound(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, slim_offlen* in_offlen, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r, TRect* out_bound, slim_fxp* out_width)
{
	TDisplayDrawCookie cookie;
	TSVGDraw  draw;
	slim_bool ok;
	slim_int  err;
	slim_char* contstr;
	slim_int  width;

	ok = TSVGDraw_Initialize(&(self->fDrawClass), &draw);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	err = SVGDisplay_SetupDraw(&draw, &(in_ictx->fStyleReader), &cookie, TDisplayContext_CodeClass(in_ctx), in_tm, &(in_ctx->fViewportSize), slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	contstr = TDisplayScope_LockContentString((TDisplayContext_Scope(in_ctx)));
	err = TSVGDraw_TextLocalBound(&draw, self->fTextDC, self->fClass->fCharset, in_x, in_y, in_r, contstr + in_offlen->off, in_offlen->len, out_bound, &width);
	SLIM_FXP_SET_INT(*out_width, width);
	TDisplayScope_UnlockContentString((TDisplayContext_Scope(in_ctx)));
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	SVGDisplay_TeardownDraw(&draw, &(in_ictx->fStyleReader), &cookie);

 finish:
	TSVGDraw_Finalize(&draw);

	return err;
}

static slim_pix
TSVGDisplay_AppendText(TSVGDisplay *self, slim_pix in_parent, slim_offlen *in_offlen, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r, slim_fxp in_w, slim_fxp in_start)
{
	slim_pix pix;
	TDisplayText *text;

	pix = TDisplayTree_NewItem(&(self->fTree), sizeof(TDisplayText));
	if (slim_pix_nil == pix) {
		return slim_pix_nil;
	}

	text = TDisplayTree_LocateItem(&(self->fTree), pix);
	text->fOfflen = *in_offlen;
	text->fX = in_x;
	text->fY = in_y;
	text->fRotate = in_r;
	text->fWidth = in_w;
	text->fStart = in_start;
	TDisplayTree_UnlocateItem(&(self->fTree), pix);

	TDisplayTree_ChainChildLast(&(self->fTree), in_parent, pix);

	return pix;
}

static void
TSVGDisplay_RemoveTextList(TSVGDisplay* self, slim_pix in_parent)
{

	slim_pix pix;

	pix = TDisplayTree_FirstChild(&(self->fTree), in_parent);
	while (pix) {
		TDisplayTree_Remove(&(self->fTree), pix);
		pix = TDisplayTree_FirstChild(&(self->fTree), in_parent);
	}
}

SLIM_PROTECTED slim_int
TSVGDisplay_Validate_TextFormat(TSVGDisplay *self, TDisplayContext *in_ctx, TDisplayItemContext *in_ictx, TFXPTransform *in_tm, slim_pix in_text_pix, slim_offlen *in_offlen, TStayCookie *in_stay)
{
	slim_int err;
	TDisplayTextCursor *cursor;
	TFXPCodeClass *ccls;
	slim_vhandle contstr;
	TRect bound;
	slim_fxp x, y, r, w, k, start, line;
	slim_offlen content, nc;
	slim_pix font, pix;

	cursor  = &(in_ctx->fState->fTextCursor);
	ccls    = TDisplayContext_CodeClass(in_ctx);
	contstr = TDisplayContext_ContentString(in_ctx);

	if (TDisplayState_IsGlyph(in_ctx->fState)) {
		/* malicious ... skip  */
		SLIM_SVG_TRACE();
		TDisplayItem_SetAnchorInvalid(in_ictx->fItem);
		TSVGDisplay_RemoveTextList(self, in_text_pix);
		TRect_SetXYWH(&(in_ictx->fItem->uGraphics.fLocalBound), 0,0,0,0);
		return SLIM_E_OK;
	}

	font = TSVGDisplay_FindFontStyle(self, &(in_ctx->fScope), &(in_ictx->fItem->uBase.fStyle));
	TDisplayTextCursor_SetOneByOne(cursor, (slim_pix_nil != font));

	if (!TDisplayTextCursor_IsProgress(cursor)) {
		/*
		 * first time.
		 * if consumed any, the process is continuing from last Validate()
		 * so we should skip following initialization.
		 */
		TDisplayItem_SetAnchorInvalid(in_ictx->fItem);
		TSVGDisplay_RemoveTextList(self, in_text_pix);
		TRect_SetXYWH(&(in_ictx->fItem->uGraphics.fLocalBound), 0,0,0,0);
		TDisplayTextCursor_SetText(cursor, self->fClass->fCharset, in_offlen);
		TDisplayTextCursor_Start(cursor);
	}

	SLIM_FXP_SET(start, cSlim_fxp_zero);
	SLIM_FXP_SET(line, cSlim_fxp_zero);

	while (!TDisplayTextCursor_IsEOL(cursor)) {

		SLIM_ASSERT(TDisplayTextCursor_IsProgress(cursor));

		TDisplayTextCursor_CurrentPosition(cursor, ccls, &x, &y, &r);
		TDisplayTextCursor_CurrentContent(cursor, ccls, contstr, &content);
	
		if (font) {
			err = TSVGDisplay_GlyphTextBound(self, in_ctx, in_ictx, font, in_tm, &content, x, y, r, &bound, &w);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				TDisplayTextCursor_End(cursor);
				return err;
			}

			TDisplayTextCursor_NextContent(cursor, ccls, contstr, &nc);
			TSVGDisplay_FontKernWidth(self, in_ctx, in_ictx, font, &content, &nc, &k);
			SLIM_FXP_SUB(w, w, k);
		} else {
			err = TSVGDisplay_SystemTextBound(self, in_ctx, in_ictx, in_tm, &content, x, y, r, &bound, &w);
		}
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TDisplayTextCursor_End(cursor);
			return err;
		}

		err = TDisplayTextCursor_XAt(cursor, ccls);
		if ((SLIM_E_OK == err) || (!SLIM_FXP_EQL(line, y))) {
			SLIM_FXP_SET(start, x);
			SLIM_FXP_SET(line, y);
		}
		/* ToDo: at vertical text */

		TRect_UnionRect(&(in_ictx->fItem->uGraphics.fLocalBound), &bound, &(in_ictx->fItem->uGraphics.fLocalBound));
		TSVGBBoxRect_UnionRect(&(in_ictx->fItem->uGraphics.fBBox), &bound);

		pix = TSVGDisplay_AppendText(self, in_text_pix, &content, x, y, r, w, start);
		if (!pix) {
			TDisplayTextCursor_End(cursor);
			return SLIM_E_NOMEM;
		}

		TDisplayTextCursor_MoveNext(cursor, content.len, x, y, w);

		if (!TStayCookie_IsStayable(in_stay)) {
			return SLIM_E_WOULDBLOCK;
		}

	} 

	TDisplayTextCursor_End(cursor);

	return SLIM_E_OK;
}

slim_int
TSVGDisplay_Validate_Graphics(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TStayCookie* in_stay)
{
	slim_int err = SLIM_E_OK;
	slim_pix gpix, cpix;
	TDisplayCoord* coord;
	TDisplayGraphics*  gr;
	TDisplayItem_Graphics* item;

	item = &(in_ictx->fItem->uGraphics);
	gpix = item->fGraphics;
	cpix = item->fCoord;
	coord = TDisplayTree_LockCoord(&(self->fTree), cpix);
	gr    = TDisplayTree_LockGraphics(&(self->fTree), gpix);

	if (!TDisplayItem_IsStyleValid(in_ictx->fItem) ||
		!TDisplayItem_IsAttributeValid(in_ictx->fItem)) {

		switch (gr->uBase.fType->fID) {
		case SLIM_SVG_DISPLAY_GR_TYPE_SHAPE:
			err = TSVGDisplay_Validate_ShapeBound(self, in_ctx, in_ictx, &(coord->fView), &(gr->uShape));
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_SVG_DISPLAY_GR_TYPE_IMAGE:
			err = TSVGDisplay_Validate_ImageBound(self, in_ctx, in_ictx, &(coord->fView), &(gr->uImage));
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_SVG_DISPLAY_GR_TYPE_TEXT:
			err = TSVGDisplay_Validate_TextFormat(self, in_ctx, in_ictx, &(coord->fView), gpix, &(gr->uText.fOfflen), in_stay);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			err = SLIM_E_GENERIC;
			SLIM_ASSERT(slim_false);
			break;
		}

	}

	SVGDraw_TRect_IncludeMapped(&(item->fLocalBound), &(coord->fView), &(item->fScreenBound));

	TDisplayTree_UnlockGraphics(&(self->fTree), gpix);
	TDisplayTree_UnlockCoord(&(self->fTree), cpix);

	return err;
}


static slim_int
TSVGDisplay_Validate_Text(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItem_Text* in_item)
{
	if (0 == in_ctx->fState->fTextDepth) {
		TDisplayTextCursor_Set(&(in_ctx->fState->fTextCursor), &(in_item->fPosition));
	}

	return SLIM_E_OK;
}

static void
TSVGDisplay_Validate_ItemPropagateBound(TSVGDisplay *self, slim_pix in_ipix)
{
	slim_pix ppix;
	TDisplayItem *item, *parent;
	TDisplayItemContext ctx;
	TRect rect;
	slim_bool display_none;

	TSVGDisplay_LockItemContext(self, in_ipix, &ctx);

	/* when display property is none, it's bounding box doesn't contribute to parents's one */
	display_none = (SLIM_SVG_DISPLAY_NONE == TDisplayStyleReader_Display(&(ctx.fStyleReader)));
	TSVGDisplay_UnlockItemContext(self, in_ipix, &ctx);
	if (display_none) {
		return;
	}

	ppix = TDisplayTree_Parent(&(self->fTree), in_ipix);
	SLIM_ASSERT(slim_pix_nil != ppix);

	item   = TDisplayTree_LocateItem(&(self->fTree), in_ipix);
	parent = TDisplayTree_LocateItem(&(self->fTree), ppix);

	if (!TSVGBBoxRect_IsNull(&(item->uBase.fBBox))) {
		if (!TSVGBBoxRect_IsNull(&(item->uBase.fTrfmBBox))) {
			TSVGBBoxRect_UnionRect(&(parent->uBase.fBBox), &(item->uBase.fTrfmBBox.fBase));
		} else {
			SVGDraw_TRect_IncludeMapped(&(item->uBase.fBBox.fBase), &(item->uBase.fTransform), &rect);
			TSVGBBoxRect_UnionRect(&(parent->uBase.fBBox), &rect);
		}
	}

	TDisplayTree_UnlocateItem(&(self->fTree), ppix);
	TDisplayTree_UnlocateItem(&(self->fTree), in_ipix);
}

static void
TSVGDisplay_Validate_ItemPropagateScreen(TSVGDisplay* self, slim_pix in_ipix)
{
	slim_pix ppix;
	TDisplayItem* item;
	TDisplayItem* parent;

	ppix = TDisplayTree_Parent(&(self->fTree), in_ipix);
	SLIM_ASSERT(ppix);

	item   = TDisplayTree_LocateItem(&(self->fTree), in_ipix);
	parent = TDisplayTree_LocateItem(&(self->fTree), ppix);

	TSVGDisplay_Validate_PropagateScreen(self, item, parent);

	TDisplayTree_UnlocateItem(&(self->fTree), ppix);
	TDisplayTree_UnlocateItem(&(self->fTree), in_ipix);
}

static slim_int
TSVGDisplay_CalcNumberPos(TSVGDisplay *self, TDisplayItem *in_item, slim_pix in_text, slim_fxp *out_w)
{
	TDisplayText *text;
	slim_pix pix;
	slim_int i;
	slim_fxp start;

	i = 0;
	SLIM_FXP_SET(start, cSlim_fxp_zero);

	pix = TDisplayTree_FirstChild(&(self->fTree), in_text);
	while (slim_pix_nil != pix) {
		text = TDisplayTree_LocateText(&(self->fTree), pix);
		if ((0 == i) || (!SLIM_FXP_EQL(start, text->fStart))) {
			SLIM_FXP_SET(start, text->fStart);
			SLIM_FXP_SET(*out_w, text->fWidth);
			i++;
		} else {
			SLIM_FXP_ADD(*out_w, *out_w, text->fWidth);
		}
		TDisplayTree_UnlocateText(&(self->fTree), pix);

		pix = TDisplayTree_Next(&(self->fTree), pix);
	}
	return i;
}

static void
TSVGDisplay_AnchorText(TSVGDisplay *self, TDisplayItem *in_item, slim_pix in_text, TDisplayState *in_state)
{
	TDisplayStyleReader reader;	
	TDisplayText* text;
	slim_pix pix;
	slim_fxp dw, w, text_block_width, x_bound, w_bound, endline, tmp_endline;
	slim_int i, num;
	slim_byte text_anchor_type;

	i = 0;
	SLIM_FXP_SET(dw, cSlim_fxp_zero);
	SLIM_FXP_SET(x_bound, cSlim_fxp_zero);
	SLIM_FXP_SET(tmp_endline, cSlim_fxp_zero);

	num = TSVGDisplay_CalcNumberPos(self, in_item, in_text, &text_block_width);

	TDisplayStyleReader_Start(&reader, &(self->fTree), &(in_item->uBase.fStyle), SLIM_DISPLAYSTYLE_TYPE_FONT);
	text_anchor_type = reader.fFont->fTextAnchor;
	TDisplayStyleReader_End(&reader);

	pix = TDisplayTree_FirstChild(&(self->fTree), in_text);
	while (slim_pix_nil != pix) {
		i++;
		text = TDisplayTree_LocateText(&(self->fTree), pix);
		if (i >= num) {
			SLIM_FXP_SET(w, text_block_width);
		} else {
			SLIM_FXP_SET(w, text->fWidth);
		}
		switch (text_anchor_type) {
		case SLIM_SVG_TEXT_ANCHOR_START:
			SLIM_FXP_SET_INT(dw, 0);
			break;
		case SLIM_SVG_TEXT_ANCHOR_END:
			SLIM_FXP_SET(dw, w);
			break;
		case SLIM_SVG_TEXT_ANCHOR_MIDDLE:
			SLIM_FXP_IDIV(dw, w, 2);
			break;
		default:
			SLIM_ASSERT(slim_false);
			SLIM_FXP_SET_INT(dw, 0);
			break;
		}
		SLIM_FXP_SUB(text->fX, text->fX, dw);
		if (1 == i) {
			SLIM_FXP_SET(x_bound, text->fX);
			SLIM_FXP_ADD(tmp_endline, text->fX, w);
		} else {
			if (SLIM_FXP_LT(text->fX, x_bound)) {
				SLIM_FXP_SET(x_bound, text->fX);
			}
			if (i <= num) {
				SLIM_FXP_ADD(endline, text->fX, w);
				if (SLIM_FXP_GT(endline, tmp_endline)) {
					SLIM_FXP_SET(tmp_endline, endline);
				}
			}
		}

		TDisplayTree_UnlocateText(&(self->fTree), pix);
		pix = TDisplayTree_Next(&(self->fTree), pix);
	}
	in_item->uGraphics.fLocalBound.fX = SLIM_FXP_INT(x_bound);
	in_item->uGraphics.fBBox.fBase.fX = SLIM_FXP_INT(x_bound);
	SLIM_FXP_SUB(w_bound, tmp_endline, x_bound);
	in_item->uGraphics.fLocalBound.fWidth = SLIM_FXP_INT(w_bound);
	in_item->uGraphics.fBBox.fBase.fWidth = SLIM_FXP_INT(w_bound);
	/* todo: in case a back character moves before a front character by kerning */
}

static void
TSVGDisplay_Validate_AnchorText(TSVGDisplay* self, TDisplayState* in_state)
{
	TTreeTraverse trav;
	slim_pix pix, root;
	slim_int dir;
	TDisplayItem* item;

	SLIM_ASSERT(0 == in_state->fTextDepth);
	SLIM_ASSERT(TDisplayTextCursor_IsEnd(&(in_state->fTextCursor)));
	
	root = in_state->fTrav.fPix;

	item = TDisplayTree_LocateDisplayItem(&(self->fTree), root);
	SLIM_ASSERT(SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT == item->uBase.fType->fID);
	TSVGBBoxRect_SetNull(&(item->uText.fBBox));
	TDisplayTree_UnlocateDisplayItem(&(self->fTree), root);

	TDisplayTreeTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {

		TDisplayTreeTraverse_Next(&trav, &(self->fTree), &pix, &dir);
		
		if (SLIM_DOWN == dir) {
			TDisplayGraphics* gr;
			TDisplayCoord* coord;

			item = TDisplayTree_LockDisplayItem(&(self->fTree), pix);
			TRect_SetXYWH(&(item->uBase.fScreenBound), 0,0,0,0);

			switch (item->uBase.fType->fID) {
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
				gr = TDisplayTree_LockGraphics(&(self->fTree), item->uGraphics.fGraphics);
				coord = TDisplayTree_LockCoord(&(self->fTree), item->uGraphics.fCoord);
				switch (gr->uBase.fType->fID) {
				case SLIM_SVG_DISPLAY_GR_TYPE_TEXT:
					/* re-compute screen bound and bounding box */
					if (TDisplayItem_IsAnchorInvalid(item)) {
						TSVGDisplay_AnchorText(self, item, item->uGraphics.fGraphics, in_state);
						TDisplayItem_SetAnchorAnchored(item);
					}

					SVGDraw_TRect_IncludeMapped(&(item->uGraphics.fLocalBound), &(coord->fView), &(item->uBase.fScreenBound));
					TDisplayState_InvalidateArea(in_state, &(item->uBase.fScreenBound));
					break;
				default:
					SLIM_SVG_TRACE();
					/* possible ? */
					break;
				}

				TDisplayTree_UnlockCoord(&(self->fTree), item->uGraphics.fCoord);
				TDisplayTree_UnlockGraphics(&(self->fTree), item->uGraphics.fGraphics);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
				break;
			default:
				break;
			}

			TDisplayTree_UnlockDisplayItem(&(self->fTree), pix);
		} else {
			TSVGDisplay_Validate_ItemPropagateBound(self, pix);
			TSVGDisplay_Validate_ItemPropagateScreen(self, pix);
		}

		if (TDisplayTreeTraverse_Visited(&trav, root, SLIM_UP)) {
			break;
		}
	}

	return;
}

SLIM_PROTECTED void
TSVGDisplay_Validate_ComputeDerive(TSVGDisplay* self, slim_pix in_pix, TFXPTuple* in_vpsize, slim_bool* out_validated)
{
	TDisplayItem *item, *parent;
	slim_pix ppix;

	ppix   = TDisplayTree_Parent(&(self->fTree), in_pix);
	item   = TDisplayTree_LockDisplayItem(&(self->fTree), in_pix);
	parent = TDisplayTree_LockDisplayItem(&(self->fTree), ppix);

	SLIM_ASSERT(TDisplayItem_IsContainer(parent));
	TSVGDisplay_Validate_DeriveInvalid(self, item, parent);

	*out_validated = TDisplayItem_IsValidated(item);
	if (*out_validated) {
		goto finish_lockitem;
	} else {
		TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_DOWN, slim_nil, in_pix);
	}

	TSVGDisplay_Validate_DeriveCoord(self, in_pix, item, parent, in_vpsize);
	TSVGDisplay_Validate_DeriveStyle(self, item, parent);

 finish_lockitem:
	TDisplayTree_UnlockDisplayItem(&(self->fTree), ppix);
	TDisplayTree_UnlockDisplayItem(&(self->fTree), in_pix);

	return;
}

slim_int
TSVGDisplay_ValidateTraverse(TSVGDisplay* self, TDisplayContext* in_ctx, TStayCookie* in_stay)
{
	TTreeTraverse* trav;

	trav = &(in_ctx->fState->fTrav);
	for (;;) {
		slim_int dir;
		slim_pix pix;
		slim_int err;

		err = SLIM_E_OK;
		TDisplayTreeTraverse_Next(trav, &(self->fTree), &pix, &dir);

		if (SLIM_DOWN == dir) {
			slim_bool validated;
			TDisplayItemContext item_ctx;
			TRect* sbound;
			TRect* inval;

			/*
			 * try skip - condition: 
			 * - subtree is valid
			 * - self is valid
			 */
			TSVGDisplay_Validate_ComputeDerive(self, pix, &(in_ctx->fViewportSize), &validated);
			if (validated) {
				TDisplayTreeTraverse_SkipDescendants(trav);
				goto finish_down;
			}

			TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_SKIP, slim_nil, pix);

			TSVGDisplay_LockItemContext(self, pix, &item_ctx);
			sbound = &(item_ctx.fItem->uBase.fScreenBound);
			inval  = &(in_ctx->fState->fInvalArea);


			/*
			 * TODO: try skip validation if possible
			 */
			switch (TDisplayItemContext_TypeID(&item_ctx)) {
			case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
				SLIM_ASSERT(slim_false);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
				TRect_SetXYWH(sbound, 0, 0, 0, 0);
				TSVGDisplay_ContextUpdateScope(self, in_ctx, pix);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
				if (!TDisplayItem_IsCoordValid(item_ctx.fItem)) {
					/* why? seems redundant... */
					TRect_UnionRect(inval, sbound, inval);
				}
				TRect_SetXYWH(sbound, 0, 0, 0, 0);
				TSVGDisplay_ContextUpdateViewport(self, in_ctx, pix);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
				SLIM_ASSERT(TSVGDisplay_ContextIsValid(self, in_ctx, pix));
				TRect_UnionRect(inval, sbound, inval); /* collect old bound */
				err = TSVGDisplay_Validate_Graphics(self, in_ctx, &item_ctx, in_stay);
				TRect_UnionRect(inval, sbound, inval); /* collect new bound */
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
				SLIM_ASSERT(TSVGDisplay_ContextIsValid(self, in_ctx, pix));
				TRect_SetXYWH(sbound, 0, 0, 0, 0);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
				SLIM_ASSERT(TSVGDisplay_ContextIsValid(self, in_ctx, pix));
				SLIM_ASSERT(0 <= in_ctx->fState->fTextDepth);
				TRect_SetXYWH(sbound, 0, 0, 0, 0);
				err = TSVGDisplay_Validate_Text(self, in_ctx, &(item_ctx.fItem->uText));
				in_ctx->fState->fTextDepth++;
				break;
			default:
				err = SLIM_E_GENERIC;
				SLIM_ASSERT(slim_false);
				break;
			}

			/* item skippability should keep unchanged: change it at "UP"  */
			SLIM_ASSERT(!TDisplayItem_IsValidated(item_ctx.fItem));
			TSVGDisplay_UnlockItemContext(self, pix, &item_ctx);

		finish_down:
			/* TODO: check err */
			if (SLIM_E_WOULDBLOCK == err) {
				/* node blocked internally, so require re-visit */
				TDisplayTreeTraverse_SetVisited(&(in_ctx->fState->fTrav), slim_false);
			} else {
				SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			}
		} else {
			slim_pix  ascent;

			if (TSVGDisplay_IsItemValidated(self, pix)) {
				goto finish_up;
			}

			switch (TSVGDisplay_ItemType(self, pix)) {
			case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
				/* root type only shown as a parent */
				SLIM_ASSERT(slim_false);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
				ascent = TSVGDisplay_FindAscent(self, TDisplayTree_Parent(&(self->fTree), pix), SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE);
				TSVGDisplay_ContextUpdateScope(self, in_ctx, ascent);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
				ascent = TSVGDisplay_FindAscent(self, TDisplayTree_Parent(&(self->fTree), pix), SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT);
				TSVGDisplay_ContextUpdateViewport(self, in_ctx, ascent);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
				SLIM_ASSERT(TSVGDisplay_ContextIsValid(self, in_ctx, pix));
				in_ctx->fState->fTextDepth--;
				SLIM_ASSERT(0 <= in_ctx->fState->fTextDepth);
				if (0 == in_ctx->fState->fTextDepth) {
					TSVGDisplay_Validate_AnchorText(self, in_ctx->fState);
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}

			SLIM_ASSERT(!TSVGDisplay_IsItemValidated(self, pix));
			TSVGDisplay_ItemSetValid(self, pix);
			TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_UP, in_ctx, pix);

		finish_up:
			TSVGDisplay_Validate_ItemPropagateBound(self, pix);
			TSVGDisplay_Validate_ItemPropagateScreen(self, pix);
		}

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
			return err;
		}

		if (TDisplayState_WholeVisited(in_ctx->fState)) {
			return SLIM_E_OK;
		}

		if (!TStayCookie_IsStayable(in_stay)) {
			return SLIM_E_WOULDBLOCK;
		}

	}

	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}


slim_int
TSVGDisplay_Validate(TSVGDisplay* self, TDisplayState* in_state, TStayCookie* in_stay)
{
	slim_int  err;
	TDisplayContext context;

	SLIM_ASSERT(TDisplayState_IsValidating(in_state));
	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_VALIDATING, in_state, slim_nil);

	if (!in_state->fRoot) {
		return SLIM_E_OK;
	}

	TSVGDisplay_ContextResume(self, &context, in_state, slim_nil, 0);
	err = TSVGDisplay_ValidateTraverse(self, &context, in_stay);
	TSVGDisplay_ContextSuspend(self, &context, in_state);
	SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

	return err;
}

static void
TSVGDisplay_AncestorComputeDeriv(TSVGDisplay *self, TDisplayContext *inout_cnt, slim_pix in_dstart, TLinearArray *in_ancestor, slim_bool *out_validated)
{
	slim_pix pix;
	slim_int i, length;
	slim_bool validated;
	TDisplayItemContext item_ctx;

	/*
	 * compute transform chain and style inheritance, 
	 * skip computeing bounding box which require all children validated
	 * and does not make sense in partial valdation.
	 */
	*out_validated = slim_false;
	length = TLinearArray_Length(in_ancestor);
	for(i = 1; i < length; i++){
		TLinearArray_GetAt(in_ancestor, (length - 1) - i, &pix);
		TSVGDisplay_Validate_ComputeDerive(self, pix, &inout_cnt->fViewportSize, &validated);
		if (validated) {
			*out_validated = slim_true;
			return ;
		}

		TSVGDisplay_LockItemContext(self, pix, &item_ctx);
		switch (TDisplayItemContext_TypeID(&item_ctx)) {
		case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
			TSVGDisplay_ContextUpdateScope(self, inout_cnt, pix);
			break;
		case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
			TSVGDisplay_ContextUpdateViewport(self, inout_cnt, pix);
			break;
		case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
			break;
		case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
		case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
		case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
			break;
		case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
			break;
		case SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT:
			SLIM_ASSERT(slim_false);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TSVGDisplay_UnlockItemContext(self, pix, &item_ctx);
	}
}

static slim_bool
TSVGDisplay_ValidatePartial_CollectParents(TSVGDisplay *self, slim_pix in_dstart, TLinearArray *in_res)
{
	slim_pix pix = in_dstart;
	pix = TSVGDisplay_ParentItem(self, pix);
	while(pix){
		if(!TLinearArray_Append(in_res, &pix))
			return slim_false;
		pix = TSVGDisplay_ParentItem(self, pix);
	}
	return slim_true;
}


static slim_int
TSVGDisplay_ValidatePartial_Ancestor(TSVGDisplay *self, slim_pix in_dstart, slim_int in_width, slim_int in_height, slim_int *out_width, slim_int *out_height, slim_bool *out_validated)
{
	TLinearArray arr;
	TDisplayState state;
	TDisplayContext context;
	slim_pix root;

	if(!TLinearArray_Initialize(&arr, sizeof(slim_pix)))
		return SLIM_E_NOMEM;
	if(!TSVGDisplay_ValidatePartial_CollectParents(self, in_dstart, &arr)){
		TLinearArray_Finalize(&arr);
		return SLIM_E_NOMEM;
	}

	*out_validated = slim_false;

	if (0 < TLinearArray_Length(&arr)) {
		TLinearArray_GetAt(&arr, TLinearArray_Length(&arr)-1, &root);
		TDisplayState_Clear(&state);
		TDisplayState_Start(&state, SLIM_DISPLAY_STATE_VALIDATING, SLIM_DISPLAY_STATE_ATTR_NONE, root, in_width, in_height);
		TSVGDisplay_ContextResume(self, &context, &state, slim_nil, 0);
		TSVGDisplay_AncestorComputeDeriv(self, &context, in_dstart, &arr, out_validated);
		*out_width  = state.fWidth;
		*out_height = state.fHeight;
		TSVGDisplay_ContextSuspend(self, &context, &state);
		TDisplayState_End(&state);
	}

	TLinearArray_Finalize(&arr);

	return SLIM_E_OK;
}

/* blocking */
static slim_int
TSVGDisplay_ValidatePartialAttr(TSVGDisplay *self, slim_int in_attr, slim_pix in_dstart, slim_int in_width, slim_int in_height)
{
	TStayCookie stay;
	TDisplayState state;
	TDisplayContext context;
	slim_int err;
	slim_int subtree_width, subtree_height;
	slim_bool validated;
	
	err = TSVGDisplay_ValidatePartial_Ancestor(self, in_dstart, in_width, in_height, &subtree_width, &subtree_height, &validated);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if(validated)
		return SLIM_E_OK;

	TDisplayState_Clear(&state);
	TDisplayState_Start(&state, SLIM_DISPLAY_STATE_VALIDATING, in_attr, in_dstart, subtree_width, subtree_height);
	TSVGDisplay_ContextResume(self, &context, &state, slim_nil, 0);
	TStayCookie_Set(&stay, SLIM_SVG_STAY_NEVERBLOCK);
	err = TSVGDisplay_ValidateTraverse(self, &context, &stay);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	TSVGDisplay_ContextSuspend(self, &context, &state);
	TDisplayState_End(&state);

	return err;
}

slim_int
TSVGDisplay_ValidatePartial(TSVGDisplay *self, slim_pix in_dstart, slim_int in_width, slim_int in_height)
{
	return TSVGDisplay_ValidatePartialAttr(self, SLIM_DISPLAY_STATE_ATTR_NONE, in_dstart, in_width, in_height);
}

slim_int
TSVGDisplay_ValidateGlyph(TSVGDisplay *self, slim_pix in_dstart, slim_int in_width, slim_int in_height)
{
	return TSVGDisplay_ValidatePartialAttr(self, SLIM_DISPLAY_STATE_ATTR_GLYPH, in_dstart, in_width, in_height);
}

static slim_bool
SVGDisplay_IsDrawSkippable(TDisplayStyleReader* in_reader, slim_bool in_use_fill, slim_bool in_use_strk, slim_bool in_none_validated)
{
	slim_bool cf, cs;

	if (SLIM_SVG_VISIBILITY_HIDDEN == in_reader->fPaint->fVisibility || 
		SLIM_SVG_DISPLAY_NONE      == TDisplayStyleReader_Display(in_reader)) {
		return slim_true;
	}

	cf = (!in_use_fill) || (in_reader->fPaint->fFill.fType   == SLIM_SVG_PAINT_TYPE_NONE);
	cs = (!in_use_strk) || (in_reader->fPaint->fStroke.fType == SLIM_SVG_PAINT_TYPE_NONE);
	
	if (cf && cs) {
		return in_none_validated;
	}

	return slim_false;
}

static void
TSVGDraw_SetRasterizeTypeByColorRendering(TSVGDraw *self, slim_int in_type)
{
	switch (in_type) {
	case SLIM_SVG_COLOR_RENDERING_SPEED:
		TSVGDraw_SetRasterizeType(self, SLIM_DRAW_RASTERIZE_TYPE_SIMPLE);
		break;
	case SLIM_SVG_COLOR_RENDERING_MIDDLE:
		TSVGDraw_SetRasterizeType(self, SLIM_DRAW_RASTERIZE_TYPE_MIDDLE);
		break;
	case SLIM_SVG_COLOR_RENDERING_QUALITY:
		TSVGDraw_SetRasterizeType(self, SLIM_DRAW_RASTERIZE_TYPE_SMOOTH);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TSVGDisplay_Render_DrawShape(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, TDisplayGraphics_Shape* in_shape)
{
	TDisplayDrawCookie cookie;
	TDisplayItem_Graphics* item;
	TSVGDraw draw;
	slim_bool ok;
	slim_int  err;

	item = &(in_ictx->fItem->uGraphics);

	ok = TSVGDraw_Initialize(&(self->fDrawClass), &draw);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	/* setup transform and styles */
	err = SVGDisplay_SetupDraw(&draw, &(in_ictx->fStyleReader), &cookie, TDisplayContext_CodeClass(in_ctx), in_tm, &(in_ctx->fViewportSize), &(item->fLocalBound));
	if (SLIM_E_OK != err) {
		goto finish;
	}

	if (SVGDisplay_IsDrawSkippable(&(in_ictx->fStyleReader), slim_true, slim_true, slim_true)) {
		err = SLIM_E_OK;
		goto finish_draw;
	}

	TSVGDraw_SetRasterizeTypeByColorRendering(&draw, in_ictx->fStyleReader.fPaint->fColorRendering);

	if (!SVGDraw_TRect_IsSafeRange(&(item->fLocalBound), in_tm)) {
		SLIM_DP(("TSVGDisplay_Render_DrawShape: Can Overflow!"));
		/* TODO: consider return value */
		goto finish_draw;
	}

	SLIM_ASSERT(TRect_SVG_IntersectRect(&(in_ctx->fState->fInvalArea), &(item->fScreenBound), slim_nil));
	if (SLIM_FXP_LT(TDisplayStyleReader_Opacity(&(in_ictx->fStyleReader)), cSlim_fxp_one)) {
		err = TSVGDraw_DrawPath_Opacity(&draw, TDisplayContext_CodeClass(in_ctx), &(in_shape->fPath), in_ctx->fViewList, in_ctx->fNumViews, &(item->fCache), &(item->fScreenBound));
	} else {
		err = TSVGDraw_DrawPath(&draw, TDisplayContext_CodeClass(in_ctx), &(in_shape->fPath), in_ctx->fViewList, in_ctx->fNumViews, &(item->fScreenBound));
	}
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

 finish_draw:
	SVGDisplay_TeardownDraw(&draw, &(in_ictx->fStyleReader), &cookie);
 finish:
	TSVGDraw_Finalize(&draw);

	return err;
}

static slim_int
TSVGDisplay_Render_DrawImagePixelMap(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, TWWWPixelMap* in_pm, TFXPRect* in_image_rect)
{
	slim_bool ok;
	slim_int err;
	slim_word alpha;
	TSVGDraw draw;
	TDisplayItem_Graphics* item;

	item = &(in_ictx->fItem->uGraphics);

	ok = TSVGDraw_Initialize(&(self->fDrawClass), &draw);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	/* setup transform and styles */
	TSVGDraw_SetTransform(&draw, in_tm);
	TSVGDraw_SetPaint_Image(&draw, SLIM_DRAW_PAINT_TARGET_FILL, in_pm, in_tm, in_image_rect);
	TSVGDraw_SetRasterizeType(&draw, SLIM_DRAW_RASTERIZE_TYPE_SIMPLE);

	alpha = SLIM_CLAMP(SLIM_FXP_FRAC(TDisplayStyleReader_Opacity(&(in_ictx->fStyleReader))), SLIM_SVG_OPACITY_TRANSP, SLIM_SVG_OPACITY_OPAQUE);
	TSVGDraw_SetFillOpacity(&draw, alpha); /* for applying value of @opacity.*/

	SLIM_ASSERT(TRect_SVG_IntersectRect(&(in_ctx->fState->fInvalArea), &(item->fScreenBound), slim_nil));
	err = TSVGDraw_DrawRect(&draw, &(item->fLocalBound), in_ctx->fViewList, in_ctx->fNumViews, &(item->fScreenBound));
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	
	TSVGDraw_Finalize(&draw);

	return err;
}

static slim_int
WWWImage_SVGNativePixelMapType(TWWWImageClass* in_class, slim_int in_org_type)
{
	SLIM_ASSERT(in_org_type >= 0 && in_org_type < SLIM_WWWPIXMAP_TYPES);
	return in_class->fPixelMapTypeTo[in_org_type].fNativePixelMapType;
}

static slim_int
TSVGDisplay_Render_DrawImage(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, TDisplayGraphics_Image* in_image)
{
	TDisplayItem_Graphics* item;
	TWWWPixelMap tmp_pm;
	TWWWPixelMap* pm;
	iTWWWImage* iimage;
	slim_int curr_frame;
	slim_int  err;
	slim_bool ok;

	item = &(in_ictx->fItem->uGraphics);

	if (SVGDisplay_IsDrawSkippable(&(in_ictx->fStyleReader), slim_false, slim_false, slim_false)) {
		return SLIM_E_OK;
	}

	if (!SVGDraw_TRect_IsSafeRange(&(item->fLocalBound), in_tm)) {
		SLIM_DP(("TSVGDisplay_Render_DrawImage: Can Overflow!"));
		return SLIM_SVG_E_OVERFLOW;
	}

	if (!(in_image->fImage)) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	iimage     = TWWWImage_Locate(in_image->fImage);
	curr_frame = iimage->fCurFrame;
	TWWWImage_Unlocate(in_image->fImage);

	pm = TWWWImage_LockPixelMap(in_image->fImage, curr_frame);
	if (pm->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED) {
		err = TSVGDisplay_Render_DrawImagePixelMap(self, in_ctx, in_ictx, in_tm, pm, &(in_image->fRect));
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	} else {
		ok = TWWWPixelMap_InitializePixelMap(&tmp_pm, WWWImage_SVGNativePixelMapType(iimage->fClass, pm->fPixelMapType), pm->fWidth, pm->fHeight, pm);
		if (!ok) {
			SLIM_SVG_TRACE();
			err = SLIM_E_NOMEM;
			goto finish;
		}

		err = TSVGDisplay_Render_DrawImagePixelMap(self, in_ctx, in_ictx, in_tm, &tmp_pm, &(in_image->fRect));
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
		TWWWPixelMap_Finalize(&tmp_pm);
	}
 finish:

	TWWWImage_UnlockPixelMap(in_image->fImage, curr_frame);

	return err;
}

static slim_int
TSVGDisplay_GlyphDrawTextOne(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, slim_pix in_font, TFXPTransform* in_tm, slim_offlen* in_offlen, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r)
{
	slim_int err;
	slim_char* s;
	slim_int   len;
	slim_fxp   size;
	slim_pix   glyph_pix;
	TDisplayGlyph* glyph;
	TDisplayFont* font;
	TFXPTransform tm;

	SLIM_ASSERT(!TDisplayState_IsGlyph(in_ctx->fState));

	err  = SLIM_E_OK;
	size = in_ictx->fStyleReader.fFont->fFontSize;

	s   = TDisplayScope_LockContentString(&(in_ctx->fScope));
	s  += in_offlen->off;
	len = in_offlen->len;
	glyph_pix = TSVGDisplay_FontFindGlyph(self, in_font, s, len);
	TDisplayScope_UnlockContentString(&(in_ctx->fScope));

	if (!glyph_pix) {
		/* no glyph given : draw nothing */
		return SLIM_E_OK;
	}

	font  = TDisplayTree_LockFont(&(self->fTree), in_font);
	glyph = TDisplayTree_LockGlyph(&(self->fTree), glyph_pix);

	/*
	 * NOTE:
	 * copying style require re-all-validate, that cause performance problem.
	 * we can copy the style only if they have different style
	 * to sppeedup.
	 */	 
	TDisplayFont_GlyphTransform(font, glyph, size, in_x, in_y, in_r, &tm);
	TFXPTransform_SetAccumulate(&tm, in_tm, &tm);
	TSVGDisplay_SetRootTransform(self, glyph->fRoot, &tm);
	TSVGDisplay_ItemCopyStyle(self, glyph->fRoot, in_ctx->fState->fTrav.fPix);

	err = TSVGDisplay_ValidateGlyph(self, TDisplayTree_FirstChild(&(self->fTree), glyph->fRoot), SLIM_FXP_IFLOOR(in_ctx->fViewportSize.fX), SLIM_FXP_IFLOOR(in_ctx->fViewportSize.fY));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	err = TSVGDisplay_RenderGlyph(self, TDisplayTree_FirstChild(&(self->fTree), glyph->fRoot), SLIM_FXP_IFLOOR(in_ctx->fViewportSize.fX), SLIM_FXP_IFLOOR(in_ctx->fViewportSize.fY), in_ctx->fViewList, in_ctx->fNumViews, &(in_ctx->fState->fInvalArea));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

 finish:
	TDisplayTree_UnlockGlyph(&(self->fTree), glyph_pix);
	TDisplayTree_UnlockFont(&(self->fTree), in_font);

	return SLIM_E_OK;
}

static slim_int
TSVGDisplay_SystemDrawTextOne(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TFXPTransform* in_tm, slim_offlen* in_offlen, slim_fxp in_x, slim_fxp in_y, slim_fxp in_r)
{
	TDisplayDrawCookie  cookie;
	TDisplayItem_Graphics* item;
	TSVGDraw   draw;
	slim_bool  ok;
	slim_int   err;
	slim_char* contstr;
	TRect bound;

	item = &(in_ictx->fItem->uGraphics);

	ok = TSVGDraw_Initialize(&(self->fDrawClass), &draw);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	/* setup transform and styles */
	err = SVGDisplay_SetupDraw(&draw, &(in_ictx->fStyleReader), &cookie, TDisplayContext_CodeClass(in_ctx), in_tm, &(in_ctx->fViewportSize), &(item->fLocalBound));
	if (SLIM_E_OK != err) {
		goto finish;
	}

	TSVGDraw_SetRasterizeTypeByColorRendering(&draw, in_ictx->fStyleReader.fPaint->fColorRendering);

	if (SVGDisplay_IsDrawSkippable(&(in_ictx->fStyleReader), slim_true, slim_false, slim_true)) {
		err = SLIM_E_OK;
		goto finish_draw;
	}

	if (!SVGDraw_TRect_IsSafeRange(&(item->fLocalBound), in_tm)) {
		SLIM_DP(("TSVGDisplay_Render_DrawShape: Can Overflow!"));
		/* TODO: consider return value */
		goto finish_draw;
	}

	SLIM_ASSERT(TRect_SVG_IntersectRect(&(in_ctx->fState->fInvalArea), &(item->fScreenBound), slim_nil));

	contstr = TDisplayScope_LockContentString((TDisplayContext_Scope(in_ctx)));

	err = TSVGDraw_DrawText(&draw, self->fTextDC, self->fClass->fCharset, in_x, in_y, in_r, contstr + in_offlen->off, in_offlen->len, in_ctx->fViewList, in_ctx->fNumViews, &bound);
	TRect_UnionRect(&(item->fScreenBound), &bound, &(item->fScreenBound));

	TDisplayScope_UnlockContentString((TDisplayContext_Scope(in_ctx)));
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

 finish_draw:
	SVGDisplay_TeardownDraw(&draw, &(in_ictx->fStyleReader), &cookie);
 finish:
	TSVGDraw_Finalize(&draw);

	return err;
}

static slim_int
TSVGDisplay_Render_DrawText(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TStayCookie* in_stay, TFXPTransform* in_tm, slim_pix in_gr)
{
	slim_int err;
	slim_pix font;
	TDisplayText* text;
	TDisplayTextRender* render;

	render = &(in_ctx->fState->fTextRender);

	if (TDisplayState_IsGlyph(in_ctx->fState)) {
		/* malicious ... skip  */
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	font = TSVGDisplay_FindFontStyle(self, &(in_ctx->fScope), &(in_ictx->fItem->uBase.fStyle));

	if (!TDisplayTextRender_IsProgress(render)) {
		/* first time */
		TDisplayTextRender_Start(render, &(self->fTree), in_gr);
	}

	while (!TDisplayTextRender_IsEOL(&(in_ctx->fState->fTextRender))) {
		text = TDisplayTree_LockText(&(self->fTree), TDisplayTextRender_Text(render));
		if (font) {
			err = TSVGDisplay_GlyphDrawTextOne(self, in_ctx, in_ictx, font, in_tm, &(text->fOfflen), text->fX, text->fY, text->fRotate);
		} else {
			err = TSVGDisplay_SystemDrawTextOne(self, in_ctx, in_ictx, in_tm, &(text->fOfflen), text->fX, text->fY, text->fRotate);
		}
		TDisplayTree_UnlockText(&(self->fTree), TDisplayTextRender_Text(render));

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TDisplayTextRender_End(render);
			return err;
		}

		TDisplayTextRender_Next(render, &(self->fTree));

		if (!TStayCookie_IsStayable(in_stay)) {
			return SLIM_E_WOULDBLOCK;
		}
	}

	TDisplayTextRender_End(render);

	return SLIM_E_OK;
}

slim_int
TSVGDisplay_Render_Graphics(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx, TStayCookie* in_stay)
{
	slim_int err;
	TDisplayItem_Graphics* item;
	TDisplayCoord* coord;
	TDisplayGraphics*  gr;

	item  = &(in_ictx->fItem->uGraphics);
	coord = TDisplayTree_LockCoord(&(self->fTree), item->fCoord);
	gr    = TDisplayTree_LockGraphics(&(self->fTree), item->fGraphics);
	switch (gr->uBase.fType->fID) {
	case SLIM_SVG_DISPLAY_GR_TYPE_SHAPE:
		err = TSVGDisplay_Render_DrawShape(self, in_ctx, in_ictx, &(coord->fView), &(gr->uShape));
		break;
	case SLIM_SVG_DISPLAY_GR_TYPE_IMAGE:
		err = TSVGDisplay_Render_DrawImage(self, in_ctx, in_ictx, &(coord->fView), &(gr->uImage));
		break;
	case SLIM_SVG_DISPLAY_GR_TYPE_TEXT:
		err = TSVGDisplay_Render_DrawText(self, in_ctx, in_ictx, in_stay, &(coord->fView), item->fGraphics);
		break;
	default:
		err = SLIM_E_GENERIC;
		SLIM_ASSERT(slim_false);
		break;
	}
	TDisplayTree_UnlockDisplayItem(&(self->fTree), item->fGraphics);
	TDisplayTree_UnlockCoord(&(self->fTree), item->fCoord);

	return err;
}

static slim_int
TSVGDisplay_Render_Text(TSVGDisplay* self, TDisplayContext* in_ctx, TDisplayItemContext* in_ictx)
{
	TDisplayTextRender_Clear(&(in_ctx->fState->fTextRender));
	return SLIM_E_OK;
}

static slim_bool
TDisplayItemContext_IsRenderValidated(TDisplayItemContext* self, TRect* in_clip)
{
	slim_bool ok;

	ok = TRect_SVG_IntersectRect(in_clip, &(self->fItem->uBase.fScreenBound), slim_nil);
	if (!ok) {
		return slim_true;
	}

	ok = (SLIM_SVG_DISPLAY_NONE == TDisplayStyleReader_Display(&(self->fStyleReader)));
	if (ok) {
		return slim_true;
	}

	return slim_false;
}


slim_int
TSVGDisplay_RenderTraverse(TSVGDisplay* self, TDisplayContext* in_ctx, TStayCookie* in_stay)
{
	slim_int  err;
	TTreeTraverse* trav;

	trav = &(in_ctx->fState->fTrav);
	for (;;) {
		slim_int dir;
		slim_pix pix;

		TDisplayTreeTraverse_Next(trav, &(self->fTree), &pix, &dir);
		err = SLIM_E_OK;

		if (SLIM_DOWN == dir) {
			TDisplayItemContext item_ctx;

			TSVGDisplay_LockItemContext(self, pix, &(item_ctx));

			if (TDisplayItemContext_IsRenderValidated(&item_ctx, &(in_ctx->fState->fInvalArea))) {
				TDisplayTreeTraverse_SkipDescendants(trav);
				goto finish_item;
			}

			TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_VISIT, in_ctx->fState, pix);

			switch (TDisplayItemContext_TypeID(&item_ctx)) {
			case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
				TSVGDisplay_ContextUpdateScope(self, in_ctx, pix);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
				TSVGDisplay_ContextUpdateViewport(self, in_ctx, pix);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
				TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_DRAW, in_ctx, pix);
				err = TSVGDisplay_Render_Graphics(self, in_ctx, &item_ctx, in_stay);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
				err = TSVGDisplay_Render_Text(self, in_ctx, &item_ctx);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}

		finish_item:
			TSVGDisplay_UnlockItemContext(self, pix ,&(item_ctx));

			if (SLIM_E_WOULDBLOCK == err) {
				/* node blocked internally, so require re-visit */
				TDisplayTreeTraverse_SetVisited(&(in_ctx->fState->fTrav), slim_false);
			} else {
				SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			}

		} else {
			slim_pix ascent;

			switch (TSVGDisplay_ItemType(self, pix)) {
			case SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE:
				ascent = TSVGDisplay_FindAscent(self, TDisplayTree_Parent(&(self->fTree), pix), SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE);
				TSVGDisplay_ContextUpdateScope(self, in_ctx, ascent);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT:
				ascent = TSVGDisplay_FindAscent(self, TDisplayTree_Parent(&(self->fTree), pix), SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT);
				TSVGDisplay_ContextUpdateViewport(self, in_ctx, ascent);
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS:
				break;
			case SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE:
			case SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT:
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}

		}

		if(SLIM_E_OK != err) {

			SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
			return err;
		}

		if (TDisplayState_WholeVisited(in_ctx->fState)) {
			return SLIM_E_OK;
		}

		if (!TStayCookie_IsStayable(in_stay)) {
			return SLIM_E_WOULDBLOCK;
		}
	}

	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}

slim_int
TSVGDisplay_Render(TSVGDisplay* self, TDisplayState* in_state, TPixelMapView* in_target, slim_int in_target_sz, TStayCookie* in_stay)
{
	slim_int  err;
	TDisplayContext context;

	SLIM_ASSERT(TDisplayState_IsRendering(in_state));
	TSVGDisplay_DebugInspect(self, SLIM_SVG_DISPLAY_INSPECT_RENDERING, in_state, slim_nil);

	if (!in_state->fRoot) {
		return SLIM_E_OK;
	}

	TSVGDisplay_ContextResume(self, &context, in_state, in_target, in_target_sz);
	err = TSVGDisplay_RenderTraverse(self, &context, in_stay);
	TSVGDisplay_ContextSuspend(self, &context, in_state);
	SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

	return err;
}

static slim_int
TSVGDisplay_RenderPartialAttr(TSVGDisplay* self, slim_int in_attr, slim_pix in_dstart, slim_int in_width, slim_int in_height, TPixelMapView* in_target, slim_int in_target_sz, TRect* in_inval)
{
	slim_int  err;
	TStayCookie stay;
	TDisplayState state;
	TDisplayContext context;
	
	TDisplayState_Clear(&state);
	TDisplayState_Start(&state, SLIM_DISPLAY_STATE_RENDERING, in_attr, in_dstart, in_width, in_height);
	TDisplayState_InvalidateArea(&state, in_inval);
	TSVGDisplay_ContextResume(self, &context, &state, in_target, in_target_sz);
	TStayCookie_Set(&stay, SLIM_SVG_STAY_NEVERBLOCK);
	err = TSVGDisplay_RenderTraverse(self, &context, &stay);
	TSVGDisplay_ContextSuspend(self, &context, &state);
	TDisplayState_End(&state);
	SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

	return err;
}

slim_int
TSVGDisplay_RenderPartial(TSVGDisplay* self, slim_pix in_dstart, slim_int in_width, slim_int in_height, TPixelMapView* in_target, slim_int in_target_sz, TRect* in_inval)
{
	return TSVGDisplay_RenderPartialAttr(self, SLIM_DISPLAY_STATE_ATTR_NONE, in_dstart, in_width, in_height, in_target, in_target_sz, in_inval);
}

slim_int
TSVGDisplay_RenderGlyph(TSVGDisplay* self, slim_pix in_dstart, slim_int in_width, slim_int in_height, TPixelMapView* in_target, slim_int in_target_sz, TRect* in_inval)
{
	return TSVGDisplay_RenderPartialAttr(self, SLIM_DISPLAY_STATE_ATTR_GLYPH, in_dstart, in_width, in_height, in_target, in_target_sz, in_inval);
}
/* anchor related operations */

void
TSVGDisplay_ItemSetListener(TSVGDisplay *self, slim_pix in_ditem, slim_pix in_lsn)
{
	slim_pix bind;
	bind = TSVGDisplay_ItemBind(self, in_ditem);
	SLIM_ASSERT(bind);
	TSVGDisplay_BindSetListener(self, bind, in_lsn);
}

slim_pix
TSVGDisplay_ItemListener(TSVGDisplay *self, slim_pix in_ditem)
{
	slim_pix bind;

	bind = TSVGDisplay_ItemBind(self, in_ditem);
	if (slim_pix_nil == bind) {
		return slim_pix_nil;
	}

	return TSVGDisplay_BindListener(self, bind);
}

static slim_bool
SVGDisplay_IsFocusableTrue(TDisplayTree *in_tree, slim_pix in_ditem)
{
	slim_bool focusable;
	TDisplayStyleReader reader;
	TDisplayItem* item;

	item = TDisplayTree_LocateDisplayItem(in_tree, in_ditem);
	TDisplayStyleReader_Start(&reader, in_tree, &(item->uBase.fStyle), 0);
	focusable = (SLIM_SVG_FOCUSABLE_TRUE == TDisplayStyleReader_Focusable(&reader));
	TDisplayStyleReader_End(&reader);
	TDisplayTree_UnlocateDisplayItem(in_tree, in_ditem);
	return focusable;
}

static slim_bool
SVGDisplay_IsDisplayVisible(TDisplayTree *in_tree, slim_pix in_ditem)
{
	slim_pix  pix;

	SLIM_ASSERT(in_ditem);
	pix = in_ditem;
	while (pix) {
		slim_bool none;
		TDisplayStyleReader reader;
		TDisplayItem* item;
		item = TDisplayTree_LocateDisplayItem(in_tree, pix);
		TDisplayStyleReader_Start(&reader, in_tree, &(item->uBase.fStyle), 0);
		none = (SLIM_SVG_DISPLAY_NONE == TDisplayStyleReader_Display(&reader));
		TDisplayStyleReader_End(&reader);
		TDisplayTree_UnlocateDisplayItem(in_tree, pix);
		if (none) {
			return slim_false;
		}
		pix = TDisplayTree_Parent(in_tree, pix);
	}

	return slim_true;
}

slim_bool
TSVGDisplay_HasAncestorTranslateItem(TSVGDisplay *self, slim_pix in_ditem)
{
	slim_pix pix;
	slim_int type;

	SLIM_ASSERT(slim_pix_nil != in_ditem);
	pix = TSVGDisplay_ParentItem(self, in_ditem);
	while (slim_pix_nil != pix) {
		type = TSVGDisplay_ItemType(self, pix);
		if (SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE == type) {
			return slim_true;
		}

		pix = TSVGDisplay_ParentItem(self, pix);
	}

	return slim_false;
}

slim_bool
TSVGDisplay_HasAncestorImageItem(TSVGDisplay *self, slim_pix in_ditem)
{
	slim_pix pix;
	slim_int type;

	SLIM_ASSERT(slim_pix_nil != in_ditem);
	pix = TSVGDisplay_ParentItem(self, in_ditem);
	while (slim_pix_nil != pix) {
		type = TSVGDisplay_ItemType(self, pix);
		if (SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE == type) {
			return slim_true;
		}

		pix = TSVGDisplay_ParentItem(self, pix);
	}

	return slim_false;
}

slim_bool
TSVGDisplay_IsFocusable(TSVGDisplay *self, slim_pix in_ditem)
{
	slim_bool displayed, focusable;
	slim_bool has_area;
	TDisplayItem *item;
	
	item = TDisplayTree_LocateDisplayItem(&self->fTree, in_ditem);
	focusable = SVGDisplay_IsFocusableTrue(&self->fTree, in_ditem);
	has_area = !TRect_IsEmpty(&(item->uBase.fScreenBound));
	displayed = SVGDisplay_IsDisplayVisible(&self->fTree, in_ditem);
	TDisplayTree_UnlocateDisplayItem(&self->fTree, in_ditem);

	return has_area && displayed && focusable;
}

slim_pix
TSVGDisplay_CurrentFocus(TSVGDisplay *self)
{
	SLIM_ASSERT(slim_pix_nil == self->fCurrentFocus ||
				TSVGDisplay_NodeIsItem(self, self->fCurrentFocus));
	return self->fCurrentFocus;
}

void
TSVGDisplay_SetCurrentFocus(TSVGDisplay *self, slim_pix in_focus)
{
	SLIM_ASSERT(slim_pix_nil == in_focus ||
				TSVGDisplay_NodeIsItem(self, in_focus));
	self->fCurrentFocus = in_focus;
}

slim_pix
TSVGDisplay_FirstFocus(TSVGDisplay *self)
{
	return TSVGDisplay_NextFocus(self, TSVGDisplay_RootItem(self));
}

slim_pix
TSVGDisplay_NextFocus(TSVGDisplay *self, slim_pix in_focus)
{
	TDisplayTreeTraverse trav;
	slim_pix pix, root;
	slim_int dir;
	root = TSVGDisplay_RootItem(self);
	if (slim_pix_nil == in_focus)
		in_focus = root;
	TDisplayTreeTraverse_Initialize(&trav, in_focus, SLIM_DOWN);
	TDisplayTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
	while (!TDisplayTreeTraverse_Visited(&trav, root, SLIM_UP)) {
		TDisplayTreeTraverse_Next(&trav, &self->fTree, &pix, &dir);
		if (SLIM_DOWN == dir) {
			if (TSVGDisplay_IsFocusable(self, pix)) {
				return pix;
			}
		}
	}
	return slim_pix_nil;
}

slim_pix
TSVGDisplay_PrevFocus(TSVGDisplay *self, slim_pix in_focus)
{
	TDisplayTreeTraverse trav;
	slim_pix pix, root;
	slim_int dir;
	root = TSVGDisplay_RootItem(self);
	if (slim_pix_nil == in_focus)
		in_focus = root;
	TDisplayTreeTraverse_Initialize(&trav, in_focus, SLIM_UP);
	TDisplayTreeTraverse_Prev(&trav, &self->fTree, &pix, &dir);
	while (!TDisplayTreeTraverse_Visited(&trav, root, SLIM_UP)) {
		TDisplayTreeTraverse_Prev(&trav, &self->fTree, &pix, &dir);
		if (SLIM_UP == dir) {
			if (TSVGDisplay_IsFocusable(self, pix)) {
				return pix;
			}
		}
	}
	return slim_pix_nil;
}

slim_pix
TSVGDisplay_AscentFocus(TSVGDisplay *self, slim_pix in_focus)
{
	slim_pix pix;
	
	pix = TDisplayTree_Parent(&(self->fTree), in_focus);
	while (pix) {
		if (TSVGDisplay_IsFocusable(self, pix)) {
			return pix;
		}
		pix = TDisplayTree_Parent(&(self->fTree), pix);
	}

	return slim_pix_nil;
}

void
TSVGDisplay_ItemScreenBound(TSVGDisplay *self, slim_pix in_focus, TRect *out_rect)
{
	TDisplayItem *item;
	item = TDisplayTree_LocateDisplayItem(&self->fTree, in_focus);
	*out_rect = item->uBase.fScreenBound;
	TDisplayTree_UnlocateDisplayItem(&self->fTree, in_focus);
}

void
TFXPTransform_SetInvertViewportInfo(TFXPTransform *self, TFXPTransform *in_t0)
{
	slim_fxp_h val[6];
	SLIM_ASSERT(SLIM_FXP_H_EQL(self->fValues[1],  cSlim_fxp_h_zero) && SLIM_FXP_H_EQL(self->fValues[3], cSlim_fxp_h_zero));
	SLIM_FXP_H_DIV(val[0], cSlim_fxp_h_one, in_t0->fValues[0]);
	SLIM_FXP_H_SET(val[1], cSlim_fxp_h_zero);
	SLIM_FXP_H_DIV(val[2], in_t0->fValues[2], in_t0->fValues[0]);
	SLIM_FXP_H_NEG(val[2], val[2]);
	SLIM_FXP_H_SET(val[3], cSlim_fxp_h_zero);
	SLIM_FXP_H_DIV(val[4], cSlim_fxp_h_one, in_t0->fValues[4]);
	SLIM_FXP_H_DIV(val[5], in_t0->fValues[5], in_t0->fValues[4]);
	SLIM_FXP_H_NEG(val[5], val[5]);

	SLIM_FXP_H_SET(self->fValues[0], val[0]);
	SLIM_FXP_H_SET(self->fValues[1], val[1]);
	SLIM_FXP_H_SET(self->fValues[2], val[2]);
	SLIM_FXP_H_SET(self->fValues[3], val[3]);
	SLIM_FXP_H_SET(self->fValues[4], val[4]);
	SLIM_FXP_H_SET(self->fValues[5], val[5]);
}

void
TSVGDisplay_ItemBBox(TSVGDisplay *self, slim_pix in_ditem, TSVGBBoxRect *out_bbox)
{
	TDisplayItem *item;

	item = TDisplayTree_LocateDisplayItem(&self->fTree, in_ditem);
	TSVGBBoxRect_Copy(out_bbox, &(item->uBase.fBBox));
	TDisplayTree_UnlocateDisplayItem(&self->fTree, in_ditem);
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
