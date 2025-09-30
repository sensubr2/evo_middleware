/*
	slim_media_ctrl.c
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_media_ctrl.c
 *
 * @brief  Implementation of the media data controller.
 */

#include <slim/libwww.h>
#include <slim/private/slimex/mediactr.h>
#include <slim/slimex/mediaitr.h>

/*------------
	Private
 ------------*/

enum {
	SLIM_BRLCPRM_MEDIADATACTRL = SLIM_BRLCPRM_USER_start + 333,	/**< For browser local param */
	SLIM_BRLCPRM_MEDIADATACTRL_end
};

/**
 * @brief  Browser local param for media data controller.
 *
 * This structure is Local param to get pointer to the media data contoroller instance 
 * from Browser Engine instance.
 */
struct TMediaDataCtrlLocalParam_ {
	TBRLocalParam fBase;
	TMediaDataCtrl *fMediaDataCtrl;
};
typedef struct TMediaDataCtrlLocalParam_ TMediaDataCtrlLocalParam;

/**
 * Gets the media data contoroller instance from Browser Engine instance.
 *
 * @param[in]	self		Browser Engine instance.
 *
 * @retval	Media data contoroller instance.
 *
 */
static TMediaDataCtrl *
TBrowser_MediaDataCtrl(TBrowser *self)
{
	slim_pix lc_pix;
	TMediaDataCtrl *media_data_ctrl;
	TMediaDataCtrlLocalParam *local_param;
	lc_pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_MEDIADATACTRL);
	if (lc_pix == slim_pix_nil) {
		return slim_nil;
	}
	local_param = TBrowser_LocateLocalParam(self, lc_pix);
	media_data_ctrl = local_param->fMediaDataCtrl;
	TBrowser_UnlocateLocalParam(self, lc_pix);
	return media_data_ctrl;
}

/**
 * check valid sound data or not.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_content	TContent of sound data.
 * @param[out]	out_result	Result.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_CheckSound(THTMLPageMaker *self, TContent in_content, slim_int *out_result)
{
	slim_int mime_type, len, error;
	slim_byte *buf;
	slim_vhandle content;
	TBrowser *browser;
	TMediaDataCtrl *media_data_ctrl;

	browser = self->fBase.fPane->fClass->fBrowser;
	media_data_ctrl = TBrowser_MediaDataCtrl(browser);
	*out_result = SLIM_MEDIADATA_FLAG_NONE;

	if (media_data_ctrl->fCheckSoundProc == slim_nil) {
		return SLIM_E_OK;
	} else {
		mime_type = TContent_ContentType(in_content);
		len = TContent_ContentLength(in_content);
		content = TContent_Content(in_content);
		buf = slim_vhandle_lock(content);
		error = (*media_data_ctrl->fCheckSoundProc)(media_data_ctrl->fCheckSoundAux, mime_type, buf, len, out_result);
		slim_vhandle_unlock(content);
		return error;
	}
}

/**
 * Gets DRM type.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_content	TContent.
 *
 * @retval	SLIM_MEDIADATA_DRMTYPE_UNKNOWN	No DRM data
 * @retval	SLIM_MEDIADATA_DRMTYPE_FL		Forward lock
 * @retval	SLIM_MEDIADATA_DRMTYPE_SD		Separate delivery
 * @retval	SLIM_MEDIADATA_DRMTYPE_CD		Combined delivery
 * @retval	SLIM_MEDIADATA_DRMTYPE_FLSD		Forward lock + Separate delivery
 */
static slim_int
MediaDataCtrl_DRMType(THTMLPageMaker *self, TContent in_content)
{
	slim_int drm_type;
	TBrowser *browser;
	TMediaDataCtrl *media_data_ctrl;

	browser = self->fBase.fPane->fClass->fBrowser;
	media_data_ctrl = TBrowser_MediaDataCtrl(browser);

	if (media_data_ctrl->fCheckDRMTypeProc == slim_nil) {
		return SLIM_MEDIADATA_DRMTYPE_UNKNOWN;
	} else {
		drm_type = (*media_data_ctrl->fCheckDRMTypeProc)(media_data_ctrl->fCheckDRMTypeAux, in_content);
		return drm_type;
	}
}

