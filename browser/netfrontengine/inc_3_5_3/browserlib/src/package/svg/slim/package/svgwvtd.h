/*
	svgwvtd.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /Work/hajime/windmill/src/slim/test/svgbed/slim/www/ml/svg/svgnpp.h 9     04/06/10 22:43 Hajime $ */

#ifndef SLIM_WWW_SVGWVTD_H
#define SLIM_WWW_SVGWVTD_H

#include <slim/libcore.h>
#include <slim/www/ml/svg/svg.h> /* for TSVGTextDraw */

SLIM_BEGIN_C_LINKAGE

#ifdef  SLIM_CONFIG_USE_SVG

/*
 * Note:
 *  TWAVETextDraw assumes wave graphics peer initialized.
 */

struct TWAVETextDraw_ {
	TSVGTextDraw fBase;
};
typedef struct TWAVETextDraw_ TWAVETextDraw;

slim_bool TWAVETextDraw_Initialize(TWAVETextDraw* self);
void      TWAVETextDraw_Finalize(TWAVETextDraw* self);
#define   TWAVETextDraw_Context(self) ((TSVGTextDrawContext)self)

#else

typedef slim_opaque TWAVETextDraw;
#define   TWAVETextDraw_Initialize(self) (slim_true)
#define   TWAVETextDraw_Finalize(self) (slim_true)
#define   TWAVETextDraw_Context(self) ((TSVGTextDrawContext)self)

#endif

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVGWVTD_H*/

