#ifndef _OIPFPEER_APPLICATION_MANAGER_H_
#define _OIPFPEER_APPLICATION_MANAGER_H_

#include <slim/slim.h>
#include <slim/hbbtv/oipf_application_manager.h>
#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/hbbtv/oipfpeer_oipfinstance.h>

#ifdef __cplusplus
extern "C"
{
#endif


/*!
	\addtogroup OIPFApplicationManagerPeer
	@{
*/


/*! 
	This API is being used to notify the platform of certain events
	by ApplicationManager class.
	Those occasions correspond partially to the [OIPF] section 7.2.2.2 methods
	<ul>
		<li>createApplication()</li>
		<li>destroyApplication()</li>
		<li>show()</li>
		<li>hide()</li>
	</ul>
	and furthermore to situations where 
	<ul>
		<li>no visible application is present</li>
		<li>no application is currently present at all</li>
	</ul>

	If the browser sends a notification the platform decides what to do with it. 

	It is possible to send certain notifications without filling parameter in_target. Those
	are \ref OIPF_APPMGR_NOTIFY_NO_VISIBLE_APP and \ref OIPF_APPMGR_NOTIFY_NO_APP

	\param in_ctx the global user-specified context object
	\param in_notificationType type of notification that is being sent to platform, one of \ref OIPFAppMgrNotificationEnum
	\param in_target pointer to the object that the notification is related to. May be slim_nil if not needed.

	\see OIPFAppMgrNotificationEnum valid values of in_notificationType
*/
void
OIPFAppMgr_notifyApplicationPeer(TOIPFContext in_ctx, OIPFAppMgrNotificationEnum in_notificationType, uTOIPFPeerNotificationTarget* in_target);

/*! This function checks whether the broadband connection is operational

\param in_ctx the global user-specified context object

\return slim_true if the broadband connection is operational, slim_false otherwise
*/
slim_bool
OIPFAppMgr_isBroadbandOperationalPeer(TOIPFContext in_ctx);

/*! This function retrieves the keyset mask available on the platform.
It is called only once at startup of the browser.
Corresponds to 10.2.2 of [HbbTV] and 7.2.5 of [OIPF].

\param in_ctx the global user-specified context object

\return the key set mask based on the [OIPF] section 7.2.5.1
*/
slim_word
OIPFAppMgr_getPlatformAvailableKeySetPeer(TOIPFContext in_ctx);

/*! This function sets the key set for all the browser applications, 
i.e. the OR'ed mask of all HbbTV applications running in the browser.
It is called upon any change in the keyset by the applications.
Corresponds to 10.2.2 of [HbbTV] and 7.2.5 of [OIPF].

\param in_ctx the global user-specified context object
\param in_keyset the key set mask based on the [OIPF] section 7.2.5.1

*/
void
OIPFAppMgr_setKeySetPeer(TOIPFContext in_ctx, slim_word in_keyset);

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
void OIPFAppMgr_StopAppPeer(slim_opaque in_panel, slim_opaque in_ctx);
#endif
/*!
@}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*_OIPFPEER_APPLICATION_MANAGER_H_*/
