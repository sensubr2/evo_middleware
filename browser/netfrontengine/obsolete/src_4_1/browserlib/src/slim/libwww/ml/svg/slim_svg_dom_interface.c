/*
	slim_svg_dom_interface.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/www/ml/svg/svgdom.h>
#include <slim/private/www/ml/svg/svgdom.h>
#include <slim/private/www/ml/svg/svgplyr.h>

#ifdef  SLIM_CONFIG_USE_SVG
#ifdef SLIM_CONFIG_SVG_USE_DOM

#ifdef SLIM_CONFIG_SVG_USE_DOM_INTERFACE

SLIM_API TSVGDOM *
SVGDOM_New(TSVGPlayer *in_player)
{
	TSVGDOM *self;
	TSVGBound *bound;

	bound = &(in_player->fMaker.fRootScript->fBound);
	if (!bound) {
		return slim_nil;
	}
	
	self = slim_memory_zeroalloc(sizeof(TSVGDOM));
	if (!self) {
		return slim_nil;
	}
	self->fBound = bound;

	return self;
}

SLIM_API void
TSVGDOM_Delete(TSVGDOM *self)
{
	slim_memory_free(self);
}


SLIM_API slim_int
TSVGDOM_Document_createElementNS(TSVGDOM *self, slim_char *in_namespace_uri, slim_int in_namespace_uri_len, slim_char *in_qualified_name, slim_int in_qualified_name_len, slim_pix *out_element)
{
	slim_int err;
	err = TSVGBound_Document_createElementNSSS(self->fBound, in_namespace_uri, in_namespace_uri_len, in_qualified_name, in_qualified_name_len, out_element);

	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	SLIM_ASSERT(*out_element);
	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_Document_documentElement(TSVGDOM *self, slim_pix *out_element)
{
	slim_int err;

	err = TSVGBound_Document_documentElement(self->fBound, out_element);

	return err;
}

SLIM_API slim_int
TSVGDOM_Document_getElementById(TSVGDOM *self, slim_char *in_id, slim_int in_id_len, slim_pix *out_element)
{
	slim_int err;
	err = TSVGBound_Document_getElementByIdSS(self->fBound, in_id, in_id_len, out_element);

	return err;
}

SLIM_API slim_int
TSVGDOM_Node_appendChild(TSVGDOM *self, slim_pix in_ctx_node, slim_pix in_new_child, slim_pix *out_node)
{
	TSVGBound *bound;
	slim_int err;
	slim_bool ok;

	bound = self->fBound;
	if (bound->fReplyState == SLIM_SVG_BOUND_REPLY_NORMAL) {
		if (TSVGBound_IsAncestorOrSelf(bound, in_ctx_node, in_new_child)){
			return SLIM_SVG_E_DOM_HIERARCHY_REQUEST_ERR;
		}
		if (!TSVGDocument_BoxIsRemovable(TSVGBound_Document(bound), in_new_child)) {
			return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		}
		if (TSVGBound_IsChained(bound, in_new_child)) {
			err = TSVGBound_Node_removeChild(bound, TSVGBound_ParentNode(bound, in_new_child), in_new_child, slim_nil);
			SLIM_SVG_TRACE_IF(err != SLIM_SVG_E_DOM_YIELD);
			SLIM_ASSERT(bound->fWaitMsg == SLIM_SVG_BOUND_MSG_REMOVECHILD);
			return err;
		} else {
			ok = TSVGBound_StartAppend(bound, in_ctx_node, in_new_child);
			if (!ok) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		}
	}

	switch(bound->fWaitMsg) {
	case SLIM_SVG_BOUND_MSG_REMOVECHILD:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			ok = TSVGBound_StartAppend(bound, in_ctx_node, in_new_child);
			if(!ok) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
	case SLIM_SVG_BOUND_MSG_APPENDCHILD:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			SLIM_ASSERT(bound->fMsgResult.fItem.uPix == in_new_child);
			if (out_node) {
				*out_node = bound->fMsgResult.fItem.uPix;
			}
			bound->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
			return SLIM_SVG_E_DOM_SUCCESS;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
	default :
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

SLIM_API slim_int
TSVGDOM_Node_localName(TSVGDOM *self, slim_pix in_ctx_node, TString *out_str)
{
	slim_int err;

	err = TSVGBound_SVGElement_localName(self->fBound, in_ctx_node, out_str);
	
	return err;
}

SLIM_API slim_int
TSVGDOM_Node_namespaceURI(TSVGDOM *self, slim_pix in_ctx_node, TString *out_str)
{
	slim_int err;

	err = TSVGBound_SVGElement_namespaceURI(self->fBound, in_ctx_node, out_str);

	return err;
}

SLIM_API slim_int
TSVGDOM_Node_parentNode(TSVGDOM *self, slim_pix in_ctx_node, slim_pix *out_node)
{
	*out_node = TSVGBound_ParentNode(self->fBound, in_ctx_node);

	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_Node_insertBefore(TSVGDOM *self, slim_pix in_ctx_node, slim_pix in_new_child, slim_pix in_ref_child, slim_pix *out_node)
{
	TSVGBound *bound;
	slim_int err;
	slim_bool ok;

	if (!in_ref_child) {
		err = TSVGDOM_Node_appendChild(self, in_ctx_node, in_new_child, out_node);
		return err;
	}

	bound = self->fBound;
	if (bound->fReplyState == SLIM_SVG_BOUND_REPLY_NORMAL) {
		if (TSVGBound_IsAncestorOrSelf(bound, in_ctx_node, in_new_child)) {
			return SLIM_SVG_E_DOM_HIERARCHY_REQUEST_ERR;
		}
		if (!TSVGBound_IsChild(bound, in_ctx_node, in_ref_child)) {
			return SLIM_SVG_E_DOM_NOT_FOUND_ERR;
		}
		if (!TSVGDocument_BoxIsRemovable(TSVGBind_Document(self), in_new_child)) {
			return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		}
		if (TSVGBound_IsChained(bound, in_new_child)) {
			err = TSVGBound_Node_removeChild(bound, TSVGBound_ParentNode(bound, in_new_child), in_new_child, slim_nil);
			SLIM_SVG_TRACE_IF(err != SLIM_SVG_E_DOM_YIELD);
			SLIM_ASSERT(bound->fWaitMsg == SLIM_SVG_BOUND_MSG_REMOVECHILD);
			return err;
		} else {
			ok = TSVGBound_StartInsertBefore(bound, in_ctx_node, in_new_child, in_ref_child);
			if (!ok) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		}
	}
	switch(bound->fWaitMsg) {
	case SLIM_SVG_BOUND_MSG_REMOVECHILD:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			ok = TSVGBound_StartInsertBefore(bound, in_ctx_node, in_new_child, in_ref_child);
			if (!ok) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
	case SLIM_SVG_BOUND_MSG_INSERTBEFORE:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			SLIM_ASSERT(bound->fMsgResult.fItem.uPix == in_new_child);
			if (out_node) {
				*out_node = bound->fMsgResult.fItem.uPix;
			}
			bound->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
			return SLIM_SVG_E_DOM_SUCCESS;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
	default :
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

SLIM_API slim_int
TSVGDOM_Node_removeChild(TSVGDOM *self, slim_pix in_ctx_node, slim_pix in_old_child, slim_pix *out_node)
{
	slim_int err;

	err = TSVGBound_Node_removeChild(self->fBound, in_ctx_node, in_old_child, out_node);

	return err;
}

SLIM_API slim_int
TSVGDOM_ElementTimeControl_beginElementAt(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_offset)
{
	slim_int err;

	err = TSVGBound_ElementTimeControl_beginElementAt(self->fBound, in_ctx_pix, in_offset);

	return err;
}

SLIM_API slim_int
TSVGDOM_ElementTimeControl_endElementAt(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_offset)
{
	slim_int err;

	err = TSVGBound_ElementTimeControl_endElementAt(self->fBound, in_ctx_pix, in_offset);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGElement_getId(TSVGDOM *self, slim_pix in_ctx_pix, TString *out_str)
{
	slim_int err;

	err = TSVGBound_SVGElement_id(self->fBound, in_ctx_pix, out_str);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGElement_setId(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_id, slim_int in_id_len)
{
	slim_int err;

	err = TSVGBound_TraitAccess_setId(self->fBound, in_ctx_pix, in_id, in_id_len);

	return err;
}

SLIM_API slim_int
TSVGDOM_ElementTraversal_firstElementChild(TSVGDOM *self, slim_pix in_ctx_pix, slim_pix *out_pix)
{
	*out_pix = TSVGBound_ElementTraversal_firstElementChild(self->fBound, in_ctx_pix);
	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_ElementTraversal_nextElementSibling(TSVGDOM *self, slim_pix in_ctx_pix, slim_pix *out_pix)
{
	*out_pix = TSVGBound_ElementTraversal_nextElementSibling(self->fBound, in_ctx_pix);
	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getMatrixTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGMatrix *out_matrix)
{
	slim_int err;
	slim_fxp_h a, b, c, d, e, f;

	err = TSVGBound_TraitAccess_getMatrixTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, &a, &b, &c, &d, &e, &f);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TSVGMatrix_SetMatrixFXPH(out_matrix, a, b, c, d, e, f);

	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getFloatTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_fxp)
{
	slim_int err;

	err = TSVGBound_TraitAccess_getFloatTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, out_fxp);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getPathTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *out_path)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getRectTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height)
{
	slim_int err;

	err = TSVGBound_TraitAccess_getRectTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, out_x, out_y, out_width, out_height);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getRGBColorTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_r, slim_int *out_g, slim_int *out_b)
{
	slim_int err;

	err = TSVGBound_TraitAccess_getRGBColorTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, out_r, out_g, out_b);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TString *out_str)
{
	slim_int err;

	err = TSVGBound_TraitAccess_getTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, out_str);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_getTraitNS(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, TString *out_str)
{
	slim_int err;

	err = TSVGBound_TraitAccess_getTraitNS(self->fBound, in_ctx_pix, in_namespace, in_namespace_len, in_name, in_name_len, out_str);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setFloatTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_val)
{
	slim_int err;

	err = TSVGBound_TraitAccess_setFloatTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, in_val);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setMatrixTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGMatrix *in_matrix)
{
	slim_int err;
	slim_fxp_h a, b, c, d, e, f;

	TSVGMatrix_Get(in_matrix, 0, 0, &a);
	TSVGMatrix_Get(in_matrix, 0, 1, &b);
	TSVGMatrix_Get(in_matrix, 1, 0, &c);
	TSVGMatrix_Get(in_matrix, 1, 1, &d);
	TSVGMatrix_Get(in_matrix, 2, 0, &e);
	TSVGMatrix_Get(in_matrix, 2, 1, &f);

	err = TSVGBound_TraitAccess_setMatrixTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, a, b, c, d, e, f);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setPathTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *in_path)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setRectTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_x, slim_fxp in_y, slim_fxp in_width, slim_fxp in_height)
{
	slim_int err;

	err = TSVGBound_TraitAccess_setRectTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, in_x, in_y, in_width, in_height);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setRGBColorTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int in_r, slim_int in_g, slim_int in_b)
{
	slim_int err;

	err = TSVGBound_TraitAccess_setRGBColorTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, in_r, in_g, in_b);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
	slim_int err;

	err = TSVGBound_TraitAccess_setTrait(self->fBound, in_ctx_pix, in_name, in_name_len, in_val, in_val_len);

	return err;
}

SLIM_API slim_int
TSVGDOM_TraitAccess_setTraitNS(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
	slim_int err;

	err = TSVGBound_TraitAccess_setTraitNS(self->fBound, in_ctx_pix, in_namespace, in_namespace_len, in_name, in_name_len, in_val, in_val_len);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGLocatable_getBBox(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height)
{
	slim_int err;

	err = TSVGBound_SVGLocatable_getBBox(self->fBound, in_ctx_pix, out_x, out_y, out_width, out_height);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGLocatable_getScreenBBox(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height)
{
	slim_int err;

	err = TSVGBound_SVGLocatable_getScreenBBox(self->fBound, in_ctx_pix, out_x, out_y, out_width, out_height);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGLocatable_getScreenCTM(TSVGDOM* self, slim_pix in_ctx_pix, TSVGMatrix *out_matrix)
{
	slim_int err;
	TFXPTransform trfm;
	slim_fxp_h a, b, c, d, e, f;
	
	err = TSVGBound_SVGLocatable_getScreenCTM(self->fBound, in_ctx_pix, &trfm);
	if (SLIM_SVG_E_DOM_SUCCESS == err) {
		TFXPTransform_Get(&trfm, 0, 0, &a);
		TFXPTransform_Get(&trfm, 0, 1, &b);
		TFXPTransform_Get(&trfm, 0, 2, &c);
		TFXPTransform_Get(&trfm, 1, 0, &d);
		TFXPTransform_Get(&trfm, 1, 1, &e);
		TFXPTransform_Get(&trfm, 1, 2, &f);

		TSVGMatrix_SetMatrixFXPH(out_matrix, a, d, b, e, c, f);

		return SLIM_SVG_E_DOM_SUCCESS;
	}

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGMatrix_getComponent(TSVGDOM *self, TSVGMatrix *in_matrix, slim_int in_index, slim_fxp_h *out_component)
{
	slim_int i, j;
	
	if (in_index < 0 || in_index > 5) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INDEX_SIZE_ERR;
	}

	i = in_index / 2;
	SLIM_ASSERT((0 <= i) && (i <= 2));
	j = in_index % 2;
	SLIM_ASSERT((0 <= j) && (j <= 1));
	TSVGMatrix_Get(in_matrix, i, j, out_component);
	
	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGMatrix_inverse(TSVGDOM *self, TSVGMatrix *in_matrix, TSVGMatrix *out_inverse_matrix)
{
	slim_fxp_h a1, b1, c1, d1, e1, f1;
	slim_fxp_h a2, b2, c2, d2, e2, f2;
	slim_fxp_h determinant;
	slim_fxp_h t1, t2;

	TSVGMatrix_Get(in_matrix, 0, 0, &a1);
	TSVGMatrix_Get(in_matrix, 0, 1, &b1);
	TSVGMatrix_Get(in_matrix, 1, 0, &c1);
	TSVGMatrix_Get(in_matrix, 1, 1, &d1);
	TSVGMatrix_Get(in_matrix, 2, 0, &e1);
	TSVGMatrix_Get(in_matrix, 2, 1, &f1);

	SLIM_FXP_H_MUL(t1, a1, d1);
	SLIM_FXP_H_MUL(t2, b1, c1);
	SLIM_FXP_H_SUB(determinant, t1, t2);
	if (SLIM_FXP_H_EQL(determinant, cSlim_fxp_h_zero)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_SVG_MATRIX_NOT_INVERTABLE;
	}

	SLIM_FXP_H_DIV(a2, d1, determinant);

	SLIM_FXP_H_NEG(b2, b1);
	SLIM_FXP_H_DIV(b2, b2, determinant);

	SLIM_FXP_H_NEG(c2, c1);
	SLIM_FXP_H_DIV(c2, c2, determinant);

	SLIM_FXP_H_DIV(d2, a1, determinant);

	SLIM_FXP_H_MUL(t1, c1, f1);
	SLIM_FXP_H_MUL(t2, d1, e1);
	SLIM_FXP_H_SUB(e2, t1, t2);
	SLIM_FXP_H_DIV(e2, e2, determinant);

	SLIM_FXP_H_MUL(t1, b1, e1);
	SLIM_FXP_H_MUL(t2, a1, f1);
	SLIM_FXP_H_SUB(f2, t1, t2);
	SLIM_FXP_H_DIV(f2, f2, determinant);

	TSVGMatrix_SetMatrixFXPH(out_inverse_matrix, a2, b2, c2, d2, e2, f2);

	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGMatrix_mMultiply(TSVGDOM *self, TSVGMatrix *inout_matrix, TSVGMatrix *in_second_matrix)
{
	TSVGMatrix_SetAccumulate(inout_matrix, inout_matrix, in_second_matrix);
	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGMatrix_mRotate(TSVGDOM *self, TSVGMatrix *inout_matrix, slim_fxp in_angle)
{
	TSVGMatrix rotate;

	TSVGMatrix_SetRotate(&rotate, in_angle);
	TSVGMatrix_SetAccumulate(inout_matrix, inout_matrix, &rotate);
	
	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGMatrix_mScale(TSVGDOM *self, TSVGMatrix *inout_matrix, slim_fxp in_scale)
{
	TSVGMatrix scale;

	TSVGMatrix_SetScale(&scale, in_scale);
	TSVGMatrix_SetAccumulate(inout_matrix, inout_matrix, &scale);

	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGMatrix_mTranslate(TSVGDOM *self, TSVGMatrix *inout_matrix, slim_fxp in_x, slim_fxp in_y)
{
	TSVGMatrix translate;

	TSVGMatrix_SetTranslate(&translate, in_x, in_y);
	TSVGMatrix_SetAccumulate(inout_matrix, inout_matrix, &translate);

	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGPath_close(TSVGDOM *self, TSVGPath *in_path)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_curveTo(TSVGDOM *self, TSVGPath *in_path,slim_fxp in_x1, slim_fxp in_y1, slim_fxp in_x2, slim_fxp in_y2, slim_fxp in_x3, slim_fxp in_y3)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_getNumberOfSegment(TSVGDOM *self, TSVGPath *in_path, slim_int *out_seg_num)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_getSegment(TSVGDOM *self, TSVGPath *in_path, slim_int in_cmd_index, slim_int *out_seg)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_getSegmentParam(TSVGDOM *self, TSVGPath *in_path)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_lineTo(TSVGDOM *self, TSVGPath *in_path, slim_fxp in_x, slim_fxp in_y)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_moveTo(TSVGDOM *self, TSVGPath *in_path, slim_fxp in_x, slim_fxp in_y)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGPath_quadTo(TSVGDOM *self, TSVGPath *in_path, slim_fxp in_x1, slim_fxp in_y1, slim_fxp in_x2, slim_fxp in_y2)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_createSVGMatrixComponents(TSVGDOM *self, slim_fxp_h in_a, slim_fxp_h in_b, slim_fxp_h in_c, slim_fxp_h in_d, slim_fxp_h in_e, slim_fxp_h in_f, TSVGMatrix *out_matrix)
{
	TSVGMatrix_SetMatrixFXPH(out_matrix, in_a, in_b, in_c, in_d, in_e, in_f);

	return SLIM_SVG_E_DOM_SUCCESS;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_createSVGPath(TSVGDOM *self, TSVGPath *out_path)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}

SLIM_API slim_int TSVGDOM_SVGSVGElement_deleteSVGPath(TSVGDOM *self, TSVGPath *in_path)
{
	/* TODO imple */
	return SLIM_SVG_E_DOM_NOT_IMPLEMENTATION;
}


