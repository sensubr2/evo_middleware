/*
	pgthmbnl.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   pgthmbnl.h
 * @brief  The page thumbnail module (private header)
 */

#ifndef SLIM_BLIBEX_PGTHMBNL_H_PRIVATE
#define SLIM_BLIBEX_PGTHMBNL_H_PRIVATE

#include <slim/slim.h>
#include <slim/package/libbrow/pgthmbnl.h>

SLIM_BEGIN_C_LINKAGE

/* Configuratinos */

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_PGTHMBNL_DEBUG
#endif

/* Disk Cache Device I/F */

/**
 * Opens a map file.
 *
 * @param       in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]   in_flag       Access mode and open mode (SLIM_STREAM_XXX)
 * @param[out]  out_desc      File descriptor
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_INVAL
 * @retval  SLIM_E_NONEM
 * @retval  SLIM_E_GENERIC
 *
 * You can specify OR of access mode and open mode to in_flag. Access mode must be specified.
 * For description of SLIM_STREAM_XXX, please refer nf_slim_peer_api_spec_xxx.pdf.
 */
typedef slim_int (*TDiskCacheDeviceOpenMapProc)(slim_opaque in_user_data, slim_int in_flag,
	slim_opaque *out_desc);

/**
 * Closes a map file.
 *
 * @param      in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]  in_desc       File descriptor
 *
 * @return  None
 */
typedef void (*TDiskCacheDeviceCloseMapProc)(slim_opaque in_user_data, slim_opaque in_desc);

/**
 * Opens a dat file.
 *
 * @param       in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]   in_flag       SLIM_STREAM_XXX
 * @param[out]  out_desc      File descriptor
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_INVAL
 * @retval  SLIM_E_NONEM
 * @retval  SLIM_E_GENERIC
 *
 * You can specify OR of access mode and open mode to in_flag. Access mode must be specified.
 * For description of SLIM_STREAM_XXX, please refer nf_slim_peer_api_spec_xxx.pdf.
 */
typedef slim_int (*TDiskCacheDeviceOpenDatProc)(slim_opaque in_user_data, slim_int in_flag,
	slim_opaque *out_desc);

/**
 * Closes a dat file.
 *
 * @param      in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]  in_desc       File descriptor
 *
 * @return  None
 */
typedef void (*TDiskCacheDeviceCloseDatProc)(slim_opaque in_user_data, slim_opaque in_desc);

/**
 * Moves a file pointer to a specific position.
 *
 * @param       in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]   in_desc       File descriptor
 * @param[in]   in_offset     Amount of movement (bytes)
 * @param[in]   in_origin     Position of staring movement (SLIM_SEEK_XXX)
 * @param[out]  out_offset    Offset from beginning of file to position of file pointer after
 *                            movement (bytes)
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_INVAL
 * @retval  SLIM_E_NOMEM
 * @retval  SLIM_E_GENERIC
 */
typedef slim_int (*TDiskCacheDeviceSeekProc)(slim_opaque in_user_data, slim_opaque in_desc,
	slim_int in_offset, slim_int in_origin, slim_int *out_offset);

/**
 * Reads data from a file.
 *
 * @param       in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]   in_desc       File descriptor
 * @param[in]   in_len        Size of out_buf (bytes)
 * @param[out]  out_buf       Output buffer
 * @param[out]  out_len
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_EOF
 * @retval  SLIM_E_GENERIC
 */
typedef slim_int (*TDiskCacheDeviceReadProc)(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_len, void *out_buf, slim_int *out_len);

/**
 * Writes data to a file.
 *
 * @param       in_user_data  User data (= TDiskCacheDevice::fUserData)
 * @param[in]   in_desc       File descriptor
 * @param[in]   in_len        Size of in_buf (bytes)
 * @param[in]   in_buf        Input buffer
 * @param[out]  out_len       Written data size (bytes)
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_GENERIC
 */
typedef slim_int (*TDiskCacheDeviceWriteProc)(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_len, void *in_buf, slim_int *out_len);

/**
 * Removes all files in a device.
 *
 * @param  in_user_data  User data (= TDiskCacheDevice::fUserData)
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_GENERIC
 */
typedef slim_int (*TDiskCacheDeviceClearProc)(slim_opaque in_user_data);

