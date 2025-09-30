/*
	ezfront.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file ezfront.h
*	\brief EZFront.h
*/

#ifndef _EZFRONT_H_
#define _EZFRONT_H_

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/brwlib.h>

#include <ebl/config/eblconfig.h>
#include "ezsettings.h"
#include "widget/WidgetMainFrm.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*!
 *	\name API Version
 *
 *	<b>Description:</b>
 *	The definition EBL_API_VERSION reflects the current state of the EBL API
 *	Version. This definition should help to identify the different EBL versions.
 */
/*@{*/

#define EBL_API_VERSION		20070910

/*@}*/

/*!
 *	\name Typedefs
 *	<b>Description:</b>
 *	Type definitions comprise two main abstractions used throughout EZFront
 *	code. <b>hEZFront</b> presents the browser object and is the main component
 *	that is responsible for communicating with the User Interface available on
 *	the platform.
 *	EZFront supports multiple panels, i.e. multiple tab browsing.
 *	<h2>hEZPanel</h2> presents the object for each window handled by EZFront.
 *	There is a set of EZPanel functions that enable various settings as well
 *	as directing the EZPanel to perform certain action.
 *
 *	\see EZBFront_initialize
 *	\see EZBFront_finalize
 *	\see EZBFront_panelCreate
 *	\see EZBFront_panelCreateCustom
 *	\see EZBPanel_delete
 */
/*@{*/
typedef slim_handle EZObject;
typedef EZObject hEZFront;
typedef EZObject hEZPanel;

/*@}*/
typedef union WidgetPanel_
{
	hEZPanel panel;
	CWidgetMainFrame *widgetfrm;	

} WidgetPanel;


/*@}*/

/*!
 *	\name Typedef'ed enumerations.
 *	<b>Description:</b>
 *	These section defines enumerations used by EZFront API.
 */
/*@{*/

typedef enum EZBFrontStates_
{
	EZBFRONT_E_RUNNING = 0,
	EZBFRONT_E_STOPPING,
	EZBFRONT_E_SUSPENDED

} EZBFrontStates;

/*!
 *	\brief <h2>Callback status</h2>
 *
 *	This enumeration is used in the command passing mechanism from NF core 
 *	to EZFront and later to the UI.
 */
typedef enum EZBCallbackStatus_
{
	EZB_E_FRONT_MSG_OK,			/*!<EZFront should reply to command directly
									 without executing default behaviour.*/
	EZB_E_FRONT_MSG_DEFAULT,	/*!<EZFront should execute default behaviour.*/
	EZB_E_FRONT_MSG_WAIT,		/*!<EZFront should not execute default
									behaviour and should not send a reply. The
									command is	finalized by EZFront,therefore
									the application has to store it.*/
	EZB_E_FRONT_MSG_DEFAULT_WAIT/*!<EZFront should execute default behaviour,
									but should not send a reply.
									The command is finalized by EZFront,
									therefore the application has to store
									them. */
} EZBCallbackStatus;

/*!
 *	\brief <h2>Download notification</h2>
 *
 *	 This enumeration is used to inform about the state of the download.
 */
typedef enum EZBDownloadNotification_
{
	EZB_E_DOWNLOAD_NEW,			/*!<New DownloadItem has been started.*/
	EZB_E_DOWNLOAD_PROGRESS,	/*!<Progress of the DownloadItem.*/
	EZB_E_DOWNLOAD_COMPLETED,	/*!<DownloadItem has been completed.*/
	EZB_E_DOWNLOAD_UPDATELIST	/*!<The list should be updated.*/
} EZBDownloadNotification;

/*!
 *	\brief <h2>Wrapping mode</h2>
 *
 *	This enumeration presents the wrapping mode the browser is using
 *	to display a web site.
 *
 *	\see EZBPanel_setWrapMode
 */
typedef enum EZBWrapMode_
{
	EZB_E_WRAP_AS_IS,			/*!<Desktop mode. Rendered as on the PC with
									use of scrollbars.*/
	EZB_E_WRAP_JUSTFIT,			/*!<JustFit mode. 
									-Images scaled down to fit the screen width
									-Tables scaled down to fit the screen width
									 without changing layout*/
	EZB_E_WRAP_SMARTFIT			/*!<SmartFit mode.
									-Images scaled down to fit the screen width
									-Tables split vertically and scaled down to
									 fit the screen width 

	More info at: http://www.access.co.jp/develop/en/tips01.html
	or in smartjustfit.pdf.
*/
} EZBWrapMode;

/*!
 *	\brief <h2>Browsing mode</h2>
 *
 *	This enumeration is used to set the browsing mode. Default modus is set to
 *	EZB_E_BROWSING_FULL. Alternatives are EZB_E_BROWSING_TEXT and
 *	EZB_E_BROWSING_RAPID. To enable a browsing mode, use
 *	"void EZBPanel_setBrowsingMode(hEZPanel self, EZBBrowsingMode in_mode)".
 *	Keep in mind that this setting is a default preference. Therefore only the
 *	current panel will be updated.
 *
 *	\see EZBPanel_setBrowsingMode
 */
typedef enum EZBBrowsingMode_
{
	EZB_E_BROWSING_FULL,		/*!<Full browsing.*/
	EZB_E_BROWSING_TEXT,		/*!<Text-only browsing.*/
	EZB_E_BROWSING_RAPID,		/*!<Rapid browsing: first full text, then images.*/
	EZB_E_BROWSING_SIMPLE		/*!<Simple browsing.*/
} EZBBrowsingMode;

/*!
 *	\brief <h2>Doctype mode</h2>
 *
 *	This enumeration is used to set the doctype  mode. Default modus is set to
 *	EZB_E_DOCTYPEMODE_AUTO. Alternatives are EZB_E_DOCTYPEMODE_QUIRKS,
 *	EZB_E_DOCTYPE_ALMOST_STANDARDS and EZB_E_DCOTYPEMODE_FULL_STANDARDS.
 *	To enable a browsing mode, use
 *	"void EZBPanel_setDoctypeMode(hEZPanel self, EZBDoctypeMode in_mode)".
 *
 *	\see EZBPanel_setDoctypeMode
 */
typedef enum EZBDoctypeMode_
{
	EZB_E_DOCTYPEMODE_AUTO,
	EZB_E_DOCTYPEMODE_QUIRKS,
	EZB_E_DOCTYPEMODE_ALMOST_STANDARDS,
	EZB_E_DOCTYPEMODE_FULL_STANDARDS
} EZBDoctypeMode;

/*!
 *	\brief <h2>Status of file operations</h2>
 *
 *	The elements of this enumeration describe file operations. 
 */
typedef enum EZBReadWrite_
{
	EZB_E_RW_OPEN_READ,			/*!<Archive has to be opened for reading.*/
	EZB_E_RW_OPEN_WRITE,		/*!<Archive has to be opened for writing.*/
	EZB_E_RW_READ,				/*!<Callback wants to read to buffer from
									archive.*/
	EZB_E_RW_WRITE,				/*!<Callback wants to write a buffer to
									archive.*/
	EZB_E_RW_CLOSE				/*!<Archive has to be closed.*/
} EZBReadWrite;

/*!
 *	\brief <h2>Control panel handling</h2>
 *
 *	This enumeration is used to control panel handling.
 */
typedef enum EZBUIPanelNotification_
{
	EZB_E_UI_PANEL_NEW,			/*!<New Panel has been created.*/
	EZB_E_UI_PANEL_DELETE,		/*!<Panel has been deleted.*/
	EZB_E_UI_PANEL_ACTIVATE,	/*!<Panel has been activated.*/
	EZB_E_UI_PANEL_TITLE_URL,	/*!<Information about title and url is ready*/
	EZB_E_UI_PANEL_PERCENTAGE,	/*!<Information about download progress.*/
	EZB_E_UI_PANEL_BUTTONS		/*!<Buttons have to be updated.*/
} EZBUIPanelNotification;

/*!
 *	\brief <h2>Navigation buttons</h2>
 *
 *	This enumeration is used to control the navigation buttons.
 */
typedef enum EZBUINavigationButtons_
{
	EZB_BF_BUTTON_NEXT_ENABLED		= 0x00000001,
	EZB_BF_BUTTON_PREV_ENABLED		= 0x00000002,
	EZB_BF_BUTTON_RELOAD_ENABLED	= 0x00000004,
	EZB_BF_BUTTON_STOP_ENABLED		= 0x00000008
} EZBUINavigationButtons;
 
/*!
 *	\brief <h2>Cookie handling</h2>
 *
 *	This enumeration is used to control cookie handling.
 */
typedef enum EZBAcceptCookies_
{
	EZB_E_ACCEPT_COOKIES_ASK = 0,/*!<EZFront should ask for acceptance.*/
	EZB_E_ACCEPT_COOKIES_ALWAYS,	 /*!<EZFront should never accept cookies.*/
	EZB_E_ACCEPT_COOKIES_NEVER  /*!<EZFront should always accept cookies.*/
} EZBAcceptCookies;

/*!
 *	\brief <h2>Popup blocker</h2>
 *
 *	This enumeration is used to control the popup blocking.
 */
typedef enum EZBBlockPopups_
{
	EZB_E_BLOCK_NO_POPUP = 0,	/*!<EZFront blocks no popup*/
	EZB_E_BLOCK_ALL_POPUPS,		/*!<EZFront blocks all popups*/		
	EZB_E_BLOCK_UNWANTED_POPUPS	/*!<EZFront blocks only unwanted popups,
									e.g. popups created automatically
									without link*/
} EZBBlockPopups;

/*!
 *	\brief <h2>WML Buttons support</h2>
 *
 *	 This enumeration is used to when informing about WML Buttons updates.
 */
typedef enum EZBWMLButtons_
{
	EZB_E_WML_BUTTONS_ADD = 0,	/*!<A new button has to be added.*/
	EZB_E_WML_BUTTONS_DELETEALL	/*!<All buttons have to be deleted
									(the page is unloaded).*/
} EZBWMLButtons;

/*!
 *	\brief <h2>Reload Modes</h2>
 *
 *	This enumeration is used to set the reload mode.
 *	The default mode is set to EZB_E_RELOAD_NORMAL.
 */
typedef enum EZBReloadModes_
{
	EZB_E_RELOAD_NORMAL = 0,
	EZB_E_RELOAD_FORCE,
	EZB_E_RELOAD_WEAK

} EZBReloadModes;

/*!
 *	\brief <h2>Thread Local Storage modes</h2>
 *
 *	This enumeration is used for controlling the TLS callback function.
 */
typedef enum EZBtlsModes_
{
	EZB_E_TLS_INIT = 0,
	EZB_E_TLS_FINALIZE,
	EZB_E_TLS_SET,
	EZB_E_TLS_GET

} EZBtlsModes;

typedef enum EZBTextBoxType_
{
	EZB_E_TEXTBOX_TYPE_AREA = 1,
	EZB_E_TEXTBOX_TYPE_FIELD = 2,
	EZB_E_TEXTBOX_TYPE_PASSWORD = 4,

	EZB_E_TYPES
} EZBTextBoxType;

typedef enum EZBTextBoxUsage_
{
	EZB_E_TEXTBOX_USAGE_NONE = 0,
	EZB_E_TEXTBOX_USAGE_URL = 1,
	EZB_E_TEXTBOX_USAGE_ZEN_KANA,
	EZB_E_TEXTBOX_USAGE_HAN_KANA,
	EZB_E_TEXTBOX_USAGE_ALPHA,
	EZB_E_TEXTBOX_USAGE_NUM,
	EZB_E_TEXTBOX_USAGE_ZEN_KATAKANA,
	EZB_E_TEXTBOX_USAGE_PHONENUMBER,
	EZB_E_TEXTBOX_USAGE_EMAILADDR,
	EZB_E_TEXTBOX_USAGE_NUMERIC,
	EZB_E_TEXTBOX_USAGE_DECIMAL,
	EZB_E_TEXTBOX_USAGES,

	EZB_E_USAGE_EXTENDED_BASE = 0x10000
} EZBTextBoxUsage;

typedef enum EZBTextBoxResult_
{
	EZB_E_TEXTBOX_RESULT_CANCEL = 0,
	EZB_E_TEXTBOX_RESULT_OK,
	EZB_E_TEXTBOX_RESULT_ABORT,
	EZB_E_TEXTBOX_RESULTS
} EZBTextEditorResult;

typedef enum EZBScrollType_
{
	EZB_E_SCROLLTYPE_VERTICAL = 0,
	EZB_E_SCROLLTYPE_HORIZONTAL

} EZBScrollType;

/*@}*/

/*!
 *	\name Structures
 *	<b>Description:</b>
 *	The following structures are used by callback functions.
 *	These event structures are filled by EZFront and have
 *	to be analyzed by the UI application.
 */
/*@{*/

/*!
 *	\brief Callback function EZFront_MallocProc
 *
 *	This callback function is used during initialization to create the heap.
 *	All the memory management happens on the heap.
 *
 *	\param size amount of memory to be allocated. A parameter of
				EZBFront_initialize
 */
typedef void* (*EZBFront_CB_malloc)(slim_int size);

/*!
 *	\brief Callback function EZFront_FreeProc
 *
 *	This callback function corresponds to MallocProc and is called
 *	during finalization to destroy the heap.
 *
 *	\param arg pointer to the memory block to be freed. arg is the value
 *			   returned by EZBFront_CB_malloc.
 */
typedef void (*EZBFront_CB_free)(void* arg);