SLIM_API slim_int
TSVGDOM_SVGSVGElement_getCurrentRotate(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp* out_fxp)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_currentRotate(self->fBound, in_ctx_pix, out_fxp);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_getCurrentScale(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp* out_fxp)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_currentScale(self->fBound, in_ctx_pix, out_fxp);
	return err;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_getCurrentTime(TSVGDOM* self, slim_pix in_ctx_pix, slim_fxp *out_time)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_getCurrentTime(self->fBound, in_ctx_pix, out_time);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_getCurrentTranslate(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp *out_x, slim_fxp *out_y)
{
	slim_int err;
	TFXPTuple tuple;
	
	err = TSVGBound_SVGSVGElement_currentTranslate(self->fBound, in_ctx_pix, &tuple);
	if (SLIM_SVG_E_DOM_SUCCESS == err) {
		*out_x = tuple.fX;
		*out_y = tuple.fY;
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_setCurrentRotate(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_fxp)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_setCurrentRotate(self->fBound, in_ctx_pix, in_fxp);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_setCurrentScale(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_fxp)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_setCurrentScale(self->fBound, in_ctx_pix, in_fxp);

	return err;
}

SLIM_API slim_int
TSVGDOM_SVGSVGElement_setCurrentTime(TSVGDOM* self, slim_pix in_ctx_pix, slim_fxp in_time)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_setCurrentTime(self->fBound, in_ctx_pix, in_time);

	return err;
}

