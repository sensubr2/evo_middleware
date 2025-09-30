#ifndef _OIPF_APPLICATION_MANAGER_H_
#define _OIPF_APPLICATION_MANAGER_H_

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/slim.h>

#if defined SLIM_CONFIG_USE_HBBTV

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup OIPFApplicationManager
@{
*/

typedef enum DVBApplicationControlCode_
{
	DVBAPPLICATION_CONTROLCODE_AUTOSTART = 0x01, /* AUTOSTART */
	DVBAPPLICATION_CONTROLCODE_PRESENT = 0x02, /* PRESENT */
	DVBAPPLICATION_CONTROLCODE_KILL = 0x04, /* KILL */
	DVBAPPLICATION_CONTROLCODE_DISABLED = 0x07 /* DISABLED */
} DVBApplicationControlCode;

typedef enum DVBApplicationProtocol_
{
	DVBAPPLICATION_PROTOCOL_DSMCC,
	DVBAPPLICATION_PROTOCOL_HTTP
} DVBApplicationProtocol;

/*!
Indicates whether the application may be visible to the end user.
*/
typedef enum DVBApplicationVisibilityEnum_ {
	/*!
		Application shall not be visible either to other apps nor to the user
		with the exception of error handling and logging.
	 */
	DVB_NOT_VISIBLE_ALL = 0,
	/*!
		Application shall not be visible to the user,
		but visible to other apps.
	 */
	DVB_NOT_VISIBLE_USERS = 1,
	/*!
		Application can be visible either to other apps or to the user.
	 */
	DVB_VISIBLE_ALL = 3
} DVBApplicationVisibilityEnum;

typedef struct TDVBApplicationTransportProtocol_ {
	DVBApplicationProtocol	fProtocolID;
	slim_char*	fBaseURL;
} TDVBApplicationTransportProtocol;

typedef struct TDVBApplicationName_ {
	slim_char	fISO639Code[3];
	slim_char*	fName;
} TDVBApplicationName;

/*! API related to DVB's AI processing, TS 102 809 */
typedef struct TDVBApplicationInformation_ {
	slim_half	fApplicationID; /*!< 5.2.3 */
	slim_word	fOrganisationID; /*!< 5.2.3 */
	DVBApplicationVisibilityEnum	fVisibility; /*!< 5.2.6 */
	slim_byte	fPriority; /*!< 5.2.7 */
	DVBApplicationControlCode	fControlCode; /*!< 5.3.4.6 */
	slim_int fTransportProtocolsCount; /*!< 5.3.6 */
	TDVBApplicationTransportProtocol* fTransportProtocols; /*!< 5.3.6 */
	slim_bool	fIsServiceBound; /*!< 5.3.5.3 */
	slim_char*	fLocation; /*!< 5.3.7 */
	slim_int fBoundariesCount;
	slim_char** fBoundaries; /*!< 5.3.8 */
	slim_int fNamesCount;
	TDVBApplicationName*	fNames; /*!< 5.3.5.6.1 */
	slim_char*	fIconLocator;
	slim_word	fIconFlags;
} TDVBApplicationInformation;

typedef slim_handle TOIPFAppMgr ;

/*! Launch reasons for creating an application */
typedef enum OIPFApplicationType_
{
	OIPFAPPLICATIONTYPE_USER, /*!< application created by a call to OIPFAppMgr_createApp() on behalf of the user */
	OIPFAPPLICATIONTYPE_DVBAIT, /*!< application originating from the broadcast AIT */
	OIPFAPPLICATIONTYPE_WEBAIT, /*!< application created from the download XML AIT */
	OIPFAPPLICATIONTYPE_PLATFORM, /*!< application created by a call to OIPFAppMgr_createApp() on behalf of the platform */
	OIPFAPPLICATIONTYPE_JS_OPEN_WINDOW, /*!< application created by: a call to document.open in JavaScript or anchor tag, e.g. <a target="_blank"></a> */
	OIPFAPPLICATIONTYPE_JS_CREATEAPP /*!< application created by a call to Application.createApplication() in JavaScript */
} OIPFApplicationType;


/*!
\brief <h2>Initialization function.</h2>

This startup function initializes Application Manager, EBL, all internal browser components,
including SLIM, WAVE, network interface and the EBL instance.

\param in_ctx				Callback functions' argument to keep context
\return						Instance of EBL or 0 if unsuccessful.
*/
TOIPFAppMgr
TOIPFAppMgr_Initialize(slim_opaque in_ctx);

/*!
\brief <h2>Finalization procedure.</h2>

The finalization function destroys the browser object and is responsible
for deleting Netfronts components and for clean up all platform-related
dependencies.

\param self Application Manager instance
*/
void
TOIPFAppMgr_Finalize(TOIPFAppMgr self);

/*!
\brief <h2>Application creation.</h2>

Creates new HbbTv application based on the provided parameters.
This function corresponds to the [OIPF] section 7.2.2.2 methods:

\param self Application Manager instance
\param in_uri URI of the application
\param in_child Indicator whether the application should be child or sibling of the caller
\param in_parentId id of the parent application, only used if in_parentpix is slim_pix_nil
\param in_parentpix pix of the parent application
\param in_apptype the cause of launching the application, as defined in \ref OIPFApplicationType
\param out_appid internal identifier of the created application. It must not be freed by the platform.
\param out_bw browser window associated with the created application
\param out_panel EBL panel associated with the created application (cast to hEBLPanel)
\param out_apppix slim_pix of the newly created application

\return	slim_true if successful.
*/
slim_bool
TOIPFAppMgr_CreateApp(TOIPFAppMgr self,
					 slim_char*	in_uri,
					 slim_bool	in_child, TString in_parentId, slim_pix in_parentpix, OIPFApplicationType in_apptype,
					 TString* out_appid, TBrowserWindow** out_bw, slim_opaque* out_panel, slim_pix* out_apppix);
	
/*!
\brief <h2>Application destruction.</h2>

Destroys HbbTv application.
This function corresponds to the [OIPF] section 7.2.2.2 method.
in_appid is used only if in_apppix is slim_pix_nil.

\param self Application Manager instance
\param in_apppix slim_pix of the application to be destroyed
\param in_appid Identifier of the application to be destroyed

\return	SLIM_E_OK if successful, SLIM_E_GENERIC otherwise.
*/
slim_int
TOIPFAppMgr_KillApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid);
	