/*!
 *	\brief Callback function EZFront_FreeProc
 *
 *	This callback function corresponds to MallocProc and is called
 *	during finalization to destroy the heap.
 *
 *	\param arg pointer to the memory block to be freed. arg is the value
 *			   returned by EZBFront_CB_malloc.
 */
typedef void* (*EZBFront_CB_realloc)(void* arg, slim_int size);

/*!
 *	\brief <h2>Environment Settings</h2>
 *
 *	This structure contains preferences for the browser's environment.
 */

typedef struct sEZBEnvironmentPrefs_
{
	slim_char			*iniPath;
	slim_char			*platformSeparator;
	slim_char			*platformLinefeed;

	slim_bool			wirelessProfile;
	EZBFront_CB_malloc	mallocProc;
	EZBFront_CB_free	freeProc;

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

	void				*heap;
	slim_int			heapSize;

#ifdef SLIM_CONFIG_MOD_MEMORY

		slim_int			tankMemoryMaxTotalBytes;
		slim_int			tankMemoryMinSubTankBytes;
		slim_bool			tankMemoryAutoExtend;
		EZBFront_CB_realloc reallocProc;

#endif
#endif
		slim_bool			memmap_optional;
	
} sEZBEnvironmentPrefs;

/*!
 *	\brief <h2>URL and Title</h2>
 *
 *	This structure contains information about URL and title.
 */
typedef struct sEZBTitleURL_
{
	slim_char	*title;
	slim_char	*url;
} sEZBTitleURL;

/*!
 *	\brief <h2>Sending UI events</h2>
 *
 *	This structure is used in UIControl callback function.
 */
typedef struct sEZBUIEvent_
{
	EZBUIPanelNotification	fID;/*!<ID of the requested operation.*/
	slim_int	fPanelIndex;	/*!<ID of the affected panel.*/
	hEZPanel	fPanel;			/*!<Handle of the affected panel.*/
	union
	{
		slim_int fPercentage;	/*!<Information about the load progress.
									Valid only for
									fID = EZB_E_UI_PANEL_PERCENTAGE*/
		slim_int fButtons;		/*!<Information about the buttons to be
									enabled. Valid only for
									fID = EZB_E_UI_PANEL_BUTTONS*/
		sEZBTitleURL fURLTitle;	/*!<Information about title and URL*/
	}u;
} sEZBUIEvent;

/*!
 *	\brief <h2>Sending Downloader event</h2>
 *
 *	 This structure is used in Downloader callback function.
 */
typedef struct sEZBDownloaderEvent_
{
	EZBDownloadNotification	fID;	/*!<ID of the requested operation.*/
	slim_int				fItem;	/*!<ID of the affected download item.*/
	slim_char				*fFilename; /*!<filename download item.*/
	slim_char				*fURL; /*!<Requested URL download item.*/
	slim_int				totallen; /*!<Total length of the download item.*/
	slim_int				currentlen; /*!<Current length of the download item.*/
	slim_int				state; /*!<Current state of the download item.*/

} sEZBDownloaderEvent;

/*!
 *	\brief <h2>Sending WML Buttons event</h2>
 *
 *	 This structure is used when informing about the WML button updates.
 */
typedef struct sEZBWMLButtonEvent_
{
	EZBWMLButtons	fID;		/*!<ID of the requested operation.*/
	slim_int		fArg;		/*!<argument to be passed to
									EZBFront_WML_enterButton.*/
	slim_char*		fLabel;		/*!<text for the button*/
	slim_int		fLen;		/*!<length of the text for the button*/
	slim_int		fType;		/*!<one of WMLDoElementType values
									as specified in wmlpmake.h*/
	slim_bool fOptional;		/*!<indication whether the button is optional*/
} sEZBWMLButtonEvent;

/*!
 *	\brief <h2>Sending input field event</h2>
 *
 *	 This structure is used when a platform input field should be opened.
 */
typedef struct sEZBFepParam_
{
	slim_char	*fTemplate;		/* template string */
	slim_int	fCharset;		/* charset parameter */
	slim_int	fMaxLength;		/* maximum length of strings acceptable */
	slim_char	*fFormat;		/* string format restriction */

	slim_int	fTextBoxCompoType;
	slim_int	fTextBoxCompoUsage;

	slim_int	fEchoChar;
	slim_int	fSelectedRangeStart;
	slim_int	fSelectedRangeEnd;
	slim_int	fSelectedRangeDirection;
	TRect		fTextBoxCompoRect;

	slim_int	fFontID;
	slim_int	fFlag;
	slim_opaque fFormInputCtrl;

} sEZBFepParam;

/*!
 *	\brief <h2>Struct containing data related to a plug in.</h2>
 *
 *	This structure is used when informing about registered plug ins inside
 *	NetFront Core. It contains data related to one special plug in.
 */
typedef struct sEZPlugin_
{
	slim_char	*fName;
	slim_int	fNameLen;
	slim_char	*fMimetype;
	slim_int	fMimetypeLen;
	slim_char	*fDescription;
	slim_int	fDescriptionLen;
	slim_bool	fActive;
	void		*fRegisterFunction;
} sEZPlugin;

/*!
 *	\brief <h2>Struct containing data related to a certificate.</h2>
 *
 *	This structure is used when informing about registered certificates inside
 *	NetFront Core. It contains data related to one special certificate.
 */
typedef struct sEZCertificate_
{
	slim_char*	fName;
	slim_int	fNameLen;
	slim_int	fPurposes;
	slim_char*	fSerialNumber;
	slim_int	fSerialNumberLen;
	slim_char*	fIssuedToName;
	slim_int	fIssuedToNameLen;
	slim_char*	fIssuedToOrganization;
	slim_int	fIssuedToOrganizationLen;
	slim_char*	fIssuedToOrganizationalUnit;
	slim_int	fIssuedToOrganizationalUnitLen;
	slim_char*	fIssuedByName;			
	slim_int	fIssuedByNameLen;
	slim_char*	fIssuedByOrganization;
	slim_int	fIssuedByOrganizationLen;
	slim_char*	fIssuedByOrganizationalUnit;
	slim_int	fIssuedByOrganizationalUnitLen;
	slim_int	fValidFromDay;
	slim_int	fValidFromMsec;
	slim_int	fValidToDay;
	slim_int	fValidToMsec;
	slim_int	fSubjectPublicKeyAlgorithm;
	slim_int	fCertificateSignatureAlgorithm;
	slim_char*	fSHA5Fingerprint;
	slim_int	fSHA5FingerprintLen;
	slim_char*	fMD5Fingerprint;
	slim_int	fMD5FingerprintLen;
	slim_int	fCertType;
	slim_int	fIndex;
	
} sEZCertificate;

/*@}*/

/*!
 *	\name Callbacks
 *	<b>Description:</b>
 *	Callback functions used within EZFront interface.
 */
/*@{*/
/*!
 *	\brief <h2>This is the callback interface to commands received from core.
 *		  </h2>
 *
 *	\param self      ezFront instance
 *	\param arg       argument passed during initialization
 *	\param in_cmd    this structure is provided by the browser core.
 *					 The data included in in_cmd must
 *                   be copied if it is to be kept after return
 *					 from this function.
 *	\param in_reply  This structure may be filled directly
 *					 within the callback function (and then the
 *                   function should return EZFRONT_MSG_OK)
 *					 or the callback should return
 *                   EZFRONT_MSG_WAIT and reply later with EZFront_Reply.
 *					 The data included in in_reply will be
 *                   read by the core, no changes will take place.
 *					 The caller is responsible for deleting the data.	 
 *                   Values returned by the callback function.
 *
 *	\return one of the values specified in description of EZBCallbackStatus.
 */
typedef slim_int (*EZBFront_CB_handleCommand)(hEZFront self, void* arg,
								TBrowserCommand *in_cmd,
								TBrowserReply *in_reply);

/*!
 *	\brief <h2>This callback function is used to load the content saved
 *				in MHT format as panel's content.</h2>
 *
 *	\param arg Argument passed during callback registration.
 *	\param in_op_id Identifier of the requested operation.
 *	\param in_buf Buffer to be read to from archive or written from to archive.
 *	\param inout_buflen Length of the supplied buffer on input,
 *					    length read/written on output.
 *
 *	\return slim_true if the operation was successful
 */
typedef slim_bool (*EZBPanel_CB_rwProc)(void* arg, EZBReadWrite in_op_id,
									    slim_byte* in_buf,
										slim_int* inout_buflen);

/*!
 *	\brief <h2>Callback interface to plugin registration</h2>
 *
 *	\param self pointer to TNSPlugin instance require for registration
 */
typedef slim_bool (*EZBFront_CB_registerPlugin)(TNSPlugin *self);

/*!
 *	\brief <h2>This callback function is used to control the UI from the
				ezfront.</h2>
 *
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_ui_event the specification of the event
 *					   as described under EZBUIEvent
 */
typedef void (*EZBFront_CB_uiControl)(hEZFront self, void* arg,
									  sEZBUIEvent* in_uievent);

/*!
 *	\brief <h2>This callback function is used to notify the UI about download
 *			   events.</h2>
 *
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_downloaderevent the specification of the event
 *							  as described under EZBDownloaderEvent
 */
typedef void (*EZBFront_CB_downloader)(hEZFront self, void* arg,
									  sEZBDownloaderEvent* in_downloaderevent);

/*!
 *	\brief <h2>This callback function is used to notify the UI about
				encountering the registered scheme.</h2>
 *
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_url url that was found 
 */
typedef void (*EZBFront_CB_scheme)(hEZFront self, void* arg,
									  slim_char* in_url);

/*!
 *	\brief <h2>This callback function is used to send cookie items to the
			   UI.</h2>
 *
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_name name of the cookie
 *	\param in_value value of the cookie
 *	\param in_domain domain of the cookie
 *	\param in_path path of the cookie
 *	\param in_expires expire date
 */
 
typedef void (*EZBFront_CB_cookie)(hEZFront self, void* arg,
								   slim_char* in_name,
								   slim_char* in_value, slim_char* in_domain,
								   slim_char* in_path, slim_time* in_expires);

/*!
 *	\brief <h2>This callback function is used to notify the UI about focus
 *			   movement.</h2>

 *	\param arg ezFront instance
 *	\param in_currentpanel current panel in which focus has changed
 *	\param in_previouspanel previous panel
 */									  
typedef void (*EZBFront_CB_focusinfo) (void *arg, hEZPanel in_currentPanel,
									   hEZPanel in_previousPanel);

/*!
 *	\brief <h2>This callback function is used to notify the UI about
 *			   a scrolling event.</h2>
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_scroll_type scrolling type
 *	\param in_view_begin y coordinate of viewable area
 *	\param in_view_length length of viewable area
 *	\param in_content_length length of the whole displayed content
 */									  
typedef void (*EZBFront_CB_scrollinfo) (hEZPanel self,
										void *in_arg,
										slim_int in_scroll_type,
										slim_int in_view_begin,
										slim_int in_view_length,
										slim_int in_content_length);

typedef void (*EZBFront_CB_scrollPositionProc)(hEZFront self, slim_int in_scroll_type,
											   slim_int in_view_begin, slim_int in_view_length,
											   slim_int in_content_length);

/*!
 *	\brief <h2>This callback function is used to notify the UI about
 *			   the states of the Virtual Pointer.</h2>
 *	\param self ezPanel instance
 *	\param arg parameter passed during callback registration
 *	\param in_x x-coordinate
 *	\param in_y y-coordinate
 *	\param in_shape shape the virtual pointers turns to
 *	\param in_show switch whether VP is shown or not
 */									  
typedef void (*EZBFront_CB_virtualPointerStateInfo)(hEZPanel self, void *in_arg,
													TBrowserWindow *in_window,
													slim_int in_x, slim_int in_y,
													slim_int in_shape, slim_bool in_show);

/*!
 *	\brief <h2>This callback function is used to set the mouse cursor   by the UI.</h2>
 *
 *	\param self ezPanel instance
 *	\param arg parameter passed during callback registration
 *	\param in_window related browser window
 *	\param in_pane related browser pane
 *	\param in_info information about the mouse cursor
 */									  
typedef void (*EZBFront_CB_setMouseCursor)(hEZPanel self, void *in_arg,
										   TAWSWindow in_window, TAWSPane in_pane,
										   TAWSCursorInfo *in_info);

/*!
 *	\brief <h2>This callback function is used as interface to the platform
				text editor.</h2>
 * 
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_param struct containing editor data
 *
 *	\return slim_true if editing continues. The UI layer must call
 *					  EZBFront_completeTextInput once editing is completed.
 *					  Until then the browser is suspended.
 *
 */
typedef slim_bool (*EZBFront_CB_textEditor)(hEZFront self, void* arg,
											sEZBFepParam *in_param);

/*!
 *	\brief <h2>This callback function is used to inform about updates 
 *			of the WML buttons.</h2>
 * 
 *	\param self ezFront instance
 *	\param arg parameter passed during callback registration
 *	\param in_WMLButtonEvent contains the event information
 */
typedef void (*EZBFront_CB_WMLButtons)(hEZFront self, void* arg,
									   sEZBWMLButtonEvent* in_WMLButtonEvent);

/*!
 *	\brief Callback function EZFront_SetTimerProc.
 *
 *	This callback function may be called only once by the core
 *	during EZFront_Progress execution.
 *	It sets to procedure to set the timer.
 *	For detailed description see
 *	"EZFront API Design Overview" chapter 2, "Runtime".
 *
 *	\param arg parameter passed during callback registration
 *	\param timeout timeout to elapse before the next call to EZBFront_progress
 */
