/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : GIF
*  File Name           : gif_stubs.c
*  Author              : 
*  Originated          :
*
*  Description         : API stubs are exposed to application if the the feature FEATURE_GIF_IMAGE is not enabled.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:     $$Date:   $
*
******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"

STATUS APIGetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifDecodeIntoBuffer(/*TAG area, */UBYTE *imageBuffer, OSDYUVCOLOUR *palette, const UBYTE *gif_data)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifInitialize(const UBYTE *gif_data, TAG *gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifDestroy(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifGetAnimationStatus(TAG gif_tag, USHORT *ani_status, USHORT *frame_number)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifHide(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifSetDisplayParameters(TAG area, TAG gif_tag, USHORT x, USHORT y, USHORT dw, USHORT dh)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifShow(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifStart(TAG gif_tag, BOOLEAN anim_infinite)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIGifStop(TAG gif_tag)
{
	return (ILLEGAL_FEATURE);
}

STATUS APIIsAnimatedGif(const UBYTE *gif_data, BOOLEAN *isAnimated)
{
	return (ILLEGAL_FEATURE);
}
