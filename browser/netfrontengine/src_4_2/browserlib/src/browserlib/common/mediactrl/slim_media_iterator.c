/*
	slim_media_iterator.c
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_media_iterator.c
 *
 * @brief  Implementation of the media data iterator.
 */

#include <slim/libwww.h>
#include <slim/www/npglue.h>
#include <slim/private/slimex/mediactr.h>
#include <slim/slimex/mediaitr.h>

/*------------
	Private
 ------------*/

enum {
	SLIM_MEDIAITERATOR_TYPE_WINDOW = 0,		/**< the media data iterator from Browser window. */
	SLIM_MEDIAITERATOR_TYPE_PANE,			/**< the media data iterator from Browser pane. */
	SLIM_MEDIAITERATOR_TYPES
};

/**
 * Gets inclusion pix of a background-image.
 *
 * @param[in]	in_cur_pane		Browser pane.
 *
 * @retval	The inclusion pix of BGImage.
 *
 * If a background-image is not found, this function returns slim_pix_nil.
 */
static slim_pix
MediaDataIterator_PaneBGImage(TBrowserPane *in_pane)
{
	TPageEditor *editor;
	TPageDepot *depot;
	slim_pix bgimage_pix, incl_pix;

	editor = TBrowserPane_PageEditor(in_pane);
	depot = TBrowserPane_PageDepot(in_pane);
	bgimage_pix = editor->fPageLayout->fCanvasStyle.fBackgroundImage;
	if (bgimage_pix){
		incl_pix = TPageDepot_ParentItem(depot, bgimage_pix);
		return incl_pix;
	}
	return slim_pix_nil;
}

/**
 * Gets the inclusion pix from the outline pix.
 *
 * @param[in]	in_pane			Browser pane.
 * @param[in]	in_pix			The outline pix.
 * @param[out]	out_datatype	The media data type(SLIM_MEDIADATA_TYPE_XXX).
 * @param[out]	out_dataflag	The media data flag(SLIM_MEDIADATA_FLAG_XXX).
 *
 * @retval The inclusion pix.
 *
 * If in_pix is root outline pix, this function returns inclusion pix 
 * of a background-image in the browser pane.
 */