/**
 * Notifies that a device is attached to a page thumbnail cache.
 *
 * @param  in_user_data  User data (= TDiskCacheDevice::fUserData)
 *
 * @return  None
 */
typedef void (*TDiskCacheDeviceNotifyAttachProc)(slim_opaque in_user_data);

/**
 * Notifies that a device is detached from a page thumbnail cache.
 *
 * @param  in_user_data  User data (= TDiskCacheDevice::fUserData)
 *
 * @return  None
 *
 * Device implementation has to free memory in this method if memory is allocated.
 */
typedef void (*TDiskCacheDeviceNotifyDetachProc)(slim_opaque in_user_data);

struct TDiskCacheDevice_ {
	slim_opaque fUserData;
	slim_int fBlockSize;
	slim_int fCapacity;
	TDiskCacheDeviceOpenMapProc fOpenMapProc;
	TDiskCacheDeviceCloseMapProc fCloseMapProc;
	TDiskCacheDeviceOpenDatProc fOpenDatProc;
	TDiskCacheDeviceCloseDatProc fCloseDatProc;
	TDiskCacheDeviceSeekProc fSeekProc;
	TDiskCacheDeviceReadProc fReadProc;
	TDiskCacheDeviceWriteProc fWriteProc;
	TDiskCacheDeviceClearProc fClearProc;
	TDiskCacheDeviceNotifyAttachProc fNotifyAttachProc;
	TDiskCacheDeviceNotifyDetachProc fNotifyDetachProc;
};
typedef struct TDiskCacheDevice_ TDiskCacheDevice;


/* Page Thumbnail Cache Key */

struct TPageThumbnailCacheKey_ {
	TURLString fURL;	/**< URL of a page thumbnail */
};
typedef struct TPageThumbnailCacheKey_ TPageThumbnailCacheKey;


/* Page Thumbnail */

/**
 * Appends a pixel map as the first frame of page thumbnail image.
 *
 * @param      self       Page thumbnail instance
 * @param[in]  in_pixmap  Pixel map to be appended
 *
 * @retval  SLIM_E_OK     Successful
 * @retval  SLIM_E_NOMEM  Insufficient memory
 */
slim_int TPageThumbnail_AppendFirstFrame(TPageThumbnail *self, TWWWPixelMap *in_pixmap);


/* Page Thumbnail Cache */

enum {
	SLIM_PGTHMBNLCACHE_E_NOSPACE          = SLIM_E_enum_tail,
	SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE  = SLIM_E_enum_tail - 1,
	SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE     = SLIM_E_enum_tail - 2,
	SLIM_PGTHMBNLCACHE_E_INVAL_MD         = SLIM_E_enum_tail - 3,
	SLIM_PGTHMBNLCACHE_E_INVAL_IMG_FORMAT = SLIM_E_enum_tail - 4,
	SLIM_PGTHMBNLCACHE_E_INVAL_ITEM       = SLIM_E_enum_tail - 5,
	SLIM_PGTHMBNLCACHE_E_tail             = SLIM_E_enum_tail - 6
};

enum {
	SLIM_PGTHMBNLCACHE_FLAG_PURGE         = 0x00000001,
	SLIM_PGTHMBNLCACHE_FLAG_UPDATE_LRU    = 0x00000002,
	SLIM_PGTHMBNLCACHE_FLAG_ENCODED_IMAGE = 0x00000004,
	SLIM_PGTHMBNLCACHE_FLAG_tail
};

/**
 * ID of the message digest algorithm.
 *
 * message digest is used as "checksum" to detect errors for broken file.
 *
 * SLIM_PGTHMBNLCACHE_MD_ALGO_NULL is used internally. So you don't specify it.
 *
 * In current implementation, SLIM_PGTHMBNLCACHE_MD_ALGO_MD5 is only available.
 *
 * @attention  Don't change following values. Because the value assigned to symbol is written out to
 *             MAP and DAT files.
 */
enum {
	SLIM_PGTHMBNLCACHE_MD_ALGO_NULL = 0,	/**< Internal use only */
	SLIM_PGTHMBNLCACHE_MD_ALGO_MD5  = 1,	/**< SLIM_CRYPT_MD_ALGO_MD5 */
	SLIM_PGTHMBNLCACHE_MD_ALGOS
};

