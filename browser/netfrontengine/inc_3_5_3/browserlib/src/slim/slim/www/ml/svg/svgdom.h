/*
	svgdom.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_DOM_H
#define SLIM_WWW_SVG_DOM_H

#include <slim/libcore.h>
#include <slim/www/ml/svg/svgplyr.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG
#ifdef SLIM_CONFIG_SVG_USE_DOM

enum{
	SLIM_SVG_E_DOM_SUCCESS = 0,
	SLIM_SVG_E_DOM_INDEX_SIZE_ERR = 1,
	SLIM_SVG_E_DOM_HIERARCHY_REQUEST_ERR = 3,
	SLIM_SVG_E_DOM_WRONG_DOCUMENT_ERR = 4,
	SLIM_SVG_E_DOM_NO_MODIFICATION_ALLOWED_ERR = 7,
	SLIM_SVG_E_DOM_NOT_FOUND_ERR = 8,
	SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR = 9,
	SLIM_SVG_E_DOM_INVALID_STATE_ERR = 11,
	SLIM_SVG_E_DOM_INVALID_MODIFICATION_ERR = 13,
	SLIM_SVG_E_DOM_INVALID_ACCESS_ERR = 15,
	SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR = 17,
	/* SVGException */
	SLIM_SVG_E_DOM_SVG_INVALID_VALUE_ERR = 51,
	SLIM_SVG_E_DOM_SVG_MATRIX_NOT_INVERTABLE = 52,
	/* implementation depend error */
	SLIM_SVG_E_DOM_NOMEM = 100,
	/* NOTFOUNT differs from NOT_FOUND_ERR and handled internally */
	SLIM_SVG_E_DOM_NOTFOUND, 
	SLIM_SVG_E_DOM_SAME_LISTENER,
	SLIM_SVG_E_DOM_YIELD,
	SLIM_SVG_E_DOM_NOT_IMPLEMENTATION,
	SLIM_SVG_E_DOM_INVALID,
	SLIM_SVG_E_DOM_NULL,
	SLIM_SVG_E_DOM_GENERIC,
	SLIM_SVG_DOM_types
};

enum {
	SLIM_SVG_DOM_PATH_CURVE_TO = 67,
	SLIM_SVG_DOM_PATH_LINE_TO = 76,
	SLIM_SVG_DOM_PATH_MOVE_TO = 77,
	SLIM_SVG_DOM_PATH_QUAD_TO = 81,
	SLIM_SVG_DOM_PATH_CLOSE = 90,
	SLIM_SVG_DOM_PATHS
};

typedef struct TSVGPath_ TSVGPath;
typedef struct TSVGMatrix_ TSVGMatrix;

#ifdef SLIM_CONFIG_SVG_USE_DOM_INTERFACE

typedef struct TSVGDOM_ TSVGDOM;

SLIM_API TSVGDOM *SVGDOM_New(TSVGPlayer *self);
SLIM_API void TSVGDOM_Delete(TSVGDOM *self);

/* Document */
SLIM_API slim_int TSVGDOM_Document_createElementNS(TSVGDOM *self, slim_char *in_namespace_uri, slim_int in_namespace_uri_len, slim_char *in_qualified_name, slim_int in_qualified_name_len, slim_pix *out_element);
SLIM_API slim_int TSVGDOM_Document_documentElement(TSVGDOM *self, slim_pix *out_element);
SLIM_API slim_int TSVGDOM_Document_getElementById(TSVGDOM *self, slim_char *in_id, slim_int in_id_len, slim_pix *out_element);

/* Node */
SLIM_API slim_int TSVGDOM_Node_appendChild(TSVGDOM *self, slim_pix in_ctx_node, slim_pix in_new_child, slim_pix *out_node);
SLIM_API slim_int TSVGDOM_Node_localName(TSVGDOM *self, slim_pix in_ctx_node, TString *out_str);
SLIM_API slim_int TSVGDOM_Node_namespaceURI(TSVGDOM *self, slim_pix in_ctx_node, TString *out_str);
SLIM_API slim_int TSVGDOM_Node_parentNode(TSVGDOM *self, slim_pix in_ctx_node, slim_pix *out_node);
SLIM_API slim_int TSVGDOM_Node_insertBefore(TSVGDOM *self, slim_pix in_ctx_node, slim_pix in_new_child, slim_pix in_ref_child, slim_pix *out_node);
SLIM_API slim_int TSVGDOM_Node_removeChild(TSVGDOM *self, slim_pix in_ctx_node, slim_pix in_old_child, slim_pix *out_node);