/**
 * Gets MIME Type of the media data.
 *
 * @param[in]	self			Pointer to HTMLPageMaker.
 * @param[in]	in_pix			The outline pix.
 * @param[in]	in_box			Pointer to THTMLBox.
 * @param[out]	out_mime		MIME Type of the media data.
 * @param[out]	out_drm_type	DRM Type of the media data.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 * This funcion gets MIME Type from type attribute or content-type of HTTP header.
 *
 */
static slim_int
MediaDataCtrl_ObjectType(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_int *out_mime, slim_int *out_drm_type)
{
	slim_int mime_type, drm_type, result;
	slim_offlen val;
	slim_split_ss ss;
	slim_pix pix;
	slim_bool wait_for_reply;
	TPageOutline *outline;
	TMIMEInfoClass *mime_class;
	TPageDepot *depot;
	TPageInclusion_Object *object_incl;
	TContent content;

	/* get type attribute */
	mime_type = SLIM_MIME_UNCERTAIN;
	drm_type = SLIM_MEDIADATA_DRMTYPE_UNKNOWN;
	outline = TPageMaker_PageOutline(self);
	mime_class = &self->fBase.fPane->fClass->fBrowser->fMIMEInfoClass;
	if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &val.off, &val.len) && val.off >= 0) {
		ss.s = TPageOutline_LocateContentString(outline, val.off);
		ss.len = val.len;
		mime_type = MIMEInfo_IDFindSS(mime_class, ss.s, ss.len);
		TPageOutline_UnlocateContentString(outline);
	}

	if (mime_type < 0 || MIMEInfo_IDIsDRM(mime_class, mime_type)) {
		/* get mime-type from content */
		if (THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_data, &val.off, &val.len) && val.off >= 0) {
			ss.s = TPageOutline_LockContentString(outline, val.off);
			ss.len = val.len;
			depot = THTMLPageMaker_PageDepot(self);
			result = TPageDepot_RequestObject(depot, TNetDoc_BaseURL(TPageMaker_NetDoc(self)), ss.s, ss.len, &pix);
			TPageOutline_UnlockContentString(outline);
			if (result == SLIM_E_NOMEM)
				return result;
			if (result == SLIM_E_INVAL)
				return SLIM_E_OK;
			object_incl = TPageDepot_LocateItem(depot, pix);
			content = object_incl->uBase.fContent;
			wait_for_reply = TPageInclusion_IsWaitForReply(&object_incl->uBase);
			TPageDepot_UnlocateItem(depot, pix);
			if (content == slim_nil) {
				if (wait_for_reply)
					return SLIM_E_WOULDBLOCK;
				else
					return SLIM_E_OK;
			}
			if (!TContent_CheckDone(content)
				&& (!TContent_IsContentAvail(content) || !TContent_IsTypeAvail(content)))
				return SLIM_E_WOULDBLOCK;
			if (TContent_IsDRM(content)) {
				TDRMUsageContext dummy;
				TDRMUsageContext_Initialize(&dummy);
				result = TContent_GetDRMMediaObject(content, &dummy, slim_nil);
				if (result != SLIM_E_OK) {
					return result;
				}
				drm_type = MediaDataCtrl_DRMType(self, content);
			}
			mime_type = TContent_ContentType(content);
			if (mime_type < 0)
				return TContent_CheckDone(content) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;
		}
	}

	*out_mime = mime_type;
	*out_drm_type = drm_type;
	return SLIM_E_OK;
}

/**
 * Check the plugin media data.
 *
 * @param[in]	self			Pointer to HTMLPageMaker.
 * @param[in]	in_mimetype		MIME Type.
 *
 * @retval	!= slim_false	Plugin data.
 * @retval	== slim_false	Not plugin data.
 *
 */
static slim_bool
MediaDataCtrl_IsPlugin(THTMLPageMaker *self, slim_int in_mimetype)
{
	TMIMEInfoClass *mime_class;
	TBrowser *browser;
	slim_char *s;
	slim_bool is_plugin;
	slim_split_ss type_ss;

	browser = TPageMaker_Browser(&(self)->fBase);
	mime_class = &browser->fMIMEInfoClass;
	s = MIMEInfo_IDToCS(mime_class, in_mimetype);
	if (!s)
		return slim_false;
	SLIM_SPLIT_SS_SET(type_ss, s, slim_strlen(s));
	is_plugin = (TNSPlugin_FindClass(&browser->fNSPlugin, &type_ss, slim_nil, slim_nil, slim_nil) != slim_pix_nil);
	return is_plugin;
}

