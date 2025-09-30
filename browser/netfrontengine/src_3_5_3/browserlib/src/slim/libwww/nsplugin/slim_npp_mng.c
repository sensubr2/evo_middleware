/*
	slim_npp_mng.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* New libpng already includes the setjmp.h header */
/*#include <setjmp.h>*/

#include <slim/libcodec.h>
#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifndef SLIM_CONFIG_USE_COVERITY_CONFIG
#include <ext/libpng/png.h>
#endif /* SLIM_CONFIG_USE_COVERITY_CONFIG */

/**
 * Plugin Data
 *
 * @ buffer                                   buffer+fStopOff  buffer+fEndOff
 * @ +-----------------+----------------------+----------------+
 * @ |### used data ###|%%% available data %%%|                |
 * @ +-----------------+----------------------+----------------+
 * @ |<------------------ content length --------------------->|
 */
struct TMngPData_ {
    /*** The following members are for the internal MNG decoder ***/
    TImageDecoder fDecoder; /* It need to be the first member */
    TWWWImage fImage;
    slim_int fStopOff;
    slim_int fEndOff; /* -1 means unknown */
    TImageDecoderClass *fDecoderClass;
    TWWWImageClass *fImageClass;
	slim_int fNextFrameExpire;
	slim_int fFlag;
	slim_int fDecodedFrames;
    /*** The following members are for NSPlugin ***/
    NPP fInstance;
	TAWSEmbedWindow fEmbedWindow;
    slim_int fEmbedWindowWidth;
    slim_int fEmbedWindowHeight;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	TColor fBackgroundColor;
	char *fHrefCs;
	char *fTargetCs;
};
typedef struct TMngPData_ TMngPData;

/**
 * @param len  the increase of the input data
 * @param out_poll  polling status
 *
 * @return  Length of data the function read.
 *          Negative value means an error.
 */
static slim_int
TMngPData_DecodeMng(TMngPData *pdata, slim_int len, slim_int *out_poll)
{
    slim_int poll = SLIM_POLL_ERROR;
    slim_byte *buffer;
    int32 bufferLen;

    /*SLIM_DP(("TMngPData_DecodeMng()"));*/
    SLIM_ASSERT(pdata != slim_nil);
    pdata->fStopOff += len;
    buffer = NPN_LockStream(pdata->fInstance, pdata->fStream, &bufferLen);
    if (bufferLen < pdata->fStopOff) {
        NPN_UnlockStream(pdata->fInstance, pdata->fStream);
        SLIM_DP(("MNG Plugin: bufferLen < pdata->fStopOff"));
        len = -1;
		goto escape;
    }
    poll = (*pdata->fDecoderClass->fProgressProc)
        (pdata->fDecoder, pdata->fImage, buffer, pdata->fStopOff, pdata->fEndOff,
		 pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight);
    NPN_UnlockStream(pdata->fInstance, pdata->fStream);
    if ((poll & SLIM_POLL_BITMASK) == SLIM_POLL_ERROR) {
        SLIM_DP(("MNG Plugin: Error in the Decoder's Progress"));
        len = -1;
		goto escape;
    }
    if (poll & SLIM_POLL_DONEBIT) {
		iTWWWImage *img;
		slim_bool is_last_loop;
		slim_int frames;

        (*pdata->fDecoderClass->fDeleteProc)(pdata->fDecoder);
		img = TWWWImage_Locate(pdata->fImage);
		frames = img->fFrames;
		is_last_loop = img->fLoops > 0 && img->fCurLoop == img->fLoops - 1;
		TWWWImage_Unlocate(pdata->fImage);
		if (is_last_loop || frames <= SLIM_IMAGEINCL_MAX_DECODED_IMAGE) {
			/* A decoder stops */
			pdata->fDecoder = slim_nil;
		} else {
			/* A decoder continues (active animation decoder) */
			pdata->fDecoder = (*pdata->fDecoderClass->fNewProc)(pdata->fDecoderClass);
			/*SLIM_DP(("MNG Plugin: re-initialize TMNGDecoder"));*/
			if (pdata->fDecoder == slim_nil) {
				pdata->fFlag |= SLIM_IMAGEINC_NOTIMAGE | SLIM_IMAGEINC_ALLBITS;
				SLIM_DP(("MNG Plugin: Couldn't re-initialize TMNGDecoder"));
				len = -1;
				goto escape;
			}
		}
    }
 escape:
    if (out_poll)
		*out_poll = poll;
    return len;
}