static slim_pix
MediaDataIterator_InclusionPixByOutlinePix(TBrowserPane *in_pane, slim_pix in_pix,
										   slim_int *out_datatype, slim_int *out_dataflag)
{
	slim_int data_type, data_flag, incl_flag;
	slim_pix incl_pix, embed_pix;
	TPageDepot *depot;
	TPageOutline *outline;
	TOutlineItem *outline_item;
	THTMLBox *box;
	THTMLBox_ObjectElement *object_element;
	THTMLBox_ImageElement *image_element;
	THTMLBox_BGSoundElement *bgsound_element;
	THTMLBox_EmbedElement *embed_element;
	MediaDataCtrl_ObjectElement *media_object_element;
	TPageEmbed *embed;
	TPageInclusion_Image *image_incl;

	depot = TBrowserPane_PageDepot(in_pane);
	outline = TPageDepot_PageOutline(depot);
	data_type = SLIM_MEDIADATA_TYPE_UNKNOWN;
	data_flag = SLIM_MEDIADATA_FLAG_VALID | SLIM_MEDIADATA_FLAG_SAVEABLE | SLIM_MEDIADATA_FLAG_REDISTRIBUTABLE;

	if (in_pix == TPageOutline_Root(outline)) {
		/* BGImage */
		incl_pix = MediaDataIterator_PaneBGImage(in_pane);
		data_type = SLIM_MEDIADATA_TYPE_BGIMAGE;
		goto end;
	}

	outline_item = TPageOutline_LockItem(outline, in_pix);
	box = (THTMLBox *)outline_item;
	switch (TOutlineItem_GetHTMLElementInfo(outline_item)->fBase.fID) {
	case SLIM_TKID_HTEL_object:
		/* THTMLBox_ObjectElement */
		object_element = &box->uObjectElement;
		media_object_element = (MediaDataCtrl_ObjectElement *)&box->uObjectElement;
		switch (object_element->fObjectType) {
		case SLIM_TKID_HTEL_img:
			if (media_object_element->fInclPix == slim_pix_nil) {
				incl_pix = TPageDepot_ParentItem(depot, object_element->u.fPageImage);
				image_incl = TPageDepot_LocateItem(depot, incl_pix);
				incl_flag = image_incl->fFlag;
				TPageDepot_UnlocateItem(depot, incl_pix);
				/* image */
				if (!(incl_flag & SLIM_IMAGEINC_VALID_IMAGE)) {
					incl_pix = slim_pix_nil;
				} else {
					data_type = SLIM_MEDIADATA_TYPE_IMAGE;
				}
			} else {
				/* sound */
				incl_pix = media_object_element->fInclPix;
				data_type = SLIM_MEDIADATA_TYPE_INLINESOUND;
				data_flag = media_object_element->fDataFlag;
			}
			break;
		case SLIM_TKID_HTEL_embed:	/* Flash, SVG */
			embed_pix = object_element->u.fPageEmbed;
			embed = TPageDepot_LocateItem(depot, embed_pix);
			incl_pix = embed->fNPStreamInclusionPix;
			TPageDepot_UnlocateItem(depot, embed_pix);
			data_type = SLIM_MEDIADATA_TYPE_EMBED;
			/* TODO: check plugin */
			break;
		case SLIM_TKID_HTEL_iframe:
		default:
			incl_pix = slim_pix_nil;
			break;
		}
		break;
	case SLIM_TKID_HTEL_img:
		/* THTMLBox_ImageElement */
		image_element = &box->uImageElement;
		incl_pix = TPageDepot_ParentItem(depot, image_element->fPageImage);
		data_type = SLIM_MEDIADATA_TYPE_IMAGE;
		break;
	case SLIM_TKID_HTEL_embed:
		/* THTMLBox_EmbedElement */
		embed_element = &box->uEmbedElement;
		embed_pix = embed_element->fPageEmbed;
		embed = TPageDepot_LocateItem(depot, embed_pix);
		incl_pix = embed->fNPStreamInclusionPix;
		TPageDepot_UnlocateItem(depot, embed_pix);
		data_type = SLIM_MEDIADATA_TYPE_EMBED;
		break;
	case SLIM_TKID_HTEL_bgsound:
		/* THTMLBox_BGSoundElement */
		bgsound_element = &box->uBGSoundElement;
		incl_pix = bgsound_element->fInclPix;
		data_type = SLIM_MEDIADATA_TYPE_BGSOUND;
		/* MediaDataCtrl_BGSoundElement */
		data_flag = ((MediaDataCtrl_BGSoundElement *)&box->uBGSoundElement)->fDataFlag;
		break;
	default:
		incl_pix = slim_pix_nil;
		break;
	}

	TPageOutline_UnlockItem(outline, in_pix);

end:
	if (out_datatype != slim_nil) {
		*out_datatype = data_type;
	}
	if (out_dataflag != slim_nil) {
		*out_dataflag = data_flag;
	}
	return incl_pix;
}

/**
 * Sets default value to the data information.
 *
 * @param[in]	in_pane		Browser pane.
 * @param[in]	in_incl_pix		The inclusion pix.
 * @param[inout] inout_datainfo	The data information.
 * @param[in]	in_datatype		The media data type(SLIM_MEDIADATA_TYPE_XXX).
 * @param[in]	in_dataflag		The media data flag(SLIM_MEDIADATA_FLAG_XXX).
 *
 * Caller must allocate memory of inout_datainfo.
 */
static void
MediaDataIterator_CommonDataInfo(TBrowserPane *in_pane, slim_pix in_incl_pix, TMediaDataInfo *inout_datainfo,
								 slim_int in_datatype, slim_int in_dataflag)
{
	TPageDepot *depot;
	TPageInclusion *inclusion;
	TContent content;
	TMediaDataInfo_CommonInfo *info;
	slim_bool saveable, redistributable;

	depot = TBrowserPane_PageDepot(in_pane);
	inclusion = TPageDepot_LockItem(depot, in_incl_pix);
	content = inclusion->fContent;
	SLIM_ASSERT(content != slim_nil);
	saveable = (in_dataflag & SLIM_MEDIADATA_FLAG_SAVEABLE) ? slim_true : slim_false;
	redistributable = (in_dataflag & SLIM_MEDIADATA_FLAG_REDISTRIBUTABLE) ? slim_true : slim_false;

	inout_datainfo->fDataType = in_datatype;
	info = &inout_datainfo->u.CommonInfo;
	info->fMIMEType = TContent_ContentType(content);
	info->fContent = TContent_Content(content);
	info->fContentLength = TContent_ContentLength(content);
	info->fURL = TContent_URL(content);
	info->fHTTPHeader = TContent_HTTPHeader(content);
	info->fSaveable = saveable && !TContentSpec_IsMemoryOnly(TContent_ContentSpec(content));
	info->fRedistributable = redistributable && !TContentSpec_IsForwardLock(TContent_ContentSpec(content));
	info->fDRMType = 0;	/* Ugh! */

	TPageDepot_UnlockItem(depot, in_incl_pix);
}