/**
 * Check sound media data.
 *
 * @param[in]	self			Pointer to HTMLPageMaker.
 * @param[in]	in_mimetype		MIME Type.
 *
 * @retval	!= slim_false	Sound data.
 * @retval	== slim_false	Not sound data.
 *
 */
static slim_bool
MediaDataCtrl_IsSound(THTMLPageMaker *self, slim_int in_mimetype)
{
	slim_int index, sound_mime;
	TBrowser *browser;
	TIntArray *sound_iarray;
	TMediaDataCtrl *media_data_ctrl;

	browser = self->fBase.fPane->fClass->fBrowser;
	media_data_ctrl = TBrowser_MediaDataCtrl(browser);
	sound_iarray = &media_data_ctrl->fSoundMIMETypeArray;

	/* search sound mime type */
	for(index = 0; index < TIntArray_Length(sound_iarray); index++) {
		sound_mime = TIntArray_GetItem(sound_iarray, index);
		if (in_mimetype == sound_mime) {
			return slim_true;
		}
	}
	/* not found */
	return slim_false;
}

/**
 * Check object has text.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_pix		The outline pix.
 *
 * @retval	!= slim_false	Has text.
 * @retval	== slim_false	Doesn't have text
 *
 */
static slim_bool
MediaDataCtrl_HasText(THTMLPageMaker *self, slim_pix in_pix)
{
	slim_bool has_text;
	slim_pix text_pix;
	TPageOutline *outline;
	TOutlineItem *item;

	has_text = slim_false;
	outline = TPageMaker_PageOutline(self);
	text_pix = TPageOutline_FirstChild(outline, in_pix);
	if (text_pix != slim_pix_nil) {
		item = TPageOutline_LocateItem(outline, text_pix);
		if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT) {
			/* text exists in object tag */
			has_text = slim_true;
		}
		TPageOutline_UnlocateItem(outline, text_pix);
	}

	return has_text;
}

/**
 * Check image data.
 *
 * @param[in]	self			Pointer to HTMLPageMaker.
 * @param[in]	in_mimetype		MIME Type.
 *
 * @retval	!= slim_false	Image data.
 * @retval	== slim_false	Not image data.
 *
 */
static slim_bool
MediaDataCtrl_IsImage(THTMLPageMaker *self, slim_int in_mimetype)
{
	TMIMEInfoClass *mime_class;
	slim_bool is_image;

	mime_class = &(self)->fBase.fPane->fClass->fBrowser->fMIMEInfoClass;
	is_image = MIMEInfo_IDIsX(mime_class, in_mimetype, SLIM_MIMEINFO_FLAG_IMAGE);
	return is_image;
}