/**
 * @param len  the increase of the input data
 * @param out_poll  polling status
 *
 * @return  Length of data the function read.
 *          Negative value means an error.
 */
static slim_int
TMngPData_StartMng(TMngPData *pdata, slim_int len, slim_int *out_poll)
{
    slim_int poll = SLIM_POLL_ERROR;
    slim_byte *buffer;
	slim_int width = -1, height = -1;
    int32 bufferLen;

    /*SLIM_DP(("TMngPData_StartMng()"));*/
    pdata->fStopOff = len;
    pdata->fEndOff = pdata->fStream->end;
	/* Initialize TMNGDecoder */
    pdata->fDecoder = (*pdata->fDecoderClass->fNewProc)(pdata->fDecoderClass);
    if (pdata->fDecoder == slim_nil) {
		pdata->fFlag |= SLIM_IMAGEINC_NOTIMAGE;
        SLIM_DP(("MNG Plugin: Couldn't initialize TMNGDecoder"));
        len = -1;
		goto escape;
    }
    /* Get the size of the image */
    buffer = NPN_LockStream(pdata->fInstance, pdata->fStream, &bufferLen);
    if (bufferLen < len) {
        NPN_UnlockStream(pdata->fInstance, pdata->fStream);
        SLIM_DP(("MNG Plugin: bufferLen < len"));
        len = -1;
		goto escape;
    }
    poll = (*pdata->fDecoderClass->fGetSizeProc)
        ( buffer, len, pdata->fEndOff, pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight,
		  &width, &height); /* Ugh!: Not needed */
    NPN_UnlockStream(pdata->fInstance, pdata->fStream);
    if ((poll & SLIM_POLL_BITMASK) != SLIM_POLL_DONE){
        SLIM_DP(("MNG Plugin: Couldn't get the size of the image"));
        len = -1;
		goto escape;
    }
    /* Initialize TWWWImage */
    pdata->fImage = WWWImage_New(pdata->fImageClass);
    if (pdata->fImage == slim_nil) {
        SLIM_DP(("MNG Plugin: Couldn't create a new TWWWImage"));
        len = -1;
		goto escape;
    }
    SLIM_DP(("MNG Plugin: width=%d, height=%d", width, height));
 escape:
	if (out_poll)
		*out_poll = poll;
	return len;
}

static void
TMngPData_StopMng(TMngPData *pdata)
{
    if (pdata->fDecoder) {
        (*pdata->fDecoderClass->fDeleteProc)(pdata->fDecoder);
        pdata->fDecoder = slim_nil;
    }
    if (pdata->fImage) {
        TWWWImage_Delete(pdata->fImage);
        pdata->fImage = slim_nil;
    }
}

void mngNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc);
void mngNSPlugin_UpdateWindow(NPP instance);

static NPError
mngNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
mngNPP_Shutdown(void)
{
}

static void 
TMngPData_SetupAttributes(TMngPData *pdata, int16 argc, char* argn[],
                            char* argv[])
{
	TColor c = SLIM_COLOR_TRANSPARENT;
	slim_int i;

	pdata->fHrefCs = slim_nil;
	pdata->fTargetCs = "_self";
	for (i = 0; i < argc; i++) {
		if (slim_ss_istreq_cs(SLIM_SS("bgcolor"), (slim_char*)argn[i])) {
			c = slim_www_read_html_color((slim_char*)argv[i], slim_strlen((slim_char*)argv[i]));
		} else if (slim_ss_istreq_cs(SLIM_SS("href"), (slim_char*)argn[i])) {
			pdata->fHrefCs = argv[i];
		} else if (slim_ss_istreq_cs(SLIM_SS("target"), (slim_char*)argn[i])) {
			pdata->fTargetCs = argv[i];
		}
	}
	if (c == SLIM_COLOR_TRANSPARENT)
		pdata->fBackgroundColor = SLIM_COLOR_BLACK;
	else
		pdata->fBackgroundColor = c;
}

static void
TMngPData_Initialize(TMngPData* pdata, NPP instance, NPMIMEType pluginType)
{
    slim_memset(pdata, 0, sizeof(TMngPData));
#ifdef SLIM_CONFIG_USE_MNG
    pdata->fDecoderClass = (TImageDecoderClass*)
		&((TNSPlugin_Instance*)instance->ndata)->fBrowserPane->fBrowserWindow->fApp->fMNGDecoderClass;
#endif
    pdata->fImageClass =
        &((TNSPlugin_Instance*)instance->ndata)->fBrowserPane->fPageDepot.fClass->fWWWImageClass;

    /*** The following initialization is for NSPlugin ***/
    pdata->fInstance = instance;
	pdata->fMIMEType = pluginType;
}