/**
 * Sets sound data information.
 *
 * @param[in]	in_pane			Browser pane.
 * @param[in]	in_pix			The outline pix of sound.
 * @param[inout] inout_datainfo	The data information.
 *
 * Caller must allocate memory of inout_datainfo.
 * If the outline pix is bgsound element, this function sets loop attribute, balance attribute
 * and volume attribute of bgsound elementto the data information.
 */
static void
MediaDataIterator_SoundDataInfo(TBrowserPane *in_pane, slim_pix in_pix, TMediaDataInfo *inout_datainfo)
{
	slim_int off, len;
	slim_char *s;
	TPageOutline *outline;
	TMediaDataInfo_SoundInfo *sound_info;

	SLIM_ASSERT(inout_datainfo->fDataType == SLIM_MEDIADATA_TYPE_BGSOUND ||
		inout_datainfo->fDataType == SLIM_MEDIADATA_TYPE_INLINESOUND);

	outline = TBrowserPane_PageOutline(in_pane);
	sound_info = &inout_datainfo->u.SoundInfo;

	/* set default data */
	sound_info->fLoop = 1;
	sound_info->fBalance = 0;
	sound_info->fVolume = 0;

	if (inout_datainfo->fDataType == SLIM_MEDIADATA_TYPE_BGSOUND) {
		/* loop */
		if (TPageOutline_FindHTMLElementAttributeBySS(outline, in_pix, SLIM_T("loop"), 4, &off, &len) && len > 0) {
			s = TPageOutline_LocateContentString(outline, off);
			sound_info->fLoop = slim_ss_atoi(s, len, slim_nil, slim_nil);
			TPageOutline_UnlocateContentString(outline);
		}
		/* balance */
		if (TPageOutline_FindHTMLElementAttributeBySS(outline, in_pix, SLIM_T("balance"), 7, &off, &len) && len > 0) {
			s = TPageOutline_LocateContentString(outline, off);
			sound_info->fBalance = slim_ss_atoi(s, len, slim_nil, slim_nil);
			TPageOutline_UnlocateContentString(outline);
		}
		/* volume */
		if (TPageOutline_FindHTMLElementAttributeBySS(outline, in_pix, SLIM_T("volume"), 6, &off, &len) && len > 0) {
			s = TPageOutline_LocateContentString(outline, off);
			sound_info->fVolume = slim_ss_atoi(s, len, slim_nil, slim_nil);
			TPageOutline_UnlocateContentString(outline);
		}
	}
}

/**
 * Sets NPP instance of embed data to the data information.
 *
 * @param[in]	in_pane			Browser pane.
 * @param[in]	in_pix			The outline pix of embed data.
 * @param[inout] inout_datainfo	The data information.
 *
 * Caller must allocate memory of inout_datainfo.
 */
