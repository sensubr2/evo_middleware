/*
	jscustom_bondi.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_BONDI_H
#define SLIM_BONDI_H

#ifdef SLIM_CONFIG_USE_BONDI

#ifdef SLIM_CONFIG_USE_JS_CUSTOM

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_BONDI_GALLERY

#define SLIM_BONDI_MEDIA_ITEM_TYPE_UNDEFINED 0
#define SLIM_BONDI_MEDIA_ITEM_TYPE_AUDIO 1
#define SLIM_BONDI_MEDIA_ITEM_TYPE_VIDEO 2
#define SLIM_BONDI_MEDIA_ITEM_TYPE_IMAGE 3
#define SLIM_BONDI_MEDIA_SORT_NONE 0
#define SLIM_BONDI_MEDIA_SORT_BY_FILENAME 1
#define SLIM_BONDI_MEDIA_SORT_BY_FILEDATE 2
#define SLIM_BONDI_MEDIA_SORT_BY_TYPE 3
#define SLIM_BONDI_MEDIA_SORT_BY_TITLE 20
#define SLIM_BONDI_MEDIA_SORT_BY_AUTHOR 21
#define SLIM_BONDI_MEDIA_SORT_BY_ALBUM 22
#define SLIM_BONDI_MEDIA_SORT_BY_DATE 23
#define SLIM_BONDI_MEDIA_SORT_ASCENDING 0
#define SLIM_BONDI_MEDIA_SORT_DESCENDING 1

enum {
	SLIM_BONDI_GALLERY_LOCATION_TYPE_REMOVABLE = 0,
	SLIM_BONDI_GALLERY_LOCATION_TYPE_DEVICE,
	SLIM_BONDI_GALLERY_LOCATION_TYPE_MIXED,
	SLIM_BONDI_GALLERY_LOCATION_TYPES
};

struct TBondiGalleryInfo_ {
	slim_int fLocationType;
	slim_int fMimeTypes;
	TJSCustomString *fMimeTypeList;
};
typedef struct TBondiGalleryInfo_ TBondiGalleryInfo;

struct TBondiMediaItemInfo_{
	slim_word fId;
	slim_int fType;
	TJSCustomString fMimeType;
	TJSCustomString fFileName;
	slim_int fMetaDatas;
	TJSCustomMapItemInfo *fMetaDataList;
};
typedef struct TBondiMediaItemInfo_ TBondiMediaItemInfo;

struct TBondiGalleryViewOptions_{
	slim_int fFlag;
	slim_int fOrder;
	slim_int fPrimarySortOrder;
	slim_int fSecondarySortOrder;
	slim_time fFilterStartDate;
	slim_time fFilterEndDate;
	slim_int fFilterItemType;
	slim_char *fFilterFileName;
	slim_char *fFilterMimeType;
	slim_int fFilterMetaTags;
	TJSCustomMapItemInfo *fFilterMetaTagList;
};
typedef struct TBondiGalleryViewOptions_ TBondiGalleryViewOptions;

#define SLIM_BONDI_GALLERY_VIEW_OPTION_ORDER 0x00000001
#define SLIM_BONDI_GALLERY_VIEW_OPTION_PRIMARY_SORTORDER 0x00000002
#define SLIM_BONDI_GALLERY_VIEW_OPTION_SECONDARY_SORTORDER 0x00000004
#define SLIM_BONDI_GALLERY_VIEW_OPTION_START_DATE 0x00000008
#define SLIM_BONDI_GALLERY_VIEW_OPTION_END_DATE 0x00000010
#define SLIM_BONDI_GALLERY_VIEW_OPTION_ITEM_TYPE 0x00000020
#define SLIM_BONDI_GALLERY_VIEW_OPTION_FILENAME 0x00000040
#define SLIM_BONDI_GALLERY_VIEW_OPTION_MIMETYPE 0x00000080
#define SLIM_BONDI_GALLERY_VIEW_OPTION_METATAG 0x00000100

/* gallery */

