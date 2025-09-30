/*
	slim_wwwcanvas_transform.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/www/canvas.h>

#ifdef SLIM_CONFIG_USE_CANVAS

void
TWWWCanvas_Scale(TWWWCanvas self, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	TFXPTransform tm;
	slim_fxp x, y;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	TFXPTransform_SetScale(&tm, x, y);
	TFXPTransform_SetAccumulate(&iself->fCtx.fTransform, &iself->fCtx.fTransform, &tm);
	TWWWCanvas_Unlock(self);
}

void
TWWWCanvas_Rotate(TWWWCanvas self, slim_double in_rotate)
{
	iTWWWCanvas *iself;
	TFXPTransform tm;
	slim_fxp rotate;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_DRADIAN_TO_DEGREE(rotate, in_rotate);
	TFXPTransform_SetRotate(&tm, rotate);
	TFXPTransform_SetAccumulate(&iself->fCtx.fTransform, &iself->fCtx.fTransform, &tm);
	TWWWCanvas_Unlock(self);
}

void
TWWWCanvas_Translate(TWWWCanvas self, slim_double in_x, slim_double in_y)
{
	iTWWWCanvas *iself;
	TFXPTransform tm;
	slim_fxp x, y;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(x, in_x);
	SLIM_FXP_SET_DOUBLE(y, in_y);
	TFXPTransform_SetTranslate(&tm, x, y);
	TFXPTransform_SetAccumulate(&iself->fCtx.fTransform, &iself->fCtx.fTransform, &tm);
	TWWWCanvas_Unlock(self);
}

void
TWWWCanvas_Transform(TWWWCanvas self, slim_double in_m11, slim_double in_m12,
	slim_double in_m21, slim_double in_m22, slim_double in_dx, slim_double in_dy)
{
	iTWWWCanvas *iself;
	TFXPTransform tm;
	slim_fxp m11, m12, m21, m22, dx, dy;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(m11, in_m11);
	SLIM_FXP_SET_DOUBLE(m12, in_m12);
	SLIM_FXP_SET_DOUBLE(m21, in_m21);
	SLIM_FXP_SET_DOUBLE(m22, in_m22);
	SLIM_FXP_SET_DOUBLE(dx, in_dx);
	SLIM_FXP_SET_DOUBLE(dy, in_dy);
	TFXPTransform_SetMatrix(&tm, m11, m21, dx, m12, m22, dy);
	TFXPTransform_SetAccumulate(&iself->fCtx.fTransform, &iself->fCtx.fTransform, &tm);
	TWWWCanvas_Unlock(self);
}

void
TWWWCanvas_SetTransform(TWWWCanvas self, slim_double in_m11, slim_double in_m12,
	slim_double in_m21, slim_double in_m22, slim_double in_dx, slim_double in_dy)
{
	iTWWWCanvas *iself;
	slim_fxp m11, m12, m21, m22, dx, dy;

	iself = TWWWCanvas_Lock(self);
	SLIM_FXP_SET_DOUBLE(m11, in_m11);
	SLIM_FXP_SET_DOUBLE(m12, in_m12);
	SLIM_FXP_SET_DOUBLE(m21, in_m21);
	SLIM_FXP_SET_DOUBLE(m22, in_m22);
	SLIM_FXP_SET_DOUBLE(dx, in_dx);
	SLIM_FXP_SET_DOUBLE(dy, in_dy);
	TFXPTransform_SetMatrix(&iself->fCtx.fTransform, m11, m21, dx, m12, m22, dy);
	TWWWCanvas_Unlock(self);
}

#endif /* SLIM_CONFIG_USE_CANVAS */