/*!
\brief <h2>Shows application.</h2>

Shows HbbTv application.
This function corresponds to the [OIPF] section 7.2.2.2 method.
in_appid is used only if in_apppix is slim_pix_nil.

\param self Application Manager instance
\param in_apppix slim_pix of the application to be shown
\param in_appid Identifier of the application to be shown

\return	SLIM_E_OK if successful, SLIM_E_GENERIC otherwise.
*/
slim_int
TOIPFAppMgr_ShowApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid);

	
/*!
\brief <h2>Hides application.</h2>

Hides HbbTv application.
This function corresponds to the [OIPF] section 7.2.2.2 method.
in_appid is used only if in_apppix is slim_pix_nil.

\param self Application Manager instance
\param in_apppix slim_pix of the application to be hidden
\param in_appid Identifier of the application to be hidden

\return	SLIM_E_OK if successful, SLIM_E_GENERIC otherwise.
*/
slim_int
TOIPFAppMgr_HideApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid);


/*!
\brief <h2>Updates AI table received from MPEG stream</h2>

This function notifies Application Manager about updates of the AI table.
The whole table - i.e. including information about all applications - is input to this function.

\param self Application Manager instance
\param in_ai pointer to AI table
\param in_count number of entries in AI table 

\return SLIM_E_OK, if processing was successful, SLIM_E_GENERIC on error (e.g. a memory error)
*/
slim_int
TOIPFAppMgr_OnAITUpdate(TOIPFAppMgr self, TDVBApplicationInformation* in_ai, slim_int in_count);

/*!
\brief <h2>Reacts on service selection and updates AI table received from the new MPEG stream</h2>

  This function notifies Application Manager about the service switch.
  The service bound applications are killed. 
  
	\param self Application Manager instance
*/
void
TOIPFAppMgr_OnServiceSelected(TOIPFAppMgr self);

/*!
\brief <h2>Retrieves the internal identifier of the application for the given browser pane</h2>

This function retrieves the internal application identifier for the provided browser pane.

\param self Application Manager instance
\param in_pane pointer to TBrowserPane

\return	application ID as TString. It must not be freed by the caller.
*/
TString
TOIPFAppMgr_GetApplicationID(TOIPFAppMgr self, TBrowserPane* in_pane);

/*!
\brief <h2>Retrieves the user data of the application manager</h2>

\param self Application Manager instance

\return	user data.
*/
slim_opaque
OIPFAppMgr_getUserData(TOIPFAppMgr self);


/*!
@}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*SLIM_CONFIG_USE_HBBTV*/

#endif /*_OIPF_APPLICATION_MANAGER_H_*/
