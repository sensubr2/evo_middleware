/*
	geolocation.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_GEOLOCATION_H
#define SLIM_GEOLOCATION_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_GEOLOCATION

#define SLIM_GEOLOCATION_TIMEOUT_INFINITY -1
#define SLIM_GEOLOCATION_MAXIMUMAGE_INFINITY -1

#define SLIM_GEOLOCATION_SUPPORTED_FLAG_DEFAULT				0x0000
#define SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDE			0x0001
#define SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDEACCURACY	0x0002
#define SLIM_GEOLOCATION_SUPPORTED_FLAG_HEADING				0x0004
#define SLIM_GEOLOCATION_SUPPORTED_FLAG_SPEED				0x0008

enum {
	SLIM_GEOLOCATION_NOTIFY_TYPE_SUCCESS = 0,
	SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR,
	SLIM_GEOLOCATION_NOTIFY_TYPES
};

enum {
	SLIM_GEOLOCATIONERROR_UNKNOWN = 0,
	SLIM_GEOLOCATIONERROR_PERMISSION_DENIED = 1,
	SLIM_GEOLOCATIONERROR_POSITION_UNAVAILABLE = 2,
	SLIM_GEOLOCATIONERROR_TIMEOUT = 3,
	SLIM_GEOLOCATIONERRORS
};

struct TGeolocationCoordinates_ {
	slim_int fFlag;
	slim_double fLatitude;
	slim_double fLongitude;
	slim_double fAltitude;
	slim_double fAccuracy;
	slim_double fAltitudeAccuracy;
	slim_double fHeading;
	slim_double fSpeed;
};
typedef struct TGeolocationCoordinates_ TGeolocationCoordinates;

struct TGeolocationPosition_ {
	slim_word fTimestamp;
	TGeolocationCoordinates fCoords;
};
typedef struct TGeolocationPosition_ TGeolocationPosition;

struct TGeolocationPositionOptions_ {
	slim_int fTimeout;
	slim_int fMaximumAge;
	slim_bool fEnableHighAccuracy;
};
typedef struct TGeolocationPositionOptions_ TGeolocationPositionOptions;

typedef struct iTGeolocationAsyncInfo_ **TGeolocationAsyncInfo;

/**
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimGeolocationObjectNewPeer(TBrowserPane *in_pane, slim_opaque *out_object);

/**
 *
 */
SLIM_API void slimGeolocationObjectDeletePeer(TBrowserPane *in_pane, slim_opaque in_object);

/**
 * Receiving asynchronous single shot position information.
 *
 * Requests the Geolocation API to receive the user's current position with respect to
 * the given (if any) options.
 *
 * @param[in] in_pane
 * @param[in] in_object This parameter is same as out_object assigned by slimGeolocationObjectNewPeer.
 * @param[in] in_options All options that specify the requirements for the location request.
 *                       This is on stack memory. Please copy this struct to another area for using in other function.
 * @param[in] in_async_info A parameter for "getCurrentPosition" method. Please call notify API with this parameter.
 *                         This will be freed while calling callback or closing content.
 * @param[in] in_url A parameter of URL to be needed for user's permission.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimGeolocationObjectGetCurrentPositionPeer(TBrowserPane *in_pane, slim_opaque in_object,
				TGeolocationPositionOptions *in_options, TGeolocationAsyncInfo in_async_info, TURLString in_url);

/**
 * Obtaining periodic position updates.
 *
 * Requests the Geolocation API to receive the user's current position and
 * to continuously update the position until this watch request is deleted
 * by clearWatch. Optional options can be set.
 *
 *
 * @param[in] in_pane
 * @param[in] in_object This parameter is same as out_object assigned by slimGeolocationObjectNewPeer.
 * @param[in] in_options All options that specify the requirements for the location request.
 *                       This is on stack memory. Please copy this struct to another area for using in other function.
 * @param[in] in_async_info A parameter for "watchPosition" method. Please call notify API with this parameter.
 *                         This will be freed while calling callback or closing content.
 * @param[in] in_watch_id The identifier for the created subscription.
 *                          You can delete the subscription by calling "clearWatch" method with this identifier.
 * @param[in] in_url A parameter of URL to be needed for user's permission.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimGeolocationObjectWatchPositionPeer(TBrowserPane *in_pane, slim_opaque in_object,
				TGeolocationPositionOptions *in_options, TGeolocationAsyncInfo in_async_info, slim_int in_watch_id,
				TURLString in_url);

/**
 * Canceling periodic position updates.
 *
 * Requests the Geolocation API to stop the continuously update of the user position 
 * requested by watchPosition.
 *
 *
 * @param[in] in_pane
 * @param[in] in_object This parameter is same as out_object assigned by slimGeolocationObjectNewPeer.
 * @param[in] in_async_info A parameter for "clearWatch" method. This parameter is same value as the parameter of "watchPosition".
 * @param[in] in_watch_id The identifier created by "watchPosition" method.
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimGeolocationObjectClearWatchPeer(TBrowserPane *in_pane, slim_opaque in_object,
													  TGeolocationAsyncInfo in_async_info, slim_int in_watch_id);


#endif /* SLIM_CONFIG_USE_GEOLOCATION */

SLIM_END_C_LINKAGE

#endif /* SLIM_GEOLOCATION_H */