static void
MediaDataIterator_EmbedDataInfo(TBrowserPane *in_pane, slim_pix in_pix, TMediaDataInfo *inout_datainfo)
{
	slim_pix plugin_pix, embed_pix;
	TPageDepot *depot;
	TPageOutline *outline;
	TMediaDataInfo_EmbedInfo *embed_info;
	TOutlineItem *outline_item;
	THTMLBox *box;
	THTMLBox_ObjectElement *object_element;
	THTMLBox_EmbedElement *embed_element;
	TPageEmbed *embed;
	TNSPlugin *plugin;
	TNSPlugin_Instance *plugin_instance;

	SLIM_ASSERT(inout_datainfo->fDataType == SLIM_MEDIADATA_TYPE_EMBED);

	depot = TBrowserPane_PageDepot(in_pane);
	outline = TBrowserPane_PageOutline(in_pane);
	plugin = TPageEditor_NSPlugin(TBrowserPane_PageEditor(in_pane));
	embed_info = &inout_datainfo->u.EmbedInfo;
	plugin_pix = slim_pix_nil;
	embed_pix = slim_pix_nil;

	outline_item = TPageOutline_LockItem(outline, in_pix);
	box = (THTMLBox *)outline_item;
	switch (TOutlineItem_GetHTMLElementInfo(outline_item)->fBase.fID) {
	case SLIM_TKID_HTEL_object:
		/* THTMLBox_ObjectElement */
		object_element = &box->uObjectElement;
		switch (object_element->fObjectType) {
		case SLIM_TKID_HTEL_embed:	/* Flash, SVG */
			embed_pix = object_element->u.fPageEmbed;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_TKID_HTEL_embed:
		/* THTMLBox_EmbedElement */
		embed_element = &box->uEmbedElement;
		embed_pix = embed_element->fPageEmbed;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (embed_pix != slim_pix_nil) {
		embed = TPageDepot_LocateItem(depot, embed_pix);
		plugin_pix = embed->fPluginPix;
		TPageDepot_UnlocateItem(depot, embed_pix);

		if (plugin_pix != slim_pix_nil) {
			plugin_instance = TNSPlugin_LocateItem(plugin, plugin_pix);
			embed_info->fInstance = plugin_instance->fNPInstance;
			TNSPlugin_UnlocateItem(plugin, plugin_pix);
		}
	}

	TPageOutline_UnlockItem(outline, in_pix);
}

/**
 * Makes the media data iterator.
 *
 * @retval	Pointer to the media data iterator.
 *
 * If insufficient memory occurred, this funcion returns slim_nil.
 */
static TMediaDataIterator *
MediaDataCtrl_MakeIterator(void)
{
	TMediaDataIterator *iterator;
	iterator = slim_memory_zeroalloc(sizeof(TMediaDataIterator));
	return iterator;
}

/**
 * Gets next Browser pane.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 * @param[in]	in_window		Browser window.
 * @param[in]	in_cur_pane		Current Browser pane.
 *
 * @retval	Pointer to next Browser pane.
 *
 * If next browser pane is not found, this function returns slim_nil.
 */
static TBrowserPane *
TMediaDataIterator_NextPane(TMediaDataIterator *self, TBrowserWindow *in_window, TBrowserPane *in_cur_pane)
{
	slim_int dir;
	TBrowserPane *pane, *root_pane;
	TBrowserPaneTraverse pane_trav;

	root_pane = TBrowserWindow_RootPane(in_window);

	TBrowserPaneTraverse_Initialize(&pane_trav, in_cur_pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&pane_trav, &pane, &dir);		/* current pane */
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&pane_trav, root_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&pane_trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			return pane;
		}
	}
	return slim_nil;
}

/**
 * Gets next outline pix.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 * @param[in]	in_pane			Current browser pane.
 * @param[in]	in_cur_pix		Current outline pix.
 *
 * @retval	next Outline pix.
 *
 * If in_pane is slim_pix_nil, this function assumes a first search in current browser pane.
 * If a background-image in the browser pane is found, 
 * firstly this function returns root outline pix.
 * If next outline pix is not found, this function returns slim_pix_nil.
 */