typedef void (*EZBFront_CB_setTimer)(void* arg, slim_int timeout);

/*!
 *	\brief Callback function EZBFront_CB_recoverMemory
 *
 *	This function is called when there is a memory shortage in the browser.
 *	The UI layer should perform some preventive operations, e.g. clear 
 *	the contents of panels.
 *	"in_flag" describes the source of the problem.
 *	- SLIM_BRMAIN_FLAG_MEMORYCRISIS_GENERIC,
 *	- SLIM_BRMAIN_FLAG_MEMORYCRISIS_IMAGE,
 *	- SLIM_BRMAIN_FLAG_MEMORYCRISIS_AWS.	
 *  
 *	This parameter is used, to inform the UI layer what kind of shortage
 *	occured. SLIM_BRMAIN_FLAG_MEMORYCRISIS_GENERIC value means that there is
 *  not enough memory to perform browser's internal operations.
 *  SLIM_BRMAIN_FLAG_MEMORYCRISIS_IMAGE informs that there is no enough memory
 *  to store or decode an image.
 *  SLIM_BRMAIN_FLAG_MEMORYCRISIS_AWS is related to the memory shortage
 *  in the AWS layer.
 *
 *	\param arg parameter passed during callback registration	with
 *			   EZBFront_RegisterCB_recoverMemory.
 *	\param in_flag one of the following values that indicate the source of the
 *				   problem:
 */
typedef void (*EZBFront_CB_recoverMemory)(void* arg, slim_int in_flag);

/*!
 *	\brief Callback function EZBFront_CB_fileControlBrowseProc
 *
 *	This callback function is called whenever a file has to be selected
 *	from the filesystem.
 *
 *	\param self parameter to be passed back to EZFront
 *	\param in_arg Callback functions' argument to keep context
 *	\param in_control TAWSControl related to file input
 *
 *	\return Resume or keep suspended
 *
 *	\see EZBFront_RegisterCB_FileUpload
 *	\see EZBFront_FileUpload_setSelectedFile
 */
typedef slim_bool (*EZBFront_CB_fileControlBrowseProc)(hEZFront self, void *in_arg,
													   void *in_control);

/*!
 *	\brief Callback function EZBFront_CB_certificate
 *
 *	This callback function delivers data for each certificate
 *	handled by the browser core.
 *
 *	\param self EZFront instance
 *	\param in_arg Callback functions' argument to keep context
 *	\param in_cert struct containing certificate data
 */
typedef void (*EZBFront_CB_certificate)(hEZFront self, void* arg,
										sEZCertificate in_cert);

/*!
 *	\brief Callback function EZBFront_CB_plugins
 *
 *	This callback function delivers data for each plug-in registered in
 *	the browser core.
 *
 *	\param self EZFront instance
 *	\param in_arg Callback functions' argument to keep context
 *	\param in_plugin struct containing certificate data
 */
typedef void (*EZBFront_CB_plugins)(hEZFront self, void* arg,
									sEZPlugin in_plugin);
/*@}*/

/*!
 *	\name EZPanel
 *	<b>Description:</b>
 *	EZPanel functions
 */
/*@{*/
/*!
 *	\brief <h2>Performs reload within a panel.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_mode Reload mode (EZB_E_RELOAD_NORMAL,
 *								EZB_E_RELOAD_FORCE,
 *								EZB_E_RELOAD_WEAK)
 *	\return error code
 */
slim_int EZBPanel_reload(hEZPanel self, slim_int in_mode);

/*!
 *	\brief <h2>Sets panel's location and starts loading.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_url URL to be retrieved and displayed in the panel.
 *	\return error code
 */
slim_int EZBPanel_setLocation(hEZPanel self, slim_char* in_url);

/*!
 *	\brief <h2>Gets panel's last location set by the application.</h2>
 *
 *	\param self EZPanel instance
 *	\param inout_url URL to be retrieved and displayed in the panel.
 *	\return length of url
 */
slim_int EZBPanel_getLastURLByUser(hEZPanel self, slim_char *inout_url);

/*!
 *	\brief <h2>Opens the startpage starts loading.</h2>
 *
 *	\param self EZPanel instance
 *	\return error code
 */
slim_int EZBPanel_openStartPage(hEZPanel self);

/*!
 *	\brief <h2>Sets the focus move type</h2>
 *
 *	\param self EZPanel instance
 *	\param in_type sets the type of the focushandler
 */
void EZBPanel_setFocusHandlerType(hEZPanel self, slim_int in_type);

/*!
 *	\brief <h2>Getting the URL a focused link is connected to.</h2>
 *
 *	\param self EZPanel instance
 *	\param inout_buffer containing the requested URL if existent
 *	\param inout_bufferLen containing the length of the requested URL or "0"
 */
void EZBPanel_FocusInfo_getURL(hEZPanel self, slim_char *inout_buffer, slim_int *inout_bufferLen);

/*!
 *	\brief <h2>Registering a customized focus handler.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_handler customized TFocusHandler
 *	\return the old FocusHandler for later restoration if needed.
 */
TFocusHandler* EZBFront_Register_FocusHandler(hEZFront self, TFocusHandler *in_handler);

/*!
 *	\brief <h2>Sets selection mode (toggles anchor selection mode/image
 *			   selection mode)</h2>
 *
 *	\param self EZPanel instance
 *	\param in_image_sel selection mode (slim_true for image selection mode)
 */
void EZBPanel_setImageSelectMode(hEZPanel self,slim_bool in_image_sel);

/*!
 *	\brief <h2>Saves the selected image as a file</h2>
 *
 *	\param self EZPanel instance
 *	\param in_file_name Filename without extension
 *						under which the image is to be saved
 *	\return SLIM_E_OK if successful, SLIM_E_NOMEM if memory cannot be allocated
 *					  for the full file name, SLIM_E_GENERIC if the data cannot
 *					  be written to the file system.
 */
slim_int EZBPanel_saveSelectedImage(hEZPanel self, slim_char *in_file_name);

/*!
 *	\brief <h2>Saves the selected image as a file</h2>
 *
 *	\param self EZPanel instance
 *	\return content
 */
TContent EZBPanel_selectedImageData(hEZPanel self);

/*!
 *	\brief <h2>Sets panel's content according to RFC2557.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_buf The buffer that contains the content in MHT format.
 *	\param in_len The length of the buffer.
 */
void EZBPanel_setMHT(hEZPanel self, slim_char* in_buf, slim_int in_len);

/*!
 *	\brief <h2>Sets panel's content according to RFC2557 via read
				procedure.</h2>
 *
 *	\param self EZPanel insatance
 *	\param in_arg An argument to be passed to the in_rw_proc when it is called.
 *	\param in_rw_proc The callback procedure that actually
 *					  reads/writes the content to the archive.
 *	\param in_block_len The length of the block to be read/written.
 *	\return SLIM_E_OK if successful, SLIM_E_NOMEM if the internal buffer
 *					  cannot be allocated, SLIM_E_GENERIC if the content could
 *					  not be read from the stream or errors returned by
 *					  TBrowserPageSaveInfo_Deserialize.
 */
slim_int EZBPanel_setMHTAndRead(hEZPanel self, void* in_arg,
							EZBPanel_CB_rwProc in_rw_proc,
							slim_int in_block_len);

/*!
 *	\brief <h2>Saving panel's content according to RFC2557 via write
 *				procedure.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_arg An argument to be passed to the in_rw_proc when it is called.
 *	\param in_rw_proc The callback procedure that actually
 *					  reads/writes the content to the archive.
 *	\param in_block_len The length of the block to be read/written.
 *	\return SLIM_E_OK if successful, SLIM_E_NOMEM if the internal buffer
 *					  cannot be allocated, SLIM_E_GENERIC if the content could
 *					  not be read from the stream or errors returned by
 *					  TBrowserPageSaveInfo_Deserialize.
 */
slim_int EZBPanel_savePageToMHTAndWrite(hEZPanel self, void* in_arg,
									EZBPanel_CB_rwProc in_rw_proc,
									slim_int in_block_len);

/*!
 *	\brief <h2>Saving the currently displayed web site in MHT format.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_filename presents the filename inclusive complete path to the
 *					   file
 */
slim_int EZBPanel_savePageToFile(hEZPanel self, slim_char* in_filename);

/*!
 *	\brief <h2>Loading and opening a saved page from MHT format.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_filename presents the filename inclusive complete path to the
					   file
 */
void EZBPanel_openPageFromFile(hEZPanel self, slim_char* in_filename);

/*!
 *	\brief <h2>Aborts loading.</h2>
 *
 *	\param self EZPanel instance
 */
void EZBPanel_abort(hEZPanel self);

/*!
 *	\brief <h2>Activates panel - makes it visible if it was not.</h2>
 *
 *	\param self EZPanel instance
 */
void EZBPanel_activate(hEZPanel self);

/*!
 *	\brief <h2>Move panel.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_x	x position the panel should be moved to
 *	\param in_y y position the panel should be moved to
 *	\param in_width new panel width
 *	\param in_height new panel height
 */
void EZBPanel_move(hEZPanel self, slim_int in_x, slim_int in_y, 
						slim_int in_width, slim_int in_height);

/*!
 *	\brief <h2>Activates panel - makes it visible if it was not.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_index Index of the panel.	Index is provided by the UI control
 *					function.
 */
void EZBPanel_activateByIndex(hEZFront self, slim_int in_index);

/*!
 *	\brief <h2>Checks whether back or forward by in_pos items is possible.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_pos (+ in forward direction, - in backward, 0 = current).
 *
 *	\return the value returned by TBrowser_WindowHistoryCanBackForw
 */
slim_bool EZBPanel_canBackForw(hEZPanel self, slim_int in_pos);

/*!
 *	\brief <h2>Clears the panel history.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_back	back history
 *	\param in_forward forward history
 */
void EZBPanel_clearPanelHistory(hEZPanel self, slim_bool in_back, slim_bool in_forward);

/*!
 *	\brief <h2>Check forward and backward history</h2>
 *
 *	Checks whether back or forward by in_pos items is possible
 *	and provides string data on output
 *
 *	\param self EZPanel instance
 *	\param in_pos (+ in forward direction, - in backward, 0 = current).
 *	\param out_url pointer buffer to store the url text
 *	\param inout_urllen length of the provided url buffer on input,
 *		   length of the required or used url buffer on output
 *	\param out_title pointer buffer to store the title text
 *	\param inout_titlelen length of the provided title buffer on input,
 *		   length of the required or used title buffer on output
 *
 *	\return the value returned by TBrowser_WindowHistoryCanBackForw
 */
slim_bool EZBPanel_canBackForwWithStrings(hEZPanel self, slim_int in_pos,
										  slim_char* out_url,
										  slim_int* inout_urllen,
										  slim_char* out_title,
										  slim_int* inout_titlelen);
/*!
 *	\brief <h2>Goes back or forward by in_pos items if possible.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_pos Position (+ in forward direction, - in backward)
 *				to be verified.
 */
void EZBPanel_gotoBackForw(hEZPanel self, slim_int in_pos);

/*!
 *	\brief <h2>Goes to the preset startpage.</h2>
 *
 *	\param self EZPanel instance
 */
void EZBPanel_gotoHomepage(hEZPanel self);

/*!
 *	\brief <h2>Retrieving the panel's history item.</h2>
 *
 *  Returns slim_true if the item exists.
 *
 *	\param self EZPanel instance
 *	\param in_n - position (+ in forward direction, - in backward)
 *					to retrieve the history data from
 *	\param out_url - URL of the history item
 *	\param out_title - title of the history item
 *	\param out_charset - charset of the title string
 *
 *	\return the value returned by TBrowser_WindowHistoryCanBackForw
 */
slim_bool EZBPanel_getHistoryItem(hEZPanel self, slim_int in_n, 
								  TURLString *out_url, TString *out_title,
								  slim_int *out_charset);

/*!
 *	\brief <h2>Retrieving the current id of the history (bookmark) item.</h2>
 *
 *	\param self EZPanel instance
 *	\param out_present slim_true specifies that the current URL is already
 *					   present in the history list (category 0 of the
 *					   bookmarkmanager).
 *
 *	\return ID of the current history (bookmark) item of the given panel.
 *			Otherwise if the history list is empty or the given panel is still
			unused, "-1" is returned.
 */
slim_int EZBPanel_getHistoryBookmarkID(hEZPanel self, slim_bool* out_present);

/*!
 *	\brief <h2>Setting wrapping mode.</h2>
 *
 *	\param self EZPanel instance.
 *	\param in_wrap One of the elements of the enum #EZBWrapMode.
 */
void EZBPanel_setWrapMode(hEZPanel self, EZBWrapMode in_wrap);

/*!
 *	\brief <h2>Getting wrapping mode.</h2>
 *
 *	\param self EZPanel instance.
 *	\return wrap mode as specified in the description of EZBWrapMode
 */
EZBWrapMode EZBPanel_getWrapMode(hEZPanel self);

/*!
 *	\brief <h2>Setting browsing mode.</h2>
 *
 *	\param self EZPanel instance.
 *	\param in_mode One of the elements of the enum #EZBBrowsingMode.
 */
void EZBPanel_setBrowsingMode(hEZPanel self, EZBBrowsingMode in_mode);

/*!
 *	\brief <h2>Setting doctype mode.</h2>
 *
 *	\param self EZPanel instance.
 *	\param in_mode One of the elements of the enum #EZBDoctypeMode.
 */
void EZBPanel_setDoctypeMode(hEZPanel self, EZBDoctypeMode in_mode);