/**
 * Adds currupt image or loading image.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_box		Pointer to THTMLBox.
 * @param[in]	in_type		Builtin image type.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_AddBuiltInImage(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_int in_type)
{
	TPageDepot *depot;
	slim_offlen val;
	slim_pix incl_pix;
	slim_int result;

	result = SLIM_E_OK;
	depot = THTMLPageMaker_PageDepot(self);

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement,
				SLIM_TKID_HTAT_data, &val.off, &val.len) || val.off < 0) {
		return SLIM_E_OK;
	}

	if (in_type == SLIM_BUILTINIMAGE_LOADING) {
		incl_pix = depot->fLoadingImageIncl;
	} else if (in_type == SLIM_BUILTINIMAGE_CORRUPT) {
		incl_pix = depot->fCorruptImageIncl;
	} else if (in_type == SLIM_BUILTINIMAGE_NOTFOUND) {
		incl_pix = depot->fNotFoundImageIncl;
	} else {
		SLIM_ASSERT(slim_false);
		incl_pix = slim_pix_nil;
	}

	if (incl_pix != slim_pix_nil) {
		if (in_box->uObjectElement.u.fPageImage == slim_pix_nil) {
			in_box->uObjectElement.u.fPageImage = TPageDepot_NewPageImageWithInclusion(depot, incl_pix,
																			slim_pix_nil, in_pix, slim_false);
			if (in_box->uObjectElement.u.fPageImage != slim_pix_nil) {
				in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_img;
				result = SLIM_E_OK;
			} else {
				result = SLIM_E_NOMEM;
			}
		} else {
			result = SLIM_E_OK;
		}
	}

	return result;
}

/**
 * Makes image inclusion and page image.
 *
 * @param[in]	self			Pointer to HTMLPageMaker.
 * @param[in]	in_box			Pointer to THTMLBox.
 * @param[in]	in_icon_type	Icon type.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_AddObjectIcon(THTMLPageMaker *self, slim_pix in_outline_pix, THTMLBox *in_box, slim_int in_icon_type)
{
	slim_pix image_incl_pix, page_image_pix, image_entry_pix;
	TBrowser *browser;
	TPageDepot *depot;
	TMediaDataCtrl *media_data_ctrl;
	THTMLBox_ObjectElement *object_element;
	TPageImage *page_image;
	TPageInclusion_Image *image_incl;
	TPageImageEntry *entry;

	depot = TPageMaker_PageDepot(self);
	browser = TPageDepot_Browser(depot);
	media_data_ctrl = TBrowser_MediaDataCtrl(browser);
	object_element = &in_box->uObjectElement;

	if (media_data_ctrl->fIconImage[in_icon_type] == slim_nil) {
		return SLIM_E_OK;
	}

	image_incl_pix = TPageDepot_NewItem(depot, sizeof(TPageInclusion_Image));
	if (image_incl_pix == slim_pix_nil){
		return SLIM_E_NOMEM;
	}
	image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
	slim_memset(image_incl, 0, sizeof(TPageInclusion_Image));
	image_incl->fBase.fOriginalType = SLIM_PAGEINCL_TYPE_IMAGE;
	image_incl->fBase.fInclusionType = SLIM_PAGEINCL_TYPE_IMAGE;
	image_incl->fState = SLIM_IMAGEINC_DORMANT;
	image_incl->fFlag = SLIM_IMAGEINC_SIZEAVAIL;
	image_incl->fImage = media_data_ctrl->fIconImage[in_icon_type];
	image_incl->fWidth = -1;
	image_incl->fHeight = -1;
	image_incl->fLogicalWidth = TWWWImage_Width(image_incl->fImage);
	image_incl->fLogicalHeight = TWWWImage_Height(image_incl->fImage);
	TPageDepot_UnlocateItem(depot, image_incl_pix);

	page_image_pix = TPageDepot_NewItem(depot, sizeof(TPageImage));
	if (page_image_pix == slim_pix_nil){
		return SLIM_E_NOMEM;
	}

	TPageDepot_ChainChildLast(depot, image_incl_pix, page_image_pix);
	page_image = TPageDepot_LocateItem(depot, page_image_pix);
	page_image->fPageImageType = SLIM_PAGEIMAGE_NORMAL;
	page_image->fPageImageFlag = SLIM_FLAG_NONE;
	page_image->fImage = media_data_ctrl->fIconImage[in_icon_type];
	page_image->fAltText = slim_nil;
	page_image->fImageElement = slim_pix_nil;	/* override in TPageEditor_AppendImage() */
	page_image->fDocWidth = -1;					/* override in TPageEditor_Compute2ImageInlineStyle() */
	page_image->fDocHeight = -1;				/* override in TPageEditor_Compute2ImageInlineStyle() */
	TPageDepot_UnlocateItem(depot, page_image_pix);

	image_entry_pix = TPageDepot_NewItem(depot, sizeof(TPageImageEntry));
	if (image_entry_pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainChildLast(depot, depot->fImageEntryList, image_entry_pix);
	entry = TPageDepot_LocateItem(depot, image_entry_pix);
	entry->fCommon.fType = SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY;
	entry->fCommon.fOutlinePix = in_outline_pix;
	entry->fPageImage = page_image_pix;
	TPageDepot_UnlocateItem(depot, image_entry_pix);

	object_element->fObjectType = SLIM_TKID_HTEL_img;
	object_element->u.fPageImage = page_image_pix;

	return SLIM_E_OK;
}

