#ifndef _OIPF_APPLICATION_MANAGER_H_
#define _OIPF_APPLICATION_MANAGER_H_

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/slim.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup OIPFApplicationManager
@{
*/

/*! Broadcasters are able to signal to the STB that to do with an application by using control codes. 
	Those codes tell the STB what to do with the application's lifecycle. NetFronts HbbTV implementation
	uses following subset of control codes.
	\see Chapter 5.2.4 of [DVB] for a complete list of control codes.
 */
typedef enum DVBApplicationControlCode_
{
	DVBAPPLICATION_CONTROLCODE_AUTOSTART = 0x01, /*!< The application shall be started when the service is selected, unless the application is already running. */
	DVBAPPLICATION_CONTROLCODE_PRESENT = 0x02, /*!< The application is allowed to run while the service is selected, however it shall not start automatically when the service becomes selected. */
	DVBAPPLICATION_CONTROLCODE_KILL = 0x04, /*!< The application shall be stopped as soon as possible. Attempts to start the application shall fail. */
	DVBAPPLICATION_CONTROLCODE_DISABLED = 0x07 /*!< The application shall not be started and attempts to start it shall fail. */
#ifndef STB_PATCHES_ST20
,
#endif
} DVBApplicationControlCode;

typedef enum DVBApplicationProtocol_
{
	DVBAPPLICATION_PROTOCOL_DSMCC,
	DVBAPPLICATION_PROTOCOL_HTTP
#ifndef STB_PATCHES_ST20
,
#endif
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
#ifndef STB_PATCHES_ST20
,
#endif
} DVBApplicationVisibilityEnum;

/*! Indicates which DVB transport protocol can used for receiving an application.
	\see Chapters 5.3.6f of [DVB] for more details
 */
typedef struct TDVBApplicationTransportProtocol_ {
	DVBApplicationProtocol	fProtocolID; /*!< \ref DVBApplicationProtocol of this item */
	slim_char*	fBaseURL; /*!< base URL for this application on this transport protocol */
} TDVBApplicationTransportProtocol;

typedef struct TDVBApplicationName_ {
	slim_char	fISO639Code[3]; /*!< Contains the ISO 639 2 three character langugage code of the application name*/
	slim_char*	fName; /*!< name of the application */
} TDVBApplicationName;

#ifdef STB_HBBTV_TELETEXT
/*! Defines, which kind of service is provided by an application. \see Table 11 of [DVB]
*/
typedef enum OIPFApplicationUsageType_ {
	OIPFAPPLICATION_USAGE_TYPE_GENERIC = 0,
	OIPFAPPLICATION_USAGE_TYPE_TELETEXT = 0x01 /*!< Digital Text application */
} OIPFApplicationUsageType;
#endif /* STB_HBBTV_TELETEXT */

/*! This structure is used to process applications signalled via DVB. For detailed information 
	please refer to the DVB technical specification.
	\see Chapters 5.2 and 5.3 of [DVB]
 */
typedef struct TDVBApplicationInformation_ {
	slim_half fApplicationID; /*!< Uniquely identifies an application. The application_id is being allocated by the organisation identified by \ref fOrganisationID. \see Chapter 5.2.3 of [DVB] */
	slim_word fOrganisationID; /*!< It's a globally unique value identifying the organization that is responsible for the application. A list of those identifiers can be found at http://www.dvb.org \see Chapter 5.2.3 of [DVB] */
	DVBApplicationVisibilityEnum fVisibility; /*!< Indicates if an application should be offered to an user, values are defined in \ref DVBApplicationVisibilityEnum */
	slim_byte fPriority; /*!< Defines an relative priority between applications signalled. Higher priority (i.e. higher integer value) means that an application will be started in favour of an application with a lower priority. \see Chapter 5.2.7 of [DVB] */
	DVBApplicationControlCode fControlCode; /*!< Broadcasters are able to control the lifecycle of an application by using control codes. For more details and a list of valid codes see \ref DVBApplicationControlCode */
	slim_int fTransportProtocolsCount; /*!< Indicates, how many \ref fTransportProtocols are associated to this application. */
	TDVBApplicationTransportProtocol* fTransportProtocols; /*!< Contains a list of one or many \ref TDVBApplicationTransportProtocol */
	slim_bool fIsServiceBound; /*!< If this is true, this application is only bound to the current service. If a service change ocours the process of killing this application will be started imediatly, regardless of the destination AIT. \see Chapter 5.3.5.3 of [DVB] */
	slim_char* fLocation; /*!< Identifies the application entry point, e.g. "main/index.foo" \see Chapter 5.3.7 of [DVB] */
	slim_int fBoundariesCount; /*!< Indicates how many \ref fBoundaries are set. Can be 0. */
	slim_char** fBoundaries; /*!< An application boundary defines a set of prefixes that describe the data elements that form the application. If more than one boundary is given the applicable set of data elements is the union of all boundaries. \see Chapter 5.3.8 of [DVB] */
	slim_int fNamesCount; /*!< Indicates in how many languages the application name is present, see \ref fNames. */
	TDVBApplicationName* fNames; /*!< Defines information suitable for presentation to the user. Those infomation may be available in different languages, defined in fISO639Code of \ref TDVBApplicationName \see Chapter 5.3.5.6.1 of [DVB] */
	slim_char* fIconLocator; /*! Location of the icon that will be associated with the application. Shall be of type PNG. \see Chapter 5.2.8 of [DVB] */
	slim_word fIconFlags; /*!< This 16-bit field identifies the size and aspect ratio of icons available for this application. \see Chapter 5.2.8 of [DVB] */
#ifdef STB_HBBTV_TELETEXT
	OIPFApplicationUsageType fUsageType; /*!< This field indicates which type of service is provided by that application, e.g. a TELETEXT application. \see Chapter 5.3.5.5 of [DVB] */
#endif /* STB_HBBTV_TELETEXT */
} TDVBApplicationInformation;

typedef slim_handle TOIPFAppMgr;

/*! Launch reasons for creating an application */
typedef enum OIPFApplicationType_
{
	OIPFAPPLICATIONTYPE_USER, /*!< application created by a call to OIPFAppMgr_createApp() on behalf of the user */
	OIPFAPPLICATIONTYPE_DVBAIT, /*!< application originating from the broadcast AIT */
	OIPFAPPLICATIONTYPE_WEBAIT, /*!< application created from the download XML AIT */
	OIPFAPPLICATIONTYPE_PLATFORM, /*!< application created by a call to OIPFAppMgr_createApp() on behalf of the platform */
	OIPFAPPLICATIONTYPE_JS_OPEN_WINDOW, /*!< application created by: a call to document.open in JavaScript or anchor tag, e.g. <a target="_blank"></a> */
	OIPFAPPLICATIONTYPE_JS_CREATEAPP /*!< application created by a call to Application.createApplication() in JavaScript */
#ifndef STB_PATCHES_ST20
,
#endif
} OIPFApplicationType;


/*! 
\brief <h2>Initialization function.</h2>

This startup function initializes Application Manager, EBL, all internal browser components,
including SLIM, WAVE, network interface and the EBL instance.

\param in_ctx				Callback functions' argument to keep context
\param in_browser			Pointer to TBrowser for internal configuration
\return						Instance of TOIPFAppMgr or 0 if unsuccessful.
*/
#ifndef STB_PATCHES_HBBTV_NF353_COMPAT
TOIPFAppMgr
TOIPFAppMgr_Initialize(slim_opaque in_ctx, TBrowser* in_browser);
#else
TOIPFAppMgr
TOIPFAppMgr_Initialize(slim_opaque in_ctx);
#endif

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

#ifdef STB_HBBTV_TELETEXT
/*!
\brief Informs the application manager to start teletext application

  By calling this function platform can instruct application manager to load first application in AIT 
  that is signalled as a teletext application. 
  
  \attention This API is only available if optional teletext feature is available 
  
	\see Chapter 5.3.4 [HbbTV]
	\see Chapter 5.2.10 [DVB]
*/
slim_int
TOIPFAppMgr_StartTeletext(TOIPFAppMgr self);

/*!
\brief Informs the application manager to stop teletext application, AIT will <b>not</b> be reparsed

  This function informs the application manager to stop the currently running teletext application. AIT will not
  be reparsed (until TOIPFAppMgr_OnAITUpdate triggers a reparsing).
  
  Using this function the platform is able to terminate the HbbTV teletext application in order
  to display an analogue version of teletext preventing the browser to start an autostart 
  application, which then would hide the analogue teletext application.
	
  If one likes to kill teletext application and want's AIT to be reparsed, \ref TOIPFAppMgr_KillApp should be used.
	  
  \attention This API is only available if optional teletext feature is available 
  \see Chapter 5.3.4 [HbbTV]
  \see Chapter 5.2.10 [DVB]
*/
slim_int
TOIPFAppMgr_StopTeletext(TOIPFAppMgr self);

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_bool
TOIPFAppMgr_StopApp(TOIPFAppMgr self, slim_pix in_apppix, TString in_appid);
#endif
#endif /* STB_HBBTV_TELETEXT */

/*!
@}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*_OIPF_APPLICATION_MANAGER_H_*/