/**
 * Creates a page thumbnail cache instance.
 *
 * @retval  !=slim_nil  Page thumbnail cache instance
 * @retval  ==slim_nil  Fail to create instance
 *
 * This API creates an "empty" page thumbnail cache instance. It means "no items in the cache
 * instance". Also the cache instance doesn't has a cache device. After instance creation, you have
 * to set your cache device to load previously cached items and to read/write items from/to cache
 * device.
 *
 * To set cache device, you can use the following APIs.
 *
 * <dl>
 *   <dt>TPageThumbnailCache_SetSLIMFileDevice()</dt>
 *   <dd>Set SLIM file device as cache device. SLIM file device is implemented by using SLIM file
 *       peer to access persistent media.</dd>
 *   <dt>TPageThumbnailCache_SetDevice()</dt>
 *   <dd>Set caller-specific device as cache device.</dd>
 * </dl>
 */
TPageThumbnailCache PageThumbnailCache_New(void);

/**
 * Deletes a page thumbnail cache instance.
 *
 * @param  self  Page thumbnail cache instance
 *
 * @return  None
 */
void TPageThumbnailCache_Delete(TPageThumbnailCache self);

/**
 * Set specific device as cache device.
 *
 * @param      self       Page thumbnail cache instance
 * @param[in]  in_device  Cache device
 */
slim_int TPageThumbnailCache_SetDevice(TPageThumbnailCache self, TDiskCacheDevice *in_device);

/**
 * Set SLIM file device as cache device.
 *
 * @param      self           Page thumbnail cache instance
 * @param[in]  in_dir_name    Name of directory where page thumbnail related files are stored
 * @param[in]  in_block_size  Block size of file system
 * @param[in]  in_capacity    Capacity (bytes)
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_INVAL    Invalid directory name or fail to load map file
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * in_dir_name have to be terminated with a directory separator character. For example, "foobar/"
 * in UNIX.
 */
slim_int TPageThumbnailCache_SetSLIMFileDevice(TPageThumbnailCache self, slim_char *in_dir_name,
	slim_int in_block_size, slim_int in_capacity);

/**
 * Adds a page thumbnail into the page thumbnail cache.
 *
 * @param      self          Page thumbnail cache instance
 * @param[in]  in_flag       SLIM_PGTHMBNLCACHE_FLAG_XXX
 * @param[in]  in_key        Cache key
 * @param[in]  in_thumbnail  Page thumbnail
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_INVAL    Invalid arguments
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This method write the page thumbnail data into a specific file.
 */
slim_int TPageThumbnailCache_Prepend(TPageThumbnailCache self, slim_int in_flag,
	TPageThumbnailCacheKey *in_key, TPageThumbnail *in_thumbnail);

/**
 * Gets a page thumbnail from the page thumbnail cache.
 *
 * @param       self           Page thumbnail cache instance
 * @param[in]   in_flag        SLIM_PGTHMBNLCACHE_FLAG_XXX
 * @param[in]   in_key         Cache key
 * @param[out]  out_thumbnail  Page thumbnail
 *
 * @retval  SLIM_E_OK        Successful
 * @retval  SLIM_E_INVAL     Invalid arguments
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_NOTFOUND  Not found
 * @retval  SLIM_E_GENERIC   Other error
 */
slim_int TPageThumbnailCache_Lookup(TPageThumbnailCache self, slim_int in_flag,
	TPageThumbnailCacheKey *in_key, TPageThumbnail *out_thumbnail);

/**
 * Removes a page thumbnail from the cache.
 *
 * @param      self    Page thumbnail cache instance
 * @param[in]  in_key  Cache key
 *
 * @retval  SLIM_E_OK        Successful
 * @retval  SLIM_E_NOTFOUND  Not found
 * @retval  SLIM_E_GENERIC   Other error
 */
slim_int TPageThumbnailCache_Remove(TPageThumbnailCache self, TPageThumbnailCacheKey *in_key);

/**
 * Removes all page thumbnails in the cache.
 *
 * @param  self  Page thumbnail cache instance
 *
 * @return  None
 */
void TPageThumbnailCache_MakeEmpty(TPageThumbnailCache self);


/* Browser Extensions */