SLIM_API slim_int slimBondiGalleryObjectNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque in_gallery_info, slim_opaque *out_object);
SLIM_API void slimBondiGalleryObjectDeletePeer(slim_opaque in_user_data, slim_opaque in_object);
SLIM_API slim_int slimBondiGalleryObjectOpenPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, slim_opaque in_async_info);
SLIM_API void slimBondiGalleryObjectClosePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object);
SLIM_API slim_int slimBondiGalleryObjectRefreshPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, slim_opaque in_async_info);
SLIM_API slim_int slimBondiGalleryObjectChangeViewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, slim_opaque in_async_info, TBondiGalleryViewOptions *in_options);
SLIM_API slim_int slimBondiGalleryObjectGetMediaItemsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, slim_opaque *out_items, slim_int *out_item_number);
SLIM_API slim_int slimBondiGalleryObjectGetMediaItemByIdPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, slim_int in_id, slim_opaque *out_item);
SLIM_API slim_int slimBondiGalleryObjectGetInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, TBondiGalleryInfo *inout_info);
SLIM_API slim_int slimBondiMediaItemObjectGetInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_media_item, TBondiMediaItemInfo *out_item_info);

/* gallery manager */
SLIM_API slim_int slimBondiGalleryManagerNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque *out_object);
SLIM_API void slimBondiGalleryManagerDeletePeer(slim_opaque in_user_data, slim_opaque in_object);
/* method */
SLIM_API slim_int slimBondiGalleryManagerGetGalleriesPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_object, slim_opaque *out_gallery_info, slim_int *out_gallery_number);

#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */

#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION

enum {
	SLIM_BONDI_GEOLOCATIONERROR_UNKNOWN = 0,
	SLIM_BONDI_GEOLOCATIONERROR_POSITION_UNAVAILABLE = 2,
	SLIM_BONDI_GEOLOCATIONERROR_TIMEOUT = 3,
	SLIM_BONDI_GEOLOCATIONERRORS
};

struct TBondiGeolocationCoordinates_ {
	slim_double fLatitude;
	slim_double fLongitude;
	slim_double fAltitude;
	slim_double fAccuracy;
	slim_double fAltitudeAccuracy;
	slim_double fHeading;
	slim_double fSpeed;
};
typedef struct TBondiGeolocationCoordinates_ TBondiGeolocationCoordinates;

struct TBondiGeolocationPosition_ {
	slim_time fTimestamp;
	TBondiGeolocationCoordinates fCoords;
};
typedef struct TBondiGeolocationPosition_ TBondiGeolocationPosition;

/**
 * No finalize API
 */
SLIM_API void TBondiGeolocationPosition_Initialize(TBondiGeolocationPosition *self);

struct TBondiGeolocationPositionOptions_ {
	slim_int fTimeout;
	slim_int fMaximumAge;
	slim_bool fEnableHighAccuracy;
};
typedef struct TBondiGeolocationPositionOptions_ TBondiGeolocationPositionOptions;

/**
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 * @retval  SLIM_E_NOMEM     Memory Insufficient
 *
 */
SLIM_API slim_int slimBondiGeolocationObjectNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque *out_object);

/**
 *
 */
SLIM_API void slimBondiGeolocationObjectDeletePeer(slim_opaque in_user_data, slim_opaque in_object);

/**
 * Receiving asynchronous single shot position information.
 *
 * Requests the Geolocation API to receive the user's current position with respect to
 * the given (if any) options.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_object
 * @param[in] in_options All options that specify the requirements for the location request.
 *                       This is on stack memory. Please copy this struct to othere area when using in other function
 * @param[in] in_async_info A parameter for "getCurrentPosition" method. Please call nitify API with this parameter.
 *                         This will be freed after callback or closed widget content.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiGeolocationObjectGetCurrentPositionPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
				TBondiGeolocationPositionOptions *in_options, slim_opaque in_async_info);

/**
 * Obtaining periodic position updates.
 *
 * Requests the Geolocation API to receive the user's current position and
 * to continuously update the position until this watch request is deleted
 * by using clearWatch. Optional options can be set.
 *
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_object
 * @param[in] in_options All options that specify the requirements for the location request.
 *                       This is on stack memory. Please copy this struct to othere area when using in other function
 * @param[in] in_async_info A parameter for "getCurrentPosition" method. Please call nitify API with this parameter.
 *                         This will be freed after callback or closed widget content.
 * @param[out] out_watch_id The identifier for the created subscription.
 *                          You can delete the subscription with the help of this identifier.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiGeolocationObjectWatchPositionPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
				TBondiGeolocationPositionOptions *in_options, slim_opaque in_async_info, slim_int *out_watch_id);

/**
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiGeolocationObjectClearWatchPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_int in_watch_id);

#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */




#ifdef SLIM_CONFIG_USE_BONDI_APPLAUNCHER

struct TBondiAppLauncherInstalledApplications_ {
	slim_char	**fInstalledAppList;
	slim_int	fInstalledApps;
};
typedef struct TBondiAppLauncherInstalledApplications_ TBondiAppLauncherInstalledApplications;

enum {
	SLIM_BONDI_APPLAUNCHERERROR_NOTFOUND = 0,
	SLIM_BONDI_APPLAUNCHERERROR_INVALID_ARGUMENT_ERROR = 2,
	SLIM_BONDI_APPLAUNCHERERRORS
};

/**
 *
 **/
SLIM_API slim_int slimBondiAppLauncherObjectNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque *out_object);

/**
 *
 */
SLIM_API void slimBondiAppLauncherObjectDeletePeer(slim_opaque in_user_data, slim_opaque in_object);

/**
 *
 */
SLIM_API slim_int
slimBondiAppLauncherObjectLaunchApplicationPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_char *in_app_uri, slim_char **in_app_params, slim_int in_app_params_len, slim_opaque in_async_info);

/**
 *
 */
SLIM_API slim_int
slimBondiAppLauncherObjectGetInstalledApplicationsPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_async_info);

/**
 *
 */
SLIM_API slim_int
slimBondiAppLauncherObjectGetDefaultApplicationPeer(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_char *in_mime_type, slim_char *out_path, slim_int *out_len);


#endif /* SLIM_CONFIG_USE_BONDI_APPLAUNCHER */


#ifdef SLIM_CONFIG_USE_BONDI_UI

/* ui manager */

#define SLIM_BONDI_UI_LEFTSOFTKEY 0
#define SLIM_BONDI_UI_RIGHTSOFTKEY 1

#define SLIM_BONDI_UI_NAVIGATIONCURSOR 0
#define SLIM_BONDI_UI_NAVIGATIONTABBED 1

#define SLIM_BONDI_UI_INFINITE_DURATION 0

#define SLIM_BONDI_UI_ORIENTATION_0 0
#define SLIM_BONDI_UI_ORIENTATION_90 90
#define SLIM_BONDI_UI_ORIENTATION_180 180
#define SLIM_BONDI_UI_ORIENTATION_270 270

SLIM_API slim_int TBrowser_WidgetNotifyActivate(TBrowser *self, TBrowserWindow *in_window, slim_bool in_activate);
SLIM_API slim_int TBrowser_WidgetNotifyKeyPress(TBrowser *self, TBrowserWindow *in_window, slim_int in_keycode);

SLIM_API slim_int slimBondiUiManagerNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						TBrowserWindow *in_window, slim_opaque *out_ui_manager);
SLIM_API void slimBondiUiManagerDeletePeer(slim_opaque in_user_data, slim_opaque in_ui_manager);
SLIM_API slim_int slimBondiUiManagerBeepPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager,slim_int in_duration, slim_int in_frequency);
SLIM_API slim_int slimBondiUiManagerStartVibratePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager,slim_int in_duration, slim_int in_intensity);
SLIM_API slim_int slimBondiUiManagerStopVibratePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager);
SLIM_API slim_int slimBondiUiManagerLightOnPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_int in_duration, slim_int in_intensity, slim_bool in_fadeIn);
SLIM_API slim_int slimBondiUiManagerLightOffPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool in_fadeOut);
SLIM_API slim_int slimBondiUiManagerGetIsActivePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool *out_active);
SLIM_API slim_int slimBondiUiManagerSetIsActivePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool in_active);
SLIM_API slim_int slimBondiUiManagerGetNavigationModePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_int *out_mode);
SLIM_API slim_int slimBondiUiManagerSetNavigationModePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_int in_mode);
SLIM_API slim_int slimBondiUiManagerIsRotationSupportedPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool *out_supported);
SLIM_API slim_int slimBondiUiManagerGetDisplayOrientationPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_int *out_orientation);
SLIM_API slim_int slimBondiUiManagerSetDisplayOrientationPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_int in_orientation);
SLIM_API slim_int slimBondiUiManagerGetSoftKeysVisiblePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool *out_visible);
SLIM_API slim_int slimBondiUiManagerSetSoftKeysVisiblePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool in_visible);
SLIM_API slim_int slimBondiUiManagerGetStatusBarVisiblePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool *out_visible);
SLIM_API slim_int slimBondiUiManagerSetStatusBarVisiblePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_ui_manager, slim_bool in_visible);

