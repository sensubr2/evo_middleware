/*
	eaglenftd.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_EAGLENFTD_H
#define SLIM_EAGLENFTD_H

#include <slim/libwww.h> /* AWS, etc */

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_EAGLE

struct TNFTextDraw_ {
	TEAGLETextDraw fBase;
};
typedef struct TNFTextDraw_ TNFTextDraw;

SLIM_API slim_bool TNFTextDraw_Initialize(TNFTextDraw* in_draw);
SLIM_API void      TNFTextDraw_Finalize(TNFTextDraw* in_draw);
#define	TNFTextDraw_Base(self) (&((self)->fBase))
SLIM_API void      TNFTextDraw_SetDrawTextToPixelMapProc(TNFTextDraw* self, EAGLETextDraw_DrawTextToPixelMapProc in_proc);

#else

typedef slim_opaque TNFTextDraw;
#define TNFTextDraw_Initialize(self) (slim_true)
#define TNFTextDraw_Finalize(self) (slim_true)
#define TNFTextDraw_Base(self) (self)
#define TNFTextDraw_SetDrawTextToPixelMapProc(self, proc) (slim_true)
#endif /* SLIM_CONFIG_USE_EAGLE */

SLIM_END_C_LINKAGE

#endif/*SLIM_EAGLENFTD_H*/