/**
 * @param argc  The number of attributes
 * @param argn  The array of attribute names
 * @param argv  The array of attribute values
 */
static NPError
mngNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TMngPData *pdata;

    /*SLIM_DP(("mngNPP_New()"));*/
	instance->pdata = NPN_MemAlloc(sizeof(TMngPData));
    if (instance->pdata == slim_nil) {
        return NPERR_OUT_OF_MEMORY_ERROR;
    }
	pdata = (TMngPData*)instance->pdata;
    TMngPData_Initialize(pdata, instance, pluginType);

    /* attributes */
    TMngPData_SetupAttributes(pdata, argc, argn, argv);
    
	return NPERR_NO_ERROR;
}

static NPError
mngNPP_Destroy(NPP instance, NPSavedData** save)
{
    TMngPData *pdata;

    pdata = (TMngPData*)instance->pdata;
    if (pdata) {
        TMngPData_StopMng(pdata);
        NPN_MemFree(instance->pdata);
        instance->pdata = slim_nil;
    }
	return NPERR_NO_ERROR;
}

static void
mngNSPlugin_ImageDecodeProgress(NPP instance)
{
	TMngPData *pdata;
	slim_int poll = SLIM_POLL_ERROR;

	pdata = instance->pdata;
	while (pdata->fDecoder != slim_nil &&
		   pdata->fDecodedFrames < SLIM_IMAGEINCL_MAX_DECODED_IMAGE) {
		
		if (TMngPData_DecodeMng(pdata, 0, &poll) < 0) {
            SLIM_DP(("MNG Plugin: Error at DecodeMng() in mngNSPlugin_ImageDecodeProgress()"));
            return;
		}
		if (poll & SLIM_DECODER_SIGFRAMEBITS) {
			pdata->fDecodedFrames++;
		}
	}
}

static void
mngNSPlugin_ImageDisplayProgress(NPP instance)
{
	TMngPData *pdata;
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap;
	slim_bool is_last_loop;
	slim_int curframe;

	pdata = instance->pdata;
	if (pdata->fFlag & SLIM_IMAGEINC_ALLBITS)
		return;
	if (pdata->fNextFrameExpire - slimGetTickCount() > 0)
		return;
	i_image = TWWWImage_Lock(pdata->fImage);
	curframe = i_image->fCurFrame;

	if (curframe == -1) {
		i_image->fCurFrame = 0;
		if (i_image->fFrames == 1) {
			/* still image */
			pdata->fFlag |= SLIM_IMAGEINC_ALLBITS;
		}
	} else {
		SLIM_ASSERT(i_image->fFrames > 1);
		is_last_loop = i_image->fLoops > 0 && i_image->fCurLoop == i_image->fLoops - 1;
		if (i_image->fCurFrame == i_image->fFrames - 1){
			if (i_image->fLoops == 0)	/* infinite */
				i_image->fCurLoop = 1;	/* to avoid overflow */
			else
				i_image->fCurLoop++;
			if (i_image->fCurLoop == i_image->fLoops){
				pdata->fFlag |= SLIM_IMAGEINC_ALLBITS;
			}else{
				i_image->fCurFrame = 0;
			}
		}else{
			i_image->fCurFrame += 1;
		}
		if (i_image->fCurFrame == curframe)
			goto escape;
		if (pdata->fDecodedFrames >= SLIM_IMAGEINCL_MAX_DECODED_IMAGE || is_last_loop) {
			TWWWImage_TidyFrame(pdata->fImage, curframe);
			/*SLIM_DP(("MNG Plugin: TidyFrame"));*/
			pdata->fDecodedFrames--;
		}
	}
	mngNSPlugin_UpdateWindow(instance);
	
	pixmap = TWWWImage_LockPixelMap(pdata->fImage, i_image->fCurFrame);
	pixmap->fDirtyLines = 0;
	pdata->fNextFrameExpire = slimGetTickCount() + pixmap->fDelayTime;
	TWWWImage_UnlockPixelMap(pdata->fImage, i_image->fCurFrame);

 escape:
	TWWWImage_Unlock(pdata->fImage);
}

static void
mngNSPlugin_Progress(NPP instance)
{
	mngNSPlugin_ImageDecodeProgress(instance);
	mngNSPlugin_ImageDisplayProgress(instance);
}