/* menu object */

enum {
	SLIM_BONDI_MENU_TYPE_LEFT = 0,
	SLIM_BONDI_MENU_TYPE_RIGHT,
	SLIM_BONDI_MENU_TYPE_NORMAL,
	SLIM_BONDI_MENU_TYPES
};

struct TBondiMenuItem_ {
	slim_int fType;
	slim_int fId;
	slim_char *fText;
	slim_opaque fMenuObj;
};
typedef struct TBondiMenuItem_ TBondiMenuItem;

/* method */
SLIM_API slim_int TBrowser_WidgetMenuItemNotifySelect(TBrowser *self, TBrowserWindow *in_window, slim_opaque in_menu_obj);

SLIM_API slim_int slimBondiMenuItemNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, TBondiMenuItem *in_menu, slim_opaque *out_object);
SLIM_API void slimBondiMenuItemDeletePeer(slim_opaque in_user_data, slim_opaque in_object);
SLIM_API slim_int slimBondiMenuItemAddMenuItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_parent_menu, slim_opaque in_menu);
SLIM_API void slimBondiMenuItemRemoveMenuItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_menu, slim_opaque in_child_menu);
SLIM_API void slimBondiMenuItemRemoveAllMenuItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_menu);

/* attribute */
SLIM_API slim_int slimBondiMenuItemSetTextPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_menu, slim_char *in_text, slim_int in_len);

#endif /* SLIM_CONFIG_USE_BONDI_UI */

#ifdef SLIM_CONFIG_USE_BONDI_CONTACT

#define SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_STREET 0x00000001
#define SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_NUMBER 0x00000002
#define SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_POSTALCODE 0x00000004
#define SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_CITY 0x00000008
#define SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_COUNTRY 0x00000010

#define SLIM_BONDI_CONTACT_MEMBER_FLAG_ID 0x00000001
#define SLIM_BONDI_CONTACT_MEMBER_FLAG_NAME 0x00000002
#define SLIM_BONDI_CONTACT_MEMBER_FLAG_NICKNAME 0x00000004
#define SLIM_BONDI_CONTACT_MEMBER_FLAG_PHOTO 0x00000008
#define SLIM_BONDI_CONTACT_MEMBER_FLAG_TELEPHONE 0x00000010
#define SLIM_BONDI_CONTACT_MEMBER_FLAG_EMAIL 0x00000020
#define SLIM_BONDI_CONTACT_MEMBER_FLAG_ADDRESS 0x00000040

struct TBondiContactAddressInfo_ {
	slim_int fFlag; /* must be the first field */
	TJSCustomString fStreet;
	TJSCustomString fNumber;
	TJSCustomString fPostalCode;
	TJSCustomString fCity;
	TJSCustomString fCountry;
};
typedef struct TBondiContactAddressInfo_ TBondiContactAddressInfo;

struct TBondiContactInfo_ {
	slim_int fFlag; /* must be the first field */
	slim_opaque fAddressBookIdentifier;
	slim_opaque fAddressObj;
	slim_int fProperties;
	TJSCustomMapItemInfo *fPropertyList;
	slim_int fId;
	TJSCustomString fName;
	TJSCustomString fNickName;
	TJSCustomString fPhoto;
	TJSCustomString fTelephone;
	TJSCustomString fEmail;
	TBondiContactAddressInfo fAddress;
};
typedef struct TBondiContactInfo_ TBondiContactInfo;