/*!
 *	\brief <h2>Getting doctype mode.</h2>
 *
 *	\param self EZPanel instance.
 *	\return doctype mode
 */
EZBDoctypeMode EZBPanel_getDoctypeMode(hEZPanel self);

/*!
 *	\brief <h2>Gets browsing mode.</h2>
 *
 *	\param self EZPanel instance.
 *	\returns browsing mode.
 */
EZBBrowsingMode EZBPanel_getBrowsingMode(hEZPanel self);

/*!
 *	\brief <h2>Setting magnification of the panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EZPanel instance.
 *	\param in_numer Numerator.
 *	\param in_denom Denominator.
 */
void EZBPanel_setMag(hEZPanel self, slim_int in_numer, slim_int in_denom);

/*!
 *	\brief <h2>Getting the magnification of the panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EZPanel instance.
 *	\param inout_numer Numerator
 *	\param inout_denom Denominator
 */
void EZBPanel_getMag(hEZPanel self, slim_int *inout_numer,
					 slim_int *inout_denom);

/*!
 *	\brief <h2>Setting the text magnification of the panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EZPanel instance.
 *	\param in_numer Numerator
 *	\param in_denom Denominator
 */
void EZBPanel_setTextMag(hEZPanel self, slim_int in_numer, slim_int in_denom);

/*!
 *	\brief <h2>Getting the page source of the current panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EZPanel instance.
 *	\param inout_pagesource Page source
 *	\param inout_len Len of the page source
 */
void EZBPanel_getPageSource(hEZPanel self, slim_char *inout_pagesource, slim_int *inout_len);

/*!
 *	\brief <h2>Sets character encoding of the panel.</h2>
 *
 *	\param self EZPanel instance
 *	\param in_charset Character set to use for this panel and page.
 *	\param in_langset Language set to use for this panel and page.
 */
void EZBPanel_setEncoding(hEZPanel self, slim_int in_charset,
						  slim_int in_langset);

/*!
 *	\brief <h2>Gets current character set of the panel.</h2>
 *
 *	\param self EZPanel instance
 *	\param out_charset used character set.

 */
void EZBPanel_getCurrentCharset(hEZPanel self, slim_int *out_charset);

/*!
 *	\brief <h2>Retrieving the related EZFront instance of a panel.</h2>
 *
 *	\param self EZPanel instance
 *	\return EZFront instance
 */
hEZFront EZBPanel_getEZFrontInstance(hEZPanel self);

/*!
 *	\brief <h2>Retrieving the browser window associated with the panel.</h2>
 *	TBrowser_Window* enables direct usage of NetFront functions.
 *
 *	\param self EZPanel instance
 *	\return pointer to TBrowserWindow
 */
TBrowserWindow* EZBPanel_getBrowserWindow(hEZPanel self);

/*!
 *	\brief <h2>Retrieves the panel associated with the Browser Window.</h2>
 *
 *	TBrowser_Window* enables direct usage of NetFront functions,
 *	whereas EZBPanel enables usage of EZFront API.
 *
 *	\param self EZFront instance
 *	\param in_bw pointer to TBrowserWindow
 *	\return hEZPanel instance
 */
hEZPanel EZBFront_findPanelBW(hEZFront self, TBrowserWindow* in_bw);

/*!
 *	\brief <h2>Getting title of current website within a panel</h2>
 *
 *	By calling this function the current title of a website regarding the
 *	given panel included in self is returned. Keep in mind that not every
 *	website owns a title, e.p. popups often dont have one..
 *
 *	\param self EZPanel instance
 *	\param out_title sets the buffer where the string data is to be copied
 *	\param inout_titlelen in: length of the provided buffer;
 *		out: length of the data copied
 */
void EZBPanel_getTitle(hEZPanel self, slim_char* out_title,
					   slim_int* inout_titlelen);

/*!
 *	\brief <h2>Getting URL of a displayed website within a panel</h2>
 *
 *	\param self EZPanel instance
 *	\param out_url String containing current URL
 *	\param inout_urlLen Length of current URL
 */
void EZBPanel_getURL(hEZPanel self, slim_char* out_url,
					 slim_int* inout_urlLen);

/*!
 *	\brief <h2>Getting loading progress and secure status</h2>
 *
 *	By calling this function, the loading progress of a website
 *	and the activity of an encryption will be returned.
 *
 *	\param self EZPanel instance
 *	\param out_progress current value in oercent of the progress for the panel
 *	\param out_secure information whether the page is secure (over SSL/TLS)
 *	\returns information whether the page is secured
 */
void EZBPanel_getProgressSecureStatus(hEZPanel self,
										   slim_int* out_progress,
										   slim_bool* out_secure);

/*!
 *	\brief <h2>Searching a string in current browser panel.</h2>
 *
 *	By calling this function, a given string is searched in the currently
 *	displayed content.
 *
 *	\param self EZPanel instance
 *	\param in_s	given string which has to be looked for
 *	\param in_len length of the string
 *	\param in_flag
 *	\return text was found
 */
slim_bool EZBPanel_searchText(hEZPanel self, slim_char *in_s, slim_int in_len,
							  slim_int in_flag);

/*!
 *	\brief <h2>Enabling or disabling the Virtual Pointer.</h2>
 *
 *	By calling this function, the Virtual Pointer is enabled or disabled.
 *
 *	\param self EZPanel instance
 *	\param in_enable
 */
void EZBPanel_enableVirtualPointer(hEZPanel self, slim_bool in_enable);

/*!
 *	\brief <h2>Returns the activation status of the Virtual Pointer.</h2>
 *
 *	By calling this function, the current activation status of the Virtual
 *	Pointer is delivered.
 *
 *	\param self EZPanel instance
 *	\return is enabled
 */
slim_bool EZBPanel_isVirtualPointerEnabled(hEZPanel self);

/*!
 *	\brief <h2>Scroll to given coordinates.</h2>
 *
 *	By calling this function, the browser window scrolls to the given coordinates.
 *
 *	\param self EZPanel instance
 *	\param in_x x coordinate
 *	\param in_y y coordinate
 */
void EZBPanel_scrollTo(hEZPanel self, slim_int in_x, slim_int in_y);

/*!
 *	\brief <h2>Scroll by given coordinates.</h2>
 *
 *	By calling this function, the browser window scrolls by the given coordinates.
 *
 *	\param self EZPanel instance
 *	\param in_x x coordinate
 *	\param in_y y coordinate
 */
void EZBPanel_scrollBy(hEZPanel self, slim_int in_x, slim_int in_y);

/*!
 *	\brief <h2>Select all.</h2>
 *
 *	By calling this function the whole content of a webpage will be selected.
 *
 *	\param self EZPanel instance
 */
void EZBPanel_selectAll(hEZPanel self);

/*!
 *	\brief <h2>Clear all text selection.</h2>
 *
 *	By calling this function the whole selected content of a webpage will be deselected.
 *
 *	\param self EZPanel instance
 */
void EZBPanel_clearAll(hEZPanel self);

/*!
 *	\brief <h2>Get the selected text.</h2>
 *
 *	By calling this function, the selected text in the browser window will be returned.
 *
 *	\param self EZPanel instance
 *	\param inout_text selected text
 *	\param inout_len length of the selected text
 */
void EZBPanel_getSelectedText(hEZPanel self, slim_char *inout_text, slim_int *inout_len);

/*@}*/

/*!
 *	\name EZFront
 *	<b>Description: </b>
 *	EZFront functions
 *
 *	The EZFront object represents the main component which is responsible for
 *	communication with the User Interface available on the platform.
 *	The following set of functions describe the API to the EZFront object.
 */
/*@{*/
/*!
 *	\brief <h2>Initialization function.</h2>
 *
 *	This startup function initializes all internal browser components,
 *	including SLIM, WAVE, network interface and the EZFront instance.
 *
 *	\param pd					This is a pointer to platform dependent
 *								stuff. The functions ezfront_port_initialize and
 *								ezfront_port_finalize are called with
 *								this parameter during initialization
 *								and finalization.
 *	\param timerproc			Callback function that set the timeout
 *								before EZBFront_progress calls
 *	\param timerprocarg			Argument for the timerproc so that
 *								the execution context be kept.
 *	\param precommandproc		Callback function that is called
 *								before EZFront takes action
 *	\param postcommandproc		Callback function that is called
 *								after EZFront takes action
 *	\param in_envPrefs			Environment Preferences
 *	\param in_arg				Callback functions' argument to keep context
 *	\return						Instance of EZFront or 0 if unsuccessful.
 */ 
hEZFront EZBFront_initialize(void* pd, EZBFront_CB_setTimer timerproc,
							 void* timerprocarg,
							 EZBFront_CB_handleCommand precommandproc,
							 EZBFront_CB_handleCommand postcommandproc,
							 sEZBEnvironmentPrefs in_envPrefs, void* in_arg);

/*!
 *	\brief <h2>Finalization procedure.</h2>
 *
 *	The finalization function destroys the browser object and is responsible
 *	for deleting Netfronts components and for clean up all platform-related
 *	dependencies.
 *
 *	\param self EZFront instance
 *	\param pd a pointer to a Platform Dependent structure
 */
void EZBFront_finalize(hEZFront self, void* pd);

/*!
 *	\brief <h2>Set mouse move rate.</h2>
 *
 *	By calling this function, the mouse move rate is set.
 *	With this kind of setting the sensibility of the mouse pointer
 *	is configurable.
 *
 *	\param self EZFront instance
 *	\param in_rate mouse move rate
 */
void EZBFront_SetMouseMoveRate(hEZFront self, slim_int in_rate);

/*!
 *	\brief <h2>Returning pointer to TBrowser instance.</h2>
 *
 *	\param self EZFront instance
 *	\returns TBrowser instance
 */
TBrowser* EZBFront_getBrowser(hEZFront self);

/*!
 *	\brief <h2>Returns pointer to TWave instance in EZfront.</h2>
 *
 *	\param self EZFront instance
 *	\returns TWave instance
 */
TWave* EZBFront_getWave(hEZFront self);

/*!
 *	\brief <h2>Returns pointer to BrowserLib instance in EZfront.</h2>
 *
 *	\param self EZFront instance
 *	\returns BrowserLib instance
 */
TBrowserLib* EZBFront_getBrowserLib(hEZFront self);

/*!
 *	\brief <h2>Returns global PLATE context.</h2>
 *
 *	\param self EZFront instance
 *	\returns global PLATE context
 */
TPWSGlobalContext*	EZBFront_getGlobalPlateContext(hEZFront self);

/*!
 *	\brief <h2>Runs the browser's progress</h2>
 *
 *	Progress function is where the browser core executes.
 *	During the execution of this function the timerproc may be called.
 *
 *	\param self EZFront instance
 */
void EZBFront_progress(hEZFront self);

/*!
 *	\brief <h2>Suspending the EZFront instance.</h2>
 *
 *	\param self EZFront instance
 */
void EZBFront_suspend(hEZFront self);

/*!
 *	\brief <h2>Resuming the execution of EZFront.</h2>
 *
 *	\param self EZFront instance
 */
void EZBFront_resume(hEZFront self);

/*!
 *	\brief <h2>Sending a reply to core when the data is ready.</h2>
 *
 *	\param self EZFront instance
 *	\param in_cmd This structure is provided by the browser core.
 *				The data included in in_cmd must
 *              be copied if it is to be kept after return from this function.
 *	\param in_reply This is the pre-initialized reply to the core.
 */
void EZBFront_reply(hEZFront self, TBrowserCommand *in_cmd,
					TBrowserReply *in_reply);

/*!
 *	\brief <h2>Getting text from the textbox control.</h2>
 *
 *	\param self EZFront instance
 *	\param in_arg argument passed from the TextEditorProc
 *	\param in_buf pointer buffer to store the text
 *	\param inout_buflen length of the provided buffer on input,
 *						length of the required or used buffer on output
 *
 *	\returns - actual number of bytes written to the provided buffer or
 *				required buffer size (+ NULL termination).
 *				If in_buflen is less than the returned value,
 *				then nothing is written to the buffer.
 */
void EZBFront_textEditorGetText(hEZFront self, void* in_arg,
									slim_char* in_buf, slim_int* inout_buflen);

/*!
 *	\brief <h2>Setting text in the textbox control after edition completes.</h2>
 *
 *	\param self EZFront instance
 *	\param in_arg argument passed from the TextEditorProc
 *	\param in_buf pointer to buffer with text
 *	\param in_buflen length of the buffer
 */
void EZBFront_textEditorSetText(hEZFront self, void* in_arg,
								slim_char* in_buf, slim_int in_buflen);

/*!
 *	\brief <h2>Informing EZFront that the text input has been completed.</h2>
 *
 *	By calling this function EZFront is informed that it should resume.
 *
 *	\param self EZFront instance
 */
void EZBFront_completeTextInput(hEZFront self);


/*!
 *	\brief <h2>Set the path of the file which has to be uploaded</h2>
 *
 *	By calling this function the path of a chosen file will be set.
 *
 *	\param self EZFront instance
 *	\param in_control graphical element
 *	\param in_buf buffer containing path
 */
void EZBFront_fileUploadSetPath(hEZFront self, void *in_control, slim_char* in_buf);

/*!
 *	\brief <h2>Completing File Selection.</h2>
 *
 *	By calling this function EZFront is informed that the file selection has been completed.
 *	The browser core will be resumed.
 *
 *	\param self EZFront instance
 */
void EZBFront_completeFileSelection(hEZFront self);

