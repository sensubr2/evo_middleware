/*
	mediactr.h
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  mediactr.h
 *
 * @brief  The header file of the media data controller implementation.
 */

#ifndef SLIM_MEDIA_CTRL_H
#define SLIM_MEDIA_CTRL_H

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_OBJECTICON_NONE = 0,		/**< No icon image. */
	SLIM_OBJECTICON_UNKNOWN,		/**< Object uncertain icon image. */
	SLIM_OBJECTICON_SOUND,			/**< Object sound icon image. */
	SLIM_OBJECTICON_CORRUPTSOUND,	/**< Object sound break icon image. */
	SLIM_OBJECTICON_DRM_SD,			/**< Separate delivery icon image of DRM. */
	SLIM_OBJECTICON_DRM_CD,			/**< Combined delivery icon image of DRM. */
	SLIM_OBJECTICON_DRM_FLSD,		/**< Forward lock + Separate delivery icon image of DRM. */
	SLIM_OBJECTICONS
};

enum {
	SLIM_MEDIADATA_DRMTYPE_UNKNOWN = 0,	/**< No DRM data */
	SLIM_MEDIADATA_DRMTYPE_FL,			/**< Forward lock */
	SLIM_MEDIADATA_DRMTYPE_SD,			/**< Separate delivery */
	SLIM_MEDIADATA_DRMTYPE_CD,			/**< Combined delivery */
	SLIM_MEDIADATA_DRMTYPE_FLSD			/**< Forward lock + Separate delivery */
};

enum {
	SLIM_MEDIADATA_FLAG_NONE			= 0x00000000,	/**< ineffective data */
	SLIM_MEDIADATA_FLAG_VALID			= 0x00000001,	/**< effective data */
	SLIM_MEDIADATA_FLAG_SAVEABLE		= 0x00000002,	/**< possible to saving */
	SLIM_MEDIADATA_FLAG_REDISTRIBUTABLE	= 0x00000004	/**< possible to redistribution */
};

enum {
	SLIM_MEDIADATA_TYPE_UNKNOWN			= 0x00000000,		/**< unkown data */
	SLIM_MEDIADATA_TYPE_IMAGE			= 0x00000001,		/**< image data */
	SLIM_MEDIADATA_TYPE_BGIMAGE			= 0x00000002,		/**< background image data */
	SLIM_MEDIADATA_TYPE_INLINESOUND		= 0x00000004,		/**< inline sound data */
	SLIM_MEDIADATA_TYPE_BGSOUND			= 0x00000008,		/**< background sound data */
	SLIM_MEDIADATA_TYPE_EMBED			= 0x00000010,		/**< embed data(FLASH, SVG and so on) */
	SLIM_MEDIADATA_TYPE_ALL				= 0xFFFFFFFF		/**< all media data */
};

/* callback function */

/**
 * @brief  Callback function that confirmcontents of sound data.
 *
 * @param[in]	in_user_data	User data.
 * @param[in]	in_mime_type	MIME Type of sound data.
 * @param[in]	in_buf			Pointer of sound data.
 * @param[in]	in_len			Length of sound data (byte).
 * @param[out]	out_result		The result of sound data.
 *								SLIM_MEDIADATA_FLAG_VALID			valid data
 *								SLIM_MEDIADATA_FLAG_SAVEABLE		saveable data
 *								SLIM_MEDIADATA_FLAG_REDISTRIBUTABLE	redistributable data
 *
 * @retval SLIM_E_OK		Successful.
 * @retval SLIM_E_NOMEM		Insufficient memory.
 * @retval SLIM_E_GENERIC	Error.
 * @retval SLIM_E_WOULDBLOCK	Need call again.
 *
 * @note	This function confirms whether effective sound data , saveable data and redistributable data.
 *			This function is called after Browser Engine got the sound data completely.
 *			The data what written in Object Tag:
 *				1. Type attribute of object Tag
 *				2. Content-type of header
 *				3. Extension of file
 */
typedef slim_int (*TMediaDataCheckSoundProc)(slim_opaque in_user_data, slim_int in_mime_type, slim_byte *in_buf, slim_int in_len, slim_int *out_result);

/**
 * @brief  A callback function to get DRM type.
 *
 * @param[in]	in_user_data	User data.
 * @param[in]	in_content		TContent.
 *
 * @retval	SLIM_MEDIADATA_DRMTYPE_UNKNOWN	No DRM data
 * @retval	SLIM_MEDIADATA_DRMTYPE_FL		Forward lock
 * @retval	SLIM_MEDIADATA_DRMTYPE_SD		Separate delivery
 * @retval	SLIM_MEDIADATA_DRMTYPE_CD		Combined delivery
 * @retval	SLIM_MEDIADATA_DRMTYPE_FLSD		Forward lock + Separate delivery
 */
typedef slim_int (*TMediaDataCheckDRMTypeProc)(slim_opaque in_user_data, TContent in_content);

/* structure */

/**
 * @brief  The instance of the media data contoroller.
 *
 * This structure extends multimedia data(sound data, image data, and so on) and controls it.
 */
struct TMediaDataCtrl_{
	TBrowser *fBrowser;
	TWWWImage fIconImage[SLIM_OBJECTICONS];
	TIntArray fSoundMIMETypeArray;
	TMediaDataCheckSoundProc fCheckSoundProc;
	slim_opaque fCheckSoundAux;
	TMediaDataCheckDRMTypeProc fCheckDRMTypeProc;
	slim_opaque fCheckDRMTypeAux;
};
typedef struct TMediaDataCtrl_ TMediaDataCtrl;

/* API */