SLIM_API void TBondiContactInfo_Initialize(TBondiContactInfo *self);
SLIM_API void TBondiContactInfo_Finalize(TBondiContactInfo *self);

/* Contact */
/**
 * Create native contact object.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[in] inout_info           Contact information. inout_info->fId must be updated by peer when it is succeeded.
 * @param[out] out_contact         Native contact object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiContactNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, TBondiContactInfo *inout_info, slim_opaque *out_contact);
/**
 * Delete native contact object.
 *
 * @param[in] in_user_data
 * @param[in] in_contact            Native contact object.
 *
 * @retval  None.
 *
 */
SLIM_API void slimBondiContactDeletePeer(slim_opaque in_user_data, slim_opaque in_contact);

/* AddressBook */
/**
 * Create native addressbook object.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[in] in_identifier        Addressbook identifier.
 *                                 It gets from slimBondiContactManagerGetAddressBooksPeer().
 * @param[out] out_contact         Native addressbook object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque in_identifier, slim_opaque *out_addressbook);

/**
 * Delete native addressbook object.
 *
 * @param[in] in_user_data
 * @param[in] in_contact            Native addressbook object.
 *
 * @retval  None.
 *
 */
SLIM_API void slimBondiAddressBookDeletePeer(slim_opaque in_user_data, slim_opaque in_addressbook);

/**
 * Get supported property keies.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_addressbook       Native addressbook object.
 * @param[out] out_keys            Array of TJSCustomString. supported property keies.
 * @param[out] out_num             Supported property key's number.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOMEM     Memory Insufficient. if use the TJSCustomString_SetString.
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookSupportedPropertyPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_addressbook, TJSCustomString *out_keys, slim_int *out_num);

/**
 * Add contact to addressbook.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_addressbook       Native addressbook object.
 * @param[in] in_contact_obj       Native contact object.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookAddContactPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_addressbook, slim_opaque in_contact_obj, slim_opaque in_async_info);

/**
 * Update contact to addressbook.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_addressbook       Native addressbook object.
 * @param[in] in_contact_obj       Native contact object.
 * @param[in] in_info              Contact information.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookUpdateContactPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_addressbook, slim_opaque in_contact_obj, TBondiContactInfo *in_info, slim_opaque in_async_info);

/**
 * Delete contact from addressbook.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_addressbook       Native addressbook object.
 * @param[in] in_contact_obj       Native contact object.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookDeleteContactPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_addressbook, slim_opaque in_contact_obj, slim_opaque in_async_info);

/**
 * Delete all contact of addressbook.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_addressbook       Native addressbook object.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookDeleteAllContactsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_addressbook, slim_opaque in_async_info);

/**
 * Find contact from addressbook.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_addressbook       Native addressbook object.
 * @param[in] in_info              Contact information.
 *                                 Finds all contacts when null.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookFindContactsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_addressbook, TBondiContactInfo *in_info, slim_opaque in_async_info);

/**
 * Gets iterator for listing contact in application data.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[out] out_iter            Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookStartEnumerateContactPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque *out_iter);

/**
 * Get next contact from the iterator
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[inout] inout_iter        Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  Get last contact
 * @retval  SLIM_E_NOMEM     Memory Insufficient. if use the TJSCustomString_SetString.
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiAddressBookNextContactPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque *inout_iter, TBondiContactInfo *out_info, slim_opaque *out_contact);

/**
 * Finalize the iterator
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 *
 * @retval  None
 *
 */
SLIM_API void slimBondiAddressBookEndEnumerateContactPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque in_iter);

/* Contact Manager */
/**
 * Create native contact manager.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[out] out_manager         Native contact manager.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiContactManagerNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque *out_manager);

/**
 * Delete native contact manager.
 *
 * @param[in] in_user_data
 * @param[out] out_manager         Native contact manager.
 *
 * @retval  None
 *
 */
SLIM_API void slimBondiContactManagerDeletePeer(slim_opaque in_user_data, slim_opaque in_manager);