/**
 * Gets and checks the sound data.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_pix		The outline pix.
 * @param[in]	in_box		Pointer to THTMLBox.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_PrepareOBJECT_SoundIncl(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_pix pix;
	slim_char *s;
	slim_int off, len, err, type, sound_info;
	TPageDepot *depot;
	TPageOutline *outline;
	MediaDataCtrl_ObjectElement *sound_element;
	TPageInclusion_Object *object_incl;
	TContent content;
	slim_bool wait_for_reply;

	SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box) == SLIM_TOKEN_HTEL_object);

	if (!TPageMaker_FindHTMLAttribute(&self->fBase, in_box, SLIM_TKID_HTAT_data, &off, &len) || off < 0)
		return SLIM_E_OK;

	depot = TPageMaker_PageDepot(self);
	outline = TPageMaker_PageOutline(self);
	s = TPageOutline_LockContentString(outline, off);
	err = TPageDepot_RequestObject(depot, TNetDoc_BaseURL(TPageMaker_NetDoc(self)), s, len, &pix);
	TPageOutline_UnlockContentString(THTMLPageMaker_PageOutline(self));
	if (err == SLIM_E_NOMEM)
		return err;
	if (err == SLIM_E_INVAL)
		return SLIM_E_OK;
	object_incl = TPageDepot_LocateItem(depot, pix);
	content = object_incl->uBase.fContent;
	wait_for_reply = TPageInclusion_IsWaitForReply(&object_incl->uBase);
	TPageDepot_UnlocateItem(depot, pix);
	if (content == slim_nil) {
		if (wait_for_reply)
			return SLIM_E_WOULDBLOCK;
		else
			return SLIM_E_OK;
	}

	if (!TContent_CheckDone(content)
		&& (!TContent_IsContentAvail(content) || !TContent_IsTypeAvail(content)))
		return SLIM_E_WOULDBLOCK;
	type = TContent_ContentType(content);
	if (type < 0)
		return TContent_CheckDone(content) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;

	if (TContent_IsDRM(content)) {
		TDRMUsageContext dummy;
		TDRMUsageContext_Initialize(&dummy);
		err = TContent_GetDRMMediaObject(content, &dummy, slim_nil);
		if (err != SLIM_E_OK) {
			return err;
		}
	}

	/* check sound data */
	sound_element = (MediaDataCtrl_ObjectElement *)&in_box->uObjectElement;
	err = MediaDataCtrl_CheckSound(self, content, &sound_info);
	if (err != SLIM_E_OK) {
		return err;
	}

	if (sound_info & SLIM_MEDIADATA_FLAG_VALID) {
		/* valid sound */
		sound_element->fInclPix = pix;
		sound_element->fDataFlag = sound_info;
		err = MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_SOUND);
	} else {
		/* invalid sound */
		sound_element->fInclPix = slim_pix_nil;
		err = MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_CORRUPTSOUND);
	}

	return err;
}

/**
 * Extends sound data process.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_pix		The outline pix.
 * @param[in]	in_box		Pointer to THTMLBox.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_PrepareOBJECT(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_int mime_type, drm_type;
	slim_int error;
	slim_bool is_plugin, is_sound, is_image, has_text;

	mime_type = SLIM_MIME_UNCERTAIN;
	error = MediaDataCtrl_ObjectType(self, in_pix, in_box, &mime_type, &drm_type);
	if (error != SLIM_E_OK) {
		/* SLIM_E_WOULDBLOCK or SLIM_E_NOMEM */
		return error;
	}

	if (mime_type < 0) {
		/* unknown mime-type */
		has_text = MediaDataCtrl_HasText(self, in_pix);
		if (has_text) {
			return SLIM_E_OK;
		} else {
			return MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_UNKNOWN);
		}
	}

	if (drm_type == SLIM_MEDIADATA_DRMTYPE_SD) {
		return MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_DRM_SD);
	} else if (drm_type == SLIM_MEDIADATA_DRMTYPE_CD) {
		return MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_DRM_CD);
	} else if (drm_type == SLIM_MEDIADATA_DRMTYPE_FLSD) {
		return MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_DRM_FLSD);
	}
	/* SLIM_MEDIADATA_DRMTYPE_UNKNOWN and SLIM_MEDIADATA_DRMTYPE_FL are fall through */

	is_plugin = MediaDataCtrl_IsPlugin(self, mime_type);
	if (is_plugin) {
		if (!TBrowserPane_DisplayImage(TPageMaker_Pane(self))) {
			/* Display loading icon */
			return MediaDataCtrl_AddBuiltInImage(self, in_pix, in_box, SLIM_BUILTINIMAGE_LOADING);
		} else {
			/* The object icon is not displayed if plugin */
			return SLIM_E_OK;
		}
	}

	is_image = MediaDataCtrl_IsImage(self, mime_type);
	if (is_image) {
		if (!TBrowserPane_DisplayImage(TPageMaker_Pane(self))) {
			/* Display loading icon */
			return MediaDataCtrl_AddBuiltInImage(self, in_pix, in_box, SLIM_BUILTINIMAGE_LOADING);
		} else {
			return SLIM_E_OK;
		}
	}

	is_sound = MediaDataCtrl_IsSound(self, mime_type);
	if (is_sound) {
		error = MediaDataCtrl_PrepareOBJECT_SoundIncl(self, in_pix, in_box);
		/* MediaDataCtrl_PrepareOBJECT_SoundIncl() adds an object icon */
		return error;
	}

	has_text = MediaDataCtrl_HasText(self, in_pix);
	if (has_text) {
		return SLIM_E_OK;
	}

	/* the other mime type */
	return MediaDataCtrl_AddObjectIcon(self, in_pix, in_box, SLIM_OBJECTICON_UNKNOWN);
}