/* SVGAnimationElement */
SLIM_API slim_int TSVGDOM_ElementTimeControl_beginElementAt(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_offset);
SLIM_API slim_int TSVGDOM_ElementTimeControl_endElementAt(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_offset);

/* SVGElement */
SLIM_API slim_int TSVGDOM_SVGElement_getId(TSVGDOM *self, slim_pix in_ctx_pix, TString *out_str);
SLIM_API slim_int TSVGDOM_SVGElement_setId(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_id, slim_int in_id_len);

SLIM_API slim_int TSVGDOM_ElementTraversal_firstElementChild(TSVGDOM *self, slim_pix in_ctx_pix, slim_pix *out_pix);
SLIM_API slim_int TSVGDOM_ElementTraversal_nextElementSibling(TSVGDOM *self, slim_pix in_ctx_pix, slim_pix *out_pix);

SLIM_API slim_int TSVGDOM_TraitAccess_getMatrixTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGMatrix *out_matrix);
SLIM_API slim_int TSVGDOM_TraitAccess_getFloatTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_fxp);
SLIM_API slim_int TSVGDOM_TraitAccess_getPathTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *out_path);
SLIM_API slim_int TSVGDOM_TraitAccess_getRectTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height);
SLIM_API slim_int TSVGDOM_TraitAccess_getRGBColorTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_r, slim_int *out_g, slim_int *out_b);
SLIM_API slim_int TSVGDOM_TraitAccess_getTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TString *out_str);
SLIM_API slim_int TSVGDOM_TraitAccess_getTraitNS(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, TString *out_str);
SLIM_API slim_int TSVGDOM_TraitAccess_setFloatTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_val);
SLIM_API slim_int TSVGDOM_TraitAccess_setMatrixTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGMatrix *in_matrix);
SLIM_API slim_int TSVGDOM_TraitAccess_setPathTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *in_path);
SLIM_API slim_int TSVGDOM_TraitAccess_setRectTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_x, slim_fxp in_y, slim_fxp in_width, slim_fxp in_height);
SLIM_API slim_int TSVGDOM_TraitAccess_setRGBColorTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int in_r, slim_int in_g, slim_int in_b);
SLIM_API slim_int TSVGDOM_TraitAccess_setTrait(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);
SLIM_API slim_int TSVGDOM_TraitAccess_setTraitNS(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);

/* SVGLocatableElement */
SLIM_API slim_int TSVGDOM_SVGLocatable_getBBox(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height);
SLIM_API slim_int TSVGDOM_SVGLocatable_getScreenBBox(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height);
SLIM_API slim_int TSVGDOM_SVGLocatable_getScreenCTM(TSVGDOM* self, slim_pix in_ctx_pix, TSVGMatrix *out_matrix);

/* SVGMatrix */
SLIM_API slim_int TSVGDOM_SVGMatrix_getComponent(TSVGDOM *self, TSVGMatrix *in_matrix, slim_int in_index, slim_fxp_h *out_component);
SLIM_API slim_int TSVGDOM_SVGMatrix_inverse(TSVGDOM *self, TSVGMatrix *in_matrix, TSVGMatrix *out_inverse_matrix);
SLIM_API slim_int TSVGDOM_SVGMatrix_mMultiply(TSVGDOM *self, TSVGMatrix *inout_matrix, TSVGMatrix *in_second_matrix);
SLIM_API slim_int TSVGDOM_SVGMatrix_mRotate(TSVGDOM *self, TSVGMatrix *inout_matrix, slim_fxp in_angle);
SLIM_API slim_int TSVGDOM_SVGMatrix_mScale(TSVGDOM *self, TSVGMatrix *inout_matrix, slim_fxp in_scale);
SLIM_API slim_int TSVGDOM_SVGMatrix_mTranslate(TSVGDOM *self, TSVGMatrix *inout_matrix, slim_fxp in_x, slim_fxp in_y);