/*!
 *	\brief <h2>Set selected file.</h2>
 *
 *	By calling this function a selected file will be set.
 *
 *	\param self EZFront instance
 *	\param in_control Control element which has to be filled with path
 *	\param in_buf path to be set
 *
 *	\see EZBFront_RegisterCB_FileUpload
 */
void EZBFront_FileUpload_setSelectedFile(hEZFront self, void *in_control,
										 slim_char* in_buf);

/*!
 *	\brief <h2>Creating a tab/panel.</h2>
 *
 *	EZFront includes panels management,
 *	but the application must keep its panel list/array as well.
 *
 *	\param self EZFront instance
 *	\returns hEZPanel
 */
hEZPanel EZBFront_panelCreate(hEZFront self);

/*!
 *	\brief <h2>Creating a customized tab/panel.</h2>
 *
 *	This function also creates and delivers a new panel.
 *	In difference to EZBFront_panelCreate the user is able
 *	to customize the position and the size.
 *
 *	\param self EZFront instance
 *	\param in_x x-coordinate
 *	\param in_y y-coordinate
 *	\param in_width width of the new panel
 *	\param in_height height of the new panel
 *	\returns hEZPanel
 */
hEZPanel EZBFront_panelCreateCustom(hEZFront self, slim_int in_x, slim_int in_y,
									slim_int in_width, slim_int in_height);

/*!
 *	\brief <h2>Destroying a panel</h2>
 *
 *	\param self EZFront instance
 */
void EZBPanel_delete(hEZPanel self);

/*!
 *	\brief <h2>Destroying a panel with a given index</h2>
 *
 *	The index is displayed by the order the panel was created,
 *	beginning with "0".
 *
 *	\param self EZFront instance
 *	\param in_index index of the panel that has to be deleted
 */
void EZBPanel_deleteByIndex(hEZFront self, slim_int in_index);

/*@}*/

/*!
 *	\name EZFront Plugin Registration
 */
/*@{*/
/*!
 *	Plugin registration function.
 *
 *	\param self EZFront instance
 *	\param registerproc registration function that will be called internally
 *
 *	\returns slim_true if successful, slim_false otherwise
 */
slim_bool EZBFront_Register_Plugin(hEZFront self,
								   EZBFront_CB_registerPlugin registerproc);

/*!
 *	\brief <h2>Gets the length of a file.</h2>
 *
 *	\param self EZFront instance
 *	\param in_file path to the file
 *	\return length of file
 */
slim_int EZBFront_getFileLength(hEZFront self, slim_char *in_file);

/*!
 *	\brief <h2>Loading a file to a buffer.</h2>
 *
 *	\param self EZFront instance
 *	\param in_file path to the file
 *	\param out_buffer buffer to be filles with file data
 *	\param inout_buffer_len length of the buffer
 *	\return success
 */
slim_int EZBFront_Settings_loadFileToBuffer(hEZFront self, slim_char* in_file,
											slim_char *out_buffer,
											slim_int *inout_buffer_len);

/*@}*/

/*!
 * \name EZFrontEvents
 * <b>Description:</b>
 *	Place description for EZFrontEvents group here
 */
/*@{*/
/*!
 *	Handler of platform's mouse events
 *
 *	\param self ezFront instance
 *	\param in_event_type one of:
 *		\li \c SLIM_EVENT_MOUSEDOWN 
 *		\li \c SLIM_EVENT_MOUSEUP 
 *		\li \c SLIM_EVENT_MOUSEMOVE 
 *		\li \c SLIM_EVENT_MOUSEWHEEL
 *	\param in_x horizontal coordinate of the mouse position
 *	\param in_y vertical coordinate of the mouse position
 *	\param in_modifiers info on keys pressed when mouse event was generated,
 *			not interpreted now. 
 *		Set to 0, One of:
 *		\li \c SLIM_VK_SHIFT 
 *		\li \c SLIM_VK_CONTROL 
 *		\li \c SLIM_VK_ALT 
 *		\li \c SLIM_VK_META 
 *	\param in_delta delta value for MOUSEWHEEL event. Not used now.
 *
 */
void EZBFront_onMouseEvent(hEZFront self, slim_int in_event_type,
						   slim_int in_x, slim_int in_y,
						   slim_int in_modifiers, slim_int in_delta);

/*!
 *	\brief <h2>Handler of platform's KEYDOWN event</h2>
 *
 *	\param self EZFront instance
 *	\param keycode
 *	\param keychar
 */
void EZBFront_onKeyPress(hEZFront self, slim_word keycode, slim_word keychar);

/*!
 *	\brief <h2>Handler of platform's KEYUP/KEYRELEASE event</h2>
 *
 *	\param self EZFront instance
 *	\param keycode
 *	\param keychar
 */
void EZBFront_onKeyRelease(hEZFront self, slim_word keycode, slim_word keychar);

/*!
 *	\brief <h2>Repainting the whole visible area</h2>
 *
 *	\param self EZFront instance
 */
void EZBFront_onPaint(hEZFront self);

/*!
 *	\brief <h2>Repainting the specified rectangle of the visible area</h2>
 *
 *	\param self EZFront instance
 *	\param in_rect rectangle to be repainted
 */
void EZBFront_onPaintRect(hEZFront self, TRect* in_rect);

/*!
 *	\brief <h2>Resizes the ezfront to the requested size.</h2>
 *
 *	\param self EZFront instance
 *	\param in_width 
 *	\param in_height 
 */
void EZBFront_onResize(hEZFront self,
					   slim_int in_width, slim_int in_height);

/*@}*/

/*!
 *	\name EZFrontSettings
 *
 *	<b>Description:</b>
 *	EZFront makes several API functions available to handle and
 *	manipulate the browser settings. These functions are splitted
 *	into two category groups. The first category handles with
 *	preferences which are used by the browser core. To see these
 *	functions they are marked with <b>BrowserPrefSet</b>.
 *	On the other hand there are several customized EZFront
 *	settings. These preferences are additional settings to
 *	prefs which are already used by the browser core. To see these
 *	functions they are marked with <b>PrefSet</b>.
 *	Because of performance reasons, the ordinary way to set
 *	preferences is handled by sets. In this case it is possible
 *	to define a set of preferences and activate all of these
 *	settings at the same time. This procedure is describes by the
 *	following functions.
 */
/*@{*/

/*!
 *	\brief <h2>Initializing a browser pref set.</h2>
 *
 *	A preference set consists of two seperate structures which contains both
 *	the same data fields. One structure containes the settings data, the other
 *	one consists of slim_bool flags, which signal that the relavant data has
 *	changed and has to be activated. The second parameter in_default
 *	initializes these flags. In case of activating all data, e.p. after loading
 *	settings from file or buffer, use "in_default == slim_true". Otherwise if
 *	only some preferences are set by "EZBFront_BrowserPrefSet_set", use
 *	"in_default == slim_false". The belonging data flag will automatically
 *	be set.
 *
 *	\param set The set which has to be initialized.
 *	\param in_default Boolean to activate or deactivate all changes.
 *
 *	\see EZBFront_BrowserPrefSet_finalize
 *	\see EZBFront_BrowserPrefSet_set
 *	\see EZBFront_PrefSet_finalize
 *	\see EZBFront_PrefSet_set
 */
void EZBFront_BrowserPrefSet_initialize(TBrowserPrefSet* set,
										slim_bool in_default);

/*!
 *	\brief <h2>Finalizing a browser pref set.</h2>
 *
 *	To avoid memory leaks, preference sets have to be finalized after using.
 *	All allocated memory belonging to this pref set, will be freed.
 *
 *	\param in_set To be finalized set.
 *
 *	\see EZBFront_BrowserPrefSet_initialize
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_BrowserPrefSet_finalize(TBrowserPrefSet* in_set);

/*!
 *	\brief <h2>Initializing a EZFront pref set.</h2>
 *
 *	A preference set consists of two seperate structures which contains both
 *	the same data fields. One structure containes the settings data, the other
 *	one consists of slim_bool flags, which signal that the relavant data has
 *	changed and has to be activated. The second parameter in_default
 *	initializes these flags. In case of activating all data, e.p. after loading
 *	settings from file or buffer, use "in_default == slim_true". Otherwise if
 *	only some preferences are set by "EZBFront_PrefSet_set", use
 *	"in_default == slim_false". The belonging data flag will automatically
 *	be set.
 *
 *	\param in_set The set which has to be initialized.
 *	\param in_default Boolean to activate or deactivate all changes.
 *
 *	\see EZBFront_PrefSet_finalize
 *	\see EZBFront_PrefSet_set
 *	\see EZBFront_BrowserPrefSet_finalize
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_PrefSet_initialize(sEZBFrontPrefSet* in_set,
								 slim_bool in_default);

/*!
 *	\brief <h2>Finalizing an EZFront pref set.</h2>
 *
 *	To avoid memory leaks, preference sets have to be finalized after using.
 *	All allocated memory belonging to this pref set, will be freed.
 *
 *	\param in_set To be finalized set.
 *
 *	\see EZBFront_PrefSet_initialize
 *	\see EZBFront_PrefSet_set
 */
void EZBFront_PrefSet_finalize(sEZBFrontPrefSet* in_set);


/*!
 *	\brief <h2>Loading preferences from file.</h2>
 *
 *	Before calling this function, both preference sets have to be initialized.
 *	To avoid memory leaks, both sets have to be finalized after using.
 *
 *	\param self EZFront instance
 *	\param in_filename path inclusive filename
 *	\param inout_ezfrontPrefSet set of ezfront settings
 *	\param inout_browserPrefSet set of browser settings
 *
 *  \see EZBFront_BrowserPrefSet_initialize
 *  \see EZBFront_BrowserPrefSet_finalize
 *	\see EZBFront_PrefSet_initialize
 *	\see EZBFront_PrefSet_finalize
 */
slim_bool EZBFront_Settings_loadFromFile(hEZFront self, slim_char* in_filename,
										 sEZBFrontPrefSet* inout_ezfrontPrefSet,
										 TBrowserPrefSet* inout_browserPrefSet);

/*!
 *	\brief <h2>Saving preferences to file.</h2>
 *
 *	Before calling this function, both preference structures have to be
 *	filled by a preference snapshot.
 	It is optional to declare a filename the settings should be written to.
 *  If in_filename points to slim_nil, the filename declared in
 *  "EZBFront_Settings_loadFromFile" will be used if the settingsmanager is
 *	activated. 
 *	
 *	\param self EZFront instance
 *	\param in_filename path inclusive filename
 *	\param in_ezfrontPref structure including EZFront settings
 *	\param in_browserPref structure including browser settings
 *
 *	\see EZBFront_Settings_getSnapshot
 *	\see EZBFront_Settings_loadFromFile
 */
slim_bool EZBFront_Settings_saveToFile(hEZFront self, slim_char* in_filename,
								  sEZBFrontPref* in_ezfrontPref,
								  TBrowserPref* in_browserPref);

/*!
 *	<h2>Loading preferences from buffer.</h2>
 *		
 *	Before calling this function, both preference sets have to be initialized.
 *	To avoid memory leaks, both sets have to be finalized after using.
 *
 *	\param self	EZFront instance
 *	\param in_buffer buffer with preference data
 *	\param in_bufferLen length of given buffer
 *	\param inout_ezfrontPrefSet set of ezfront settings
 *	\param inout_browserPrefSet set of browser settings
 *
 *  \see EZBFront_BrowserPrefSet_initialize
 *  \see EZBFront_BrowserPrefSet_finalize
 *	\see EZBFront_PrefSet_initialize
 *	\see EZBFront_PrefSet_finalize
 *
 */
slim_bool EZBFront_Settings_loadFromBuffer(hEZFront self, slim_byte* in_buffer,
									  slim_int in_bufferLen,
									  sEZBFrontPrefSet* inout_ezfrontPrefSet,
									  TBrowserPrefSet* inout_browserPrefSet);

/*!
 *	\brief <h2>Saving preferences to buffer.</h2>
 *
 *	Before calling this function, both preference structures have to be filled
 *	by a preference snapshot. In addition inout_buffer has to be prepared.
 *	Therefore it is necessary to call this function two times.
 *	First the parameter in_bufferLen will be filled with the number of bytes
 *	which has to be allocated for the resulting buffer. Secondly this function
 *	is called again with the prepared parameter in_buffer. Now it will be
 *	filled with the preference data.
 *
 *	\param self EZFront instance
 *	\param inout_buffer buffer which has to be filled with data
 *	\param inout_bufferLen length of preference stream
 *	\param in_ezfrontPref ezFront preference structure
 *	\param in_browserPref browser preference structure
 *
 */
slim_bool EZBFront_Settings_saveToBuffer(hEZFront self, slim_byte* inout_buffer,
										 slim_int* inout_bufferLen,
										 sEZBFrontPref* in_ezfrontPref,
										 TBrowserPref* in_browserPref);

/*!
 *	\brief <h2>Loading environment settings</h2>
 *
 *	By calling this function the environment settings will be loaded.
 *
 *	\param self EZFront instance
 *	\param in_envPrefs
 *
 *	\returns success
 */
slim_bool EZBFront_Settings_loadEnvSettings(hEZFront self, sEZBEnvironmentPrefs *in_envPrefs);

