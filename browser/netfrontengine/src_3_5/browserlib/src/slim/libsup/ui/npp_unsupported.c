/*
	npp_unsupported.c
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header* */

#include <slim/libwww.h>
#include <slim/www/npglue.h>
/* Use Sup Handler */
#include <sdk/sup/plgunsup.h>

struct TSupUnsupportedNPPData_ {
	NPWindow *fNPWindow;
	NPMIMEType fMIMEType;
	NPStream *fStream;
};
typedef struct TSupUnsupportedNPPData_ TSupUnsupportedNPPData;

SLIM_PRIVATE TWWWPixelMap *gSupUnsupportedPlugin_Large = slim_nil;
SLIM_PRIVATE TWWWPixelMap *gSupUnsupportedPlugin_Small = slim_nil;
SLIM_PRIVATE slim_char *gSupUnsupportedPlugin_Msg1 = SLIM_T("");
SLIM_PRIVATE slim_char *gSupUnsupportedPlugin_Msg2 = SLIM_T("");
SLIM_PRIVATE slim_char *gSupUnsupportedPlugin_Msg3 = SLIM_T("");

#define UNSUPPORTED_FRAME_THICKNESS (2)
#define UNSUPPORTED_WINDOW_MARGIN (5)
#define UNSUPPORTED_TEXT_MARGIN (2)

static NPError
NPP_Unsupported_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TSupUnsupportedNPPData *pdata;

	instance->pdata = NPN_MemAlloc(sizeof(TSupUnsupportedNPPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TSupUnsupportedNPPData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fNPWindow = slim_nil;
	for(; argc > 0; argc--, argn++, argv++) {
		SLIM_NSP_DP(("[%s,%s]", *argn, *argv));
	}
	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPNVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
NPP_Unsupported_Destroy(NPP instance, NPSavedData** save)
{
	NPN_MemFree(instance->pdata);
	return NPERR_NO_ERROR;
}

static void
NSPlugin_Unsupported_Progress(NPP instance)
{
	TRect r;
	TSupUnsupportedNPPData *pdata;
	NPWindow *npwindow;

	pdata = instance->pdata;
	npwindow = pdata->fNPWindow;

	if (!npwindow || !npwindow->window)
		return;
	TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);

	APA_InvalRect(instance, pdata->fNPWindow->window, &r);
	APA_UpdateWindow(instance, pdata->fNPWindow->window);
}

static NPError
NPP_Unsupported_SetWindow(NPP instance, NPWindow* window)
{
	TSupUnsupportedNPPData *p;
	p = instance->pdata;
	p->fNPWindow = window;
	p->fStream = slim_nil;

	if (window->window)
		NPN_SetTimer(instance, 500, NSPlugin_Unsupported_Progress);
	else
		NPN_KillTimer(instance);
	return NPERR_NO_ERROR;
}

static NPError
NPP_Unsupported_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TSupUnsupportedNPPData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
NPP_Unsupported_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TSupUnsupportedNPPData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
NPP_Unsupported_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
NPP_Unsupported_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	return len;
}

static void
NPP_Unsupported_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
}

