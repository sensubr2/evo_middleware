/*
	slim.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_SLIM_H
#define SLIM_SLIM_H

#include <slim/libcore.h>
#include <slim/libinet.h>
#include <slim/libwww.h>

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
		InstanceVideoAudioHTML,
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		OipfInstanceSearchManager,
#endif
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
	OipfInstanceType fType; /*!< one of \ref OipfInstanceType */
	slim_opaque fBrowserObject; /*!< internal corresponding browser object */
	TBrowserWindow*	fBrowserWindow; /*!< browser window containing the instance */
	TBrowserPane* fBrowserPane;
	slim_opaque fUserData; /*!< can be overriden by the application side if additional information 
						   needs to be associated with this object */
#ifdef CR_NDS_PLUGIN_MIMETYPE_ADD
	slim_char *fMIMEStr; /*mimetype string*/
#endif /* CR_NDS_PLUGIN_MIMETYPE_ADD*/
} TOIPFInstanceID;

/*!
	\addtogroup oipfTypes
	@{
*/

/*!
User/Integrator-specified context information

Similar to user data pointers in other callback-oriented APIs. Can be used as a surrogate for global variables.
Also may help to distinguish multiple instances of the HbbTV Browser.
This slim_opaque information is passed in to the HbbTV browser/stack at the initialization stage and used as the 
default first argument to all oipf/hbbtv API.
*/
typedef slim_opaque TOIPFContext;

#endif

