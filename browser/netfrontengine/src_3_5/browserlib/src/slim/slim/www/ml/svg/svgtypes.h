/*
	svgtypes.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_TYPES_H
#define SLIM_WWW_SVG_TYPES_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 *	use TPreserveAspectRatio fAlign. 
 */
enum {
	SLIM_SVG_PAR_ALIGN_NIL,			/* not specified */
	SLIM_SVG_PAR_ALIGN_none,
	SLIM_SVG_PAR_ALIGN_xMinYMin,
	SLIM_SVG_PAR_ALIGN_xMidYMin,
	SLIM_SVG_PAR_ALIGN_xMaxYMin,
	SLIM_SVG_PAR_ALIGN_xMinYMid,
	SLIM_SVG_PAR_ALIGN_xMidYMid,
	SLIM_SVG_PAR_ALIGN_xMaxYMid,
	SLIM_SVG_PAR_ALIGN_xMinYMax,
	SLIM_SVG_PAR_ALIGN_xMidYMax,
	SLIM_SVG_PAR_ALIGN_xMaxYMax,
	SLIM_SVG_PAR_ALIGN_TYPES
};

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/* SLIM_WWW_SVG_TYPES_H */