SLIM_API slim_int
TSVGDOM_RenderedElement(TSVGDOM* self, slim_int in_x, slim_int in_y, slim_pix *out_element)
{
	slim_int err;

	err = TSVGBound_RenderedElement(self->fBound, in_x, in_y, out_element);
	return err;
}

/* for JSR-226 */
slim_int
TSVGDOM_TraitAccess_getPathTrait_ArraySize(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_commands_num, slim_int *out_params_num)
{
	slim_int err;
	TSVGPath path;

	err = TSVGBound_TraitAccess_getPathTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, &path);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	*out_commands_num = TSVGPath_NumberOfSegments(&path);
	*out_params_num = TSVGPath_NumberOfSegmentParams(&path);
	TSVGPath_Free(&path);

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGDOM_TraitAccess_getPathTrait_Array(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_short *out_commands, slim_int in_commands_num, slim_fxp *out_params, slim_int in_params_num)
{
	slim_int err, i;
	TSVGPath path;
	slim_int cmd;

	err = TSVGBound_TraitAccess_getPathTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, &path);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	for (i = 0; i < in_commands_num; i++) {
		err = TSVGPath_GetSegment(&path, i, &cmd);
		out_commands[i] = (slim_short)cmd;
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TSVGPath_Free(&path);
			return SLIM_SVG_E_DOM_INDEX_SIZE_ERR;
		}
	}

	for (i = 0; i < in_params_num; i++) {
		err = TSVGPath_SeekSegmentParam(&path, i, &out_params[i]);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TSVGPath_Free(&path);
			return SLIM_SVG_E_DOM_INDEX_SIZE_ERR;
		}
	}

	TSVGPath_Free(&path);
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGDOM_TraitAccess_setPathTrait_Array(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_short *in_commands, slim_int in_commands_num, slim_fxp *in_params, slim_int in_params_num)
{
	slim_int err, i, j, p;
	TSVGPath path;
	TFXPCodeBuilder builder;
	TFXPCode code;
	
	p = 0;
	TSVGBound_InitSVGPath(self->fBound, &path);
	if ((in_commands_num > 0) && (SLIM_SVG_DOM_PATH_MOVE_TO != in_commands[0])) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR;
	}

	err = SLIM_E_OK;
	TFXPCodeBuilder_Initialize(&builder, path.fClass, &code);
	for (i = 0;i < in_commands_num; i++) {
		SLIM_ASSERT(p <= in_params_num);
		switch (in_commands[i]) {
		case SLIM_SVG_DOM_PATH_CURVE_TO:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_C, 0);
			if (SLIM_E_OK != err) {
				goto finish;
			}
			for (j = 0; j < 6; j++) {
				err = TFXPCodeBuilder_AppendParam(&builder, in_params[p+j]);
				if (SLIM_E_OK != err) {
					goto finish;
				}
			}
			p += 6;
			break;
		case SLIM_SVG_DOM_PATH_LINE_TO:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_L, 0);
			if (SLIM_E_OK != err) {
				goto finish;
			}
			for (j = 0;j < 2;j++) {
				err = TFXPCodeBuilder_AppendParam(&builder, in_params[p+j]);
				if (SLIM_E_OK != err) {
					goto finish;
				}
			}
			p += 2;
			break;
		case SLIM_SVG_DOM_PATH_MOVE_TO:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_M, 0);
			if (SLIM_E_OK != err) {
				goto finish;
			}
			for (j = 0; j < 2;j++) {
				err = TFXPCodeBuilder_AppendParam(&builder, in_params[p+j]);
				if (SLIM_E_OK != err) {
					goto finish;
				}
			}
			p += 2;
			break;
		case SLIM_SVG_DOM_PATH_QUAD_TO:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_Q, 0);
			if (SLIM_E_OK != err) {
				goto finish;
			}
			for (j = 0; j < 4;j++) {
				err = TFXPCodeBuilder_AppendParam(&builder, in_params[p+j]);
				if (SLIM_E_OK != err) {
					goto finish;
				}
			}
			p += 4;
			break;
		case SLIM_SVG_DOM_PATH_CLOSE:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_Z, 0);
			if (SLIM_E_OK != err) {
				goto finish;
			}
			break;
		default:
			break;
		}
	}
 finish:
	TFXPCodeBuilder_Finalize(&builder);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	path.fCode = code;
	TSVGPath_ReuseFreeList(&path);
	err = TSVGBound_TraitAccess_setPathTrait(self->fBound, in_ctx_pix, in_attr_name, in_attr_len, &path);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

#else
typedef slim_opaque slim_this_is_just_a_trick_0;
#endif /* SLIM_CONFIG_SVG_USE_DOM_INTERFACE */

#else
typedef slim_opaque slim_this_is_just_a_trick_1;
#endif /* SLIM_CONFIG_SVG_USE_DOM */

#else
typedef slim_opaque slim_this_is_just_a_trick_2;
#endif /* SLIM_CONFIG_USE_SVG */