/**
 * Creates a page thumbnail image of a specified browser window.
 *
 * @param       self           Browser library instance
 * @param[in]   in_window      Target browser window
 * @param[in]   in_rect        Rectangle in document coordinate
 * @param[in]   in_width       Width of image to be created (dots)
 * @param[in]   in_height      Height of image to be created (dots)
 * @param[in]   in_dc          Draw Context for creating page thumbnail.
 * @param[out]  out_thumbnail  Page thumbnail instance
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_INVAL    Invalid arguments
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * You has to initialize out_thumbnail by TPageThumbnail_Initialize(). Once it is initialized,
 * you can reuse it and can call again this API with the same page thumbnail instance. This API set
 * a new image data to out_thumbnail->fImage. Therefore, you can not refer the previous image data
 * after calling this API with the same page thumbnail instance.
 *
 * When the page thumbnail instance becomes useless, caller has to call TPageThumbnail_Finalize()
 * to finalize the page thumbnail instance.
 */
slim_int TBrowser_Ex_CreatePageThumbnail(TBrowser *self, TBrowserWindow *in_window, TRect *in_rect,
	slim_int in_width, slim_int in_height, TAWSDrawContext in_dc, TPageThumbnail *out_thumbnail);


/* Page Thumbnail Information */

struct TPageThumbnailInfo_ {
	slim_int fWidth;
	slim_int fHeight;
	slim_bool fWholeImage;
	TRect fRect;
};
typedef struct TPageThumbnailInfo_ TPageThumbnailInfo;


/* Page Thumbnail Maker Task */

enum {
	SLIM_PGTHMBNLMAKER_AT_DOCDONE = 0,
	SLIM_PGTHMBNLMAKER_AT_WILL,
	SLIM_PGTHMBNLMAKER_ATS
};

/**
 * Callback function to get information about page thumbnail before creating it.
 *
 * @param       in_user_data  User data (= TPageThumbnailMakerTask::fUserData)
 * @param[in]   in_task_id    Task ID
 * @param[in]   in_window     Browser window instance
 * @param[out]  out_info      Page thumbnail information structure
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_INVAL    Ignore to create
 * @retval  SLIM_E_GENERIC  Other error
 *
 * Page thumbnail will be create only if the callback function returns SLIM_E_OK and set valid
 * values to out_info.
 */
typedef slim_int (*PageThumbnailGetInfoProc)(slim_opaque in_user_data, slim_opaque in_task_id,
	TBrowserWindow *in_window, TPageThumbnailInfo *out_info);

/**
 * Page thumbnail maker task.
 *
 * Using page thumbail maker task, you can define a task to create a page thumbnail of a browser
 * window automatically.
 */
struct TPageThumbnailMakerTask_ {
	/**
	 * SLIM_PGTHMBNLMAKER_AT_XXX
	 */
	slim_int fInvokeAt;

	/**
	 * Pointer to a function which is called before creating a page thumbnail to get information
	 * about the page thumbnail
	 */
	PageThumbnailGetInfoProc fGetInfoProc;

	/**
	 * User data for fGetInfoProc
	 */
	slim_opaque fGetInfoUserData;

	/**
	 * SLIM_PGTHMBNLCACHE_FLAG_XXX passed to TPageThumbnailCache_Prepend()
	 */
	slim_int fPrependFlag;

	/**
	 * Page thumbnail cache instance to which the page thumbnail maker instance adds page thumnails
	 */
	TPageThumbnailCache fCache;
};
typedef struct TPageThumbnailMakerTask_ TPageThumbnailMakerTask;

/**
 * Initializes a page thumbnail maker task instance.
 *
 * @param  self  Page thumbnail maker task instance
 *
 * @return  None
 *
 * You have to call this API before using the instance.
 */
void TPageThumbnailMakerTask_Initialize(TPageThumbnailMakerTask *self);

/**
 * Finalizes a page thumbnail maker task instance.
 *
 * @param  self  Page thumbnail maker task instance
 *
 * @return  None
 *
 * You have to call this API to initialized page thumbnail maker task instance to finalize the
 * instance.
 */
void TPageThumbnailMakerTask_Finalize(TPageThumbnailMakerTask *self);


/* Page Thumbnail Maker */