slim_bool
MediaDataCtrl_ExistBGSoundInHead(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLElementInfo *info;
	slim_pix parent_pix;
	THTMLBox *parent_box;

	parent_pix = THTMLPageMaker_ParentItem(self, in_pix);
	while (parent_pix) {
		parent_box = THTMLPageMaker_LocateItem(self, parent_pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)parent_box);
		THTMLPageMaker_UnlocateItem(self, parent_pix);
		if (info == SLIM_TOKEN_HTEL_head) {
			return slim_true;
		}
		parent_pix = THTMLPageMaker_ParentItem(self, parent_pix);
	}
	return slim_false;
}

/**
 * Extends bgsound data process.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_pix		The outline pix.
 * @param[in]	in_box		Pointer to THTMLBox.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_PrepareBGSound(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_bool is_sound;
	slim_int err, type, sound_info;
	slim_pix incl_pix;
	TPageDepot *depot;
	TPageInclusion *inclusion;
	MediaDataCtrl_BGSoundElement *sound_element;
	TContent content;
	slim_bool wait_for_reply;

	SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box) == SLIM_TOKEN_HTEL_bgsound);

	incl_pix = in_box->uBGSoundElement.fInclPix;
	if (incl_pix == slim_pix_nil) {
		/* MediaDataCtrl_BGSoundElement::fDataFlag = SLIM_MEDIADATA_FLAG_NONE */
		return SLIM_E_OK;
	}

	depot = TPageMaker_PageDepot(self);
	inclusion = TPageDepot_LocateItem(depot, incl_pix);
	content = inclusion->fContent;
	wait_for_reply = TPageInclusion_IsWaitForReply(inclusion);
	TPageDepot_UnlocateItem(depot, incl_pix);
	if (content == slim_nil) {
		if (wait_for_reply)
			return SLIM_E_WOULDBLOCK;
		else
			return SLIM_E_OK;
	}

	if (!TContent_CheckDone(content)
		&& (!TContent_IsContentAvail(content) || !TContent_IsTypeAvail(content)))
		return SLIM_E_WOULDBLOCK;
	type = TContent_ContentType(content);
	if (type < 0)
		return TContent_CheckDone(content) ? SLIM_E_OK : SLIM_E_WOULDBLOCK;

	if (TContent_IsDRM(content)) {
		TDRMUsageContext dummy;
		TDRMUsageContext_Initialize(&dummy);
		err = TContent_GetDRMMediaObject(content, &dummy, slim_nil);
		if (err != SLIM_E_OK) {
			return err;
		}
	}

	sound_element = (MediaDataCtrl_BGSoundElement *)&in_box->uObjectElement;
	/* check mime type */
	is_sound = MediaDataCtrl_IsSound(self, type);
	if (!is_sound) {
		in_box->uBGSoundElement.fInclPix = slim_pix_nil;
		sound_element->fDataFlag = SLIM_MEDIADATA_FLAG_NONE;
	}

	/* check sound data */
	err = MediaDataCtrl_CheckSound(self, content, &sound_info);
	if (err != SLIM_E_OK) {
		return err;
	}

	if (sound_info & SLIM_MEDIADATA_FLAG_VALID) {
		/* valid sound */
		in_box->uBGSoundElement.fInclPix = incl_pix;
		sound_element->fDataFlag = sound_info;
	} else {
		/* invalid sound */
		in_box->uBGSoundElement.fInclPix = slim_pix_nil;
		sound_element->fDataFlag = sound_info;
	}
	return err;
}

/**
 * Extends sound data process.
 *
 * @param[in]	self		Pointer to HTMLPageMaker.
 * @param[in]	in_pix		The outline pix.
 * @param[in]	in_box		Pointer to THTMLBox.
 *
 * @retval	SLIM_E_OK		Successful.
 * @retval	!= SLIM_E_OK	Error code.
 *
 */