/*!
 *	\brief <h2>Activating browser and ezFront pref sets for an ezFront
			   instance.</h2>
 *
 *	After editing browser and EZFront pref sets is finished,
 *	the set preferences have to be activated by this function.
 *	in_browserSet and in_ezfrontSet are optional parameters.
 *	Each of them can point to slim_nil. In this case, they will be ignored.
 *
 *	\param self EZFront instance
 *	\param in_browserSet Browser pref set which has to be activated in the
 *						 browser core.
 *	\param in_ezfrontSet EZFront pref set which has to be activated in the
 *						 EZFront instance.
 *	\see EZBFront_PrefSet_initalize
 *	\see EZBFront_PrefSet_finalize
 *	\see EZBFront_PrefSet_set
 *	\see EZBFront_BrowserPrefSet_initialize
 *	\see EZBFront_BrowserPrefSet_finalize
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_PrefSet_setPref(hEZFront self, TBrowserPrefSet* in_browserSet,
					  		   sEZBFrontPrefSet* in_ezfrontSet);

/*!
 *	\brief <h2>Reading ini-file from filesystem.</h2>
 *
 *	By using this API function all activated browser settings will be loaded
 *	from the filesystem.
 *
 *	\param self EZFront instance
 *	\param inout_browserSet Browser Core preference structure
 *	\param inout_ezfrontSet EZFront preference structure
 *	\param in_path path inclusive filename to the ini-file
 *	\return success
 */
slim_int EZBFront_readIniFile(hEZFront self,
							  TBrowserPrefSet *inout_browserSet,
							  sEZBFrontPrefSet	*inout_ezfrontSet,
							  slim_char *in_path);

/*!
 *	\brief <h2>Writing ini-file to filesystem.</h2>
 *
 *	By using this API function all activated browser settings will be saved
 *	to the filesystem.
 *
 *	\param self EZFront instance
 *	\param browserPref Browser Core preference structure
 *	\param ezfrontPref EZFront preference structure
 *	\param in_path path inclusive filename to the ini-file
 *	\returns success
 */
slim_int EZBFront_writeIniFile(hEZFront self,
							   TBrowserPref *browserPref,
							   sEZBFrontPref *ezfrontPref,
							   slim_char *in_path);

/*!
 *	\brief <h2>Setting proxy host and ports.</h2>
 *
 *	By calling this function, a proxy host is set. Additional it is necessary
 *	to set ports for HTTP and HTTPS.
 *	This is the second possibility to set proxy settings.
 *	Alternatively use "EZBFront_BrowserPrefSet_set" to customize preferences
 *	individually, like setting different ports for HTTP and HTTPS.
 *
 *	\param self EZFront instance
 *	\param in_proxy_addr proxy host
 *	\param in_proxy_port port for HTTP and HTTPS
 *
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_Settings_setProxy(hEZFront self,
					   			slim_char* in_proxy_addr,
								slim_int in_proxy_port);

/*!
 *	\brief <h2>Setting primary and secondary DNS</h2>
 *
 *	By calling this function, primary and secondary DNS are set.
 *	This is the second possibility to set DNS settings.
 *	Alternatively use "EZBFront_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_primary 
 *	\param in_secondary 
 *
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_Settings_setDNS(hEZFront self,
					 		  slim_char* in_primary,
							  slim_char* in_secondary);

/*!
 *	\brief <h2>Setting rapid rendering mode.</h2>
 *
 *	This is the second possibility to set the rapid rendering mode.
 *	Alternatively use "EZBFront_PrefSet_set" to change preferences.
 *
 *	\param self EZFront instance
 *	\param in_rapid 
 *
 *	\see EZBFront_PrefSet_set
 */
void EZBFront_Settings_setRapidRendering(hEZFront self, slim_bool in_rapid);

/*!
 *	\brief <h2>Setting the UserAgent text used in HTTP.</h2>
 *
 *	By calling this function, the user agent is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_BrowserPrefSet_set" to customize preferences.
 *	
 * \param self EZFront instance
 * \param in_user_agent null-terminated UserAgent text 
 *
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_Settings_setUserAgent(hEZFront self, slim_char* in_user_agent);

/*!
 *	\brief <h2>Setting the default style sheet.</h2>
 *
 *	By calling this function, the default style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_styleSheet the string containing the stylesheet data
 *
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_Settings_setDefaultStyleSheet(hEZFront self,
											slim_char* in_styleSheet);

/*!
 *	\brief <h2>Setting the user style sheet.</h2>
 *
 *	By calling this function, the user style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_stylesheet the string containing the stylesheet data
 *
 *	\see EZBFront_Settings_loadUserStyleSheet
 */
void EZBFront_Settings_setUserStyleSheet(hEZFront self, slim_char* in_stylesheet);

/*!
 *	\brief <h2>Setting the default style sheet by loading a css file.</h2>
 *
 *	By calling this function, the default style sheet will be loaded from file.
 *	When the file has been loaded successful, the css will be set.
 *
 *	\param self EZFront instance
 *	\param in_stylesheet filename of the css file
 *
 *	\see EZBFront_Settings_setDefaultStyleSheet
 */
slim_int EZBFront_Settings_loadDefaultStyleSheet(hEZFront self, slim_char* in_stylesheet);

/*!
 *	\brief <h2>Setting the user style sheet by loading a css file.</h2>
 *
 *	By calling this function, the user style sheet will be loaded from file.
 *	When the file has been loaded successful, the css will be set.
 *
 *	\param self EZFront instance
 *	\param in_stylesheet filename of the css file
 *
 *	\see EZBFront_Settings_loadDefaultStyleSheet
 */
slim_int EZBFront_Settings_loadUserStyleSheet(hEZFront self, slim_char* in_stylesheet);

/*!
 *	\brief <h2>Setting cookiehandler.</h2>
 *
 *	By calling this function, the default style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_mode Set the cookie handling mode (ask, accept or ignore).
 *
 *	\see EZBFront_BrowserPrefSet_set
 */
void EZBFront_Settings_setAcceptCookies(hEZFront self, slim_int in_mode);

/*!
 *	\brief <h2>Consume all certificates.</h2>
 *
 *	By calling this function all certificates will be consumed.
 *	Keep in mind that a cert type is necessary (client, server, ca, root, crl).
 *	Alternatively "SLIM_CERT_TYPE_NONE" or "-1" will deliver all certificates
 *	of each type.
 *
 *	\param self EZFront instance
 *	\param in_arg argument passed
 *	\param in_certType type of the cert
 *	\param in_proc callback function each certificate will be delivered to
 */
void EZBFront_Certificate_enumAll(hEZFront self, void* in_arg,
								  slim_int in_certType,
								  EZBFront_CB_certificate in_proc);

/*!
 *	\brief <h2>Cosume all registered plugins.</h2>
 *
 *	By calling this function each registered plugin will be delivered to the
 *	given callback function.
 *
 *	\param self EZFront instance
 *	\param in_arg argument passed
 *	\param in_proc this callback function is called for each plug in
 *
 */
void EZBFront_Plugins_enumAll(hEZFront self, void* in_arg, EZBFront_CB_plugins in_proc);

/*!
 *	\brief <h2>Enable a plugin.</h2>
 *
 *	This function activates or deactivates a plugin.
 *
 *	\param self EZFront instance
 *	\param in_name name of the plugin
 *	\param in_enable active status
 *
 */
void EZBFront_Plugin_enablePlugin(hEZFront self, slim_char *in_name, slim_bool in_enable);

/*!
 *	\brief <h2>Setting popup handling.</h2>
 *
 *	By calling this function, the popup handling is set.
 *	Possible settings are "allow all", "block unwanted" and "block all".
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_PrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_block one of the EZBBlockPopups values
 *
 *	\see EZBFront_PrefSet_set
 */
void EZBFront_Settings_setPopupBlock(hEZFront self, slim_int in_block);

/*!
 *	\brief <h2>Getting popup handling.</h2>
 *
 *	By calling this function, the currently set popup handling will be delivered.
 *	Possible settings are "allow all", "block unwanted" and "block all".
 *
 *	\param self EZFront instance
 *
 *	\see EZBFront_Settings_setPopupBlock
 */
slim_int EZBFront_Settings_getPopupBlock(hEZFront self);

/*!
 *	\brief <h2>Setting the default panel size.</h2>
 *
 *	By calling this function, the default panel size is set.
 *	This is the second possibility to set the default panel size.
 *	Alternatively use "EZBFront_PrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_width 
 *	\param in_height 
 *
 *	\see EZBFront_PrefSet_set
 */
void EZBFront_Settings_setDefaultPanelSize(hEZFront self, slim_int in_width,
										   slim_int in_height);

/*!
 *	\brief <h2>Setting the scrollbar size.</h2>
 *
 *	By calling this function, the size of the scrollbar is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_PrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_size 
 */
void EZBFront_Settings_setScrollBarSize(hEZFront self, slim_int in_size);

/*!
 *	\brief <h2>Getting a snapshot of browser's preferences.</h2>
 *
 *	By calling this function, all available preferences will be delivered
 *	and have to be read immediately after calling this function.
 *	The data must not be deleted or stored for further usage
 *	to avoid memory management problems.
 *
 *	\param self EZFront instance
 *	\param out_preferences browser preferences structure to be filled in
 *	\param out_EZFrontPrefs preferences structure which is not included in the
 *							browser preferences
 *
 *	\see EZBFront_Settings_saveToFile
 *	\see EZBFront_Settings_saveToBuffer
 */
void EZBFront_Settings_getSnapshot(hEZFront self,
	 TBrowserPref* out_preferences, sEZBFrontPref* out_EZFrontPrefs);
/*@}*/

/*!
 *	\name Functions for registering callbacks
 *
 *	<b>Description:</b>
 *	The following functions provide the functionality for registering
 *	callbacks. These functions are very useful and necessary to send
 *	commands and notifications to the UI layer.
 */
/*@{*/

/*!
 *	\brief <h2>Setting the memory recovery procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_recoverMemory(hEZFront self,
									   EZBFront_CB_recoverMemory in_proc,
									   void* in_arg);

/*!
 *	\brief <h2>Setting the focus info callback procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_focusinfo(hEZFront self,
							EZBFront_CB_focusinfo in_proc, void* in_arg);

/*!
 *	\brief <h2>Setting the scroll info callback procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_scrollinfo(hEZFront self, EZBFront_CB_scrollinfo in_proc,
									void *in_arg);

/*!
 *	\brief <h2>Setting the VP info callback procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_VPstateinfo(hEZFront self,
									 EZBFront_CB_virtualPointerStateInfo in_proc,
									 void *in_arg);

/*!
 *	\brief <h2>Setting the 'set cursor' callback procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_setmousecursor(hEZFront self,
									 EZBFront_CB_setMouseCursor in_proc,
									 void *in_arg);

/*!
 *	\brief <h2>Setting the UI Control procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_uiControl(hEZFront self,
							EZBFront_CB_uiControl in_proc, void* in_arg);

/*!
 *	\brief <h2>Setting the downloader callback function.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EZBFront_RegisterCB_downloader(hEZFront self,
							EZBFront_CB_downloader in_proc, void* in_arg);

/*!
 *	\brief <h2>Setting the text editor callback procedure.</h2>
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument passed from the TextEditorProc
 */
void EZBFront_RegisterCB_textEditor(hEZFront self,
							EZBFront_CB_textEditor in_proc, void* in_arg);

/*!
 *	\brief <h2>Setting the callback functions for WML buttons support.</h2>
 *	The callback function is called whenever the WML button list changes.
 *
 *	\param self EZFront instance
 *	\param in_proc callback function
 *	\param in_arg argument passed to the in_proc when it is called
 */
void EZBFront_RegisterCB_WMLButtons(hEZFront self,
									EZBFront_CB_WMLButtons in_proc,
									void* in_arg);

/*!
 *	\brief <h2>The WML buttons has been clicked.</h2>
 *	This function is called...
 *
 *	\param self EZFront instance
 *	\param in_arg the argument as passed with the EZBFront_CB_WMLButtons
				  function
 *	\param in_index index of the buttong clicked. The buttons must have
 *					zero-based index in order of adding them.
 */
void EZBFront_WML_enterButton(hEZFront self, slim_int in_arg,
							  slim_int in_index);

/*!
 *	\brief <h2>Setting the file upload callback procedure</h2>
 *
 *	By calling this function, a callback procedure is set to control the file
 *	selection. After selecting a file, it has to be set. This is done by
 *	calling "EZBFront_FileUpload_setSelectedFile".
 *
 *	\param self EZFront instance
 *	\param in_filecontrolproc callback function
 *	\param in_arg argument passed to the in_proc when it is called
 *
 *	\see EZBFront_FileUpload_setSelectedFile
 */
void EZBFront_RegisterCB_FileUpload(hEZFront self,
									EZBFront_CB_fileControlBrowseProc in_filecontrolproc,
									void* in_arg);

/*@}*/

/*!
 *	\name BookmarkCategoryManager
 *
 *	<b>Description:</b>
 *	The BookmarkCategoryManager handles and administrates
 *	categories and containing bookmark items. Different to
 *	ordinary bookmarkmanagers, this one is based on a
 *	categorymanager. Adding categories is done dynamically,
 *	and the user is able to customize the categories for his
 *	needs. After creating a category, it is able to contain
 *	any number of bookmark	items, regarding the max number of
 *	bookmark items. Also bookmark items can individually be
 *	customized.
 */
/*@{*/

/*!
 *	\brief <h2>Setting the max number of saved bookmarks.</h2>
 *
 *	By calling this function the max number of saved bookmarks is set.
 *	If more bookmarks are already handled than in_maxNumber described,
 *	no change happens and "slim_false" will be returned as result of this
 *	function. Otherwise the max number of bookmark items will be set and
 *	"slim_true" will be returned.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EZBFront_PrefSet_set" to customize preferences.
 *
 *	\param self EZFront instance
 *	\param in_maxNumber max count of bookmark items
 *	\return slim_false if the current number of bookmarks is bigger
 *			than in_maxNumber. Otherwise slim_true is returned.
 *
 *	\see EZBFront_PrefSet_set
 */