static void
NSPlugin_Unsupported_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
        TFontStyle font_style;
        TAWSFont font;
        TAWSEmbedWindow window;
        TSupUnsupportedNPPData *pdata;
		TRect			rect, inner_r;
        slim_int        width, height;
        slim_int        x, y;
        slim_int        fontSize;
        slim_char       *msg1, *msg2, *msg3;
        slim_int        msg1Len, msg2Len, msg3Len;
        slim_int        msg1Width, msg2Width, msg3Width;

        pdata = instance->pdata;
		if(!pdata) {
			return;
		}
        window = pdata->fNPWindow->window;
		if(!window) {
			return;
		}
		width = pdata->fNPWindow->width;
		height = pdata->fNPWindow->height;
 
        /* Fill Background */
	    APA_FillRect(instance, window, in_dc, in_r, SLIM_COLOR_RGB(192,192,192));

		/* Draw Boarder */
		inner_r = *in_r;
		TRect_Inset(&inner_r, UNSUPPORTED_FRAME_THICKNESS, UNSUPPORTED_FRAME_THICKNESS);
		APA_FillRect(instance, window, in_dc, &inner_r, SLIM_COLOR_WHITE);
		if (gSupUnsupportedPlugin_Large == slim_nil ||
			gSupUnsupportedPlugin_Small == slim_nil) return;

        /* Message */
        msg1 = gSupUnsupportedPlugin_Msg1;
        msg2 = gSupUnsupportedPlugin_Msg2;
        msg3 = gSupUnsupportedPlugin_Msg3;

        /* Font */
        font_style.fFontSize = SLIM_FONT_SIZE_MEDIUM;
        font_style.fFontSizeAdjust = 0;
        font_style.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
        font_style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
        font_style.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
        font_style.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;

        font = APA_FindFont(instance, slim_nil, &font_style, SLIM_CHARSET_UNKNOWN);

        if (font_style.fFontSize < 0) {
            TAWSEmbedInterface *embed_if;

            embed_if = NPN_AWSEmbedInterface(instance);
            fontSize = embed_if->fFontDatabase->fFontSizeNameToValue[-font_style.fFontSize];
        } else {
            fontSize = font_style.fFontSize;
        }

        msg1Len = slim_strlen(msg1);
        msg2Len = slim_strlen(msg2);
        msg1Width = msg1Len * fontSize / 2;
        msg2Width = msg2Len * fontSize / 2;

        /* Determine position for image and texts */
        y = (height - SLIM_MAX(gSupUnsupportedPlugin_Large->fHeight, fontSize * 2 + UNSUPPORTED_TEXT_MARGIN)) / 2;
        x = (width -
             gSupUnsupportedPlugin_Large->fWidth - UNSUPPORTED_WINDOW_MARGIN - SLIM_MAX(msg1Width, msg2Width)) / 2;

        /* Check enough space? */
        if (x >= 0 && y >= 0) {
            /* Large Icon */
            TRect_SetXYWH(&rect,
                          x, y,
                          gSupUnsupportedPlugin_Large->fWidth,
                          gSupUnsupportedPlugin_Large->fHeight);
            APA_BitBlt(instance, window, in_dc, gSupUnsupportedPlugin_Large, &rect, 0, 0);

            /* Message1 */
            APA_DrawText(instance, window, in_dc, font,
                         msg1, msg1Len,
                         SLIM_CHARSET_UNKNOWN,
                         x + gSupUnsupportedPlugin_Large->fWidth + UNSUPPORTED_WINDOW_MARGIN, y,
                         0, 0,
                         SLIM_COLOR_BLACK);

            /* Message2 */
            APA_DrawText(instance, window, in_dc, font,
                         msg2, msg2Len,
                         SLIM_CHARSET_UNKNOWN,
                         x + gSupUnsupportedPlugin_Large->fWidth + UNSUPPORTED_WINDOW_MARGIN, y + fontSize + UNSUPPORTED_TEXT_MARGIN,
                         0, 0,
                         SLIM_COLOR_BLACK);
        } else {
            /* Small Icon */
            TRect_SetXYWH(&rect,
                          2, 2,
                          gSupUnsupportedPlugin_Small->fWidth,
                          gSupUnsupportedPlugin_Small->fHeight);
            APA_BitBlt(instance, window, in_dc, gSupUnsupportedPlugin_Small, &rect, 0, 0);

			/* Font */
			font_style.fFontSize = SLIM_FONT_SIZE_SMALL;
	        font = APA_FindFont(instance, slim_nil, &font_style, SLIM_CHARSET_UNKNOWN);

			if (font_style.fFontSize < 0) {
				TAWSEmbedInterface *embed_if;

				embed_if = NPN_AWSEmbedInterface(instance);
				fontSize = embed_if->fFontDatabase->fFontSizeNameToValue[-font_style.fFontSize];
			} else {
				fontSize = font_style.fFontSize;
			}

			msg3Len = slim_strlen(msg3);
			msg3Width = msg3Len * fontSize / 2;

			/* Determine position for image and texts */
	        y = (height - (fontSize + UNSUPPORTED_TEXT_MARGIN));
			x = (width -
				gSupUnsupportedPlugin_Small->fWidth - UNSUPPORTED_WINDOW_MARGIN - msg3Width) / 2;

			if(x >= 0 && y >= 0){
				/* Message3 */
				APA_DrawText(instance, window, in_dc, font,
							 msg3, msg3Len,
							 SLIM_CHARSET_UNKNOWN,
							 0 + gSupUnsupportedPlugin_Small->fWidth + UNSUPPORTED_WINDOW_MARGIN, 2,
							 0, 0,
							 SLIM_COLOR_BLACK);
			}
        }
        APA_ForgetFont(instance, font);
}

static int16
NPP_Unsupported_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TSupUnsupportedNPPData *pdata;
	NPWindow *npwindow;

	pdata = instance->pdata;
	npwindow = pdata->fNPWindow;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
		NSPlugin_Unsupported_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
		break;
	}
	return slim_true;
}

/* */


static NPError
NPP_Unsupported_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    return NPERR_GENERIC_ERROR;
}


static slim_bool
TNSPlugin_Unsupported_Initialize(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	return slim_true;
}

static void
TNSPlugin_Unsupported_Finalize(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
}

/* API */
slim_bool
Sup_Unsupported_Initialize(TWWWPixelMap *in_pixelmap_large,
						   TWWWPixelMap *in_pixelmap_small,
						   slim_char *in_msg_large_1,
						   slim_char *in_msg_large_2,
						   slim_char *in_msg_small)
{
	gSupUnsupportedPlugin_Large = in_pixelmap_large;
	gSupUnsupportedPlugin_Small = in_pixelmap_small;
	gSupUnsupportedPlugin_Msg1 = in_msg_large_1;
	gSupUnsupportedPlugin_Msg2 = in_msg_large_2;
	gSupUnsupportedPlugin_Msg3 = in_msg_small;

    return slim_true;
}

void
Sup_Unsupported_Finalize(void)
{
	/* Nothing to do */
}

slim_bool
TNSPlugin_RegisterUnsupportedClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_Unsupported_Initialize;
	plugin_class.fClassFinProc = TNSPlugin_Unsupported_Finalize;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = NPP_Unsupported_New;
	plugin_class.fNPPFuncs.destroy = NPP_Unsupported_Destroy;
	plugin_class.fNPPFuncs.setwindow = NPP_Unsupported_SetWindow;
	plugin_class.fNPPFuncs.newstream = NPP_Unsupported_NewStream;
	plugin_class.fNPPFuncs.destroystream = NPP_Unsupported_DestroyStream;
	plugin_class.fNPPFuncs.asfile = NPP_Unsupported_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = NPP_Unsupported_WriteReady;
	plugin_class.fNPPFuncs.write = NPP_Unsupported_Write;
	plugin_class.fNPPFuncs.event = NPP_Unsupported_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = NPP_Unsupported_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("Unsupported"));
	plugin_class.fDescription = String_NewCS(SLIM_T("Unsupported"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/x-not-support"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T(""));
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("Unsupported"));

	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	return slim_false;
}