static slim_int
MediaDataCtrl_PrepareOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	THTMLElementInfo *info;
	slim_int error;
	slim_bool exist_head;

	error = SLIM_E_OK;
	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	if (info->fBase.fID == SLIM_TKID_HTEL_object) {
		error = MediaDataCtrl_PrepareOBJECT(self, in_pix, in_box);
		if (error != SLIM_E_OK) {
			return error;
		}
	}

	if (THTMLPageMaker_Class(self)->fFlag & SLIM_HTMLMAKER_FLAG_BGSOUND_ENABLED) {
		if (info->fBase.fID == SLIM_TKID_HTEL_bgsound) {
			exist_head = MediaDataCtrl_ExistBGSoundInHead(self, in_pix, in_box);
			if (!exist_head) {
				return SLIM_E_OK;
			}
		}
	}

	error = THTMLPageMaker_PrepareOpenElement(self, in_pix, in_box);
	if (error != SLIM_E_OK) {
		return error;
	}

	if (THTMLPageMaker_Class(self)->fFlag & SLIM_HTMLMAKER_FLAG_BGSOUND_ENABLED) {
		if (info->fBase.fID == SLIM_TKID_HTEL_bgsound) {
			error = MediaDataCtrl_PrepareBGSound(self, in_pix, in_box);
			if (error != SLIM_E_OK) {
				return error;
			}
		}
	}

	return error;
}

/**
 * Extends THTMLBox_ObjectElement structure.
 *
 * @param[in]	in_outline_item_type	The outline item type.
 * @param[in]	in_nameid		The outline name ID.
 * @param[in]	in_default_size	The default size.
 *
 * @retval size of the structure.
 *
 */
static slim_int
MediaDataCtrl_ItemSize(slim_int in_outline_item_type, TOutlineNameID *in_nameid, slim_int in_default_size)
{
	slim_int size;
	THTMLElementInfo *element_info;

	size = HTMLPageMaker_ItemSize(in_outline_item_type, in_nameid, in_default_size);
	switch (in_outline_item_type) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		element_info = TOutlineNameID_ToHTMLElementInfo(in_nameid);
		if (element_info) {
			switch (element_info->fBase.fID) {
			case SLIM_TKID_HTEL_object:
				size = sizeof(MediaDataCtrl_ObjectElement);
				break;
			case SLIM_TKID_HTEL_bgsound:
				size = sizeof(MediaDataCtrl_BGSoundElement);
				break;
			default:
				/* do nothing */
				break;
			}
		}
	}

	return size;
}

/*--------
	API
 --------*/

SLIM_API slim_int
TMediaDataCtrl_Initialize(TMediaDataCtrl *self, TBrowser *in_browser)
{
	slim_pix lp_pix;
	slim_bool ok;
	TMediaDataCtrlLocalParam local_param;

	slim_memset(self, 0, sizeof(TMediaDataCtrl));

	self->fBrowser = in_browser;

	/* use local param to get TMediaDataCtrl from TBrowser */
	lp_pix = TBrowser_FindLocalParam(in_browser, SLIM_BRLCPRM_MEDIADATACTRL);
	SLIM_ASSERT(lp_pix == slim_pix_nil);
	local_param.fMediaDataCtrl = self;
	TBRLocalParam_Init(&local_param.fBase, SLIM_BRLCPRM_MEDIADATACTRL, slim_nil);
	lp_pix = TBrowser_AppendLocalParam(in_browser, &local_param.fBase, sizeof(TMediaDataCtrlLocalParam));
	if (lp_pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}

	ok = TIntArray_Initialize(&self->fSoundMIMETypeArray);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	/* hook to handle multimedia data and draw object icon */
	in_browser->fNetDocProcessorClass.fItemSizeProc = MediaDataCtrl_ItemSize;
	in_browser->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen = MediaDataCtrl_PrepareOpenElement;

	/* enable bgsound to get the sound data */
	TBrowser_HTMLEnableBGSound(in_browser);

	return SLIM_E_OK;
}

SLIM_API void
TMediaDataCtrl_Finalize(TMediaDataCtrl *self)
{
	slim_int i;

	/* free icon images */
	for (i = 0; i < SLIM_OBJECTICONS; i++) {
		if (self->fIconImage[i] != slim_nil) {
			TWWWImage_Delete(self->fIconImage[i]);
		}
	}

	TIntArray_Finalize(&self->fSoundMIMETypeArray);
}