/**
 * Get addressbooks.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_manager           Native contact manager.
 * @param[out] out_identifiers     AddressBook identifiers
 * @param[out] out_num             Number of addressbooks
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiContactManagerGetAddressBooksPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_manager, slim_opaque *out_identifiers, slim_int *out_num);

#endif /* SLIM_CONFIG_USE_BONDI_CONTACT */

#ifdef SLIM_CONFIG_USE_BONDI_CALENDAR

#define SLIM_BONDI_EVENT_MEMBER_FLAG_ID 0x00000001
#define SLIM_BONDI_EVENT_MEMBER_FLAG_DESCRIPTION 0x00000002
#define SLIM_BONDI_EVENT_MEMBER_FLAG_SUMMARY 0x00000004
#define SLIM_BONDI_EVENT_MEMBER_FLAG_STARTTIME 0x00000008
#define SLIM_BONDI_EVENT_MEMBER_FLAG_ENDTIME 0x00000010
#define SLIM_BONDI_EVENT_MEMBER_FLAG_LOCATION 0x00000020
#define SLIM_BONDI_EVENT_MEMBER_FLAG_RECURRENCE 0x00000040

struct TBondiEventInfo_ {
	slim_int fFlag; /* must be the first field */
	slim_opaque fCalendarIdentifier;
	slim_int fProperties;
	TJSCustomMapItemInfo *fPropertyList;
	slim_int fId;
	TJSCustomString fDescription;
	TJSCustomString fSummary;
	slim_time fStartTime;
	slim_time fEndTime;
	TJSCustomString fLocation;
	slim_int fRecurrence;
};
typedef struct TBondiEventInfo_ TBondiEventInfo;

SLIM_API void TBondiEventInfo_Initialize(TBondiEventInfo *self);
SLIM_API void TBondiEventInfo_Finalize(TBondiEventInfo *self);

/* Event */
/**
 * Create native event object.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[in] inout_info           Event information. inout_info->fId must be updated by peer when it is succeeded.
 * @param[out] out_event           Native event object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiEventNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, TBondiEventInfo *inout_info, slim_opaque *out_event);
/**
 * Delete native event object.
 *
 * @param[in] in_user_data
 * @param[in] in_event             Native event object.
 *
 * @retval  None.
 *
 */
SLIM_API void slimBondiEventDeletePeer(slim_opaque in_user_data, slim_opaque in_event);

/* Calendar */
/**
 * Create native calendar object.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[in] in_identifier      Identifier of calendar
 *                               It gets from slimBondiCalendarManagerGetCalendarsPeer().
 * @param[out] out_event         Native calendar object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque in_identifier, slim_opaque *out_calendar);

/**
 * Delete native calendar object.
 *
 * @param[in] in_user_data
 * @param[in] in_event             Native calendar object.
 *
 * @retval  None.
 *
 */
SLIM_API void slimBondiCalendarDeletePeer(slim_opaque in_user_data, slim_opaque in_calendar);

/**
 * Get supported property keies.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_calendar          Native calendar object.
 * @param[out] out_keys            Array of TJSCustomString. supported property keies.
 * @param[out] out_num             Supported property key's number.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOMEM     Memory Insufficient. if use the TJSCustomString_SetString.
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarSupportedPropertyPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_calendar, TJSCustomString *out_keys, slim_int *out_num);

/**
 * Add event to calendar.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_calendar          Native calendar object.
 * @param[in] in_event_obj         Native event object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarAddEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_calendar, slim_opaque in_event_obj);

/**
 * Update event to calendar.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_calendar          Native calendar object.
 * @param[in] in_event_obj         Native event object.
 * @param[in] in_info              Event information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarUpdateEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_calendar, slim_opaque in_event_obj, TBondiEventInfo *in_info);

/**
 * Delete event from calendar.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_calendar          Native calendar object.
 * @param[in] in_event_obj         Native event object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarDeleteEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_calendar, slim_opaque in_event_obj);

/**
 * Delete all event of calendar.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_calendar          Native calendar object.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarClearEventsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_calendar, slim_opaque in_async_info);

/**
 * Find event from calendar.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_calendar          Native calendar object.
 * @param[in] in_info              Event information.
 *                                 Finds all events when null.
 * @param[in] in_async_info        ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarFindEventsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_calendar, TBondiEventInfo *in_info, slim_opaque in_async_info);

/**
 * Gets iterator for listing event in application data.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[out] out_iter            Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarStartEnumerateEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque *out_iter);

/**
 * Get next event from the iterator
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[inout] inout_iter        Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  Get last event
 * @retval  SLIM_E_NOMEM     Memory Insufficient. if use the TJSCustomString_SetString.
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarNextEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque *inout_iter, TBondiEventInfo *out_info, slim_opaque *out_event);

/**
 * Finalize the iterator
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 *
 * @retval  None
 *
 */
