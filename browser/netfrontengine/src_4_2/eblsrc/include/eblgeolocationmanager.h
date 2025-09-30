#ifndef EBL_GEOLOCATIONMANAGER_H_
#define EBL_GEOLOCATIONMANAGER_H_

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblsettings.h"

#ifdef EBL_USE_GEOLOCATION_MANAGER

SLIM_BEGIN_C_LINKAGE

/*! 
\addtogroup eblgeolocation
@{
*/

/*!
 *	\brief <h2>Geolocation Preferences</h2>
 *
 *	This structure contains preferences for the Geolocation.
 */
struct sEBLGoelocationPreferences_ 
{	
	slim_bool fGeolocationSupportAltitude;			/*!< bool indicating of supporting altitude */
	slim_bool fGeolocationSupportAltitudeAccuracy;  /*!< bool indicating of supporting accuracy */
	slim_bool fGeolocationSupportHeading;           /*!< bool indicating of supporting heading */
	slim_bool fGeolocationSupportSpeed;	            /*!< bool indicating of supporting speed */
};

typedef struct sEBLGoelocationPreferences_ sEBLGoelocationPreferences;

/*!
 *	\brief <h2>Geolocation Preferences</h2>
 *
 *	This structure contains position for the Geolocation.
 */
struct sEBLGeoPositionInfo_ {
	slim_time fTimestamp;                           /*!< slim_time indicating of time stamp*/
	slim_int fFlag;                                 /*!< slim_int indicating of supporting flag*/ 
	slim_double fLatitude;							/*!< slim_double indicating of latitude */ 
	slim_double fLongitude;							/*!< slim_double indicating of longitude*/ 
	slim_double fAltitude;							/*!< slim_double indicating of altitude*/ 
	slim_double fAccuracy;							/*!< slim_double indicating of accuracy*/ 
	slim_double fAltitudeAccuracy;					/*!< slim_double indicating of altitude accuracy*/ 
	slim_double fHeading;							/*!< slim_double indicating of heading*/ 
	slim_double fSpeed;								/*!< slim_double indicating of speed*/ 
};
typedef struct sEBLGeoPositionInfo_ sEBLGeoPositionInfo;

/*!
 *	\brief <h2>prompt. security dialog</h2>
 *
 *	\param self EBL instance
 *  \param arg  Callback arguments
 *  \param in_panel ebl panel
 *
 */

typedef void (*EBL_onGeolocationCreatePrompt)(hEBL self, void* arg, hEBLPanel in_panel);

/*!
 *	\brief <h2>set. security dialog callback</h2>
 *
 *	\param self EBL instance
 *  \param arg  Callback arguments
 *  \param in_createprompt dialog callback
 *
 */

void EBL_setGeolocationManagerCB(hEBL self, void* arg, 
								 EBL_onGeolocationCreatePrompt in_createprompt);


/*!
 *	\brief <h2>GeolocationManager get the security allowance</h2>
 *
 *	\param self EBL instance
 *	\param in_allow allow to get geolocation info
 *
 */
void EBL_GeolocationManagePendingTask(hEBL self, slim_int in_allow);

/*!
 *	\brief <h2>Get geolocation manager</h2>
 *
 *	\param self EBL instance
 *  \return hEBLGeolocationManager
 */
hEBLGeolocationManager EBL_GetGeolocationManager(hEBL ebl);

/*!
 *	\brief <h2>initialize geolocation manager</h2>
 *
 *  \param hEBLGeolocationManager
 *	\param self EBL instance
 *  \return true if intialize succeed
 */
slim_bool EBLGeolocationManager_initialize(hEBLGeolocationManager* self, hEBL hEbl);

/*!
 *	\brief <h2>finalize geolocation manager</h2>
 *
 *  \param self hEBLGeolocationManager
 *	\return if finalize succeed
 */
slim_bool EBLGeolocationManager_finalize(hEBLGeolocationManager self);

/*!
 *	\brief <h2>notify that browser can not get position</h2>
 *
 *  \param self hEBLGeolocationManager
 */
void EBLGeolocationManager_NotifyPositionUnavailable(hEBLGeolocationManager self);

/*!
 *	\brief <h2>notify the browser about new position</h2>
 *
 *  \param self hEBLGeolocationManager
 *  \param in_position new position
 *  \see sEBLGeoPositionInfo
 */
void EBLGeolocationManager_NotifyPositionChanged(hEBLGeolocationManager self, sEBLGeoPositionInfo* in_position);

/*!
 *	\brief <h2>set new preference to the browser</h2>
 *
 *  \param self hEBLGeolocationManager
 *  \param in_prefs input preferences
 *  \see sEBLGoelocationPreferences
 */
void EBLGeolocationManager_SetGeolocationPreferences(hEBLGeolocationManager self, sEBLGoelocationPreferences* in_prefs);

/*!
@}
*/

SLIM_END_C_LINKAGE
#endif /* EBL_USE_GEOLOCATION_MANAGER */
#endif