static NPError
mngNPP_SetWindow(NPP instance, NPWindow* window)
{
	TMngPData *p;

	/*SLIM_DP(("mngNPP_SetWindow()"));*/
	p = instance->pdata;
	p->fEmbedWindow = window->window;
    p->fEmbedWindowWidth = window->width;
    p->fEmbedWindowHeight = window->height;

	mngNSPlugin_UpdateWindow(instance);
	return NPERR_NO_ERROR;
}

static NPError
mngNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TMngPData *p;
	/*SLIM_DP(("mngNPP_NewStream()"));*/
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILEONLY;
	return NPERR_NO_ERROR;
}

static NPError
mngNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	/*SLIM_DP(("mngNPP_DestroyStream()"));*/
	return NPERR_NO_ERROR;
}

static int32
mngNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
mngNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	/*SLIM_DP(("mngNPP_Write(offset=%d, len=%d)", offset, len));*/
	return len;
}

static void
mngNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
    TMngPData *pdata;
    int32 bufferLen;

	/*SLIM_DP(("mngNPP_StreamAsFile()"));*/
    pdata = instance->pdata;
    NPN_LockStream(pdata->fInstance, pdata->fStream, &bufferLen);
    NPN_UnlockStream(pdata->fInstance, pdata->fStream);

	if (TMngPData_StartMng(pdata, bufferLen, slim_nil) < 0) {
		SLIM_DP(("MNG Plugin: Error at StartMng() in mngNPP_StreamAsFile()"));
		return;
	}
	pdata->fDecodedFrames = 0;
	mngNSPlugin_ImageDecodeProgress(instance);
	pdata->fNextFrameExpire = slimGetTickCount();
	NPN_SetTimer(instance, 1, mngNSPlugin_Progress);
}

/** for OnPaint **/

static slim_int
composite_alpha(slim_int in_fg, slim_int in_bg, slim_int in_alpha)
{
	slim_word t = in_fg * SLIM_COLOR_ALPHA_TO_OPAQUE(in_alpha)
				+ in_bg * SLIM_COLOR_ALPHA_TO_TRANSPARENT(in_alpha) + 128;
	return (t + (t >> 8)) >> 8;
}

void
mngNSPlugin_MixBackgroundColor(NPP instance, TWWWPixelMap *in_pixmap)
{
	TMngPData *pdata;
	TColor *pixel;
	slim_int x, y, alpha;
	TColor *pix, fg, bg;

	if (in_pixmap->fPixelMapType != SLIM_WWWPIXMAP_ARGB32)
		return;
	pdata = instance->pdata;
	pixel = TWWWPixelMap_LockPixel(in_pixmap, slim_nil, slim_nil);
	bg = pdata->fBackgroundColor;
	for (y = 0; y < in_pixmap->fHeight; y++){
		pix = pixel + y * in_pixmap->fWidth;
		for (x = 0; x < in_pixmap->fWidth; x++){
			alpha = SLIM_COLOR_PEEK_ALPHA(*pix);
			if (alpha == SLIM_COLOR_ALPHA_OPAQUE){
				/* Do nothing */
			} else if (alpha == SLIM_COLOR_ALPHA_TRANSPARENT){
				*pix = bg; /* Full transparent */
			} else {
				fg = *pix;
				*pix = SLIM_COLOR_RGB
					(composite_alpha(SLIM_COLOR_PEEK_RED(fg), SLIM_COLOR_PEEK_RED(bg), alpha),
					 composite_alpha(SLIM_COLOR_PEEK_GREEN(fg), SLIM_COLOR_PEEK_GREEN(bg), alpha),
					 composite_alpha(SLIM_COLOR_PEEK_BLUE(fg), SLIM_COLOR_PEEK_BLUE(bg), alpha));
			}
			pix++;
		}
	}
	TWWWPixelMap_UnlockPixel(in_pixmap);
}

