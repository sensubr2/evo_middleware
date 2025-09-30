#ifndef _OIPFPEER_OIPFINSTANCE_H_
#define _OIPFPEER_OIPFINSTANCE_H_

#ifdef SLIM_CONFIG_USE_HBBTV

#ifdef __cplusplus
extern "C"
{
#endif

#include <slim/hbbtv/oipfpeer_types.h>

/*!
\addtogroup oipfInstance
@{
*/

typedef enum {
	OipfInstanceVideoBroadcast,
	OipfInstanceApplicationManager,
	OipfInstanceDownloadManager,
	OipfInstanceApplication,
	OipfInstanceConfiguration,
	OipfInstanceDownloadTrigger,
	OipfInstanceParentalControlManager,
	OipfInstanceCapabilities,
	OipfInstanceAVControl,
	OipfInstanceDRMAgent,
	/* ... */
	OipfInstanceLast
} OipfInstanceType;

/*!
Struct to reference instances of oipf objects.

Used for initialization of oipf objects and referencing them for injecting events. The HbbTV browser
notifies the application side through Oipf_CreateOipfInstancePeer and Oipf_DiscardOipfInstancePeer when
a new instance is created and an obsolete one can be discarded.
*/
typedef struct TOIPFInstanceID_ {
	OipfInstanceType fType; /*!< one of \see OipfInstanceType */
	slim_opaque fBrowserObject; /*!< internal corresponding browser object */
	slim_opaque fUserData; /*!< can be overriden by the application side if additional information 
						   needs to be associated with this object */
} TOIPFInstanceID;

/*!
Called when a new top level oipf object (video/broadcast, AV Control, OIPFConfiguration, etc. ) 
is instantiated through either an OBJECT tag in the HTML or programmatically 
through JS. This function serves to notify the application when an oipf object is instatiated on the HbbTV browser side.
For certain objects the application has a chance to do specific initialization work, 
for example for bringing up a new video broadcast object. 
Also, this notification is used for referencing newly created oipf object if the application side needs to inject
events to them later on. The member fUserData is provided for the application side to store application side 
data to reference this object.

\param in_ctx global user-specified HbbTV context information
\param inout_oipfInstanceId OipfInstanceId whose fUserData can be overridden by the application

\return SLIM_E_OK, or a slim error code if an error occured during initialization.
*/
slim_int Oipf_CreateOipfInstancePeer(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId);

/*!
Called when a reference to a top level OIPF object that was used by the HbbTV browser is discarded, for example when 
the HbbTv application is closed or when the video/broadcast object is removed from the page by JavaScript DOM operations.

\param in_ctx global user-specified HbbTV context information
\param in_instance id of the oipf object to be discarded
*/
void Oipf_DiscardOipfInstancePeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance);

/*! Notifies the platform to free resources associated with a particular OIPF/HbbTV JavaScript object.

The Netfront HbbTV extensions make use of unique IDs to refer to objects that are returned or generated
from the top level OIPF objects, as defined by the OIPF specification. For top level objects, such as video/broadcast, AV Control,
DRM Agent, configuration object, etc. the above two methods are used: \ref Oipf_CreateOipfInstancePeer, \ref Oipf_DiscardOipfInstancePeer.
These objects return sub objects that we enumerate and access the properties of by referring to their IDs: For example, a Channel object
has a ccid, a Download object has a download ID, an AV Component object has an AV Component ID. 

The platform has to allocate resources when returning properties for such objects. This function is meant to inform the platform
that the reference count of the associated JavaScript object has decreased to zero is no longer used in the JavaScript interpreter's context.
Associated resources can be released.

This function makes use of the property of the IDs to be uniquely identifying objects. We pass the TOIPFInstanceID which denotes
the origin of the object, e.g. a Channel object originates from a video/broadcast object, an AV Component object can originate from
video/broadcast or AV control object. 

If there are no associated resources on the platform with one particular object's ID, the platform may simply ignore this call.

\param in_ctx global user-specified HbbTV context information
\param in_instance the instance id that denotes the origin of the object that can be discarded
\param in_objID the ID of the object that can be released, for example a Channel ID, an AV component ID, a Download ID or similar
*/
void Oipf_DiscardOipfObjectByIDPeer(TOIPFContext in_ctx, TOIPFInstanceID* in_instance, slim_char *in_objID);

/*!
@}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*SLIM_CONFIG_USE_HBBTV*/
#endif /* _OIPFPEER_OIPFINSTANCE_H_ */