SLIM_API void slimBondiCalendarEndEnumerateEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque in_iter);

/* Calendar Manager */

enum {
	SLIM_BONDI_CALENDAR_NO_RECURRENCE = 0,
	SLIM_BONDI_CALENDAR_DAILY_RECURRENCE,
	SLIM_BONDI_CALENDAR_WEEKLY_RECURRENCE,
	SLIM_BONDI_CALENDAR_MONTHLY_RECURRENCE,
	SLIM_BONDI_CALENDAR_YEARLY_RECURRENCE,
	SLIM_BONDI_CALENDAR_RECURRENCEs
};

/**
 * Create native calendar manager.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[out] out_manager         Native calendar manager.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarManagerNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque *out_manager);

/**
 * Delete native calendar manager.
 *
 * @param[in] in_user_data
 * @param[out] out_manager         Native calendar manager.
 *
 * @retval  None
 *
 */
SLIM_API void slimBondiCalendarManagerDeletePeer(slim_opaque in_user_data, slim_opaque in_manager);

/**
 * Get calendars.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_manager           Native calendar manager.
 * @param[out] out_identifiers     Calendar identifiers
 * @param[out] out_num             Number of calendar
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiCalendarManagerGetCalendarsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_manager, slim_opaque *out_identifiers, slim_int *out_num);

#endif /* SLIM_CONFIG_USE_BONDI_CALENDAR */

#ifdef SLIM_CONFIG_USE_BONDI_TASK

#define SLIM_BONDI_TASK_MEMBER_FLAG_ID 0x00000001
#define SLIM_BONDI_TASK_MEMBER_FLAG_PRIORITY 0x00000002
#define SLIM_BONDI_TASK_MEMBER_FLAG_NOTE 0x00000004
#define SLIM_BONDI_TASK_MEMBER_FLAG_SUMMARY 0x00000008
#define SLIM_BONDI_TASK_MEMBER_FLAG_DUE 0x00000010
#define SLIM_BONDI_TASK_MEMBER_FLAG_STATUS 0x00000020

struct TBondiTaskInfo_ {
	slim_int fFlag; /* must be the first field */
	slim_opaque fTaskListIdentifier;
	slim_int fProperties;
	TJSCustomMapItemInfo *fPropertyList;
	slim_int fId;
	slim_int fStatus;
	slim_int fPriority;
	TJSCustomString fNote;
	TJSCustomString fSummary;
	slim_time fDue;
};
typedef struct TBondiTaskInfo_ TBondiTaskInfo;

SLIM_API void TBondiTaskInfo_Initialize(TBondiTaskInfo *self);
SLIM_API void TBondiTaskInfo_Finalize(TBondiTaskInfo *self);

/* Task */
/**
 * Create native task object.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[in] inout_info           Task information. inout_info->fId must be updated by peer when it is succeeded.
 * @param[out] out_task           Native task object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, TBondiTaskInfo *inout_info, slim_opaque *out_task);
/**
 * Delete native task object.
 *
 * @param[in] in_user_data
 * @param[in] in_task             Native task object.
 *
 * @retval  None.
 *
 */
SLIM_API void slimBondiTaskDeletePeer(slim_opaque in_user_data, slim_opaque in_task);

