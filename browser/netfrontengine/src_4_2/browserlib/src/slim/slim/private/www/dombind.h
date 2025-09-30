/*
	dombind.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOMBIND_H_PRIVATE
#define SLIM_DOMBIND_H_PRIVATE

SLIM_BEGIN_C_LINKAGE


#ifdef SLIM_CONFIG_DOM

#if defined SLIM_CONFIG_USE_TYPEDARRAYS && defined SLIM_CONFIG_USE_HBBTV
#define SLIM_DOM_MAX_MODULES 5
#elif defined SLIM_CONFIG_USE_TYPEDARRAYS || defined SLIM_CONFIG_USE_HBBTV
#define SLIM_DOM_MAX_MODULES 4
#else 
#define SLIM_DOM_MAX_MODULES 3
#endif

/* Ugh!: These values have to be same as values defined in dom_idl2txt.pl */
#define SLIM_DOM_ATTR_RW 1
#define SLIM_DOM_ATTR_RO 2
#define SLIM_DOM_ATTR_MIX 4
#define SLIM_DOM_ATTR_TOSTRING 8
#define SLIM_DOM_ATTR_TONUMBER 16
#define SLIM_DOM_ATTR_DONTENUM 32
#define SLIM_DOM_ATTR_ALL (SLIM_DOM_ATTR_RW|SLIM_DOM_ATTR_RO|SLIM_DOM_ATTR_MIX|SLIM_DOM_ATTR_TOSTRING|SLIM_DOM_ATTR_TONUMBER|SLIM_DOM_ATTR_DONTENUM)

#ifdef SLIM_CONFIG_LOOM
#include <slim/private/www/loom_dom0bind.h>
#include <slim/private/www/loom_dom1bind.h>
#include <slim/private/www/loom_dom2bind.h>
#include <slim/private/www/loom_dom712bind.h>
#include <slim/private/www/loom_dom822bind.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/private/www/dom0bind.h>
#include <slim/private/www/dom1bind.h>
#include <slim/private/www/dom2bind.h>
#include <slim/private/www/dom712bind.h>
#include <slim/private/www/dom822bind.h>
#endif /* end !SLIM_CONFIG_LOOM */

#include <slim/private/token/domc.h>

#define CreateNodeObj(window_pix, tree_pix, rw) \
 (!TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine, (window_pix), (tree_pix), (rw), -1, out_val)))

#define CreateNodeObjWithIF(window_pix, tree_pix, iftype, rw) \
 (!TDOMObj_IsNil(DOMBind_CreateNodeObj(in_bind->fClass, in_engine, (window_pix), (tree_pix), (rw), (iftype), out_val)))

#define CreateSimpleObj(iftype, rw, attr) \
 (!TDOMObj_IsNil(\
	TDOMBind_CreateSimpleObj(in_bind, in_engine, in_obj, &in_info->fBase, (rw), (attr), (iftype), out_val)))

#define CreateComplexObj(iftype, arg, rw, attr) \
 (!TDOMObj_IsNil(\
	TDOMBind_CreateComplexObj(in_bind, in_engine, in_obj, &in_info->fBase, arg, (rw), (attr), (iftype), out_val)))

#define CreateSimpleList(iftype, rw, attr) \
 (!TDOMObj_IsNil(\
	DOMBind_CreateSimpleList(in_bind->fClass, in_engine, in_obj, &in_info->fBase, slim_nil, (rw), (attr), (iftype), out_val)))
#define CreateSimpleListWithToken(iftype, tknam, rw, attr) \
 (!TDOMObj_IsNil(\
	DOMBind_CreateSimpleList(in_bind->fClass, in_engine, in_obj, &in_info->fBase, (tknam), (rw), (attr), (iftype), out_val)))

#define CreateComplexList(iftype, arg, rw, attr) \
 (!TDOMObj_IsNil(\
	DOMBind_CreateComplexList(in_bind->fClass, in_engine, in_obj, &in_info->fBase, (arg), (rw), (attr), (iftype), out_val)))

#define CreateAttrNodeMap(rw) \
 (!TDOMObj_IsNil(\
	DOMBind_CreateAttrNodeMap(in_engine, in_obj, (rw), out_val)))

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif
