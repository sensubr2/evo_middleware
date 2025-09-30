/*
	mediaitr.h
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  mediaitr.h
 *
 * @brief  The header file of the media data iterator implementation.
 *
 * Media data iterator iterates following content data.
 * - Images described in img element.
 * - Images described in object element and in embed element.
 * - One background image described in background attribute of body element or in CSS every browser pane.
 * - Inline sounds described in object element and in embed element.
 * - Background sounds described in bgsound element.
 */

#ifndef SLIM_MEDIA_ITERATOR_H
#define SLIM_MEDIA_ITERATOR_H

#include <slim/www/npglue.h>

SLIM_BEGIN_C_LINKAGE

/**
 * @brief  The media data iterator instance.
 *
 * a structure to iterate the media data.
 */
struct TMediaDataIterator_ {
	slim_int fType;
	slim_int fDataType;
	TBrowserWindow *fWindow;
	TBrowserPane *fCurrentPane;
	slim_pix fCurrentPix;
	slim_int fCurrentDataType;
};
typedef struct TMediaDataIterator_ TMediaDataIterator;

/**
 * @brief  Common data information.
 */
#define MEDIADATAINFO_COMMONINFO			\
	slim_int fMIMEType;						\
	slim_vhandle fContent;					\
	slim_int fContentLength;				\
	TURLString fURL;						\
	TString fHTTPHeader;					\
	slim_bool fSaveable;					\
	slim_bool fRedistributable;				\
	slim_int fDRMType;						\

/**
 * @brief  Common data information.
 */
struct TMediaDataInfo_CommonInfo_ {
	MEDIADATAINFO_COMMONINFO
};
typedef struct TMediaDataInfo_CommonInfo_ TMediaDataInfo_CommonInfo;

/**
 * @brief  Sound data information.
 */
struct TMediaDataInfo_SoundInfo_ {
	MEDIADATAINFO_COMMONINFO
	slim_int fLoop;
	slim_int fBalance;
	slim_int fVolume;
};
typedef struct TMediaDataInfo_SoundInfo_ TMediaDataInfo_SoundInfo;

/**
 * @brief  Image data information.
 *
 * image data includes Flash and SVG.
 */
struct TMediaDataInfo_ImageInfo_ {
	MEDIADATAINFO_COMMONINFO
};
typedef struct TMediaDataInfo_ImageInfo_ TMediaDataInfo_ImageInfo;

/**
 * @brief  Embed data information.
 */
struct TMediaDataInfo_EmbedInfo_ {
	MEDIADATAINFO_COMMONINFO
	NPP fInstance;
};
typedef struct TMediaDataInfo_EmbedInfo_ TMediaDataInfo_EmbedInfo;

/**
 * @brief  Media data information.
 */
struct TMediaDataInfo_ {
	slim_int fDataType;
	union {
		TMediaDataInfo_CommonInfo CommonInfo;
		TMediaDataInfo_SoundInfo SoundInfo;
		TMediaDataInfo_ImageInfo ImageInfo;
		TMediaDataInfo_EmbedInfo EmbedInfo;
	} u;
};
typedef struct TMediaDataInfo_ TMediaDataInfo;

/**
 * Makes the media data iterator from the browser window.
 *
 * @param[in]	in_window		Browser window.
 * @param[in]	in_data_type	Data type to get by the iterator.
 *
 * @retval	The media data iterator instance.
 *
 * If insufficient memory occurred, this funcion returns slim_nil.
 * When you don't need the media data iterator, you must call TMediaDataIterator_Delete() to clear it.
 *
 */
SLIM_API TMediaDataIterator *MediaDataIterator_NewFromWindow(TBrowserWindow *in_window, slim_int in_data_type);

/**
 * Makes the media data iterator from the browser pane.
 *
 * @param[in]	in_pane			Browser pane.
 * @param[in]	in_data_type	Data type to get by the iterator.
 *
 * @retval	The media data iterator instance.
 *
 * If insufficient memory occurred, this funcion returns slim_nil.
 * When you don't need the media data iterator, you must call TMediaDataIterator_Delete() to clear it.
 *
 */
SLIM_API TMediaDataIterator *MediaDataIterator_NewFromPane(TBrowserPane *in_pane, slim_int in_data_type);

/**
 * Gets the browser pane of current media data.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 *
 * @retval	Current browser pane.
 *
 * - When TMediaDataIterator instance was made from the browser pane,
 *   this function always returns the browser pane.
 *
 * - When TMediaDataIterator instance was made from the browser window,
 *   this function returns the browser pane of current media data.
 *   If you don't call TMediaDataIterator_Next() once, 
 *   this function returns slim_nil.
 */
SLIM_API TBrowserPane *TMediaDataIterator_CurrentBrowserPane(TMediaDataIterator *self);

/**
 * Gets pix of current media data.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 *
 * @retval	Pix of current media data.
 *
 * If you don't call TMediaDataIterator_Next() once, 
 * this function returns slim_pix_nil.
 */
SLIM_API slim_pix TMediaDataIterator_CurrentPix(TMediaDataIterator *self);

/**
 * Gets data type of current media data.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 *
 * @retval	The data type(SLIM_MEDIADATA_TYPE_XXX).
 *
 * If you don't call TMediaDataIterator_Next() once, 
 * this function returns SLIM_MEDIADATA_TYPE_UNKNOWN.
 */
SLIM_API slim_int TMediaDataIterator_CurrentDataType(TMediaDataIterator *self);

/**
 * Forwards the media data iterator.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 *
 * @retval	!=slim_false	Found.
 * @retval	==slim_false	Not found.
 *
 * If next media data is not found, this function returns slim_false
 * and previous media data is last one.
 * When this function returns slim_false, current media data is not changed.
 */
SLIM_API slim_bool TMediaDataIterator_Next(TMediaDataIterator *self);

/**
 * Tidies the media data iterator instance.
 *
 * @param[in]	self			Pointer to the media data iterator instance.
 *
 * @retval	Current browser pane.
 *
 * This funcion clears the memory of the media data iterator instance.
 */
SLIM_API void TMediaDataIterator_Delete(TMediaDataIterator *self);

/**
 * Makes the data information of the media object.
 *
 * @param[in]	in_pane			Browser pane.
 * @param[in]	in_pix			Pix of the media data.
 * @param[out]	out_datainfo	The media data information.
 *
 * @retval SLIM_E_OK		Successful.
 * @retval SLIM_E_NOMEM		Insufficient memory.
 * @retval SLIM_E_INVAL		in_pix is invalid.
 *
 * This function makes the data information of image (including Flash and SVG) and sound.
 * You must call TMediaDataInfo_Delete() and free memory after you call this funcion and get data.
 */
SLIM_API slim_int MediaDataInfo_New(TBrowserPane *in_pane, slim_pix in_pix, TMediaDataInfo **out_datainfo);
/**
 * Deletes the data information of the media object.
 *
 * @param[in]	self			Pointer to the media data information instance.
 *
 * This function must be called, after MediaDataInfo_New() is called.
 */
SLIM_API void TMediaDataInfo_Delete(TMediaDataInfo *self);

SLIM_END_C_LINKAGE

#endif