SLIM_API slim_int
TMediaDataCtrl_SetObjectIconImage(TMediaDataCtrl *self, slim_int in_icon_type,
								  slim_int in_mime_type, slim_byte *in_buf, slim_int in_len)
{
	/* refer to TBrowser_SetImage() */
	slim_int result;
	TPageDepotClass *depot_class;
	TImageDecoder decoder;
	TPageImageDecoder *page_image_decoder;
	TImageDecoderClass *decoder_class;
	TWWWImage image;
	slim_int poll;

	result = SLIM_E_OK;
	decoder = slim_nil;
	image = slim_nil;

	depot_class = &self->fBrowser->fPageDepotClass;
	if ((in_icon_type < SLIM_OBJECTICON_NONE) || (in_icon_type >= SLIM_OBJECTICONS))
		return SLIM_E_INVAL;

	page_image_decoder = PageDepot_FindImageDecoder(depot_class, in_mime_type);
	if (page_image_decoder == slim_nil)
		return SLIM_E_NOTFOUND;
	
	decoder_class = page_image_decoder->fImageDecoderClass;
	decoder = (*decoder_class->fNewProc)(decoder_class);
	if (decoder == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	image = WWWImage_New(&depot_class->fWWWImageClass);
	if (image == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/* decode */
	poll = 0;
	while (!(poll & SLIM_POLL_DONEBIT)) {
		poll = (*decoder_class->fProgressProc)(decoder, image, in_buf, in_len, in_len, -1, -1);
	}
	if (!TWWWImage_Optimize(image)) {
		TWWWImage_Delete(image);
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	if (self->fIconImage[in_icon_type]) {
		TWWWImage_Delete(self->fIconImage[in_icon_type]);
	}
	self->fIconImage[in_icon_type] = image;

 error_exit:
	if (decoder)
		(*decoder_class->fDeleteProc)(decoder);
	return result;
}

SLIM_API slim_int
TMediaDataCtrl_RegisterSoundMIMEType(TMediaDataCtrl *self, slim_int in_mime_type)
{
	slim_int result;
	result = TIntArray_Append(&self->fSoundMIMETypeArray, in_mime_type);
	if (result == -1) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

SLIM_API void 
TMediaDataCtrl_SetCheckSoundProc(TMediaDataCtrl *self, TMediaDataCheckSoundProc in_proc, slim_opaque in_user_data)
{
	self->fCheckSoundProc = in_proc;
	self->fCheckSoundAux = in_user_data;
}

SLIM_API void 
TMediaDataCtrl_SetCheckDRMTypeProc(TMediaDataCtrl *self, TMediaDataCheckDRMTypeProc in_proc, slim_opaque in_user_data)
{
	self->fCheckDRMTypeProc = in_proc;
	self->fCheckDRMTypeAux = in_user_data;
}

SLIM_API slim_int
TMediaDataCtrl_ObjectEntries(TMediaDataCtrl *self, TBrowserWindow *in_window, slim_int *out_element_count)
{
	slim_int count;
	TMediaDataIterator *iterator;
	slim_bool result;

	SLIM_ASSERT(out_element_count != slim_nil);

	iterator = MediaDataIterator_NewFromWindow(in_window, SLIM_MEDIADATA_TYPE_ALL);
	if (iterator == slim_nil) {
		return SLIM_E_NOMEM;
	}
	for (count = 0; ; count++) {
		result = TMediaDataIterator_Next(iterator);
		if (!result) {
			break;
		}
	}
	TMediaDataIterator_Delete(iterator);
	*out_element_count = count;

	return SLIM_E_OK;
}

SLIM_API slim_bool
TMediaDataCtrl_ObjectRect(TMediaDataCtrl *self, TBrowserPane *in_pane, slim_pix in_target_pix, TRect *out_rect)
{
	TPageDepot *depot;
	slim_pix focus_target_pix;

	if (in_pane == slim_nil || out_rect == slim_nil) {
		return slim_false;
	}

	depot = TBrowserPane_PageDepot(in_pane);
	focus_target_pix = TPageDepot_FindFocusTargetByOutline(depot, in_target_pix);
	return TPageDepot_FocusTargetPixOutlineRect(depot, focus_target_pix, out_rect);
}