/**
 * Creates a page thumbnail maker instance.
 *
 * @retval  !=slim_nil  Page thumbnail maker instance
 * @retval  ==slim_nil  Fail to create instance
 */
TPageThumbnailMaker PageThumbnailMaker_New(void);

/**
 * Deletes a page thumbnail maker instance.
 *
 * @param  self  Page thumbnail maker instance
 *
 * @return  None
 */
void TPageThumbnailMaker_Delete(TPageThumbnailMaker self);

/**
 * Adds a task.
 *
 * @param       self      Page thumbnail maker instance
 * @param[in]   in_task   Task to be added
 * @param[out]  out_id    Task ID newly created
 *
 * @retval  SLIM_E_OK        Successful
 * @retval  SLIM_E_INVAL     Invalid arguments
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_NOTFOUND  No more tasks can be added
 * @retval  SLIM_E_GENERIC   Other error
 *
 * You don't have to delete in_task->fCache before removing the task by
 * TPageThumbnailMaker_RemoveTask.
 *
 * If you set TPageThumbnailMakerTask::fGetInfoProc slim_nil, a default callback is set to it.
 *
 * You can pass slim_nil to out_id if you don't need to get task ID. You can not get task ID except
 * for using this API. Therefore, you have to save the task ID if you want to remove the task later.
 */
slim_int TPageThumbnailMaker_AddTask(TPageThumbnailMaker self,
	TPageThumbnailMakerTask *in_task, slim_opaque *out_id);

/**
 * Sets PageThumbnailGetInfoProc()
 *
 * @param       self			Page thumbnail maker instance
 * @param[in]   in_proc			Pointer to PageThumbnailGetInfoProc()
 * @param[out]  in_user_data	User data
 * @param[in]	in_id			Task ID
 *
 * @return NONE
 *
 * This function sets PageThumbnailGetInfoProc().
 * in_id is task id that obtained by TPageThumbnailMaker_AddTask().
 */
void
TPageThumbnailMaker_SetGetInfoProc(TPageThumbnailMaker self, PageThumbnailGetInfoProc in_proc, slim_opaque in_user_data, slim_opaque in_id);

/**
 * Removes a task specified by a task ID.
 *
 * @param      self   Page thumbnail maker instance
 * @param[in]  in_id  Task ID to be removed
 *
 * @retval  SLIM_E_OK        Successful
 * @retval  SLIM_E_NOTFOUND  No task identified by in_id
 * @retval  SLIM_E_GENERIC   Other error
 *
 * You can remove a task previously added by TPageThumbnailMaker_AddTask() by task ID returned by
 * TPageThumbnailMaker_AddTask().
 */
slim_int TPageThumbnailMaker_RemoveTask(TPageThumbnailMaker self, slim_opaque in_id);

#if 0
/**
 * @todo  This API is not implemented at present. We'll implement this API if we have to save a page
 *        thumbnail to a device, progressively.
 */
slim_int TPageThumbnailMaker_Progress(TPageThumbnailMaker self);
#endif

/**
 * Notifies event to TPageThumbnailMakerTask.
 *
 * @param		self		Page thumbnail maker instance
 * @param[in]	in_at		Kinds of event about SLIM_PGTHMBNLMAKER_AT_XXX
 * @param[in]	in_window	Browser window
 *
 * @retval SLIM_E_OK	Successful
 *
 * This API notifies event to TPageThumbnailMakerTask. And makes page thumbnail.
 */
slim_int
TPageThumbnailMaker_NotifyEvent(TPageThumbnailMaker self, slim_int in_at, TBrowserWindow *in_window);

/**
 * Set callback to get and release draw context.
 *
 * @param		self			Page thumbnail maker instance
 * @param[in]	in_get_proc		Callback to get draw context
 * @param[in]	in_release_prco	Callback to release draw context
 */
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
void
TPageThumbnailMaker_SetCallback(TPageThumbnailMaker self, TAWSPane_GetPageThumbnailDrawContextProc in_get_proc, TAWSPane_ReleasePageThumbnailDrawContextProc in_release_proc);
#endif /* BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL */

/* Unit Test */

#ifdef SLIM_CONFIG_PGTHMBNL_DEBUG
void PageThumbnail_TEST(void);
#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_BLIBEX_PGTHMBNL_H_PRIVATE */