/* TaskList */
/**
 * Create native task list object.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[in] in_identifier      Identifier of task list
 *                               It gets from slimBondiTaskManagerGetTaskListsPeer().
 * @param[out] out_task         Native task list object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque in_identifier, slim_opaque *out_task_list);

/**
 * Delete native task list object.
 *
 * @param[in] in_user_data
 * @param[in] in_task             Native task list object.
 *
 * @retval  None.
 *
 */
SLIM_API void slimBondiTaskListDeletePeer(slim_opaque in_user_data, slim_opaque in_task_list);

/**
 * Get supported property keies.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_task_list          Native task list object.
 * @param[out] out_keys            Array of TJSCustomString. supported property keies.
 * @param[out] out_num             Supported property key's number.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOMEM     Memory Insufficient. if use the TJSCustomString_SetString.
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListSupportedPropertyPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_task_list, TJSCustomString *out_keys, slim_int *out_num);

/**
 * Add task to task list.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_task_list          Native task list object.
 * @param[in] in_task_obj         Native task object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListAddTaskPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_task_list, slim_opaque in_task_obj);

/**
 * Update task to task list.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_task_list          Native task list object.
 * @param[in] in_task_obj           Native task object.
 * @param[in] in_info               Task information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListUpdateTaskPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_task_list, slim_opaque in_task_obj, TBondiTaskInfo *in_info);

/**
 * Delete task from task list.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_task_list          Native task list object.
 * @param[in] in_task_obj           Native task object.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListDeleteTaskPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_task_list, slim_opaque in_task_obj);

/**
 * Delete all task of task list.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_task_list          Native task list object.
 * @param[in] in_async_info         ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListClearTasksPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_task_list, slim_opaque in_async_info);

/**
 * Find task from task list.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_task_list          Native task list object.
 * @param[in] in_info               Task information.
 *                                  Finds all tasks when null.
 * @param[in] in_async_info         ASYNC information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListFindTasksPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_task_list, TBondiTaskInfo *in_info, slim_opaque in_async_info);

/**
 * Gets iterator for listing task in application data.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[out] out_iter            Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListStartEnumerateTaskPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque *out_iter);

/**
 * Get next task from the iterator
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 * @param[inout] inout_iter        Iterator information.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  Get last task
 * @retval  SLIM_E_NOMEM     Memory Insufficient. if use the TJSCustomString_SetString.
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskListNextTaskPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque *inout_iter, TBondiTaskInfo *out_info, slim_opaque *out_task);

/**
 * Finalize the iterator
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_result_data          Application data. It is the fourth argument of TBrowserLib_JSCustomNotifyAsync().
 *
 * @retval  None
 *
 */
SLIM_API void slimBondiTaskListEndEnumerateTaskPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_result_data, slim_opaque in_iter);

/* Task Manager */

enum {
	SLIM_BONDI_TASK_HIGH_PRIORITY = 0,
	SLIM_BONDI_TASK_MEDIUM_PRIORITY,
	SLIM_BONDI_TASK_LOW_PRIORITY
};

enum {
	SLIM_BONDI_TASK_STATUS_DONE,
	SLIM_BONDI_TASK_STATUS_PENDING,
	SLIM_BONDI_TASK_STATUS_ONGOING
};

/**
 * Create native task manager.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_window
 * @param[out] out_manager         Native task list manager.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskManagerNewPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				TBrowserWindow *in_window, slim_opaque *out_manager);

/**
 * Delete native task manager.
 *
 * @param[in] in_user_data
 * @param[out] out_manager         Native task list manager.
 *
 * @retval  None
 *
 */
SLIM_API void slimBondiTaskManagerDeletePeer(slim_opaque in_user_data, slim_opaque in_manager);

/**
 * Get task lists.
 *
 * @param[in] in_user_data
 * @param[in] in_instance_id
 * @param[in] in_manager           Native task manager.
 * @param[out] out_identifiers     Task lists identifier
 * @param[out] out_num             Number of task list
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimBondiTaskManagerGetTaskListsPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_manager, slim_opaque *out_identifiers, slim_int *out_num);

#endif /* SLIM_CONFIG_USE_BONDI_TASK */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

#endif /* SLIM_CONFIG_USE_BONDI */

#endif /* SLIM_BONDI_H */