void
mngNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc)
{
	TAWSEmbedInterface *aws_if = NPN_AWSEmbedInterface(instance);
	TRect r;
	TAWSPane pane;
	TMngPData *pdata;
    TWWWPixelMap *pixmap, resized_map;
	iTWWWImage *i_image;
	slim_int curframe = -1;
	TBrowser *browser;

	/*SLIM_DP(("mngNSPlugin_OnPaint()"));*/

	pdata = instance->pdata;
	pane = pdata->fEmbedWindow;

	if (pdata->fImage) {
		i_image = TWWWImage_Locate(pdata->fImage);
		curframe = i_image->fCurFrame;
		TWWWImage_Unlocate(pdata->fImage);
	}
	if (curframe < 0 || curframe >= TWWWImage_Frames(pdata->fImage)) {
		TRect_SetXYWH(&r, 0, 0, pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight);
		SLIM_LOG_FUNCENTER(AWS, FillRect, in_dc, ("(%d,%d):(%d,%d)", r.fX, r.fY, r.fWidth, r.fHeight));
		(*aws_if->fFillRectProc)(pane, in_dc, &r, pdata->fBackgroundColor);
		SLIM_LOG_FUNCEXIT((""));
		return;
	}

    pixmap = TWWWImage_LockPixelMap(pdata->fImage, curframe);
	mngNSPlugin_MixBackgroundColor(instance, pixmap);

	if (pdata->fEmbedWindowWidth == pixmap->fWidth
        && pdata->fEmbedWindowHeight == pixmap->fHeight){
		TRect_SetXYWH(&r, 0, 0, pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight);
		if (r.fHeight > pixmap->fValidLines)
			r.fHeight = pixmap->fValidLines;
		(*aws_if->fBitBltProc)(pane, in_dc, pixmap, &r, 0, 0);
	}else{
		browser = NPN_Browser(instance);
		TWWWPixelMap_Initialize(&resized_map, &browser->fPageDepotClass.fWWWPixelMapClassPool);
		TWWWPixelMap_SetType(&resized_map, pixmap->fPixelMapType);
		if (TWWWPixelMap_Resize(pixmap, pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight,
                                &resized_map)){
			TRect_SetXYWH(&r, 0, 0, pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight);
			if (r.fHeight > resized_map.fValidLines)
				r.fHeight = resized_map.fValidLines;
			(*aws_if->fBitBltProc)(pane, in_dc, &resized_map, &r, 0, 0);
			TWWWPixelMap_Finalize(&resized_map);
		}
	}
	TWWWImage_UnlockPixelMap(pdata->fImage, curframe);
}

void 
mngNSPlugin_UpdateWindow(NPP instance)
{
	TAWSEmbedInterface *aws_if = NPN_AWSEmbedInterface(instance);
	TMngPData *pdata;
	TAWSPane pane;
	TRect r;

	/*SLIM_DP(("mngNSPlugin_UpdateWindow()"));*/

	pdata = instance->pdata;

	pane = pdata->fEmbedWindow;
	TRect_SetXYWH(&r, 0, 0, pdata->fEmbedWindowWidth, pdata->fEmbedWindowHeight);
	SLIM_LOG_FUNCENTER(AWS, InvalRect, 0, ("(%d,%d):(%d,%d)", r.fX, r.fY, r.fWidth, r.fHeight));
	(*aws_if->fInvalRectProc)(pane, &r);
	SLIM_LOG_FUNCEXIT((""));
	(*aws_if->fUpdateWindowProc)(pane);
	SLIM_LOG_MSG(("AWS:UpdatePane pane=%d", pane));
}

void
mngNSPlugin_OnMouseDown(NPP instance)
{
	TMngPData *pdata;
	pdata = instance->pdata;

	/*SLIM_DP(("mngNSPlugin_OnMouseDown()"));*/
	if (pdata->fHrefCs) {
		NPN_GetURL(instance, pdata->fHrefCs, pdata->fTargetCs);
	}
}

static int16
mngNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
		mngNSPlugin_OnPaint(instance, aws_event->fAWSDC);
		break;
	case SLIM_EVENT_MOUSEDOWN:
		mngNSPlugin_OnMouseDown(instance);
		break;
	}
	return slim_true;
}

/* register class */

static slim_bool
TNSPlugin_InitializeMngClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = mngNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeMngClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	mngNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterMngClass(TNSPlugin *self)
{
#ifdef SLIM_CONFIG_USE_MNG
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeMngClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeMngClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = mngNPP_New;
	plugin_class.fNPPFuncs.destroy = mngNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = mngNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = mngNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = mngNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = mngNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = mngNPP_WriteReady;
	plugin_class.fNPPFuncs.write = mngNPP_Write;
	plugin_class.fNPPFuncs.event = mngNPP_HandleEvent;

	plugin_class.fName = String_NewCS(SLIM_T("MNG plugin"));
	plugin_class.fDescription = String_NewCS(SLIM_T("MNG plugin for using internal decoder"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("video/x-mng"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("mng"));
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("MNG image file (*.mng)"));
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
#endif /* SLIM_CONFIG_USE_MNG */
	return slim_false;
}
