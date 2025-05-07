#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"

#include "hdiosd.h"
#include "scrnman.h"

typedef struct graphic_object
{
    GRAPHIC_OBJ_PROPS properties;    /* colour depth, num colours, num bitmaps */
    OSDAREA           osdarea;       /* Contains coords, colour depth, etc. */
    GRAPHIC_OBJ_TYPE  go_type;       /* Either subtitle or fingerprint */
    TAG               go_tag;        /* Unique identifier */
    TAG               mem_tag;       /* Pointer to CMM tag for the palette + bitmap */
    BOOLEAN           sent;          /* Has the bitmap been sent to the EPG yet */
    BOOLEAN           mem_owned;     /* TRUE if CMM block owned by subtitle task */
} GRAPHIC_OBJECT;


STATUS APIClearArea(TAG area_tag, UBYTE bg_colour)
{

}
STATUS FreeOSDArea(TAG area_tag)
    {
    return OK;
    }

void InitialiseOSDLanguage(void)
    {
    return OK;
    }

STATUS GetOSDLanguage(ISO639 *lang)
{
return OK;
}

STATUS SetOSDLanguage(const ISO639 *lang)
{
return OK;
}

STATUS GuiDrawTextTrueColor(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *font_format)
{
return OK;
}

STATUS APIDavinci_SetOutputResolution(ULONG resolution)
{
return OK;
}

STATUS GetAreaBitsPerPixel(TAG area_tag, BPP *bits_per_pixel)
{
	return OK;
}

STATUS ShowArea(TAG area_tag, BOOLEAN show)
{
return OK;
}

STATUS GuiDrawRow(TAG area, USHORT x, USHORT y, UBYTE *l_buf, USHORT width)
{
    return OK;
}
STATUS GuiDrawGraphicObjectRow(TAG go_tag, USHORT x, USHORT y, UBYTE *indata, USHORT width)
{
    return OK;
}

STATUS RequestOSDArea(const OSDAREA *area, TAG *area_tag)
{
    return OK;
}

STATUS GuiGetGraphicObjectBPP(TAG go_tag, BPP *bits_per_pixel)
{
return OK;
}

STATUS GuiClearGraphicObject(TAG go_tag, UBYTE bg_colour)
{
return OK;
}

STATUS GuiClearGraphicObjectTrueColor(TAG go_tag, ULONG colourInARGB)
{
    return OK;
}

STATUS GuiDisplayGraphicObject(TAG go_tag)
{
    return OK;
}

STATUS GuiRemoveGraphicObject(TAG go_tag)
{
    return OK;
}

GRAPHIC_OBJECT *GuiGetGraphicObject(TAG go_tag)
{
    return OK;
}

STATUS GuiCreateGraphicObjectEx(const GraphicObjectV2 *graphicObject, TAG *goTag)
{
return OK;
}

STATUS GuiClearGraphicObjectPool(void)
{
return OK;
}

STATUS GetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height)
{
	return FEATURE_NOT_SUPPORTED;
}

STATUS CoreMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y)
{
return OK;
}

void HDSurface_attach(void)
{

}

STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
{
return OK;
}
STATUS APIRgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv)
{
return OK;
}



ULONG crc32(ULONG crc, const UBYTE *buf, ULONG len)
{
    return 0;
}

HDI_STATUS HDIOSDDisplay (BOOLEAN display_OSD)
{
    return 0;
}