/* SVG path */
SLIM_API slim_int TSVGDOM_SVGPath_close(TSVGDOM *self, TSVGPath *in_path);
SLIM_API slim_int TSVGDOM_SVGPath_curveTo(TSVGDOM *self, TSVGPath *in_path,slim_fxp in_x1, slim_fxp in_y1, slim_fxp in_x2, slim_fxp in_y2, slim_fxp in_x3, slim_fxp in_y3);
SLIM_API slim_int TSVGDOM_SVGPath_getNumberOfSegment(TSVGDOM *self, TSVGPath *in_path, slim_int *out_seg_num);
SLIM_API slim_int TSVGDOM_SVGPath_getSegment(TSVGDOM *self, TSVGPath *in_path, slim_int in_cmd_index, slim_int *out_seg);
SLIM_API slim_int TSVGDOM_SVGPath_getSegmentParam(TSVGDOM *self, TSVGPath *in_path);
SLIM_API slim_int TSVGDOM_SVGPath_lineTo(TSVGDOM *self, TSVGPath *in_path, slim_fxp in_x, slim_fxp in_y);
SLIM_API slim_int TSVGDOM_SVGPath_moveTo(TSVGDOM *self, TSVGPath *in_path, slim_fxp in_x, slim_fxp in_y);
SLIM_API slim_int TSVGDOM_SVGPath_quadTo(TSVGDOM *self, TSVGPath *in_path, slim_fxp in_x1, slim_fxp in_y1, slim_fxp in_x2, slim_fxp in_y2);

/* SVGSVGElement*/
SLIM_API slim_int TSVGDOM_SVGSVGElement_createSVGMatrixComponents(TSVGDOM *self, slim_fxp_h in_a, slim_fxp_h in_b, slim_fxp_h in_c, slim_fxp_h in_d, slim_fxp_h in_e, slim_fxp_h in_f, TSVGMatrix *out_matrix);
SLIM_API slim_int TSVGDOM_SVGSVGElement_createSVGPath(TSVGDOM *self, TSVGPath *out_path);
SLIM_API slim_int TSVGDOM_SVGSVGElement_deleteSVGPath(TSVGDOM *self, TSVGPath *in_path);
SLIM_API slim_int TSVGDOM_SVGSVGElement_getCurrentRotate(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp* out_fxp);
SLIM_API slim_int TSVGDOM_SVGSVGElement_getCurrentScale(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp* out_fxp);
SLIM_API slim_int TSVGDOM_SVGSVGElement_getCurrentTime(TSVGDOM* self, slim_pix in_ctx_pix, slim_fxp *out_time);
SLIM_API slim_int TSVGDOM_SVGSVGElement_getCurrentTranslate(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp *out_x, slim_fxp *out_y);
SLIM_API slim_int TSVGDOM_SVGSVGElement_setCurrentRotate(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_fxp);
SLIM_API slim_int TSVGDOM_SVGSVGElement_setCurrentScale(TSVGDOM *self, slim_pix in_ctx_pix, slim_fxp in_fxp);
SLIM_API slim_int TSVGDOM_SVGSVGElement_setCurrentTime(TSVGDOM* self, slim_pix in_ctx_pix, slim_fxp in_time);

/* utility */
SLIM_API slim_int TSVGDOM_RenderedElement(TSVGDOM* self, slim_int in_x, slim_int in_y, slim_pix *out_element);

/* for JSR-226 */
slim_int TSVGDOM_TraitAccess_getPathTrait_ArraySize(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_commands_num, slim_int *out_params_num);
slim_int TSVGDOM_TraitAccess_getPathTrait_Array(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_short *out_commands, slim_int in_commands_num, slim_fxp *out_params, slim_int in_params_num);
slim_int TSVGDOM_TraitAccess_setPathTrait_Array(TSVGDOM *self, slim_pix in_ctx_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_short *in_commands, slim_int in_commands_num, slim_fxp *in_params, slim_int in_params_num);

#endif /*SLIM_CONFIG_SVG_USE_DOM_INTERFACE*/

#endif /*SLIM_CONFIG_SVG_USE_DOM*/
#endif /*SLIM_CONFIG_USE_SVG*/

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_DOM_H*/