slim_bool EZBFront_Bookmark_setMax(hEZFront self, slim_int in_maxNumber);

/*!
 *	\brief <h2>Adding a new bookmark item.</h2>
 *
 *	This function adds a new item to the bookmarkmanager.
 *	To keep in mind is that no bookmark item can be added if the max number
 *	of bookmark items is already reached. In this case, "-1" will be returned.
 *	Otherwise the ID of the new added bookmark item will be returned.
 *
 *	\param self EZFront instance
 *	\param in_url URL of bookmark which will be added.
 *				  If in_url == slim_nil, the URL and title of the current
				  displayed content will be added as bookmark.
 *	\param in_title Title of bookmark
 *					If slim_nil, the current page will be added as bookmark.
 *	\param in_description Description of the bookmark
 *	\param in_category Category in which the new bookmark ought to be added
 *	\param in_outCustomValueOne First custom value of the bookmark
 *	\param in_outCustomValueTwo Second custom value of the bookmark
 *	\param in_outCustomValueThree Third custom value of the bookmark
 *
 *	\return ID of the new bookmark or -1 if bookmark could not be added.
 */
slim_int EZBFront_Bookmark_add(hEZFront self, slim_char* in_url,
							   slim_char* in_title, slim_char* in_description,
							   slim_int in_category,
							   slim_char* in_outCustomValueOne,
							   slim_char* in_outCustomValueTwo,
							   slim_char* in_outCustomValueThree);

/*!
 *	\brief <h2>Deleting a bookmark item.</h2>
 *
 *	By calling this function a given bookmark item will be deleted.
 *	Every item within a category is clearly defined by an ID handled by the
 *	bookmarkcategorymanager.
 *
 *	\param self EZFront instance
 *	\param in_id ID of the bookmark which ought to be deleted
 *	\param in_category Category which contains the bookmark
 *
 *	\return success Return true if bookmark item exists in given category.
 *					Otherwise return slim_false.
 */
slim_bool EZBFront_Bookmark_delete(hEZFront self, slim_int in_id,
								   slim_int in_category);

/*!
 *	\brief <h2>Deletes all bookmark items.</h2>
 *
 *	By calling this function all bookmark items will be deleted.
 *
 *	\param self EZFront instance
 */
void EZBFront_Bookmark_deleteAll(hEZFront self);

/*!
 *	\brief <h2>Updating the data of an already added bookmark.</h2>
 *
 *	Each string parameter is optional so that only the data which really should
 *	be updated has to be filled. If "slim_nil" is used, the relevant string is
 *	ignored. But keep in mind that existing parameters with empty content will
 *	be assumed. Excepting the URL is mandatory, and therefore it is not
 *	possible to delete it or update this string with an empty content.
 *	In this case, the URL string will not be updated.
 *
 *	If the bookmark item should be moved into
 *	another category, in_category has to be filled. Otherwise in_category
 *	should be the same as old_category.
 *
 *	\param self EZFront instance
 *	\param inout_id ID of the bookmark which ought to be updated
 *	\param in_url URL of the bookmark which will be updated
 *	\param in_title Title of the bookmark
 *	\param in_description Description of the bookmark
 *	\param in_category Category in which the new bookmark ought to be updated
 *	\param in_categoryOld Previous category in which the bookmark was
 *	\param in_customValueOne First custom value of the bookmark
 *	\param in_customValueTwo Second custom value of the bookmark
 *	\param in_customValueThree Third custom value of the bookmark
 *
 *	\return success If the item with the given ID is not found, slim_false
					will be returned.
 */
slim_bool EZBFront_Bookmark_update(hEZFront self, slim_int* inout_id,
									slim_char* in_url,
									slim_char* in_title,
									slim_char* in_description,
									slim_int in_category,
									slim_int in_categoryOld,
									slim_char* in_customValueOne,
									slim_char* in_customValueTwo,
									slim_char* in_customValueThree);

/*!
 *	\brief <h2>Gets the first bookmark of a category.</h2>
 *
 *	By calling this function the first bookmark item in the given category
 *	will be returned. Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *
 *	\param self EZFront instance
 *	\param out_url URL of the bookmark
 *	\param inout_urlLen Length of the url string
 *	\param out_title Title of the bookmark
 *	\param inout_titleLen Length of the title
 *	\param out_description Description of the bookmark
 *	\param inout_descriptionLen Length of the description
 *	\param in_category Category in which the new bookmark
 *	\param out_customValueOne First custom value of the bookmark
 *	\param inout_customValueOneLen Length of the first custom value
 *	\param out_customValueTwo Second custom value of the bookmark
 *	\param inout_customValueTwoLen Length of the second custom value
 *	\param out_customValueThree Third custom value of the bookmark
 *	\param inout_customValueThreeLen Length of the third custom value
 *
 *	\return ID of the bookmark. If no bookmark is applied to the given
 *			category, "0" is returned.
 */
slim_int EZBFront_Bookmark_getFirst(hEZFront self,
									 slim_char* out_url,
									 slim_int* inout_urlLen,
									 slim_char* out_title,
									 slim_int* inout_titleLen,
									 slim_char* out_description,
									 slim_int* inout_descriptionLen,
									 slim_int in_category,
									 slim_char* out_customValueOne,
									 slim_int* inout_customValueOneLen,
									 slim_char* out_customValueTwo,
									 slim_int* inout_customValueTwoLen,
									 slim_char* out_customValueThree,
									 slim_int* inout_customValueThreeLen);

/*!
 *	\brief <h2>Getting the next bookmark of a category. It increments the
				internal</h2>
 *	pointer to the bookmark list only when *inout_urlLen is greater than 0.
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *
 *	\param self EZFront instance
 *	\param out_url URL of the bookmark
 *	\param inout_urlLen Length of the url string
 *	\param out_title Title of the bookmark
 *	\param inout_titleLen Length of the title
 *	\param out_description Description of the bookmark
 *	\param inout_descriptionLen Length of the description
 *	\param in_category Category in which the new bookmark
 *	\param out_customValueOne First custom value of the bookmark
 *	\param inout_customValueOneLen Length of the first custom value
 *	\param out_customValueTwo Second custom value of the bookmark
 *	\param inout_customValueTwoLen Length of the second custom value
 *	\param out_customValueThree Third custom value of the bookmark
 *	\param inout_customValueThreeLen Length of the third custom value
 *
 *	\return ID of the bookmark. If no bookmark is applied to the given
 *			category or all items have been delivered, "0" is returned.
 */
slim_int EZBFront_Bookmark_getNext(hEZFront self,
									slim_char* out_url,
									slim_int *inout_urlLen,
									slim_char* out_title,
									slim_int* inout_titleLen,
									slim_char* out_description,
									slim_int* inout_descriptionLen,
									slim_int in_category,
									slim_char* out_customValueOne,
									slim_int* inout_customValueOneLen,
									slim_char* out_customValueTwo,
									slim_int* inout_customValueTwoLen,
									slim_char* out_customValueThree,
									slim_int* inout_customValueThreeLen);

/*!
 *	\brief <h2>Getting the bookmark of a category with a given ID.</h2>
 *
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *
 *	\param self EZFront instance
 *	\param in_id ID of the bookmark
 *	\param out_url URL of the bookmark
 *	\param inout_urlLen Length of the url string
 *	\param out_title Title of the bookmark
 *	\param inout_titleLen Length of the title
 *	\param out_description Description of the bookmark
 *	\param inout_descriptionLen Length of the description
 *	\param in_category Category in which the new bookmark
 *	\param out_customValueOne First custom value of the bookmark
 *	\param inout_customValueOneLen Length of the first custom value
 *	\param out_customValueTwo Second custom value of the bookmark
 *	\param inout_customValueTwoLen Length of the second custom value
 *	\param out_customValueThree Third custom value of the bookmark
 *	\param inout_customValueThreeLen Length of the third custom value
 *
 *	\return ID of the bookmark. If no item with the given ID exists, "0" is
 *			returned.
 */
slim_int EZBFront_Bookmark_getNth(hEZFront self, slim_int in_id,
								   slim_char *out_url,
								   slim_int *inout_urlLen,
								   slim_char *out_title,
								   slim_int* inout_titleLen,
								   slim_char* out_description,
								   slim_int* inout_descriptionLen,
								   slim_int in_category,
								   slim_char* out_customValueOne,
								   slim_int* inout_customValueOneLen,
								   slim_char* out_customValueTwo,
								   slim_int* inout_customValueTwoLen,
								   slim_char* out_customValueThree,
								   slim_int* inout_customValueThreeLen);

/*!
 *	\brief <h2>Getting the bookmark item specified by an URL.</h2>
 *
 *	By calling this function all applied categories will be searched after
 *	an item which is specified by a given URL. The first matching will be
 *	returned.
 *
 *	\param self EZFront instance
 *	\param in_url URL of the bookmark which has to be given
 *	\param out_category Category in which the bookmark was located
 *
 *	\return ID of the bookmark or "0" if it was not found.
 */
slim_int EZBFront_Bookmark_getIfExists(hEZFront self, slim_char* in_url,
		 							   slim_int* out_category);

/*!
 *	\brief <h2>Getting the number of bookmark items which are stored in the
 *				given category.</h2>
 *
 *	\param self EZFront instance
 *	\param in_category Category which has to be counted
 *
 *	\see EZBFront_Bookmark_getAllCount
 *
 *	\return number of bookmarks
 */
slim_int EZBFront_Bookmark_getCountInCategory(hEZFront self,
											   slim_int in_category);

/*!
 *	\brief <h2>Getting the number of all bookmarks of all categories.</h2>
 *
 *	\param self EZFront instance
 *	\return number of all bookmarks
 *
 *	\see EZBFront_Bookmark_getCountInCategory
 */
slim_int EZBFront_Bookmark_getAllCount(hEZFront self);

/*!
 *	\brief <h2>Getting the first category.</h2>
 *
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *	Note that different to getting bookmark items, in this case "-1" is
 *	returned, if no category is applied.
 *
 *	\param self EZFront instance
 *	\param inout_categoryName 
 *	\param inout_categoryNameLen Length of the second custom value
 *	\param out_customValueOne First custom value of the category
 *	\param out_customValueTwo Second custom value of the category
 *
 *	\return ID of the category or "-1" if no category is applied.
 */
slim_int EZBFront_Category_getFirst(hEZFront self,
								  	slim_char* inout_categoryName,
									slim_int* inout_categoryNameLen,
									slim_int* out_customValueOne,
									slim_int* out_customValueTwo);

/*!
 *	\brief <h2>Gets next category.</h2>
 *
 *	It increments the internal pointer to the category list only when
 *	inout_categoryName is greater than 0.
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *
 * \param self EZFront instance
 * \param inout_categoryName 
 * \param inout_categoryNameLen Length of the second custom value
 * \param out_customValueOne Third custom value of the bookmark
 * \param out_customValueTwo Second custom value of the category
 * 
 * \return ID of the category or "-1" if no category is applied or the last
 *		   category was delivered.
 */
slim_int EZBFront_Category_getNext(hEZFront self,
								   slim_char* inout_categoryName,
								   slim_int* inout_categoryNameLen,
								   slim_int* out_customValueOne,
								   slim_int* out_customValueTwo);

/*!
 *	\brief <h2>Adding a new category</h2>
 *
 *	By calling this function a new category will be added.
 *	Note that in_categoryName is mandatory.
 *	Otherwise no category will be added.
 *
 *	\param self EZFront instance
 *	\param in_categoryName Name of the new category
 *	\param out_customValueOne First custom value
 *	\param out_customValueTwo Second custom value
 *
 *	\return ID of the new category or "-1" if the category could not be added.
 */
slim_int EZBFront_Category_add(hEZFront self, slim_char* in_categoryName,
							   slim_int out_customValueOne,
							   slim_int out_customValueTwo);

/*!
 *	\brief <h2>Updates an already added category.</h2>
 *
 *	By calling this function a new category will be updated.
 *	Note that in_categoryName is mandatory.
 *	Otherwise no category will be added.

 *	\param self EZFront instance
 *	\param in_id ID of the category which ought to be updated
 *	\param in_categoryName Name of the category
 *	\param out_customValueOne First custom value
 *	\param out_customValueTwo Second custom value
 *
 *	\return success
 */
slim_bool EZBFront_Category_update(hEZFront self, slim_int in_id,
								  slim_char* in_categoryName,
								  slim_int out_customValueOne,
								  slim_int out_customValueTwo);

/*!
 *	\brief <h2>Deleting a category.</h2>
 *
 *	This function deletes a category described by an ID.
 *	If any bookmarks are available in this category, it is possible to move
 *	them in another applied category. This category is described with the
 *	incoming parameter in_move. If the category with ID in_move does not exist,
 *	all bookmarks included by in_categoryID, will be lost.
 *
 *	\param self EZFront instance
 *	\param in_categoryID ID of the category which ought to be deleted.
 *	\param in_move ID of the category all items should be moved to
 *
 *	\return success slim_true will be returned if category is applied.
 *			Otherwise slim_false will be returned.
 */
slim_bool EZBFront_Category_delete(hEZFront self, slim_int in_categoryID,
								   slim_int in_move);

/*!
 *	\brief <h2>Gets the number of applied categories.</h2>
 *
 *	Note that the number of applied categories is not the same as the max
 *	number of available categories. This count describes only the already
 *	created categories.
 *
 *	\param self EZFront instance
 *	\return number of categories
 */