/**
 * Initialization related to the media data contoroller.
 *
 * @param[in]	self		Pointer to the media data contoroller instance.
 * @param[in]	in_browser	Pointer to the browser instance.
 *
 * @retval SLIM_E_OK		Successful.
 * @retval SLIM_E_NOMEM		Insufficient memory.
 *
 * @note	This function initializes related to the media data contoroller.
 *			You have to call this function just after calling TBrowser_StandardInitialize.
 *
 * @note	This function processes the following task
 *			- Overriding object tag and embed tag behaviours.
 *
 * @note	Lifetime of TMediaDataCtrl must be same as lifetime of TBrowser.
 */
SLIM_API slim_int TMediaDataCtrl_Initialize(TMediaDataCtrl *self, TBrowser *in_browser);

/**
 * Finalization related to the media data contoroller.
 *
 * @param[in]	self	Pointer to the media data contoroller instance.
 *
 * @note	This function finalizes related to the media data contoroller.
 *			You have to call this function before calling TBrowser_StandardFinalize.
 */
SLIM_API void TMediaDataCtrl_Finalize(TMediaDataCtrl *self);

/**
 * Setting Object Icon image.
 *
 * @param[in]	self			Pointer to the media data contoroller instance.
 * @param[in]	in_type			Type of add icon.
 *								SLIM_OBJECTICON_SOUND			Object sound icon image
 *								SLIM_OBJECTICON_CORRUPTSOUND	Object sound break icon image
 *								SLIM_OBJECTICON_DRM_SD			Separate delivery icon image of DRM
 *								SLIM_OBJECTICON_DRM_CD			Combined delivery icon image of DRM
 *								SLIM_OBJECTICON_DRM_FLSD		Forward lock + Separate delivery icon image of DRM
 * @param[in]	in_mime_type	Image MIME type.
 * @param[in]	in_buf			Image data pointer.
 * @param[in]	in_len			Image data length (byte).
 *
 * @retval SLIM_E_OK		Successful.
 * @retval SLIM_E_NOMEM		Insufficient memory.
 * @retval SLIM_E_NOTFOUND	Decoder is not found.
 * @retval SLIM_E_INVAL		Argument is invalid.
 *
 * @note	This function is set displayed icon when the Ojbect Tag exist.
 *			The specified image icon in the Ojbect Tag displayed in the set image 
 *			is by "TBrowser_SetImage" function as well as image Tag.
 *			If Icon isnft set, nothing is displayed.
 */
SLIM_API slim_int TMediaDataCtrl_SetObjectIconImage(TMediaDataCtrl *self, slim_int in_type, slim_int in_mime_type, slim_byte *in_buf, slim_int in_len);

/**
 * Registers sound MIME type;
 *
 * @param[in]	self			Pointer to the media data contoroller instance.
 * @param[in]	in_mime_type	sound MIME type.
 *
 * @retval SLIM_E_OK		Successful.
 * @retval SLIM_E_NOMEM		Insufficient memory.
 *
 * @note	This function registers MIME type to process as sound data.
 */
SLIM_API slim_int TMediaDataCtrl_RegisterSoundMIMEType(TMediaDataCtrl *self, slim_int in_mime_type);

/**
 * adds a callback function to check sound data.
 *
 * @param[in]	self			Pointer to the media data contoroller instance.
 * @param[in]	in_proc			Callback function for confirm whether effective sound data.
 * @param[in]	in_user_data	The user data of callback function.
 */
SLIM_API void TMediaDataCtrl_SetCheckSoundProc(TMediaDataCtrl *self, TMediaDataCheckSoundProc in_proc, slim_opaque in_user_data);

/**
 * adds a callback function to get DRM type.
 *
 * @param[in]	self			Pointer to the media data contoroller instance.
 * @param[in]	in_proc			A callback function to get DRM type.
 * @param[in]	in_user_data	The user data of callback function.
 */
SLIM_API void TMediaDataCtrl_SetCheckDRMTypeProc(TMediaDataCtrl *self, TMediaDataCheckDRMTypeProc in_proc, slim_opaque in_user_data);

/**
 * Returns selective element count in object select mode
 *
 * @param[in]	self				Pointer to the media data contoroller instance.
 * @param[in]	in_window			Browser Window.
 * @param[out]	out_element_count	element count.
 *
 * @retval  ==SLIM_E_OK			Success
 * @retval  ==SLIM_E_NOMEM		Memory shortage
 *
 * Returns selective element count in window.
 * Selective element is image, sound, BGImage, BGSound, Flash, SVG.
 * Not selective element is corrupt data and unknown data.
 * If image display mode is off, image data(Flash, SVG) isn't selective element.
 */
SLIM_API slim_int TMediaDataCtrl_ObjectEntries(TMediaDataCtrl *self, TBrowserWindow *in_window, slim_int *out_element_count);

/**
 * Gets object rect by pix
 *
 * @param[in]	self			Pointer to the media data contoroller instance.
 * @param[in]	in_pane			Browser Pane.
 * @param[in]	in_target_pix	Pix of object to obtain rect.
 * @param[out]	out_rect		Information of object rect.
 *
 * @retval  !=slim_false		Success
 * @retval  ==slim_false		Failure
 *
 * in_target_pix is pix obtained to use TMediaDataIterator_CurrentPix().
 * out_rect contains width and height of bound rect, 
 * and upper left coordinate of object in document coordinate.
 */
SLIM_API slim_bool TMediaDataCtrl_ObjectRect(TMediaDataCtrl *self, TBrowserPane *in_pane, slim_pix in_target_pix, TRect *out_rect);

SLIM_END_C_LINKAGE

#endif
