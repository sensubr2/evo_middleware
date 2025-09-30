/*
	canvas.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CANVAS_H
#define SLIM_CANVAS_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_CANVAS

typedef struct iTWWWCanvas_ **TWWWCanvas;
typedef struct iTCanvasGradient_ **TCanvasGradient;

enum {
	SLIM_WWWCANVAS_STYLE_UNKNOWN,
	SLIM_WWWCANVAS_STYLE_COLOR,
	SLIM_WWWCANVAS_STYLE_GRADIENT,
	SLIM_WWWCANVAS_STYLE_PATTERN,
	SLIM_WWWCANVAS_STYLES
};

#endif /* SLIM_CONFIG_USE_CANVAS */

SLIM_END_C_LINKAGE

#endif