slim_int EZBFront_Category_getCount(hEZFront self);

/*@}*/

/*!
 * \name Downloader
 * <b>Description:</b>
 *	The Downloader manages the downloaded items.		
 */
/*@{*/

/*!
 *	\brief <h2>Adding a download entry</h2>
 *
 *	By calling this function, a download entry is added, i.e. specification of
 *	data that is to be downloaded by NetFront, consisting of MIME type
 *	information and file extensions.
 *
 *	\param self EZFront instance
 *	\param in_mimetype Identifier of the MIME type registered with NetFront.
 *	\param in_extensions List of file extensions (separated by space).
 *	\returns slim_true if successful, slim_false otherwise.
 */
slim_bool EZBFront_addDownloadEntry(hEZFront self, slim_int in_mimetype,
									slim_char* in_extensions);

/*!
 *	\brief <h2>Adding a download entry</h2>
 *
 *	By calling this function, a download entry is added, i.e. specification of
 *	data that is to be downloaded by NetFront, consisting of MIME type
 *	information and file extensions.
 *
 *	\param self EZFront instance
 *	\param in_mimetype MIME type string that will be registered with NetFront.
 *	\param in_extensions List of file extensions (separated by space).
 *	\returns slim_true if successful, slim_false otherwise.
 */
slim_bool EZBFront_addDownloadEntryWithMIMERegistration(hEZFront self,
													slim_char* in_mimetype,
													slim_char* in_extensions);

/*!
 *	\brief <h2>Getting the identifier of the first download entry.</h2>
 *	Used to enumerate all entries.
 *
 *	\param self EZFront instance
 *	\returns identifier of the first download entry.
 *			 May be used to obtain entry data.
 */
slim_int EZBFront_getFirstDownloadEntry(hEZFront self);

/*!
 *	\brief <h2>Getting the identifier of the next download entry
 *	Used to enumerate all entries.</h2>
 *
 * \param self EZFront instance
 * \returns identifier of the next download entry
 *		May be used to obtain entry data.
 */
slim_int EZBFront_getNextDownloadEntry(hEZFront self);

/*!
 *	\brief <h2>Getting data associated with the download entry.</h2>
 *
 *	Download entry specifies what mimetype/suffix combinations
 *	will be downloaded by NetFront after selecting associated anchor.
 *
 *	\param self EZFront instance
 *	\param out_mimetype buffer to be filled in with MIME type information
 *	\param inout_mimetypelen length of the buffer for MIME information
 *	\param out_suffix buffer to be filled in with suffix (file extension)
 *	\param inout_suffixlen length of the suffix buffer
 */
void EZBFront_getDownloadEntryData(hEZFront self,
									 slim_char* out_mimetype,
									 slim_int* inout_mimetypelen,
									 slim_char* out_suffix,
									 slim_int* inout_suffixlen);

/*!
 *	\brief <h2>Getting the identifier of the first downloaded item.</h2>
 *
 *	Used to enumerate all items.
 *
 *	\param self EZFront instance
 *	\returns identifier of the first downloaded item.
 *						May be used to obtain item data.
 */
slim_int EZBFront_getFirstDownloadItem(hEZFront self);

/*!
 *	\brief <h2>Getting the identifier of the next downloaded item.</h2>
 *
 *	Used to enumerate all items.
 *
 *	\param self EZFront instance
 *	\returns identifier of the next downloaded item.
 *		May be used to obtain item data.
 */
slim_int EZBFront_getNextDownloadItem(hEZFront self);

/*!
 *	\brief <h2>Getting data associated with the downloaded item.</h2>
 *
 *	Download item specifies to what file the data is downloaded,
 *	what is the url where the data is retrieved from,
 *	what is the MIME type of the downloaded data,
 *	what are the total and current lengths.
 *
 *	\param self EZFront instance
 *	\param out_url buffer to be filled in with URL information
 *	\param inout_urllen length of the buffer for URL information
 *	\param out_mimetype buffer to be filled in with MIME type information
 *	\param inout_mimetypelen length of the buffer for MIME information
 *	\param out_filename buffer to be filled in with filename
 *	\param inout_filenamelen length of the buffer for filename information
 *	\param out_totallength total length of the downloaded item
 *	\param out_currentlength currently downloaded length of the item
 */
void EZBFront_getDownloadItemData(hEZFront self,
									slim_char* out_url,
									slim_int* inout_urllen,
									slim_char* out_mimetype,
									slim_int* inout_mimetypelen,
									slim_char* out_filename,
									slim_int* inout_filenamelen,
									slim_int* out_totallength,
									slim_int* out_currentlength);

/*!
 *	\brief <h2>Stop downloading of the indicated item.</h2>
 *
 *	\param self EZFront instance
 *	\param in_downloaditem identifier of the item to be stopped.
 */
void EZBFront_stopDownloadItem(hEZFront self, slim_int in_downloaditem);

/*!
 *	\brief <h2>Deleting the indicated item.</h2>
 *
 *	\param self EZFront instance
 *	\param in_downloaditem identifier of the item to be deleted.
 */
void EZBFront_deleteDownloadItem(hEZFront self, slim_int in_downloaditem);

/*!
 *	\brief <h2>Resuming download of the indicated item.</h2>
 *
 * \param self EZFront instance
 * \param in_downloaditem identifier of the item to be downloaded.
 *
 * \returns error code
 */
slim_int EZBFront_startDownloadItem(hEZFront self, slim_int in_downloaditem);

/*!
 *	\brief <h2>Setting Download filename</h2>
 *
 *	By calling this function, the pointer is set to a filename where the
 *	current item is to be downloaded to.
 *	To be used only from the registered callback function!!!
 *
 *	\param self EZFront instance
 *	\param in_filename filename where the item is to be stored to.
 *	\returns SLIM_E_OK if the filename has been set
 */
slim_int EZBFront_setDownloadFileName(hEZFront self, slim_char* in_filename);

/*!
 *	\brief <h2>Getting filename where the current item is to be downloaded to.
 *		   </h2>
 *
 *	To be used only from the registered callback function!!!
 *
 *	\param self EZFront instance
 *	\param out_filename buffer to be filled in with filename
 *	\param inout_filenamelen length of the buffer for filename information
 */
void EZBFront_getDownloadFileName(hEZFront self, slim_char* out_filename,
								  slim_int* inout_filenamelen);

/*!
 *	\brief <h2>Getting filename where the current item is to be downloaded to.
 *		   </h2>
 *
 *	\param self EZFront instance
 *	\param in_pix id of the download item
 *	\param out_filename buffer to be filled in with filename
 *	\param inout_filenamelen length of the buffer for filename information
 */
void EZBFront_getDownloadFileNameByPix(hEZFront self, slim_pix in_pix,
									   slim_char* out_filename,
									   slim_int* inout_filenamelen);

/*!
 *	\name Scheme Manager
 *	<b>Description:</b>
 *	The Scheme Manager manages the list of schemes,
 *	upon encountering of which the associated callback function
 *	has to be called.		
 */
/*@{*/

/*!
 *	\brief <h2>Registering an URL scheme</h2>
 *
 *	By calling this function an URL scheme is registererd and the callback
 *	function that will be called once the scheme will be encountered in the
 *	anchor tag.
 *
 *	\param self EZFront instance
 *	\param in_arg An argument to be passed to the in_proc when it is called.
 *	\param in_proc The callback procedure.
 *	\param in_scheme The scheme to be registered.
 *
 *	\returns slim_true if successful, slim_false otherwise
 */
slim_bool EZBFront_addScheme(hEZFront self, void* in_arg,
									 EZBFront_CB_scheme in_proc,
									 slim_char* in_scheme);

/*!
 *	\brief <h2>Unregistering an URL scheme.</h2>
 *
 * \param self EZFront instance
 * \param in_scheme The scheme to be unregistered.
 */
void EZBFront_removeScheme(hEZFront self, slim_char* in_scheme);
/*@}*/

/*!
 *	\name Cookie Manager
 *	<b>Description:</b>
 *	This collection of API functions makes necessary services
 *	for cookiehandling available. Optionally it is possible to
 *	load and save cookie data from or to disc. On the other hand
 *	it is also possible to get or set just buffers which contain
 *	cookie data in a CSV format.
 */

/*@{*/

/*!
 *	\brief <h2>Getting all cookies handled by the browser.</h2>
 *
 *	For each cookie a callback function is used to give the data to UI.
 *	In this case the following typedef is used:
 *	typedef void (*EZBFront_CB_cookie)
 *
 *	\param self EZFront instance
 *	\param in_arg parameter passed for callback function
 *	\param in_proc callback function pointer
 */
void EZBFront_Cookies_enumAll(hEZFront self, void* in_arg,
							  EZBFront_CB_cookie in_proc);

/*!
 *	\brief <h2>Getting the cookie buffer from the browser.</h2>
 *
 *	By calling this function all cookie data will be saved in a stream.
 *	Keep in mind that the buffer can only be filled if memory was allocated
 *	before. So it is necessary to call this function two times.
 *	First to find out the length of the buffer and second to fill the
 *	buffer with data.
 *
 * \param self EZFront instance
 * \param out_buf outgoing buffer with string in TSV format
 * \param inout_bufLen Length of outgoing buffer
 */
void EZBFront_Cookies_saveToBuffer(hEZFront self, slim_char* out_buf,
								slim_int* inout_bufLen);

/*!
 *	\brief <h2>Setting a cookie buffer.</h2>
 *
 *	By calling this function a string containing a cookie data stream
 *	in TSV format will be send to the browser core.
 *
 *	\param self EZFront instance
 *	\param in_buf buffer with string in TSV format
 *	\param in_bufLen Length of buffer
 */
slim_bool EZBFront_Cookies_loadFromBuffer(hEZFront self, slim_char* in_buf,
									slim_int in_bufLen);

/*!
 *	\brief <h2>Loading cookie data from file</h2>
 *
 *	This function loads a cookie buffer string from a file and gives it
 *	to the browser core. The name of the cookie file will be taken
 *	from the securefilemanager, if in_filename points to slim_nil.
 *	Otherwise the path included in in_filename is used
 *	to load the cookies from file.
 *
 *	\param self EZFront instance
 *	\param in_filename optional filename
 */
void EZBFront_Cookies_loadFromFile(hEZFront self, slim_char* in_filename);

/*!
 *	\brief <h2>Saving cookie data to file.</h2>
 *
 *	This function gets the cookie buffer from the browser core
 *	and saves it to a file.
 *	The name of the cookie file is also handled by the settingsmanager.
 *	If "slim_nil" is used for in_filename, the cookiemanager tries to
 *	use the filename saved in the settingsmanager.
 *
 *	\param self EZFront instance
 *	\param in_filename optional paramter.
 */
void EZBFront_Cookies_saveToFile(hEZFront self, slim_char* in_filename);

/*!
 *	\brief <h2>Deleting one selected cookie.</h2>
 *
 *	By calling this function one selected cookie item will be deleted.
 *	To describe the cookie, all parameter have to be filled.
 *
 *	\param self EZFront instance
 *	\param in_name name of the cookie
 *	\param in_value value of the cookie
 *	\param in_domain domain of the cookie
 *	\param in_path path of the cookie
 *
 *	\returns count of deleted cookies
 */
slim_int EZBFront_Cookies_delete(hEZFront self, slim_char* in_name,
								 slim_char* in_value, slim_char* in_domain,
								 slim_char* in_path);

/*!
 *	\brief <h2>Deleting all handled cookies.</h2>
 *
 *	By calling this function all cookies handled by the browser are cleared.
 *
 *	\param self EZFront instance
 */
void EZBFront_Cookies_deleteAll(hEZFront self);

/*!
 *	\brief <h2>Deleting all handled cookies and delete file.</h2>
 *
 *	By calling this function all cookies handled by the browser are cleared.
 *	Also the file described in "in_filename" will be deleted.
 *	To clear the cooie buffer only, use "slim_nil" for the parameter
 *	"in_filename".
 *
 *	\param self EZFront instance
 *	\param in_filename path inclusive filename
 */
void EZBFront_Cookies_clearAndDeleteFile(hEZFront self,
										 slim_char* in_filename);
/*@}*/
#ifdef EBL_USE_WEBDATA_MANAGER
TWebDataManager* EZBFront_getWebDataManager(hEZFront self);
#endif
slim_pix EZBFront_VisitManager_getFirstVisitString(hEZFront self,
												   slim_char *out_buf,
												  slim_int *out_buflen);
slim_pix EZBFront_VisitManager_getNextVisitString(hEZFront self,
												  slim_pix in_pix,
												  slim_char *out_buf,
												  slim_int *out_buflen);
void EZBPanel_getControlInfo(hEZPanel self, TAWSControl in_control, TAWSControlInfo *out_info);

#ifdef EZB_USE_DRAWATONCE

/*!
 * \name Draw at once
 * <b>Description:</b>
 */

/*@{*/

 /*!
 *	\brief <h2>enable draw at once feature</h2>
 *
 *	\param self EZFront instance
 *	\param in_enable enable or disable this feature
 */
void EZBFront_EnableDrawAtOnce(hEZFront self,slim_bool in_enable);
/*@}*/
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
void EZBFront_webdataRemoveMasterKey(hEZFront self);
#endif

#ifdef STB_PATCHES_122
hEZPanel EZBFront_getCurrentPanel(hEZFront self);
#endif

#ifdef __cplusplus
}
#endif
#endif