static slim_pix
TMediaDataIterator_NextOutline(TMediaDataIterator *self, TBrowserPane *in_pane, slim_pix in_cur_pix, slim_int *out_datatype)
{
	slim_int dir, data_type;
	slim_pix cur_pix, root_pix, pix, incl_pix;
	TPageOutline *outline;
	TPageOutlineTraverse outline_trav;

	outline = TBrowserPane_PageOutline(in_pane);
	root_pix = TPageOutline_Root(outline);
	if (in_cur_pix == slim_pix_nil) {
		/* first search in the pane */
		if (self->fDataType & SLIM_MEDIADATA_TYPE_BGIMAGE) {
			if (MediaDataIterator_PaneBGImage(in_pane) != slim_pix_nil) {
				/* if bgimage is found, the outline pix is root */
				*out_datatype = SLIM_MEDIADATA_TYPE_BGIMAGE;
				return root_pix;
			}
		}
		cur_pix = root_pix;
	} else {
		cur_pix = in_cur_pix;
	}

	TPageOutlineTraverse_Initialize(&outline_trav, cur_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&outline_trav, outline, &pix, &dir);	/* current pix */
	for (;;) {
		if (TPageOutlineTraverse_Visited(&outline_trav, root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&outline_trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			/* If data type is same, this function returns outline pix */
			incl_pix = MediaDataIterator_InclusionPixByOutlinePix(in_pane, pix, &data_type, slim_nil);
			if (incl_pix != slim_pix_nil && (data_type & self->fDataType)) {
				*out_datatype = data_type;
				return pix;
			}
		}
	}
	return slim_pix_nil;
}

/*--------
	API
 --------*/

SLIM_API TMediaDataIterator *
MediaDataIterator_NewFromWindow(TBrowserWindow *in_window, slim_int in_data_type)
{
	TMediaDataIterator *iterator;

	SLIM_ASSERT(in_window != slim_nil);

	iterator = MediaDataCtrl_MakeIterator();
	if (iterator == slim_nil) {
		return slim_nil;
	}

	iterator->fType = SLIM_MEDIAITERATOR_TYPE_WINDOW;
	iterator->fWindow = in_window;
	iterator->fCurrentPane = slim_nil;
	iterator->fCurrentPix = slim_pix_nil;
	iterator->fDataType = in_data_type;
	return iterator;
}

SLIM_API TMediaDataIterator *
MediaDataIterator_NewFromPane(TBrowserPane *in_pane, slim_int in_data_type)
{
	TMediaDataIterator *iterator;

	SLIM_ASSERT(in_pane != slim_nil);

	iterator = MediaDataCtrl_MakeIterator();
	if (iterator == slim_nil) {
		return slim_nil;
	}

	iterator->fType = SLIM_MEDIAITERATOR_TYPE_PANE;
	iterator->fWindow = slim_nil;
	iterator->fCurrentPane = in_pane;
	iterator->fCurrentPix = slim_pix_nil;
	iterator->fDataType = in_data_type;
	return iterator;
}

SLIM_API TBrowserPane *
TMediaDataIterator_CurrentBrowserPane(TMediaDataIterator *self)
{
	return self->fCurrentPane;
}

SLIM_API slim_pix
TMediaDataIterator_CurrentPix(TMediaDataIterator *self)
{
	return self->fCurrentPix;
}

SLIM_API slim_int
TMediaDataIterator_CurrentDataType(TMediaDataIterator *self)
{
	return self->fCurrentDataType;
}

SLIM_API slim_bool
TMediaDataIterator_Next(TMediaDataIterator *self)
{
	slim_int data_type;
	slim_pix outline_pix;
	TBrowserPane *pane;
	TBrowserWindow *window;

	window = self->fWindow;
	pane = self->fCurrentPane;
	outline_pix = self->fCurrentPix;
	data_type = self->fCurrentDataType;

	switch (self->fType) {
	case SLIM_MEDIAITERATOR_TYPE_WINDOW:
		SLIM_ASSERT(window);
		if (pane == slim_nil) {
			pane = TBrowserWindow_RootPane(window);
		}
		for (;;) {
			outline_pix = TMediaDataIterator_NextOutline(self, pane, outline_pix, &data_type);
			if (outline_pix != slim_pix_nil) {
				break;
			}
			pane = TMediaDataIterator_NextPane(self, window, pane);
			if (pane == slim_nil) {
				/* end */
				break;
			}
		}
		break;
	case SLIM_MEDIAITERATOR_TYPE_PANE:
		SLIM_ASSERT(pane);
		outline_pix = TMediaDataIterator_NextOutline(self, pane, outline_pix, &data_type);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (pane != slim_nil && outline_pix != slim_pix_nil) {
		self->fCurrentPane = pane;
		self->fCurrentPix = outline_pix;
		self->fCurrentDataType = data_type;
		return slim_true;
	}
	return slim_false;
}

SLIM_API void
TMediaDataIterator_Delete(TMediaDataIterator *self)
{
	slim_memory_free(self);
}

SLIM_API slim_int
MediaDataInfo_New(TBrowserPane *in_pane, slim_pix in_pix, TMediaDataInfo **out_datainfo)
{
	slim_int data_type, data_flag;
	slim_pix incl_pix;
	TMediaDataInfo *datainfo;

	SLIM_ASSERT(out_datainfo != slim_nil);

	if (in_pix == slim_pix_nil) {
		return SLIM_E_INVAL;
	}

	incl_pix = MediaDataIterator_InclusionPixByOutlinePix(in_pane, in_pix, &data_type, &data_flag);

	if (incl_pix == slim_pix_nil || data_type == SLIM_MEDIADATA_TYPE_UNKNOWN) {
		return SLIM_E_INVAL;
	}

	datainfo = slim_memory_zeroalloc(sizeof(TMediaDataInfo));
	if (datainfo == slim_nil) {
		return SLIM_E_NOMEM;
	}

	MediaDataIterator_CommonDataInfo(in_pane, incl_pix, datainfo, data_type, data_flag);

	switch (datainfo->fDataType) {
	case SLIM_MEDIADATA_TYPE_IMAGE:
	case SLIM_MEDIADATA_TYPE_BGIMAGE:
		/* Image data info is same as common data info. */
		break;
	case SLIM_MEDIADATA_TYPE_INLINESOUND:
	case SLIM_MEDIADATA_TYPE_BGSOUND:
		MediaDataIterator_SoundDataInfo(in_pane, in_pix, datainfo);
		break;
	case SLIM_MEDIADATA_TYPE_EMBED:
		MediaDataIterator_EmbedDataInfo(in_pane, in_pix, datainfo);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	*out_datainfo = datainfo;
	return SLIM_E_OK;
}

SLIM_API void
TMediaDataInfo_Delete(TMediaDataInfo *self)
{
	slim_memory_free(self);
}
