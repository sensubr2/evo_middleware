/*
	ebl.h
	Copyright(c) 2005-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef _EBL_H_
#define _EBL_H_

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/brwlib.h>
#include <slim/hbbtv/oipfpeer.h>
#include <slim/config/stb_patches.h>

#ifdef STB_PATCHES_113
#include "eblversion.h"
#endif

#ifdef EBL_USE_OLD_API
#error "The OLD API is obsolete and should not be used for new projects"
#include "ezfront.h"
#endif /* EBL_USE_OLD_API */

#include <ebl/config/eblconfig.h>
#include "eblsettings.h"
/*#include "eblapimapping.h"*/

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
#include <slim/app/plginmgr.h>
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

SLIM_BEGIN_C_LINKAGE

/*!
 *	\name API Version
 *
 *	<b>Description:</b>
 *	The definition EBL_C_API_VERSION reflects the current state of the EBL API
 *	Version. This definition should help to identify the different EBL versions.
 */
/*@{*/

#define EBL_C_API_VERSION		20070910
#ifdef SLIM_CONFIG_USE_WIDGET
#define WIDGET_PANE_TYPE 100
#endif /* SLIM_CONFIG_USE_WIDGET */
/*@}*/

#ifdef STB_PATCHES_WIDGET
#define BORDER_WIDTH 20
#endif /* STB_PATCHES_WIDGET */

/*!
 *	\name Typedefs
 *	<b>Description:</b>
 *	Type definitions comprise two main abstractions used throughout EBL
 *	code. <b>hEBL</b> presents the browser object and is the main component
 *	that is responsible for communicating with the User Interface available on
 *	the platform.
 *	EBL supports multiple panels, i.e. multiple tab browsing.
 *	<h2>hEBLPanel</h2> presents the object for each window handled by EBL.
 *	There is a set of EBLPanel functions that enable various settings as well
 *	as directing the EBLPanel to perform certain action.
 *
 *	\see EBL_initialize
 *	\see EBL_finalize
 *	\see EBL_createPanel
 *	\see EBL_createCustomPanel
 *	\see EBLPanel_delete
 */
/*@{*/
typedef slim_handle EBLObject;
typedef EBLObject hEBL;
typedef EBLObject hEBLPanel;

#ifdef EBL_USE_JS_DEBUGGER
typedef EBLObject hEBLJSDebugger;
typedef EBLObject hEBLJSDebuggerFileEntry;
typedef EBLObject hEBLJSDebuggerPanelEntry;
typedef EBLObject hEBLJSDebuggerErrorEntry;
#endif

#ifdef EBL_USE_GEOLOCATION_MANAGER
typedef EBLObject hEBLGeolocationManager;
typedef EBLObject hEBLGeolocationTaskInfo;
#endif

#ifdef EBL_USE_MEDIAPLAYER_MANAGER
typedef EBLObject hEBLMediaPlayerManager;
#endif

/*@{*/

/*!
 *	\name Typedef'ed enumerations.
 *	<b>Description:</b>
 *	These section defines enumerations used by EBL API.
 */
/*@{*/

typedef enum EBLStates_
{
	EBL_E_STATE_RUNNING = 0,	/*!< Running state of EBL */
	EBL_E_STATE_STOPPING,		/*!< Stopping state of EBL */
	EBL_E_STATE_SUSPENDED		/*!< Suspended state of EBL */

} EBLStates;

typedef enum EBLINIStates_
{
	EBL_MSG_INI_DEFAULT         = 0x0,		/*!< Default initialization message */
	EBL_ERR_INI					= 0x1,		/*!< Initialization error */
	EBL_MSG_CREATE_BAK			= 0x10,		/*!< Created backup message */
	EBL_MSG_CREATE_INI			= 0x100,	/*!< Created ebl.ini */
    EBL_MSG_CURRUPT_INI			= 0x1000,	/*!< Corrupt initialization file message */
	EBL_MSG_ATTR_INI     		= 0x10000,	/*!< Attribute initialization message */
	EBL_MSG_PARSE               = 0x100000	/*!< Parsing message */
}EBLINIStates;

#ifdef MEMORY_CRISIS_STB_PATCHES
typedef enum EBLADVTOOLFLAG_
{
	EBL_ADV_TOOL_DEFAULT            = 0x0,     
	EBL_ADV_TOOL_MEM_CRISIS_HDL     = 0x1,
	EBL_ADV_TOOL_MEM_PICK_INFO     	= 0x10	
}EBLADVTOOLFLAG;
#endif /* MEMORY_CRISIS_STB_PATCHES */

/*!
 *	\brief <h2>Callback status</h2>
 *
 *	This enumeration is used in the command passing mechanism from NF core 
 *	to EBL and later to the UI.
 */
typedef enum EBLCallbackStatus_
{
	EBL_E_MSG_OK,					/*!<EBL should reply to command directly
										without executing default behaviour.*/
	EBL_E_MSG_DEFAULT,				/*!<EBL should execute default behaviour.*/
	EBL_E_MSG_WAIT,					/*!<EBL should not execute default
										behaviour and should not send a reply. The
										command is	finalized by EBL,therefore
										the application has to store it.*/
	EBL_E_MSG_DEFAULT_WAIT			/*!<EBL should execute default behaviour,
										but should not send a reply.
										The command is finalized by EBL,
										therefore the application has to store
										them. */
} EBLCallbackStatus;

/*!
 *	\brief <h2>Download notification</h2>
 *
 *	 This enumeration is used to inform about the state of the download.
 */
typedef enum EBLDownloadNotification_
{
	EBL_E_DOWNLOAD_NEW,			/*!<New DownloadItem has been started.*/
	EBL_E_DOWNLOAD_PROGRESS,	/*!<Progress of the DownloadItem.*/
	EBL_E_DOWNLOAD_COMPLETED,	/*!<DownloadItem has been completed.*/
	EBL_E_DOWNLOAD_UPDATELIST,	/*!<The list should be updated.*/
	EBL_E_DOWNLOAD_AGAIN_ERR	/*!<Download fails.*/
} EBLDownloadNotification;

/*!
 *	\brief <h2>Wrapping mode</h2>
 *
 *	This enumeration presents the wrapping mode the browser is using
 *	to display a web site.
 *
 *	\see EBLPanel_setWrapMode
 */
typedef enum EBLWrapMode_
{
	EBL_E_WRAP_AS_IS,			/*!<Desktop mode. Rendered as on the PC with
									use of scrollbars.*/
	EBL_E_WRAP_JUSTFIT,			/*!<JustFit mode. 
									-Images scaled down to fit the screen width
									-Tables scaled down to fit the screen width
									 without changing layout*/
	EBL_E_WRAP_SMARTFIT			/*!<SmartFit mode.
									-Images scaled down to fit the screen width
									-Tables split vertically and scaled down to
									 fit the screen width 

	More info at: http://www.access.co.jp/develop/en/tips01.html
	or in smartjustfit.pdf.
*/
} EBLWrapMode;

/*!
 *	\brief <h2>Browsing mode</h2>
 *
 *	This enumeration is used to set the browsing mode. Default modus is set to
 *	EBL_E_BROWSING_FULL. Alternatives are EBL_E_BROWSING_TEXT and
 *	EBL_E_BROWSING_RAPID. To enable a browsing mode, use
 *	"void EBLPanel_setBrowsingMode(hEBLPanel self, EBLBrowsingMode in_mode)".
 *	Keep in mind that this setting is a default preference. Therefore only the
 *	current panel will be updated.
 *
 *	\see EBLPanel_setBrowsingMode
 */
typedef enum EBLBrowsingMode_
{
	EBL_E_BROWSING_FULL,		/*!<Full browsing.*/
	EBL_E_BROWSING_TEXT,		/*!<Text-only browsing.*/
	EBL_E_BROWSING_RAPID,		/*!<Rapid browsing: first full text, then images.*/
	EBL_E_BROWSING_SIMPLE		/*!<Simple browsing.*/

} EBLBrowsingMode;

/*!
 *	\brief <h2>Doctype mode</h2>
 *
 *	This enumeration is used to set the doctype  mode. Default modus is set to
 *	EBL_E_DOCTYPEMODE_AUTO. Alternatives are EBL_E_DOCTYPEMODE_QUIRKS,
 *	EBL_E_DOCTYPE_ALMOST_STANDARDS and EBL_E_DCOTYPEMODE_FULL_STANDARDS.
 *	To enable a browsing mode, use
 *	"void EBLPanel_setDoctypeMode(hEBLPanel self, EBLDoctypeMode in_mode)".
 *
 *	\see EBLPanel_setDoctypeMode
 */
typedef enum EBLDoctypeMode_
{
	EBL_E_DOCTYPEMODE_AUTO,				/*!< Default: automatic doctype mode */
	EBL_E_DOCTYPEMODE_QUIRKS,			/*!< Quirks mode - backwards compatibility*/
	EBL_E_DOCTYPEMODE_ALMOST_STANDARDS,	/*!< Almost standards mode - strict mode */
	EBL_E_DOCTYPEMODE_FULL_STANDARDS	/*!< Standards mode */

} EBLDoctypeMode;

/*!
 *	\brief <h2>Text size</h2>
 *
 *	The elements of this enumeration describe text size of current tab. 
 */
typedef enum EBLFontSizeId_
{
	EBL_E_TEXTSIZE_EXTRASMALL,	/*!< Extra small font size */
	EBL_E_TEXTSIZE_SMALL,		/*!< Small font size */
	EBL_E_TEXTSIZE_MEDIUM,		/*!< Medium font size */
	EBL_E_TEXTSIZE_LARGE,		/*!< Large font size */
	EBL_E_TEXTSIZE_EXTRALARGE	/*!< Extra large font size */

} EBLFontSizeId;

/*!
 *	\brief <h2>Status of file operations</h2>
 *
 *	The elements of this enumeration describe file operations. 
 */
typedef enum EBLReadWrite_
{
	EBL_E_RW_OPEN_READ,			/*!<Archive has to be opened for reading.*/
	EBL_E_RW_OPEN_WRITE,		/*!<Archive has to be opened for writing.*/
	EBL_E_RW_READ,				/*!<Callback wants to read to buffer from
									archive.*/
	EBL_E_RW_WRITE,				/*!<Callback wants to write a buffer to
									archive.*/
	EBL_E_RW_CLOSE				/*!<Archive has to be closed.*/

} EBLReadWrite;

/*!
 *	\brief <h2>Control panel handling</h2>
 *
 *	This enumeration is used to control panel handling.
 */
typedef enum EBLUIPanelNotification_
{
	EBL_E_UI_PANEL_NEW,			/*!<New Panel has been created.*/
	EBL_E_UI_PANEL_DELETE,		/*!<Panel has been deleted.*/
	EBL_E_UI_PANEL_ACTIVATE,	/*!<Panel has been activated.*/
	EBL_E_UI_PANEL_TITLE_URL,	/*!<Information about title and url is ready*/
	EBL_E_UI_PANEL_PERCENTAGE,	/*!<Information about download progress.*/
	EBL_E_UI_PANEL_BUTTONS		/*!<Buttons have to be updated.*/

} EBLUIPanelNotification;

/*!
 *	\brief <h2>Navigation buttons</h2>
 *
 *	This enumeration is used to control the navigation buttons.
 */
typedef enum EBLUINavigationButtons_
{
	EBL_E_BUTTON_NEXT_ENABLED = 0x00000001,		/*!< Forward button enabled */
	EBL_E_BUTTON_PREV_ENABLED = 0x00000002,		/*!< Backward button enabled */
	EBL_E_BUTTON_RELOAD_ENABLED = 0x00000004,	/*!< Page reload button enabled */
	EBL_E_BUTTON_STOP_ENABLED = 0x00000008		/*!< Stop page loading button enabled */

} EBLUINavigationButtons;
 
/*!
 *	\brief <h2>Cookie handling</h2>
 *
 *	This enumeration is used to control cookie handling.
 */
typedef enum EBLAcceptCookies_
{
	EBL_E_ACCEPT_COOKIES_ASK = 0,		/*!<EBL should ask for acceptance.*/
	EBL_E_ACCEPT_COOKIES_ALWAYS,		/*!<EBL should never accept cookies.*/
	EBL_E_ACCEPT_COOKIES_NEVER			/*!<EBL should always accept cookies.*/

} EBLAcceptCookies;

/*!
 *	\brief <h2>Popup blocker</h2>
 *
 *	This enumeration is used to control the popup blocking.
 */
typedef enum EBLBlockPopups_
{
	EBL_E_BLOCK_NO_POPUP = 0,	/*!<EBL doesn't block popups*/
	EBL_E_BLOCK_ALL_POPUPS,		/*!<EBL blocks all popups*/		
	EBL_E_BLOCK_UNWANTED_POPUPS	/*!<EBL blocks only unwanted popups,
									e.g. popups created automatically
									without link*/
} EBLBlockPopups;

/*!
 *	\brief <h2>WML Buttons support</h2>
 *
 *	 This enumeration is used to when informing about WML Buttons updates.
 */
typedef enum EBLWMLButtons_
{
	EBL_E_WML_BUTTONS_ADD = 0,	/*!<A new button has to be added.*/
	EBL_E_WML_BUTTONS_DELETEALL	/*!<All buttons have to be deleted
									(the page is unloaded).*/
} EBLWMLButtons;

/*!
 *	\brief <h2>Reload Modes</h2>
 *
 *	This enumeration is used to set the reload mode.
 *	The default mode is set to EBL_E_RELOAD_NORMAL.
 */
typedef enum EBLReloadModes_
{
	EBL_E_RELOAD_NORMAL = 0,	/*!< Checks for changes on the page and reloads */
	EBL_E_RELOAD_FORCE,			/*!< Reloads from whole page from the server */
	EBL_E_RELOAD_WEAK			/*!< First checks the server */

} EBLReloadModes;

/*!
 *	\brief <h2>Thread Local Storage modes</h2>
 *
 *	This enumeration is used for controlling the TLS callback function.
 */
typedef enum EBLTLSModes_
{
	EBL_E_TLS_INIT = 0, /*!< Initialize mode of thread local storage */
	EBL_E_TLS_FINALIZE,	/*!< Finalize mode of thread local storage */
	EBL_E_TLS_SET,		/*!< Set mode of thread local storage */
	EBL_E_TLS_GET		/*!< Get mode of thread local storage */

} EBLtlsModes;

typedef enum EBLTextBoxType_
{
	EBL_E_TEXTBOX_TYPE_AREA = 1,	/*!< Multiline textbox */
	EBL_E_TEXTBOX_TYPE_FIELD = 2,	/*!< Regular textfield type */
	EBL_E_TEXTBOX_TYPE_PASSWORD = 4	/*!< Password type textbox */

} EBLTextBoxType;

typedef enum EBLTextBoxUsage_
{
	EBL_E_TEXTBOX_USAGE_NONE = 0,		/*!< No textbox usage */
	EBL_E_TEXTBOX_USAGE_URL = 1,		/*!< Textbox used for URL */
	EBL_E_TEXTBOX_USAGE_ZEN_KANA,		/*!< Textbox used for zen kana */
	EBL_E_TEXTBOX_USAGE_HAN_KANA,		/*!< Textbox used for han kana */
	EBL_E_TEXTBOX_USAGE_ALPHA,			/*!< Textbox used for alphanumeric characters */
	EBL_E_TEXTBOX_USAGE_NUM,			/*!< Textbox used for numbers */
	EBL_E_TEXTBOX_USAGE_ZEN_KATAKANA,	/*!< Textbox used for zen katakana */
	EBL_E_TEXTBOX_USAGE_PHONENUMBER,	/*!< Textbox used for phonenumber */
	EBL_E_TEXTBOX_USAGE_EMAILADDR,		/*!< Textbox used for email address */
	EBL_E_TEXTBOX_USAGE_NUMERIC,		/*!< Textbox used for numerical characters */
	EBL_E_TEXTBOX_USAGE_DECIMAL,		/*!< Textbox used for decimal numbers */
	EBL_E_TEXTBOX_USAGES				/*!< Number of usages */

} EBLTextBoxUsage;

typedef enum EBLTextBoxResult_
{
	EBL_E_TEXTBOX_RESULT_CANCEL = 0,	/*!< Textbox has been canceled */
	EBL_E_TEXTBOX_RESULT_OK,			/*!< Textbox input has been accepted */
	EBL_E_TEXTBOX_RESULT_ABORT,			/*!< Textbox has been aborted */
	EBL_E_TEXTBOX_RESULTS				/*!< Number of results */

} EBLTextEditorResult;

typedef enum EBLScrollType_
{
	EBL_E_SCROLLTYPE_VERTICAL = 0,	/*!< Vertical scroll */
	EBL_E_SCROLLTYPE_HORIZONTAL		/*!< Horizontal scroll */

} EBLScrollType;

typedef enum EBLSwiftNaviType_
{
	EBL_E_SWIFTNAVI_TYPE_NORMAL = 0,	/*!< Swift navigation mode */
	EBL_E_SWIFTNAVI_TYPE_SMOOTH_DRAG,	/*!< Smooth drag mode */
	EBL_E_SWIFTNAVI_TYPE_SMART_NAVI,	/*!< Smart navigation mode */
	EBL_E_SWIFTNAVI_TYPES				/*!< Number of types */
} EBLSwiftNaviType;

#define EBLPANEL_U 0x00000000	  /*panel type unknown */
#define EBLPANEL_N 0x00000001	  /*panel type normal */
#define EBLPANEL_W 0x00000010	  /*panel type widget */
#define EBLPANEL_H 0x00000100	  /*panel type hbbtv */

#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
struct TEBLCookiePairValue_ {
	
	slim_char* name;
	slim_char* value;
};

typedef struct TEBLCookiePairValue_ TEBLCookiePairValue;
#endif /*STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/


/*@}*/

/*!
 *	\name Structures
 *	<b>Description:</b>
 *	The following structures are used by callback functions.
 *	These event structures are filled by EBL and have
 *	to be analyzed by the UI application.
 */
/*@{*/

/*!
 *	\brief Callback function type EBL_onMallocType
 *
 *	This callback function is used during initialization to create the heap.
 *	All the memory management happens on the heap.
 *
 *	\param size amount of memory to be allocated. A parameter of
				EBL_initialize
 */
typedef void* (*EBL_onMallocType)(slim_int size);

/*!
 *	\brief Callback function type EBL_onFreeType
 *
 *	This callback function corresponds to the malloc procedure and is called
 *	during finalization to destroy the heap.
 *
 *	\param arg pointer to the memory block to be freed. arg is the value
 *			   returned by EBL_onMallocType.
 */
typedef void (*EBL_onFreeType)(void* arg);

/*!
 *	\brief Callback function type EBL_onReallocType
 *
 *	This callback function corresponds to malloc procedure and is called
 *	during finalization to destroy the heap.
 *
 *	\param arg pointer to the memory block to be freed. arg is the value
 *			   returned by EBL_onMallocType.
 */
typedef void* (*EBL_onReallocType)(void* arg, slim_int size);

/*!
 *	\brief <h2>Environment Settings</h2>
 *
 *	This structure contains preferences for the browser's environment.
 */

typedef struct sEBLEnvironmentPrefs_
{
	slim_char			*iniPath;			/*!< string with the environment preferences path */
	slim_char			*platformSeparator;	/*!< platform specific path separator */
	slim_char			*platformLinefeed;	/*!< platform specific line feed character(s) */

	slim_bool			wirelessProfile;	/*!< wireless profile enabled/disabled */
	EBL_onMallocType	mallocProc;			/*!< handle to memory allocation function used
												 during initialization*/
	EBL_onFreeType		freeProc;			/*!< handle to memory free function */

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

	void				*heap;		/*!< pointer to the allocated heap */
	slim_int			heapSize;	/*!< size of the allocated heap */

#ifdef SLIM_CONFIG_MOD_MEMORY

		slim_int			tankMemoryMaxTotalBytes;	/*!< maximum total bytes of tank memory */
		slim_int			tankMemoryMinSubTankBytes;	/*!< minimum bytes of sub tank memory */
		slim_bool			tankMemoryAutoExtend;		/*!< if memory should extend automatically */
		EBL_onReallocType	reallocProc;				/*!< function pointer to reallocate process */

#endif /* SLIM_CONFIG_MOD_MEMORY */
#endif /* ! SLIM_CONFIG_MEMORY_ALTERNATIVE */
		slim_bool			memmap_optional;	/*!< indicator whether memmap is optional */
	
} sEBLEnvironmentPrefs;

/*!
 *	\brief <h2>URL and Title</h2>
 *
 *	This structure contains information about URL and title.
 */
typedef struct sEBLTitleURL_
{
	slim_char	*title;	/*!< string carrying the title of the URL */
	slim_char	*url;	/*!< string carrying the URL itself */

} sEBLTitleURL;

/*!
 *	\brief <h2>Sending UI events</h2>
 *
 *	This structure is used in UIControl callback function.
 */
typedef struct sEBLUIEvent_
{
	EBLUIPanelNotification	fID;/*!<ID of the requested operation.*/
	slim_int	fPanelIndex;	/*!<ID of the affected panel.*/
	hEBLPanel	fPanel;			/*!<Handle of the affected panel.*/
	union
	{
		slim_int fPercentage;	/*!<Information about the load progress.
									Valid only for
									fID = EBL_E_UI_PANEL_PERCENTAGE*/
		slim_int fButtons;		/*!<Information about the buttons to be
									enabled. Valid only for
									fID = EBL_E_UI_PANEL_BUTTONS*/
		sEBLTitleURL fURLTitle;	/*!<Information about title and URL*/
	}u;

} sEBLUIEvent;

/*!
 *	\brief <h2>Sending Downloader event</h2>
 *
 *	 This structure is used in Downloader callback function.
 */
typedef struct sEBLDownloaderEvent_
{
	EBLDownloadNotification	fID;		/*!<ID of the requested operation.*/
	slim_int				fItem;		/*!<ID of the affected download item.*/
	slim_char				*fFilename; /*!<filename download item.*/
	slim_char				*fURL;		/*!<Requested URL download item.*/
	slim_int				totallen;	/*!<Total length of the download item.*/
	slim_int				currentlen; /*!<Current length of the download item.*/
	slim_int				state;		/*!<Current state of the download item.*/

} sEBLDownloaderEvent;

/*!
 *	\brief <h2>Sending WML Buttons event</h2>
 *
 *	 This structure is used when informing about the WML button updates.
 */
typedef struct sEBLWMLButtonEvent_
{
	EBLWMLButtons	fID;		/*!<ID of the requested operation.*/
	slim_int		fArg;		/*!<argument to be passed to
									EBL_WML_enterButton.*/
	slim_char*		fLabel;		/*!<text for the button*/
	slim_int		fLen;		/*!<length of the text for the button*/
	slim_int		fType;		/*!<one of WMLDoElementType values
									as specified in wmlpmake.h*/
	slim_bool fOptional;		/*!<indication whether the button is optional*/

} sEBLWMLButtonEvent;

/*!
 *	\brief <h2>Sending input field event</h2>
 *
 *	 This structure is used when a platform input field should be opened.
 */
typedef struct sEBLFepParam_
{
	slim_char	*fTemplate;				/*!< template string */
	slim_int	fCharset;				/*!< charset parameter */
	slim_int	fMaxLength;				/*!< maximum length of strings acceptable */
	slim_char	*fFormat;				/*!< string format restriction */

	slim_int	fTextBoxCompoType;		/*!< type of text box component */
	slim_int	fTextBoxCompoUsage;		/*!< text box component usage*/

	slim_int	fEchoChar;				/*!< character number which the input is echoed as, 
											 or 0 for no echo */
	slim_int	fSelectedRangeStart;	/*!< position of the beginning of the selected
											 range */
	slim_int	fSelectedRangeEnd;		/*!< position of the end of the selected range */
	slim_int	fSelectedRangeDirection;/*!< direction of the selected range */
	TRect		fTextBoxCompoRect;		/*!< rectangle which describes the text box component */

	slim_int	fFontID;				/*!< ID of used font cast from AWSFont */
	slim_int	fFlag;					/*!< parameter flag */
	slim_opaque fFormInputCtrl;			/*!< form input control */

} sEBLFepParam;

/*!
 *	\brief <h2>Struct containing data related to a plug in.</h2>
 *
 *	This structure is used when informing about registered plug ins inside
 *	NetFront Core. It contains data related to one special plug in.
 */
typedef struct sEBLPlugin_
{
	slim_char	*fName;				/*!< string with plugin name */
	slim_int	fNameLen;			/*!< length of name string */
	slim_char	*fMimetype;			/*!< string carrying mime type */
	slim_int	fMimetypeLen;		/*!< mime type string length */
	slim_char	*fDescription;		/*!< string with plugin description */
	slim_int	fDescriptionLen;	/*!< description string length */
	slim_bool	fActive;			/*!< indication whether the plugin is active or not */
	void		*fRegisterFunction;	/*!< pointer to plugin registration function */
} sEBLPlugin;

/*!
 *	\brief <h2>Struct containing data related to a certificate.</h2>
 *
 *	This structure is used when informing about registered certificates inside
 *	NetFront Core. It contains data related to one special certificate.
 */
typedef struct sEBLCertificate_
{
	slim_char*	fName;							/*!< string containing certificate's name */
	slim_int	fNameLen;						/*!< length of the certificate's name */
	slim_int	fPurposes;						/*!< usage of the certificate */
	slim_char*	fSerialNumber;					/*!< string containing certificate's serial number */
	slim_int	fSerialNumberLen;				/*!< length of the certificate's serial number */
	slim_char*	fIssuedToName;					/*!< string containing name of the certified subject/person */
	slim_int	fIssuedToNameLen;				/*!< length of the name of the certified subject/person */
	slim_char*	fIssuedToOrganization;			/*!< string with name of the certified subject's organization */
	slim_int	fIssuedToOrganizationLen;		/*!< length of the name of the certified subject's organization */
	slim_char*	fIssuedToOrganizationalUnit;	/*!< string with name of certified subject organization's unit */
	slim_int	fIssuedToOrganizationalUnitLen;	/*!< length of the name of the certified subject organization's unit */
	slim_char*	fIssuedByName;					/*!< string containing issuer name */
	slim_int	fIssuedByNameLen;				/*!< length of the issuer's name  */
	slim_char*	fIssuedByOrganization;			/*!< string containing issuer's organization name */
	slim_int	fIssuedByOrganizationLen;		/*!< length of the issuer's organization name */
	slim_char*	fIssuedByOrganizationalUnit;	/*!< string containing issuer's organization unit name */
	slim_int	fIssuedByOrganizationalUnitLen;	/*!< length of the issuer's organization unit name  */
	slim_int	fValidFromDay;					/*!< days in days which the certificate is valid 
													 since 01 January, 1970 UTC */
	slim_int	fValidFromMsec;					/*!< date from which certificate is valid in milliseconds */
	slim_int	fValidToDay;					/*!< date in days till which the certificate is valid 
													 since 01 January, 1970 UTC */
	slim_int	fValidToMsec;					/*!< date till which certificate is valid in milliseconds */
	slim_int	fSubjectPublicKeyAlgorithm;		/*!< public key algorithm */
	slim_int	fCertificateSignatureAlgorithm;	/*!< algorithm of certificate signing */
	slim_char*	fSHA5Fingerprint;				/*!< string containing SHA5 fingerprint */
	slim_int	fSHA5FingerprintLen;			/*!< SHA5 fingerprint length */
	slim_char*	fMD5Fingerprint;				/*!< string containing MD5 fingerprint */
	slim_int	fMD5FingerprintLen;				/*!< MD5 fingerprint length */
	slim_int	fCertType;						/*!< type of the certificate */
	slim_int	fIndex;							/*!< index */
	
} sEBLCertificate;


/*@}*/

/*!
 *	\name Callbacks
 *	<b>Description:</b>
 *	Callback functions used within EBL interface.
 */
/*@{*/
/*!
 *	\brief <h2>This is the callback interface to commands received from core.
 *		  </h2>
 *
 *	\param self      EBL instance
 *	\param arg       argument passed during initialization
 *	\param in_cmd    this structure is provided by the browser core.
 *					 The data included in in_cmd must
 *                   be copied if it is to be kept after return
 *					 from this function.
 *	\param in_reply  This structure may be filled directly
 *					 within the callback function (and then the
 *                   function should return EBL_MSG_OK)
 *					 or the callback should return
 *                   EBL_MSG_WAIT and reply later with EBL_Reply.
 *					 The data included in in_reply will be
 *                   read by the core, no changes will take place.
 *					 The caller is responsible for deleting the data.	 
 *                   Values returned by the callback function.
 *
 *	\return one of the values specified in description of EBLCallbackStatus.
 */
typedef slim_int (*EBL_onCommandType)(hEBL self, void* arg,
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
typedef slim_bool (*EBLPanel_onReadWriteType)(void* arg, EBLReadWrite in_op_id,
											  slim_byte* in_buf,
											  slim_int* inout_buflen);

/*!
 *	\brief <h2>Callback interface to plugin registration</h2>
 *
 *	\param self pointer to TNSPlugin instance require for registration
 *
 *	\return slim_true if the operation was successful
 */
typedef slim_bool (*EBL_onRegisterPluginType)(TNSPlugin *self);

/*!
 *	\brief <h2>This callback function is used to control the UI from the
				EBL.</h2>
 *
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_ui_event the specification of the event
 *					   as described under EBLUIEvent
 */
typedef void (*EBL_onUIUpdateType)(hEBL self, void* arg,
								  sEBLUIEvent* in_uievent);

/*!
 *	\brief <h2>This callback function is used to notify the UI about download
 *			   events.</h2>
 *
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_downloaderevent the specification of the event
 *							  as described under EBLDownloaderEvent
 */
typedef void (*EBL_onDownloadType)(hEBL self, void* arg,
									 sEBLDownloaderEvent* in_downloaderevent);

/*!
 *	\brief <h2>This callback function is used to notify the UI about
				encountering the registered scheme.</h2>
 *
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_url url that was found 
 */
typedef void (*EBL_onSchemeType)(hEBL self, void* arg,
							     slim_char* in_url);

/*!
 *	\brief <h2>This callback function is used to send cookie items to the
			   UI.</h2>
 *
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_name name of the cookie
 *	\param in_value value of the cookie
 *	\param in_domain domain of the cookie
 *	\param in_path path of the cookie
 *	\param in_expires expire date
 */
 
typedef void (*EBL_onEnumCookiesType)(hEBL self, void* arg,
								   slim_char* in_name,
								   slim_char* in_value, slim_char* in_domain,
								   slim_char* in_path, slim_time* in_expires);

#ifdef STB_PATCHES_101
#ifdef EZB_USE_NUMPAD_ENTRY
/*!
 *	\brief <h2>This callback function is used to notify the UI about focus movement.</h2>
 *	\param self EBL instance
 */
typedef void (*EBL_onFocusInfoType) (	hEBL self, void *arg,
										TAWSWindow in_focused_window,
										TAWSPane in_focused_pane,
										TAWSControl in_focused_control,
										TAWSWindow in_blur_window,
										TAWSPane in_blur_pane,
										TAWSControl in_blur_control);
#ifdef STB_PATCHES_099
typedef void (*EBL_CB_drawafterfocusoutline) (TGraphics *in_g);
#endif
#else
/*!
 *	\brief <h2>This callback function is used to notify the UI about focus
 *			   movement.</h2>

 *	\param arg EBL instance
 *	\param in_currentpanel current panel in which focus has changed
 *	\param in_previouspanel previous panel
 */
typedef void (*EBL_onFocusInfoType) (void *arg, hEBLPanel in_currentPanel,
									 hEBLPanel in_previousPanel);
#endif
#else
/*!
 *	\brief <h2>This callback function is used to notify the UI about focus
 *			   movement.</h2>

 *	\param arg EBL instance
 *	\param in_currentpanel current panel in which focus has changed
 *	\param in_previouspanel previous panel
 */									  
typedef void (*EBL_onFocusInfoType) (void *arg, hEBLPanel in_currentPanel,
									 hEBLPanel in_previousPanel);
#endif /* end patch */

/*!
 *	\brief <h2>This callback function is used to notify the UI about
 *			   a scrolling event.</h2>
 *	\param self EBL instance
 *	\param in_arg parameter passed during callback registration
 *	\param in_scroll_type scrolling type
 *	\param in_view_begin y coordinate of viewable area
 *	\param in_view_length length of viewable area
 *	\param in_content_length length of the whole displayed content
 */									  
typedef void (*EBL_onScrollInfoType) (hEBLPanel self, void *in_arg,
									  slim_int in_scroll_type,
									  slim_int in_view_begin,
									  slim_int in_view_length,
									  slim_int in_content_length);

/*!
 *	\brief <h2>This callback function is used to notify the UI about
 *			   a scrolling event.</h2>
 *	\param self EBL instance 
 *	\param in_scroll_type scrolling type
 *	\param in_view_begin y coordinate of viewable area
 *	\param in_view_length length of viewable area
 *	\param in_content_length length of the whole displayed content
 */
typedef void (*EBL_onScrollPositionType)(hEBL self, slim_int in_scroll_type,
									     slim_int in_view_begin,
										 slim_int in_view_length,
										 slim_int in_content_length);

/*!
 *	\brief <h2>This callback function is used to notify the UI about
 *			   the states of the Virtual Pointer.</h2>
 *	\param self EBLPanel instance
 *	\param arg parameter passed during callback registration
 *	\param in_x x-coordinate
 *	\param in_y y-coordinate
 *	\param in_shape shape the virtual pointers turns to
 *	\param in_show switch whether VP is shown or not
 */									  
typedef void (*EBL_onVirtualPointerStateInfoType)(hEBLPanel self, void *in_arg,
												  TBrowserWindow *in_window,
												  slim_int in_x, slim_int in_y,
												  slim_int in_shape, slim_bool in_show);

/*!
 *	\brief <h2>This callback function is used to set the mouse cursor   by the UI.</h2>
 *
 *	\param self EBLPanel instance
 *	\param arg parameter passed during callback registration
 *	\param in_window related browser window
 *	\param in_pane related browser pane
 *	\param in_info information about the mouse cursor
 */									  
typedef void (*EBL_onSetMouseCursorType)(hEBLPanel self, void *in_arg,
										 TAWSWindow in_window, TAWSPane in_pane,
										 TAWSCursorInfo *in_info);

/*!
 *	\brief <h2>This callback function is used as interface to the platform
				text editor.</h2>
 * 
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_param struct containing editor data
 *
 *	\return slim_true if editing continues. The UI layer must call
 *					  EBL_completeTextInput once editing is completed.
 *					  Until then the browser is suspended.
 *
 */
typedef slim_bool (*EBL_onTextInputType)(hEBL self, void* arg,
											sEBLFepParam *in_param);

/*!
 *	\brief <h2>This callback function is used to inform that the described
				history item was deleted.</h2>
 * 
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_url contains the url string of the deleted history item
 *	\param in_title contains the title string of the described history item
 *	\param in_customValueOne contains a string which describes a custom value
 */
typedef void (*EBL_onUpdateHistoryType)(hEBL self, void* arg,
										slim_char *in_url, slim_char *in_title,
										slim_char* in_customValueOne);

/*!
 *	\brief <h2>This callback function is used to inform about updates 
 *			of the WML buttons.</h2>
 * 
 *	\param self EBL instance
 *	\param arg parameter passed during callback registration
 *	\param in_WMLButtonEvent contains the event information
 */
typedef void (*EBL_onWMLButtonsType)(hEBL self, void* arg,
									 sEBLWMLButtonEvent* in_WMLButtonEvent);

/*!
 *	\brief Callback function EBL_onSetTimerType.
 *
 *	This callback function may be called only once by the core
 *	during EBL_Progress execution.
 *	It sets to procedure to set the timer.
 *	For detailed description see "EBL Primer" Chapter 3.5.5 "Set Timer".
 *
 *	\param arg parameter passed during callback registration
 *	\param timeout timeout to elapse before the next call to EBL_progress
 */
typedef void (*EBL_onSetTimerType)(void* arg, slim_int timeout);
/*!
 *	\brief Callback function EBL_onRecoverMemoryType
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
 *			   EBL_recoverMemoryProc.
 *	\param in_flag one of the following values that indicate the source of the
 *				   problem:
 */
typedef void (*EBL_onRecoverMemoryType)(void* arg, slim_int in_flag);

/*!
 *	\brief Callback function type EBL_onFileControlBrowseType
 *
 *	This callback function is called whenever a file has to be selected
 *	from the filesystem.
 *
 *	\param self parameter to be passed back to EBL
 *	\param in_arg Callback functions' argument to keep context
 *	\param in_control TAWSControl related to file input
 *
 *	\return Resume or keep suspended
 *
 *	\see EBL_RegisterCB_FileUpload
 *	\see EBL_FileUpload_setSelectedFile
 */
typedef slim_bool (*EBL_onFileControlBrowseType)(hEBL self, void *in_arg,
												 void *in_control);

/*!
 *	\brief Callback function EBL_onEnumCertificateType
 *
 *	This callback function delivers data for each certificate
 *	handled by the browser core.
 *
 *	\param self EBL instance
 *	\param in_arg Callback functions' argument to keep context
 *	\param in_cert struct containing certificate data
 */
typedef void (*EBL_onEnumCertificateType)(hEBL self, void* arg,
										  sEBLCertificate in_cert);

/*!
 *	\brief Callback function EBL_CB_plugins
 *
 *	This callback function delivers data for each plug-in registered in
 *	the browser core.
 *
 *	\param self EBL instance
 *	\param in_arg Callback functions' argument to keep context
 *	\param in_plugin struct containing certificate data
 */
typedef void (*EBL_onEnumPluginType)(hEBL self, void* arg,
									 sEBLPlugin in_plugin);

#ifdef EBL_USE_JS_DEBUGGER
typedef void (*EBL_onJSSourceFileAddType)(hEBL self,void* arg,hEBLJSDebuggerFileEntry in_fileentry);

typedef void (*EBL_onJSSourceFileAppendType)(hEBL self,void* arg,hEBLPanel eblpanel,slim_pix in_script_pix, slim_char* source);

typedef void (*EBL_onJSDebuggerErrorType)(hEBL self,void *arg,hEBLJSDebuggerErrorEntry in_error);

typedef void (*EBL_onJSSourceCreateTabType)(hEBL self, void* arg,hEBLJSDebuggerPanelEntry eblpanel);

typedef void (*EBL_onJSSourceRemoveTabType)(hEBL self, void* arg,hEBLJSDebuggerPanelEntry eblpanel);


hEBLJSDebugger EBL_getJSDebugger(hEBL self);

#endif
/*@{*/

/*!
 *	\name EBLPanel
 *	<b>Description:</b>
 *	EBLPanel functions
 */
/*@{*/
/*!
 *	\brief <h2>Performs reload within a panel.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_mode Reload mode (EBL_E_RELOAD_NORMAL,
 *								EBL_E_RELOAD_FORCE,
 *								EBL_E_RELOAD_WEAK)
 *
 *	\return error code
 */
slim_int EBLPanel_reload(hEBLPanel self, slim_int in_mode);

/*!
 *	\brief <h2>Sets panel's location and starts loading.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_url URL to be retrieved and displayed in the panel.
 *
 *	\return error code
 */
slim_int EBLPanel_setLocation(hEBLPanel self, slim_char* in_url);

/*!
 *	\brief <h2>Opens the startpage starts loading.</h2>
 *
 *	\param self EBLPanel instance
 *
 *	\return error code
 */
slim_int EBLPanel_openStartPage(hEBLPanel self);

/*!
 *	\brief <h2>Setting the VP info callback procedure.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setVPStateInfoCB(hEBL self,
						  EBL_onVirtualPointerStateInfoType in_proc,
						  void *in_arg);

/*!
 *	\brief <h2>Setting the 'set cursor' callback procedure.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setMouseCursorCB(hEBL self,
						  EBL_onSetMouseCursorType in_proc,
						  void *in_arg);

/*!
 *	\brief <h2>Sets the focus move type</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_type sets the type of the focushandler
 */
void EBLPanel_setFocusHandlerType(hEBLPanel self, slim_int in_type);

/*!
 *	\brief <h2>Getting the URL a focused link is connected to.</h2>
 *
 *	\param self EBLPanel instance
 *	\param inout_buffer containing the requested URL if existent
 *	\param inout_bufferLen containing the length of the requested URL or "0"
 */

void EBLPanel_getFocusedURL(hEBLPanel self, slim_char *inout_buffer,
							slim_int *inout_bufferLen);

/*!
 *	\brief <h2>Registering a customized focus handler.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_handler customized TFocusHandler
 *
 *	\return the old FocusHandler for later restoration if needed.
 */
TFocusHandler* EBL_setFocusHandler(hEBL self, TFocusHandler *in_handler);

/*!
 *	\brief <h2>Sets selection mode (toggles anchor selection mode/image
 *			   selection mode)</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_image_sel selection mode (slim_true for image selection mode)
 */
void EBLPanel_setImageSelectMode(hEBLPanel self,slim_bool in_image_sel);

/*!
 *	\brief <h2>Saves the selected image as a file</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_file_name Filename without extension
 *						under which the image is to be saved
 *
 *	\return SLIM_E_OK if successful, SLIM_E_NOMEM if memory cannot be allocated
 *					  for the full file name, SLIM_E_GENERIC if the data cannot
 *					  be written to the file system.
 */
slim_int EBLPanel_saveSelectedImage(hEBLPanel self, slim_char *in_file_name);

/*!
 *	\brief <h2>Saves the selected image as a file</h2>
 *
 *	\param self EBLPanel instance
 *
 *	\return content
 */
TContent EBLPanel_selectedImageData(hEBLPanel self);

/*!
 *	\brief <h2>Sets panel's content according to RFC2557.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_buf The buffer that contains the content in MHT format.
 *	\param in_len The length of the buffer.
 */
void EBLPanel_setMHT(hEBLPanel self, slim_char* in_buf, slim_int in_len);

/*!
 *	\brief <h2>Sets panel's content according to RFC2557 via read
				procedure.</h2>
 *
 *	\param self EBLPanel insatance
 *	\param in_arg An argument to be passed to the in_rw_proc when it is called.
 *	\param in_rw_proc The callback procedure that actually
 *					  reads/writes the content to the archive.
 *	\param in_block_len The length of the block to be read/written.
 *
 *	\return SLIM_E_OK if successful, SLIM_E_NOMEM if the internal buffer
 *					  cannot be allocated, SLIM_E_GENERIC if the content could
 *					  not be read from the stream or errors returned by
 *					  TBrowserPageSaveInfo_Deserialize.
 */
slim_int EBLPanel_setMHTAndRead(hEBLPanel self, void* in_arg,
								EBLPanel_onReadWriteType in_rw_proc,
								slim_int in_block_len);

/*!
 *	\brief <h2>Saving panel's content according to RFC2557 via write
 *				procedure.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_arg An argument to be passed to the in_rw_proc when it is called.
 *	\param in_rw_proc The callback procedure that actually
 *					  reads/writes the content to the archive.
 *	\param in_block_len The length of the block to be read/written.
 *
 *	\return SLIM_E_OK if successful, SLIM_E_NOMEM if the internal buffer
 *					  cannot be allocated, SLIM_E_GENERIC if the content could
 *					  not be read from the stream or errors returned by
 *					  TBrowserPageSaveInfo_Deserialize.
 */
slim_int EBLPanel_savePageToMHTAndWrite(hEBLPanel self, void* in_arg,
										EBLPanel_onReadWriteType in_rw_proc,
										slim_int in_block_len);

/*!
 *	\brief <h2>Saving the currently displayed web site in MHT format.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_filename presents the filename inclusive complete path to the
 *					   file
 *
 *	\return -1
 */
slim_int EBLPanel_savePageToFile(hEBLPanel self, slim_char* in_filename);

/*!
 *	\brief <h2>Loading and opening a saved page from MHT format.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_filename presents the filename inclusive complete path to the
					   file
 */
void EBLPanel_openPageFromFile(hEBLPanel self, slim_char* in_filename);

/*!
 *	\brief <h2>Aborts loading.</h2>
 *
 *	\param self EBLPanel instance
 */
void EBLPanel_abort(hEBLPanel self);

/*!
*	\brief <h2>Hides panel - makes it invisible if it was visible</h2>
*
*	\param self EBLPanel instance
*/
void EBLPanel_hide(hEBLPanel self);

/*!
 *	\brief <h2>Activates panel - makes it visible if it was not.</h2>
 *
 *	\param self EBLPanel instance
 */
void EBLPanel_activate(hEBLPanel self);

#ifdef STB_PATCHES_WIDGET
/*!
 *	\brief <h2>Activates panel - makes it visible if it was not.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_index Index of the panel.	Index is provided by the UI control
 *					function.
 */
hEBLPanel EBLPanel_activateByIndex(hEBL self, slim_int in_index);
#else /* !STB_PATCHES_WIDGET */
/*!
 *	\brief <h2>Activates panel - makes it visible if it was not.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_index Index of the panel.	Index is provided by the UI control
 *					function.
 */
void EBL_activateByIndex(hEBL self, slim_int in_index);
#endif /* STB_PATCHES_WIDGET */

/*!
 *	\brief <h2>Activates panel - makes it visible if it was not.</h2>
 *
 *	\param self EBL instance
 *	\param keycode keycode for switch to the different panel. keycode values 
 *					include SLIM_VK_A(forward switch) and SLIM_VK_D(back switch)
 */
void EBL_activateByKey(hEBL self, slim_word keycode);

/*!
 *	\brief <h2>Move panel - makes it move with the window.</h2>
 *
 *	\param self EBLPanel instance
 *	\param keycode keycode for switch to the different panel. keycode values 
 *					include SLIM_VK_UP, SLIM_VK_DOWN, SLIM_VK_LEFT, SLIM_VK_RIGHT
 *					SLIM_VK_SPACE and SLIM_VK_ESCAPE
 *
 *	\return slim_true if content moved, slim_false otherwise
 */
slim_bool EBL_MoveByKey(hEBL self, slim_word keycode);

/*!
 *	\brief <h2>Reshape panel.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_x	x position the panel should be moved to
 *	\param in_y y position the panel should be moved to
 *	\param in_width new panel width
 *	\param in_height new panel height
 */
void EBLPanel_Reshape(hEBLPanel self, slim_int in_x, slim_int in_y, 
				   slim_int in_width, slim_int in_height);

#ifdef STB_PATCHES_WIDGET
/*!
 *	\brief <h2>Move panel with a border arround it.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_x	x position the panel should be moved to
 *	\param in_y y position the panel should be moved to
 *	\param in_width new panel width
 *	\param in_height new panel height
 *	\param inside if true reduce panel size and draw border inside panel original size.
		      if false move panel offset of the border size value and draw borders arround.
 */
void EBLPanel_Move_with_border_inoutside(hEBLPanel self, slim_int in_x, slim_int in_y,
						slim_int in_width, slim_int in_height, slim_bool inside);
#endif /* STB_PATCHES_WIDGET */

/*!
 *	\brief <h2>Move panel.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_x	x position the panel should be moved to
 *	\param in_y y position the panel should be moved to
 */
void EBLPanel_Move(hEBLPanel self, slim_int in_x, slim_int in_y);

/*!
 *	\brief <h2>Checks whether back or forward by in_pos items is possible.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_pos (+ in forward direction, - in backward, 0 = current).
 *
 *	\return the value returned by TBrowser_WindowHistoryCanBackForw
 */
slim_bool EBLPanel_canBackForw(hEBLPanel self, slim_int in_pos);

/*!
 *	\brief <h2>Clears the panel history.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_back	back history
 *	\param in_forward forward history
 */
void EBLPanel_clearPanelHistory(hEBLPanel self, slim_bool in_back, slim_bool in_forward);

/*!
 *	\brief <h2>Check forward and backward history</h2>
 *
 *	Checks whether back or forward by in_pos items is possible
 *	and provides string data on output
 *
 *	\param self EBLPanel instance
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
slim_bool EBLPanel_canBackForwWithStrings(hEBLPanel self, slim_int in_pos,
										  slim_char* out_url,
										  slim_int* inout_urllen,
										  slim_char* out_title,
										  slim_int* inout_titlelen);
/*!
 *	\brief <h2>Goes back or forward by in_pos items if possible.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_pos Position (+ in forward direction, - in backward)
 *				to be verified.
 */
void EBLPanel_gotoBackForw(hEBLPanel self, slim_int in_pos);

/*!
 *	\brief <h2>Goes to the preset startpage.</h2>
 *
 *	\param self EBLPanel instance
 */
void EBLPanel_gotoHomepage(hEBLPanel self);

/*!
 *	\brief <h2>Retrieving the panel's history item.</h2>
 *
 *  Returns slim_true if the item exists.
 *
 *	\param self EBLPanel instance
 *	\param in_n - position (+ in forward direction, - in backward)
 *					to retrieve the history data from
 *	\param out_url - URL of the history item
 *	\param out_title - title of the history item
 *	\param out_charset - charset of the title string
 *
 *	\return the value returned by TBrowser_WindowHistoryCanBackForw
 */
slim_bool EBLPanel_getHistoryItem(hEBLPanel self, slim_int in_n, 
								  TURLString *out_url, TString *out_title,
								  slim_int *out_charset);

/*!
 *	\brief <h2>Retrieving the current id of the history (bookmark) item.</h2>
 *
 *	\param self EBLPanel instance
 *	\param out_present slim_true specifies that the current URL is already
 *					   present in the history list (category 0 of the
 *					   bookmarkmanager).
 *
 *	\return ID of the current history (bookmark) item of the given panel.
 *			Otherwise if the history list is empty or the given panel is still
			unused, "-1" is returned.
 */
slim_int EBLPanel_getHistoryBookmarkID(hEBLPanel self, slim_bool* out_present);

/*!
 *	\brief <h2>Setting wrapping mode.</h2>
 *
 *	\param self EBLPanel instance.
 *	\param in_wrap One of the elements of the enum #EBLWrapMode.
 */
void EBLPanel_setWrapMode(hEBLPanel self, EBLWrapMode in_wrap);

/*!
 *	\brief <h2>Getting wrapping mode.</h2>
 *
 *	\param self EBLPanel instance.
 *
 *	\return wrap mode as specified in the description of EBLWrapMode
 */
EBLWrapMode EBLPanel_getWrapMode(hEBLPanel self);

/*!
 *	\brief <h2>Setting browsing mode.</h2>
 *
 *	\param self EBLPanel instance.
 *	\param in_mode One of the elements of the enum #EBLBrowsingMode.
 */
void EBLPanel_setBrowsingMode(hEBLPanel self, EBLBrowsingMode in_mode);

/*!
 *	\brief <h2>Setting doctype mode.</h2>
 *
 *	\param self EBLPanel instance.
 *	\param in_mode One of the elements of the enum #EBLDoctypeMode.
 */
void EBLPanel_setDoctypeMode(hEBLPanel self, EBLDoctypeMode in_mode);

/*!
 *	\brief <h2>Gets browsing mode.</h2>
 *
 *	\param self EBLPanel instance.
 *
 *	\return browsing mode.
 */
EBLBrowsingMode EBLPanel_getBrowsingMode(hEBLPanel self);


/*!
 *	\brief <h2>Getting doctype mode.</h2>
 *
 *	\param self EBLPanel instance.
 *
 *	\return doctype mode
 */
EBLDoctypeMode EBLPanel_getDoctypeMode(hEBLPanel self);

/*!
 *	\brief <h2>Setting auto detect language set of the panel.</h2>
 *
 *	\param self EBLPanel instance.
 *	\param in_autodetect Auto detect Language set
 */
void EBLPanel_setAutoDetectLangset(hEBLPanel self, slim_int in_autodetect);

/*!
 *	\brief <h2>Getting auto detect language charset.</h2>
 *
 *	\param self EBLPanel instance.
 *
 *	\return current language detection setting
 */
slim_int EBLPanel_getAutoDetectLangset(hEBLPanel self);

/*!
 *	\brief <h2>Setting magnification of the panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EBLPanel instance.
 *	\param in_numer Numerator.
 *	\param in_denom Denominator.
 */
void EBLPanel_setMag(hEBLPanel self, slim_int in_numer, slim_int in_denom);

/*!
 *	\brief <h2>Getting the magnification of the panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EBLPanel instance.
 *	\param inout_numer Numerator
 *	\param inout_denom Denominator
 */
void EBLPanel_getMag(hEBLPanel self, slim_int *inout_numer,
					 slim_int *inout_denom);

/*!
 *	\brief <h2>Setting text size id of the panel.</h2>
 *
 *	\param self EBLPanel instance.
 *	\param in_id Font Size Id
 */
void EBLPanel_setFontSizeId(hEBLPanel self, slim_int in_id);

/*!
 *	\brief <h2>Gets text size id of current panel.</h2>
 *
 *	\param self EBLPanel instance.
 *
 *	\return font size id.
 */
EBLFontSizeId EBLPanel_getFontSizeId(hEBLPanel self);

/*!
 *	\brief <h2>Setting the text magnification of the panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EBLPanel instance.
 *	\param in_numer Numerator
 *	\param in_denom Denominator
 */
void EBLPanel_setTextMag(hEBLPanel self, slim_int in_numer, slim_int in_denom);

/*!
 *	\brief <h2>Getting the page source of the current panel.</h2>
 *	The magnification is numerator/denominator.
 *
 *	\param self EBLPanel instance.
 *	\param inout_pagesource Page source
 *	\param inout_len Len of the page source
 */
void EBLPanel_getPageSource(hEBLPanel self, slim_char *inout_pagesource, slim_int *inout_len);

/*!
 *	\brief <h2>Sets character encoding of the panel.</h2>
 *
 *	\param self EBLPanel instance
 *	\param in_charset Character set to use for this panel and page.
 *	\param in_langset Language set to use for this panel and page.
 */
void EBLPanel_setEncoding(hEBLPanel self, slim_int in_charset,
						  slim_int in_langset);

/*!
 *	\brief <h2>Gets current character set of the panel.</h2>
 *
 *	\param self EBLPanel instance
 *	\param out_charset used character set.
 */
void EBLPanel_getCurrentCharset(hEBLPanel self, slim_int *out_charset);

/*!
 *	\brief <h2>Retrieving the related EBL instance of a panel.</h2>
 *
 *	\param self EBLPanel instance
 *
 *	\return EBL instance
 */
hEBL EBLPanel_getEBLInstance(hEBLPanel self);

/*!
 *	\brief <h2>Retrieving the browser window associated with the panel.</h2>
 *	TBrowser_Window* enables direct usage of NetFront functions.
 *
 *	\param self EBLPanel instance
 *
 *	\return pointer to TBrowserWindow
 */
TBrowserWindow* EBLPanel_getBrowserWindow(hEBLPanel self);

/*!
 *	\brief <h2>Retrieves the panel associated with the Browser Window.</h2>
 *
 *	TBrowser_Window* enables direct usage of NetFront functions,
 *	whereas EBLPanel enables usage of EBL API.
 *
 *	\param self EBL instance
 *	\param in_bw pointer to TBrowserWindow
 *
 *	\return hEBLPanel instance
 */
hEBLPanel EBL_findPanelBW(hEBL self, TBrowserWindow* in_bw);

/*!
 *	\brief <h2>Getting title of current website within a panel</h2>
 *
 *	By calling this function the current title of a website regarding the
 *	given panel included in self is returned. Keep in mind that not every
 *	website owns a title, e.p. popups often dont have one..
 *
 *	\param self EBLPanel instance
 *	\param out_title sets the buffer where the string data is to be copied
 *	\param inout_titlelen in: length of the provided buffer;
 *		out: length of the data copied
 */
void EBLPanel_getTitle(hEBLPanel self, slim_char* out_title,
					   slim_int* inout_titlelen);

/*!
 *	\brief <h2>Getting URL of a displayed website within a panel</h2>
 *
 *	\param self EBLPanel instance
 *	\param out_url String containing current URL. Allocated string is null terminated and its size equals inout_url+1
 *	\param inout_urlLen Length of current URL
 */
void EBLPanel_getURL(hEBLPanel self, slim_char* out_url,
					 slim_int* inout_urlLen);

/*!
 *	\brief <h2>Getting loading progress and secure status</h2>
 *
 *	By calling this function, the loading progress of a website
 *	and the activity of an encryption will be returned.
 *
 *	\param self EBLPanel instance
 *	\param out_progress current value in oercent of the progress for the panel
 *	\param out_secure information whether the page is secure (over SSL/TLS)
 */
void EBLPanel_getProgressSecureStatus(hEBLPanel self,
										   slim_int* out_progress,
										   slim_bool* out_secure);

/*!
 *	\brief <h2>Searching a string in current browser panel.</h2>
 *
 *	By calling this function, a given string is searched in the currently
 *	displayed content.
 *
 *	\param self EBLPanel instance
 *	\param in_s	given string which has to be looked for
 *	\param in_len length of the string
 *	\param in_flag
 *
 *	\return slim true if text was found
 */
slim_bool EBLPanel_searchText(hEBLPanel self, slim_char *in_s, slim_int in_len,
							  slim_int in_flag);

/*!
 *	\brief <h2>Enabling or disabling the Virtual Pointer.</h2>
 *
 *	By calling this function, the Virtual Pointer is enabled or disabled.
 *
 *	\param self EBLPanel instance
 *	\param in_enable enable/disable virtual pointer
 */
void EBLPanel_enableVirtualPointer(hEBLPanel self, slim_bool in_enable);

/*!
 *	\brief <h2>Returns the activation status of the Virtual Pointer.</h2>
 *
 *	By calling this function, the current activation status of the Virtual
 *	Pointer is delivered.
 *
 *	\param self EZPanel instance
 *
 *	\return is enabled
 */
slim_bool EBLPanel_isVirtualPointerEnabled(hEBLPanel self);

/*!
 *	\brief <h2>Scroll to given coordinates.</h2>
 *
 *	By calling this function, the browser window scrolls to the given coordinates.
 *
 *	\param self EBLPanel instance
 *	\param in_x x coordinate
 *	\param in_y y coordinate
 */
void EBLPanel_scrollTo(hEBLPanel self, slim_int in_x, slim_int in_y);

/*!
 *	\brief <h2>Scroll by given coordinates.</h2>
 *
 *	By calling this function, the browser window scrolls by the given coordinates.
 *
 *	\param self EBLPanel instance
 *	\param in_x x coordinate
 *	\param in_y y coordinate
 */
void EBLPanel_scrollBy(hEBLPanel self, slim_int in_x, slim_int in_y);

/*!
 *	\brief <h2>Select all.</h2>
 *
 *	By calling this function the whole content of a webpage will be selected.
 *
 *	\param self EBLPanel instance
 */
void EBLPanel_selectAll(hEBLPanel self);

/*!
 *	\brief <h2>Clear all text selection.</h2>
 *
 *	By calling this function the whole selected content of a webpage will be deselected.
 *
 *	\param self EBLPanel instance
 */
void EBLPanel_clearSelectedText(hEBLPanel self);

/*!
 *	\brief <h2>Get the selected text.</h2>
 *
 *	By calling this function, the selected text in the browser window will be returned.
 *
 *	\param self EBLPanel instance
 *	\param inout_text selected text
 *	\param inout_len length of the selected text
 */
void EBLPanel_getSelectedText(hEBLPanel self, slim_char *inout_text, slim_int *inout_len);

/*@{*/

/*!
 *	\name EBL
 *	<b>Description: </b>
 *	EBL functions
 *
 *	The EBL object represents the main component which is responsible for
 *	communication with the User Interface available on the platform.
 *	The following set of functions describe the API to the EBL object.
 */
/*@{*/
/*!
 *	\brief <h2>Initialization function.</h2>
 *
 *	This startup function initializes all internal browser components,
 *	including SLIM, WAVE, network interface and the EBL instance.
 *
 *	\param pd					This is a pointer to platform dependent
 *								stuff. The functions EBL_port_initialize and
 *								EBL_port_finalize are called with
 *								this parameter during initialization
 *								and finalization.
 *	\param timerproc			Callback function that set the timeout
 *								before EBL_progress calls
 *	\param timerprocarg			Argument for the timerproc so that
 *								the execution context be kept.
 *	\param precommandproc		Callback function that is called
 *								before EBL takes action
 *	\param postcommandproc		Callback function that is called
 *								after EBL takes action
 *	\param in_envPrefs			Environment Preferences
 *	\param in_arg				Callback functions' argument to keep context
 *
 *	\return						Instance of EBL or 0 if unsuccessful.
 */ 
hEBL EBL_initialize(void* pd, EBL_onSetTimerType timerproc,
							 void* timerprocarg,
							 EBL_onCommandType precommandproc,
							 EBL_onCommandType postcommandproc,
							 sEBLEnvironmentPrefs in_envPrefs, void* in_arg);

/*!
 *	\brief <h2>Delete all  panels </h2>
 *
 *	The delete function delete all panels, incl widget panels
 *
 *	\param self EBL instance
 */

void EBL_deleteAllPanels(hEBL self);

/*!
 *	\brief <h2>Finalization procedure.</h2>
 *
 *	The finalization function destroys the browser object and is responsible
 *	for deleting Netfronts components and for clean up all platform-related
 *	dependencies.
 *
 *	\param self EBL instance
 *	\param pd a pointer to a Platform Dependent structure
 */
void EBL_finalize(hEBL self, void* pd);

/*!
 *	\brief <h2>Set mouse move rate.</h2>
 *
 *	By calling this function, the mouse move rate is set.
 *	With this kind of setting the sensibility of the mouse pointer
 *	is configurable.
 *
 *	\param self EBL instance
 *	\param in_rate mouse move rate
 */
void EBL_setMouseMoveRate(hEBL self, slim_int in_rate);

#ifdef STB_PATCHES_101
#ifdef EZB_USE_SDK_END_SCRIPT_CB
/*!
 *      \brief <h2>Set a callback for the PageDepot after processing an event.</h2>
 *
 *	The registered callback function will be called after each event
 *	(onkeypress, onload, etc.) processed by the browser.
 *  The callback will receive an TPageEvent_Object instance as parameter.
 *
 *	\param self 							EBL instance
 *      \param pFinishEventHandlingCallback             the actual callback function
 */
void EBL_SetFinishEventHandlingCallback(hEBL self, void (*pFinishEventHandlingCallback)(slim_opaque in_opaque));
#endif /* EZB_USE_SDK_END_SCRIPT_CB */
#endif /* end of patch */

/*!
 *	\brief <h2>Returning pointer to TBrowser instance.</h2>
 *
 *	\param self EBL instance
 *
 *	\return TBrowser instance
 */
TBrowser* EBL_getBrowser(hEBL self);

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
TPluginManager* EBL_getPlugInMgr(hEBL self);
slim_bool EBL_initPlugInMgr(hEBL self);
#endif /* SLIM_CONFIG_USE_TPLUGINMANAGER */
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

/*!
 *	\brief <h2>Returning TBrowserMain instance.</h2>
 *
 *	\param self EBL instance
 *
 *	\return TBrowser instance
 */
TBrowserMain* EBL_getBrowserMain(hEBL self);


#ifdef STB_PATCHES_102
#ifdef EZB_USE_SDK_POPUP
/*!
 *  \brief 		<h2>Returning pointer to TBrowserCompo instance.</h2>
 *
 *	\param 		self EBL Panel
 *
 *  \return 	TBrowserCompo instance
 */
TBrowserCompo* EBLPanel_getBrowserCompo(hEBLPanel self);

#endif /*EZB_USE_SDK_POPUP*/
#endif /* end of patch */
/*!
 *	\brief <h2>Returns pointer to TWave instance in EBL.</h2>
 *
 *	\param self EBL instance
 *
 *	\return TWave instance
 */
TWave* EBL_getWave(hEBL self);

/*!
 *	\brief <h2>Returns pointer to BrowserLib instance in EBL.</h2>
 *
 *	\param self EBL instance
 *
 *	\return BrowserLib instance
 */
TBrowserLib* EBL_getBrowserLib(hEBL self);

/*!
 *	\brief <h2>Returns global PLATE context.</h2>
 *
 *	\param self EBL instance
 *
 *	\return global PLATE context
 */
TPWSGlobalContext*	EBL_getGlobalPlateContext(hEBL self);

/*!
 *	\brief <h2>Runs the browser's progress</h2>
 *
 *	Progress function is where the browser core executes.
 *	During the execution of this function the timerproc may be called.
 *
 *	\param self EBL instance
 */
void EBL_progress(hEBL self);

/*!
 *	\brief <h2>Suspending the EBL instance.</h2>
 *
 *	\param self EBL instance
 */
void EBL_suspend(hEBL self);

/*!
 *	\brief <h2>Resuming the execution of EBL.</h2>
 *
 *	\param self EBL instance
 */
void EBL_resume(hEBL self);

/*!
 *	\brief <h2>Sending a reply to core when the data is ready.</h2>
 *
 *	\param self EBL instance
 *	\param in_cmd This structure is provided by the browser core.
 *				The data included in in_cmd must
 *              be copied if it is to be kept after return from this function.
 *	\param in_reply This is the pre-initialized reply to the core.
 */
void EBL_reply(hEBL self, TBrowserCommand *in_cmd,
					TBrowserReply *in_reply);

/*!
 *	\brief <h2>Getting text from the textbox control.</h2>
 *
 *	\param self EBL instance
 *	\param in_arg argument passed from the TextEditorProc
 *	\param in_buf pointer buffer to store the text
 *	\param inout_buflen length of the provided buffer on input,
 *						length of the required or used buffer on output
 *
 *	\return - actual number of bytes written to the provided buffer or
 *				required buffer size (+ NULL termination).
 *				If in_buflen is less than the returned value,
 *				then nothing is written to the buffer.
 */
void EBL_getTextInput(hEBL self, void* in_arg,
					  slim_char* in_buf, slim_int* inout_buflen);

/*!
 *	\brief <h2>Setting text in the textbox control after edition completes.</h2>
 *
 *	\param self EBL instance
 *	\param in_arg argument passed from the TextEditorProc
 *	\param in_buf pointer to buffer with text
 *	\param in_buflen length of the buffer
 */
void EBL_setTextInput(hEBL self, void* in_arg,
					 slim_char* in_buf, slim_int in_buflen);

/*!
 *	\brief <h2>Informing EBL that the text input has been completed.</h2>
 *
 *	By calling this function EBL is informed that it should resume.
 *
 *	\param self EBL instance
 */
void EBL_completeTextInput(hEBL self);


/*!
 *	\brief <h2>Set the path of the file which has to be uploaded</h2>
 *
 *	By calling this function the path of a chosen file will be set.
 *
 *	\param self EBL instance
 *	\param in_control graphical element
 *	\param in_buf buffer containing path
 */
void EBL_setFileUploadPath(hEBL self, void *in_control, slim_char* in_buf);

/*!
 *	\brief <h2>Completing File Selection.</h2>
 *
 *	By calling this function EBL is informed that the file selection has been completed.
 *	The browser core will be resumed.
 *
 *	\param self EBL instance
 */
void EBL_completeFileSelection(hEBL self);

/*!
 *	\brief <h2>Set selected file.</h2>
 *
 *	By calling this function a selected file will be set.
 *
 *	\param self EBL instance
 *	\param in_control Control element which has to be filled with path
 *	\param in_buf path to be set
 *
 *	\see EBL_RegisterCB_FileUpload
 */
void EBL_setSelectedUploadFile(hEBL self, void *in_control,
										 slim_char* in_buf);

/*!
 *	\brief <h2>Creating a tab/panel.</h2>
 *
 *	EBL includes panels management,
 *	but the application must keep its panel list/array as well.
 *
 *	\param self EBL instance
 *	\param in_rect in case of multi panels, have to pass a view rectangle.
 *	\param in_canResize boolean value that defines if the panel can be resized
 *	\param in_type the panel type (see definitions of panel types in ebl.h - look for EBLPANEL_)
 *	\returns hEBLPanel
 */
hEBLPanel EBL_createPanel(hEBL self, TRect *in_rect, slim_bool in_canResize,  slim_int in_type);

#ifdef SLIM_CONFIG_USE_HBBTV
/*!
 *	\brief <h2>Reading the data from the fUserData field of the EBL structure.</h2>
 *
 *	\param self EBL instance
 *	\returns the data stored in fUserData
 *
 *	\note obsolete function - use EBL_getAppMgr() instead
 */
slim_handle EBL_getUserData(hEBL self);

/*!
 *	\brief <h2>Storing some data in the fUserData field of the EBL structure.</h2>
 *
 *	This can be retrieved later using EBL_getUserData()
 *
 *	\param self EBL instance
 *	\param in_userdata data to be stored
 *
 *	\note obsolete function - use EBL_setAppMgr() instead
 */
void EBL_setUserData(hEBL self, slim_handle in_userdata);
#endif

/*!
*	\brief <h2>Get created panel offset relative to top left of the application.</h2>
*
*	This function return the created panel offset of top left
*
*	\param self EBL Panel
*	\param out_dx output offset in x coordinate relative to the application rect
*  \param out_dy output offset in y coordinate relative to the application rect
*/
void EBLPanel_getPanelOffset(hEBLPanel self,slim_int* out_dx, slim_int* out_dy);

/*!
 *	\brief <h2>Get created panel rect.</h2>
 *
 *	This function return the created panel rect, which is relative
 *  to the application rect 
 *
 *	\param self EBL Panel
 *	\param out_r output rect
 */
void EBLPanel_getPanelRect(hEBLPanel self, TRect* out_r);

/*!
 *	\brief <h2>Destroying a panel</h2>
 *
 *	\param self EBL instance
 */
void EBLPanel_delete(hEBLPanel self);

/*!
*	\brief <h2>get panel type</h2>
*
*	\param self EBL panel
*  \return panel type
*/
slim_int EBLPanel_GetType(hEBLPanel self);


/*!
*	\brief <h2>get panel resize</h2>
*
*	\param self EBL panel
*  \return panel can be resized
*/
slim_bool EBLPanel_CanResize(hEBLPanel self);

/*!
 *	\brief <h2>Destroying all blank panel</h2>
 *
 *	\param self EBL instance
 *
 *	\return slim_true if operation successful, slim_false otherwise
 */
slim_bool EBL_DeleteAllBlankPanel(hEBL self);

/*!
 *	\brief <h2>Destroying a panel with a given index</h2>
 *
 *	The index is displayed by the order the panel was created,
 *	beginning with "0".
 *
 *	\param self EBL instance
 *	\param in_index index of the panel that has to be deleted
 */
void EBL_deletePanelByIndex(hEBL self, slim_int in_index);

/*@{*/

/*!
 *	\name EBL Plugin Registration
 */
/*@{*/
/*!
 *	Plugin registration function.
 *
 *	\param self EBL instance
 *	\param registerproc registration function that will be called internally
 *
 *	\return slim_true if successful, slim_false otherwise
 */
slim_bool EBL_registerPlugin(hEBL self,
						     EBL_onRegisterPluginType registerproc);

/*@{*/

#ifdef STB_PATCHES_123
/*!
 *	\brief <h2>Gets the length of a file.</h2>
 *
 *	\param self EBL instance
 *	\param in_file path to the file
 *	\return length of file
 */
slim_int EBL_getFileLength(hEBL self, slim_char *in_file);

/*!
 *	\brief <h2>Loading a file to a buffer.</h2>
 *
 *	\param self EBL instance
 *	\param in_file path to the file
 *	\param out_buffer buffer to be filles with file data
 *	\param inout_buffer_len length of the buffer
 *	\return success
 */
slim_int EBL_loadFileToBuffer(hEBL self, slim_char* in_file,
											slim_char *out_buffer,
											slim_int *inout_buffer_len);
#endif /*STB_PATCHES_123*/


/*!
 * \name EBLEvents
 * <b>Description:</b>
 *	Place description for EBLEvents group here
 */
/*@{*/
/*!
 *	Handler of platform's mouse events
 *
 *	\param self EBL instance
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
void EBL_sendMouseEvent(hEBL self, slim_int in_event_type,
						   slim_int in_x, slim_int in_y,
						   slim_int in_modifiers, slim_int in_delta);

void EBL_sendKeyCharEvent(hEBL self, slim_word keycode, slim_word keychar,  slim_int in_modifiers);

/*!
 *	\brief <h2>Handler of platform's KEYDOWN event</h2>
 *
 *	\param self EBL instance
 *	\param keycode
 *	\param keychar
 *	\param in_modifiers
 */
void EBL_sendKeyPressEvent(hEBL self, slim_word keycode, slim_word keychar,  slim_int in_modifiers);

/*!
 *	\brief <h2>Handler of platform's KEYUP/KEYRELEASE event</h2>
 *
 *	\param self EBL instance
 *	\param keycode
 *	\param keychar
 */
void EBL_sendKeyReleaseEvent(hEBL self, slim_word keycode, slim_word keychar);

/*!
 *	\brief <h2>Repainting the whole visible area</h2>
 *
 *	\param self EBL instance
 */
void EBL_sendPaintEvent(hEBL self);

/*!
 *	\brief <h2>Repainting the specified rectangle of the visible area</h2>
 *
 *	\param self EBL instance
 *	\param in_rect rectangle to be repainted
 */
void EBL_sendPaintRectEvent(hEBL self, TRect* in_rect);

/*!
 *	\brief <h2>Resizes the EBL to the requested size.</h2>
 *
 *	\param self EBL instance
 *	\param in_width 
 *	\param in_height 
 */
void EBL_sendResizeEvent(hEBL self,
						 slim_int in_width, slim_int in_height);

/*@{*/

/*!
 *	\name EBLSettings
 *
 *	<b>Description:</b>
 *	EBL makes several API functions available to handle and
 *	manipulate the browser settings. These functions are splitted
 *	into two category groups. The first category handles with
 *	preferences which are used by the browser core. To see these
 *	functions they are marked with <b>BrowserPrefSet</b>.
 *	On the other hand there are several customized EBL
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
 *	only some preferences are set by "EBL_setBrowserPrefSet", use
 *	"in_default == slim_false". The belonging data flag will automatically
 *	be set.
 *
 *	\param set The set which has to be initialized.
 *	\param in_default Boolean to activate or deactivate all changes.
 *
 *	\see EBL_finalizeBrowserPrefSet
 *	\see EBL_setBrowserPrefSet
 *	\see EBL_finalizeEBLPrefSet
 *	\see EBL_setEBLPrefSet
 */
void EBL_initializeBrowserPrefSet(TBrowserPrefSet* set, slim_bool in_default);

/*!
 *	\brief <h2>Finalizing a browser pref set.</h2>
 *
 *	To avoid memory leaks, preference sets have to be finalized after using.
 *	All allocated memory belonging to this pref set, will be freed.
 *
 *	\param in_set To be finalized set.
 *
 *	\see EBL_BrowserPrefSet_initialize
 *	\see EBL_BrowserPrefSet_set
 */
void EBL_finalizeBrowserPrefSet(TBrowserPrefSet* in_set);

/*!
 *	\brief <h2>Initializing a EBL pref set.</h2>
 *
 *	A preference set consists of two seperate structures which contains both
 *	the same data fields. One structure containes the settings data, the other
 *	one consists of slim_bool flags, which signal that the relavant data has
 *	changed and has to be activated. The second parameter in_default
 *	initializes these flags. In case of activating all data, e.p. after loading
 *	settings from file or buffer, use "in_default == slim_true". Otherwise if
 *	only some preferences are set by "EBL_PrefSet_set", use
 *	"in_default == slim_false". The belonging data flag will automatically
 *	be set.
 *
 *	\param in_set The set which has to be initialized.
 *	\param in_default Boolean to activate or deactivate all changes.
 *
 *	\see EBL_PrefSet_finalize
 *	\see EBL_PrefSet_set
 *	\see EBL_BrowserPrefSet_finalize
 *	\see EBL_BrowserPrefSet_set
 */
void EBL_initializeEBLPrefSet(sEBLPrefSet* in_set,
							  slim_bool in_default);

/*!
 *	\brief <h2>Finalizing an EBL pref set.</h2>
 *
 *	To avoid memory leaks, preference sets have to be finalized after using.
 *	All allocated memory belonging to this pref set, will be freed.
 *
 *	\param in_set To be finalized set.
 *
 *	\see EBL_PrefSet_initialize
 *	\see EBL_PrefSet_set
 */
void EBL_finalizeEBLPrefSet(sEBLPrefSet* in_set);


/*!
 *	\brief <h2>Loading preferences from file.</h2>
 *
 *	Before calling this function, both preference sets have to be initialized.
 *	To avoid memory leaks, both sets have to be finalized after using.
 *
 *	\param self EBL instance
 *	\param in_filename path inclusive filename
 *	\param inout_EBLPrefSet set of EBL settings
 *	\param inout_browserPrefSet set of browser settings
 *
 *  \see EBL_BrowserPrefSet_initialize
 *  \see EBL_BrowserPrefSet_finalize
 *	\see EBL_PrefSet_initialize
 *	\see EBL_PrefSet_finalize
 *
 *	\return slim_true if operation successful, slim_false otherwise
 */
slim_bool EBL_loadSettingsFromFile(hEBL self, slim_char* in_filename,
								   sEBLPrefSet* inout_EBLPrefSet,
								   TBrowserPrefSet* inout_browserPrefSet);

/*!
 *	\brief <h2>Saving preferences to file.</h2>
 *
 *	Before calling this function, both preference structures have to be
 *	filled by a preference snapshot.
 	It is optional to declare a filename the settings should be written to.
 *  If in_filename points to slim_nil, the filename declared in
 *  "EBL_Settings_loadFromFile" will be used if the settingsmanager is
 *	activated. 
 *	
 *	\param self EBL instance
 *	\param in_filename path inclusive filename
 *	\param in_EBLPref structure including EBL settings
 *	\param in_browserPref structure including browser settings
 *
 *	\see EBL_Settings_getSnapshot
 *	\see EBL_Settings_loadFromFile
 *
 *	\return slim_true if operation successful, slim_false otherwise
 */
slim_bool EBL_saveSettingsToFile(hEBL self, slim_char* in_filename,
								 sEBLPref* in_EBLPref,
								 TBrowserPref* in_browserPref);

/*!
 *	<h2>Loading preferences from buffer.</h2>
 *		
 *	Before calling this function, both preference sets have to be initialized.
 *	To avoid memory leaks, both sets have to be finalized after using.
 *
 *	\param self	EBL instance
 *	\param in_buffer buffer with preference data
 *	\param in_bufferLen length of given buffer
 *	\param inout_EBLPrefSet set of EBL settings
 *	\param inout_browserPrefSet set of browser settings
 *
 *  \see EBL_BrowserPrefSet_initialize
 *  \see EBL_BrowserPrefSet_finalize
 *	\see EBL_PrefSet_initialize
 *	\see EBL_PrefSet_finalize
 *
 *	\return slim_true if operation successful, slim_false otherwise
 */
slim_bool EBL_loadSettingsFromBuffer(hEBL self, slim_byte* in_buffer,
									 slim_int in_bufferLen,
									 sEBLPrefSet* inout_EBLPrefSet,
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
 *	\param self EBL instance
 *	\param inout_buffer buffer which has to be filled with data
 *	\param inout_bufferLen length of preference stream
 *	\param in_EBLPref EBL preference structure
 *	\param in_browserPref browser preference structure
 *
 *	\return slim_true if operation successful, slim_false otherwise
 */
slim_bool EBL_saveSettingsToBuffer(hEBL self, slim_byte* inout_buffer,
								   slim_int* inout_bufferLen,
								   sEBLPref* in_EBLPref,
								   TBrowserPref* in_browserPref);

/*!
 *	\brief <h2>Loading environment settings</h2>
 *
 *	By calling this function the environment settings will be loaded.
 *
 *	\param self EBL instance
 *	\param in_envPrefs
 *
 *	\return slim_true if operation successful, slim_false otherwise
 */
slim_bool EBL_loadEnvSettings(hEBL self, sEBLEnvironmentPrefs *in_envPrefs);

#ifdef SLIM_CONFIG_USE_HBBTV
/*!
 *	\brief <h2>Activating browser and EBL pref sets for an EBL
			   instance.</h2>
 *
 *	After editing browser and EBL pref sets is finished,
 *	the set preferences have to be activated by this function.
 *	in_browserSet and in_EBLSet are optional parameters.
 *	Each of them can point to slim_nil. In this case, they will be ignored.
 *
 *	\param self EBL instance
 *	\param in_browserSet Browser pref set which has to be activated in the
 *						 browser core.
 *	\param in_EBLSet EBL pref set which has to be activated in the
 *						 EBL instance.
 *	\param in_panel hEBLPanel that is to be the target of the active-panel-related settings
 *	\see EBL_PrefSet_initalize
 *	\see EBL_PrefSet_finalize
 *	\see EBL_PrefSet_set
 *	\see EBL_BrowserPrefSet_initialize
 *	\see EBL_BrowserPrefSet_finalize
 *	\see EBL_BrowserPrefSet_set
 */
void EBL_activatePrefSets(hEBL self, TBrowserPrefSet* in_browserSet,
				  		    sEBLPrefSet* in_EBLSet, hEBLPanel in_panel);
#else
/*!
 *	\brief <h2>Activating browser and EBL pref sets for an EBL
			   instance.</h2>
 *
 *	After editing browser and EBL pref sets is finished,
 *	the set preferences have to be activated by this function.
 *	in_browserSet and in_EBLSet are optional parameters.
 *	Each of them can point to slim_nil. In this case, they will be ignored.
 *
 *	\param self EBL instance
 *	\param in_browserSet Browser pref set which has to be activated in the
 *						 browser core.
 *	\param in_EBLSet EBL pref set which has to be activated in the
 *						 EBL instance.
 *	\see EBL_PrefSet_initalize
 *	\see EBL_PrefSet_finalize
 *	\see EBL_PrefSet_set
 *	\see EBL_BrowserPrefSet_initialize
 *	\see EBL_BrowserPrefSet_finalize
 *	\see EBL_BrowserPrefSet_set
 */
void EBL_activatePrefSets(hEBL self, TBrowserPrefSet* in_browserSet,
				  		    sEBLPrefSet* in_EBLSet);
#endif

#ifdef STB_PATCHES_193

/*!
 *	\brief <h2>Checking ini-file from filesystem.</h2>
 *
 *	By using this API function all linefeeds in ini-file settings will be replaced
 *	with the platform linefeed.
 *
 *	\param self EBL instance
 *	\param in_path path inclusive filename to the ini-file
 */
void EBL_checkIniFile(hEBL self, slim_char *in_path);
#endif

/*!
 *	\brief <h2>Reading ini-file from filesystem.</h2>
 *
 *	By using this API function all activated browser settings will be loaded
 *	from the filesystem.
 *
 *	\param self EBL instance
 *	\param inout_browserSet Browser Core preference structure
 *	\param inout_EBLSet EBL preference structure
 *	\param in_path path inclusive filename to the ini-file
 *
 *	\return success
 */
slim_int EBL_readIniFile(hEBL self, TBrowserPrefSet *inout_browserSet,
						 sEBLPrefSet *inout_EBLSet, slim_char *in_path);

/*!
 *	\brief <h2>Writing ini-file to filesystem.</h2>
 *
 *	By using this API function all activated browser settings will be saved
 *	to the filesystem.
 *
 *	\param self EBL instance
 *	\param browserPref Browser Core preference structure
 *	\param EBLPref EBL preference structure
 *	\param in_path path inclusive filename to the ini-file
 *
 *	\return SLIM_E_GENERIC on failure, SLIM_E_OK on success
 */
slim_int EBL_writeIniFile(hEBL self, TBrowserPref *browserPref,
						  sEBLPref *EBLPref, slim_char *in_path);

/*!
 *	\brief <h2>Setting proxy host and ports.</h2>
 *
 *	By calling this function, a proxy host is set. Additional it is necessary
 *	to set ports for HTTP and HTTPS.
 *	This is the second possibility to set proxy settings.
 *	Alternatively use "EBL_setBrowserPrefSet" to customize preferences
 *	individually, like setting different ports for HTTP and HTTPS.
 *
 *	\param self EBL instance
 *	\param in_proxy_addr proxy host
 *	\param in_proxy_port port for HTTP and HTTPS
 *
 *	\see EBL_setBrowserPrefSet
 */
void EBL_setProxy(hEBL self, slim_char* in_proxy_addr, slim_int in_proxy_port);

/*!
 *	\brief <h2>Setting primary and secondary DNS</h2>
 *
 *	By calling this function, primary and secondary DNS are set.
 *	This is the second possibility to set DNS settings.
 *	Alternatively use "EBL_setBrowserPrefSet" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_primary 
 *	\param in_secondary 
 *
 *	\see EBL_setBrowserPrefSet
 */
void EBL_setDNS(hEBL self, slim_char* in_primary, slim_char* in_secondary);

/*!
 *	\brief <h2>Setting auto detect language set.</h2>
 *
 *	By calling this function, auto detect encoding language set are set.
 *	Alternatively use "EBL_setEBLPrefSet" to change preferences.
 *
 *	\param self EBL instance
 *	\param in_langset 
 *
 *	\see EBL_setEBLPrefSet
 */
void EBL_setAutoDetectLangset(hEBL self, slim_int in_langset);

/*!
 *	\brief <h2>Setting rapid rendering mode.</h2>
 *
 *	This is the second possibility to set the rapid rendering mode.
 *	Alternatively use "EBL_setEBLPrefSet" to change preferences.
 *
 *	\param self EBL instance
 *	\param in_rapid 
 *
 *	\see EBL_setEBLPrefSet
 */
void EBL_setRapidRendering(hEBL self, slim_bool in_rapid);

/*!
 *	\brief <h2>Setting the UserAgent text used in HTTP.</h2>
 *
 *	By calling this function, the user agent is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_setBrowserPrefSet" to customize preferences.
 *	
 * \param self EBL instance
 * \param in_user_agent null-terminated UserAgent text 
 *
 *	\see EBL_setBrowserPrefSet
 */
void EBL_setUserAgent(hEBL self, slim_char* in_user_agent);

#ifdef STB_PATCHES_123
/*!
 *	\brief <h2>Setting the default style sheet.</h2>
 *
 *	By calling this function, the default style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_styleSheet the string containing the stylesheet data
 *
 *	\see EBL_BrowserPrefSet_set
 */
void EBL_setDefaultStyleSheet(hEBL self,
											slim_char* in_styleSheet);

/*!
 *	\brief <h2>Setting the user style sheet.</h2>
 *
 *	By calling this function, the user style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_styleSheet the string containing the stylesheet data
 *
 *	\see EBL_Settings_loadUserStyleSheet
 */
void EBL_setUserStyleSheet(hEBL self, slim_char* in_s);

/*!
 *	\brief <h2>Setting the default style sheet by loading a css file.</h2>
 *
 *	By calling this function, the default style sheet will be loaded from file.
 *	When the file has been loaded successful, the css will be set.
 *
 *	\param self EBL instance
 *	\param in_stylesheet filename of the css file
 *
 *	\see EBL_Settings_setDefaultStyleSheet
 */
slim_int EBL_loadDefaultStyleSheet(hEBL self, slim_char* in_stylesheet);

/*!
 *	\brief <h2>Setting the user style sheet by loading a css file.</h2>
 *
 *	By calling this function, the user style sheet will be loaded from file.
 *	When the file has been loaded successful, the css will be set.
 *
 *	\param self EBL instance
 *	\param in_stylesheet filename of the css file
 *
 *	\see EBL_Settings_loadDefaultStyleSheet
 */
slim_int EBL_loadUserStyleSheet(hEBL self, slim_char* in_stylesheet);

#else /* !STB_PATCHES_123 */

/*!
 *	\brief <h2>Setting the default style sheet.</h2>
 *
 *	By calling this function, the default style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_BrowserPrefSet_set" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_styleSheet the string containing the stylesheet data
 *
 *	\see EBL_BrowserPrefSet_set
 */
void EBL_setDefaultStyleSheet(hEBL self, slim_char* in_styleSheet);

/*!
 *	\brief <h2>Setting the default style sheet by loading a css file.</h2>
 *
 *	By calling this function, the default style sheet will be loaded from file.
 *	When the file has been loaded successful, the css will be set.
 *
 *	\param self EBL instance
 *	\param in_stylesheet filename of the css file
 *
 *	\see EBL_setDefaultStyleSheet
 *
 *	\return SLIM_E_GENERIC on no memory, SLIM_E_OK on success
 */
slim_int EBL_loadDefaultStyleSheet(hEBL self, slim_char* in_stylesheet);

#endif /* STB_PATCHES_123 */
/*!
 *	\brief <h2>Setting cookiehandler.</h2>
 *
 *	By calling this function, the default style sheet is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_setBrowserPrefSet" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_mode Set the cookie handling mode (ask, accept or ignore).
 *
 *	\see EBL_setBrowserPrefSet
 */
void EBL_setAcceptCookies(hEBL self, slim_int in_mode);

/*!
 *	\brief <h2>Consume all certificates.</h2>
 *
 *	By calling this function all certificates will be consumed.
 *	Keep in mind that a cert type is necessary (client, server, ca, root, crl).
 *	Alternatively "SLIM_CERT_TYPE_NONE" or "-1" will deliver all certificates
 *	of each type.
 *
 *	\param self EBL instance
 *	\param in_arg argument passed
 *	\param in_certType type of the cert
 *	\param in_proc callback function each certificate will be delivered to
 */
void EBL_enumAllCertificates(hEBL self, void* in_arg,
							 slim_int in_certType,
							 EBL_onEnumCertificateType in_proc);

/*!
 *	\brief <h2>Cosume all registered plugins.</h2>
 *
 *	By calling this function each registered plugin will be delivered to the
 *	given callback function.
 *
 *	\param self EBL instance
 *	\param in_arg argument passed
 *	\param in_proc this callback function is called for each plug in
 *
 */
void EBL_enumAllPlugins(hEBL self, void* in_arg, EBL_onEnumPluginType in_proc);

/*!
 *	\brief <h2>Enable a plugin.</h2>
 *
 *	This function activates or deactivates a plugin.
 *
 *	\param self EBL instance
 *	\param in_name name of the plugin
 *	\param in_enable active status
 *
 */
void EBL_enablePlugin(hEBL self, slim_char *in_name, slim_bool in_enable);

/*!
 *	\brief <h2>Setting popup handling.</h2>
 *
 *	By calling this function, the popup handling is set.
 *	Possible settings are "allow all", "block unwanted" and "block all".
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_setEBLPrefSet" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_block one of the EBLBlockPopups values
 *
 *	\see EBL_setEBLPrefSet
 */
void EBL_enablePopupBlocker(hEBL self, slim_int in_block);

/*!
 *	\brief <h2>Getting popup handling.</h2>
 *
 *	By calling this function, the currently set popup handling will be delivered.
 *	Possible settings are "allow all", "block unwanted" and "block all".
 *
 *	\param self EBL instance
 *
 *	\see EBL_enablePopupBlocker
 */
slim_int EBL_getPopupBlockerStatus(hEBL self);

/*!
 *	\brief <h2>Set fActiveMemoryHandler state  of the sEBLPref struct</h2>
 *
 *	\param self EBL instance
 *	\param in_mem fActiveMemoryHandler state of the sEBLPref struct, 0 is not
 *                              actived, otherwise is actived.
 */
void EBL_setActiveMemoryHandler(hEBL self, slim_int in_mem);

/*!
 *	\brief <h2>Get fActiveMemoryHandler state of the sEBLPref struct</h2>
 *
 *	\param self EBL instance
 *
 *	\return fActiveMemoryHandler state of the sEBLPref struct	
 */
slim_int EBL_getActiveMemoryHandler(hEBL self);

/*!
 *	\brief <h2>Set fMemoryHandlerInfo state of the sEBLPref struct</h2>
 *
 *	\param self EBL instance
 *	\param in_info fMemoryHandlerInfo state of the sEBLPref struct, 0 is not
 *                 actived, otherwise is actived.
 */
void EBL_setActiveMemoryHandlerInfo(hEBL self, slim_int in_info);

/*!
 *	\brief <h2>Get fMemoryHandlerInfo state of the sEBLPref struct</h2>
 *
 *	\param self EBL instance
 *
 *	\return fMemoryHandlerInfo state of the sEBLPref struct	
 */
slim_int EBL_getActiveMemoryHandlerInfo(hEBL self);

/*!
 *	\brief <h2>Setting the default panel size.</h2>
 *
 *	By calling this function, the default panel size is set.
 *	This is the second possibility to set the default panel size.
 *	Alternatively use "EBL_setEBLPrefSet" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_width 
 *	\param in_height 
 *
 *	\see EBL_setEBLPrefSet
 */
void EBL_setDefaultPanelSize(hEBL self, slim_int in_width, slim_int in_height);

slim_bool EBL_mayOpenWindow(hEBL self, TBrowserCommand *in_cmd);

/*!
 *	\brief <h2>Getting the default panel size.</h2>
 *
 *	By calling this function, if the setting manager is enable, 
 *	the fDefaultPanelWidth and fDefaultPanelHeight of fEBLSettings
 *	would be gotten, otherwise, desktop width and height would be 
 *	gotten.
 *
 *	\param self EBL instance
 *	\param out_width width of default panel size
 *	\param out_height height of default panel size
 *
 */
void EBL_getDefaultPanelSize(hEBL self, slim_int *out_width, slim_int *out_height);

/*!
 *	\brief <h2>Setting the scrollbar size.</h2>
 *
 *	By calling this function, the size of the scrollbar is set.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_setEBLPrefSet" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_size 
 */
void EBL_setScrollBarSize(hEBL self, slim_int in_size);

/*!
 *	\brief <h2>Getting a snapshot of browser's preferences.</h2>
 *
 *	By calling this function, all available preferences will be delivered
 *	and have to be read immediately after calling this function.
 *	The data must not be deleted or stored for further usage
 *	to avoid memory management problems.
 *
 *	\param self EBL instance
 *	\param out_preferences browser preferences structure to be filled in
 *	\param out_EBLPrefs preferences structure which is not included in the
 *							browser preferences
 *
 *	\see EBL_saveSettingsToFile
 *	\see EBL_saveSettingsToBuffer
 */
void EBL_getSettingsSnapshot(hEBL self, TBrowserPref* out_preferences,
							  sEBLPref* out_EBLPrefs);
/*@{*/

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
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setRecoverMemoryCB(hEBL self, EBL_onRecoverMemoryType in_proc,
								 void* in_arg);

/*!
 *	\brief <h2>Setting the focus info callback procedure.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setFocusInfoCB(hEBL self, EBL_onFocusInfoType in_proc, void* in_arg);

#ifdef STB_PATCHES_099
#ifdef EZB_USE_NUMPAD_ENTRY
void EBL_RegisterCB_drawafterfocusoutline(hEBL self, EBL_CB_drawafterfocusoutline in_proc);
void EBL_numpadCursorPosition(TPLPlate self, slim_char *in_string, slim_int in_byte, slim_int *out_x, slim_int *out_y);
slim_bool EBL_numpadLineUpDown(TPLPlate self, slim_char *in_string, slim_int in_maxlen, slim_int *inout_byte, slim_int in_delta);
#endif
#endif
/*!
 *	\brief <h2>Setting the scroll info callback procedure.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setScrollInfoCB(hEBL self, EBL_onScrollInfoType in_proc,
						 void *in_arg);

/*!
 *	\brief <h2>Setting the UI Control procedure.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setUIUpdateCB(hEBL self, EBL_onUIUpdateType in_proc,
					   void* in_arg);

/*!
 *	\brief <h2>Setting the downloader callback function.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument that will be passed with the callback to UI
 */
void EBL_setDownloaderCB(hEBL self, EBL_onDownloadType in_proc, void* in_arg);

/*!
 *	\brief <h2>Setting the text editor callback procedure.</h2>
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument passed from the TextEditorProc
 */
void EBL_setTextInputCB(hEBL self, EBL_onTextInputType in_proc, void* in_arg);

/*!
 *	\brief <h2>Setting the history callback procedure.</h2>
 *	The callback function is called when a history item is deleted.
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument passed to the in_proc when it is called
 */
void EBL_setHistoryUpdateCB(hEBL self, EBL_onUpdateHistoryType in_proc,
							void* in_arg);

/*!
 *	\brief <h2>Setting the callback functions for WML buttons support.</h2>
 *	The callback function is called whenever the WML button list changes.
 *
 *	\param self EBL instance
 *	\param in_proc callback function
 *	\param in_arg argument passed to the in_proc when it is called
 */
void EBL_setWMLButtonsUpdateCB(hEBL self, EBL_onWMLButtonsType in_proc,
							   void* in_arg);

/*!
 *	\brief <h2>The WML buttons has been clicked.</h2>
 *	This function is called...
 *
 *	\param self EBL instance
 *	\param in_arg the argument as passed with the EBL_CB_WMLButtons
				  function
 *	\param in_index index of the buttong clicked. The buttons must have
 *					zero-based index in order of adding them.
 */
void EBL_sendWMLEnterButtonEvent(hEBL self, slim_int in_arg, slim_int in_index);

/*!
 *	\brief <h2>Setting the file upload callback procedure</h2>
 *
 *	By calling this function, a callback procedure is set to control the file
 *	selection. After selecting a file, it has to be set. This is done by
 *	calling "EBL_FileUpload_setSelectedFile".
 *
 *	\param self EBL instance
 *	\param in_filecontrolproc callback function
 *	\param in_arg argument passed to the in_proc when it is called
 *
 *	\see EBL_setSelectedUploadFile
 */
void EBL_setFileUploadCB(hEBL self,
						 EBL_onFileControlBrowseType in_filecontrolproc,
						 void* in_arg);

/*@{*/

/*!
 *	\name BookmarkCategoryManager
 *
 *	<b>Description:</b>
 *	The BookmarkCategoryManager handles and administrates
 *	categories and containing bookmark items. Different to
 *	ordinary bookmarkmanagers, this one is based on a
 *	categorymanager. Adding categories is done dynamically,
 *	and the user is able to customize the categories for his
 *	needs. Note that category "0" is reserved for the browser
 *	history. After creating a category, it is able to contain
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
 *	"slim_true" will be returned. The max number of bookmarks includes
 *	also the number of history items. Therefore this count describes the
 *	total number of bookmark and history items.
 *	This is the second possibility to set this setting.
 *	Alternatively use "EBL_setEBLPrefSet" to customize preferences.
 *
 *	\param self EBL instance
 *	\param in_maxNumber max count of bookmark items
 *
 *	\return slim_false if the current number of bookmarks is bigger
 *			than in_maxNumber. Otherwise slim_true is returned.
 *
 *	\see EBL_setEBLPrefSet
 */
slim_bool EBL_setMaxBookmarkCount(hEBL self, slim_int in_maxNumber);

/*!
 *	\brief <h2>Adding a new bookmark item.</h2>
 *
 *	This function adds a new item to the bookmarkmanager.
 *	To keep in mind is that no bookmark item can be added if the max number
 *	of bookmark items is already reached. In this case, "-1" will be returned.
 *	Otherwise the ID of the new added bookmark item will be returned.
 *
 *	\param self EBL instance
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
slim_int EBL_addBookmark(hEBL self, slim_char* in_url, slim_char* in_title,
						 slim_char* in_description, slim_int in_category,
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
 *	\param self EBL instance
 *	\param in_id ID of the bookmark which ought to be deleted
 *	\param in_category Category which contains the bookmark
 *
 *	\return success Return true if bookmark item exists in given category.
 *					Otherwise return slim_false.
 */
slim_bool EBL_deleteBookmark(hEBL self, slim_int in_id,
							 slim_int in_category);

/*!
 *	\brief <h2>Deletes all bookmark items.</h2>
 *
 *	By calling this function all bookmark items excepting history items
 *	which are included in "category 0" will be deleted.
 *
 *	\param self EBL instance
 */
void EBL_deleteAllBookmarks(hEBL self);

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
 *	\param self EBL instance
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
 *	\return slim_true if the item with the given ID is not found, slim_false
					will be returned.
 */
slim_bool EBL_editBookmark(hEBL self, slim_int* inout_id, slim_char* in_url,
							 slim_char* in_title, slim_char* in_description,
							 slim_int in_category, slim_int in_categoryOld,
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
 *	\param self EBL instance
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
slim_int EBL_getFirstBookmark(hEBL self,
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
 *	\param self EBL instance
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
slim_int EBL_getNextBookmark(hEBL self,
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
 *	\param self EBL instance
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
slim_int EBL_getNthBookmark(hEBL self, slim_int in_id,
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
 *	\brief <h2>Getting the bookmark item index of bookmark list specified by an bookmark entry pix.</h2>
 *
 *	Index number of bookmark list for one bookmark item should begin from 0
 *
 *	\param self EBL instance
 *	\param in_pix Entry pix of the bookmark
 *	\param in_category Category in which the bookmark was located
 *
 *	\return Index in bookmark list of the bookmark or "-1" if it was not found.
 */
slim_int EBL_getBookmarkIndex(hEBL self, slim_int in_pix, slim_int in_category);

/*!
 *	\brief <h2>Getting the entry pix of one bookmark item specified by index of the bookmark list.</h2>
 *
 *	\param self EBL instance
 *	\param in_index Input index of the bookmark list
 *	\param in_category Category in which the bookmark was located
 *
 *	\return ID of the bookmark or "0" if it was not found.
 */
slim_int EBL_getBookmarkPixByIndex(hEBL self, slim_int in_index, slim_int in_category);

/*!
 *	\brief <h2>Getting the bookmark item specified by an URL.</h2>
 *
 *	By calling this function all applied categories will be searched after
 *	an item which is specified by a given URL. The first matching will be
 *	returned.
 *
 *	\param self EBL instance
 *	\param in_url URL of the bookmark which has to be given
 *	\param out_category Category in which the bookmark was located
 *
 *	\return ID of the bookmark or "0" if it was not found.
 */
slim_int EBL_getBookmarkByURL(hEBL self, slim_char* in_url,
							  slim_int* out_category);

/*!
 *	\brief <h2>Getting the number of bookmark items which are stored in the
 *				given category.</h2>
 *
 *	\param self EBL instance
 *	\param in_category Category which has to be counted
 *
 *	\see EBL_Bookmark_getAllCount
 *
 *	\return number of bookmarks
 */
slim_int EBL_getBookmarkCountInCategory(hEBL self, slim_int in_category);

/*!
 *	\brief <h2>Getting the number of all bookmarks of all categories.</h2>
 *
 *	\param self EBL instance
 *
 *	\return number of all bookmarks
 *
 *	\see EBL_Bookmark_getCountInCategory
 */
slim_int EBL_getAllBookmarkCount(hEBL self);

/*!
 *	\brief <h2>Getting the first category.</h2>
 *
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *	Note that different to getting bookmark items, in this case "-1" is
 *	returned, if no category is applied. Category "0" describes the history.
 *
 *	\param self EBL instance
 *	\param inout_categoryName 
 *	\param inout_categoryNameLen Length of the second custom value
 *	\param out_customValueOne First custom value of the category
 *	\param out_customValueTwo Second custom value of the category
 *
 *	\return ID of the category or "-1" if no category is applied.
 */
slim_int EBL_getFirstBookmarkCategory(hEBL self,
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
 * \param self EBL instance
 * \param inout_categoryName 
 * \param inout_categoryNameLen Length of the second custom value
 * \param out_customValueOne Third custom value of the bookmark
 * \param out_customValueTwo Second custom value of the category
 * 
 * \return ID of the category or "-1" if no category is applied or the last
 *		   category was delivered.
 */
slim_int EBL_getNextBookmarkCategory(hEBL self,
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
 *	\param self EBL instance
 *	\param in_categoryName Name of the new category
 *	\param out_customValueOne First custom value
 *	\param out_customValueTwo Second custom value
 *
 *	\return ID of the new category or "-1" if the category could not be added.
 */
slim_int EBL_addBookmarkCategory(hEBL self, slim_char* in_categoryName,
							     slim_int out_customValueOne,
							     slim_int out_customValueTwo);

/*!
 *	\brief <h2>Updates an already added category.</h2>
 *
 *	By calling this function a new category will be updated.
 *	Note that in_categoryName is mandatory.
 *	Otherwise no category will be added.

 *	\param self EBL instance
 *	\param in_id ID of the category which ought to be updated
 *	\param in_categoryName Name of the category
 *	\param out_customValueOne First custom value
 *	\param out_customValueTwo Second custom value
 *
 *	\return slim_true on success, slim_false on failure
 */
slim_bool EBL_editBookmarkCategory(hEBL self, slim_int in_id,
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
 *	\param self EBL instance
 *	\param in_categoryID ID of the category which ought to be deleted.
 *	\param in_move ID of the category all items should be moved to
 *
 *	\return slim_true will be returned if category is applied.
 *			Otherwise slim_false will be returned.
 */
slim_bool EBL_deleteBookmarkCategory(hEBL self, slim_int in_categoryID,
								     slim_int in_move);

/*!
 *	\brief <h2>Gets the number of applied categories.</h2>
 *
 *	Note that the number of applied categories is not the same as the max
 *	number of available categories. This count describes only the already
 *	created categories.
 *
 *	\param self EBL instance
 *
 *	\return number of categories
 */
slim_int EBL_getBookmarkCategoryCount(hEBL self);

/*@{*/

/*!
 *	\name HistoryManager
 *	<b>Description:</b>
 *	The HistoryManager handles bookmark items which are located
 *	in category "0" of the bookmarkcategorymanager.
 *	History items are handled as a special case of bookmark items.
 *	These kind of bookmark items are created automatically.
 *	In this case no more customizing of history items is possible.
 *	But there is the possibility to define a max number of history
 *	items. If this number is reached and a new history item has
 *	been created, the earliest history item in the list will be
 *	deleted. The default value of max history items is "10".
 *	By changing the EBL setting "fMaxNumberHistoryItems",
 *	this value can be customized individually.
 */
/*@{*/

/*!
 *	\brief <h2>Setting the max count of registered history items.</h2>
 *   The value will be set to fMaxVisits in ini file
 *
 * \param self EBL instance
 * \param in_maxNumber max count of history items
 *
 *	\return slim_true on success
 */
slim_bool EBL_setMaxHistoryItems(hEBL self, slim_int in_maxNumber);

/*!
 *	\brief <h2>Deleting a history item.</h2>
 *
 *  Delete History item in the list
 *
 * \param self EBL instance
 * \param in_id ID of the history item which ought to be deleted
 *
 * \return success Return slim_true if item with ID in_id was found and
 *		   deleted. Otherwise slim_false will be returned.
 */
slim_bool EBL_deleteHistoryItem(hEBL self, slim_int in_id);

/*!
 *	\brief <h2>Deleting all history items.</h2>
 *
 *	By calling this function, all history items will be deleted,
 *	except the current active url.
 *
 *	\param self EBL instance
 */
void EBL_deleteAllHistoryItems(hEBL self);

/*!
 *	\brief <h2>Getting the first history item.</h2>
 *
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *
 *	\param self EBL instance
 *	\param out_url URL of the bookmark
 *	\param inout_urlLen Length of the url string
 *	\param out_title Title of the bookmark
 *	\param inout_titleLen Length of the title
 *	\param out_customValue Custom value of the bookmark, not used
 *	\param inout_customValueLen Length of the custom value, not used
 *
 *	\return history ID or "0" if no history item exists.
 */
slim_int EBL_getFirstHistoryItem(hEBL self, slim_char* out_url,
								 slim_int* inout_urlLen,
								 slim_char* out_title,			
								 slim_int* inout_titleLen,
								 slim_char* out_customValue,
								 slim_int* inout_customValueLen);

/*!
 *	\brief <h2>Getting the next history item.</h2>
 *
 *	Keep in mind that before getting string data, memory
 *	has to be allocated. Therefore this function has to be called two times.
 *	First time to find out how much bytes will be necessary for each string.
 *	After allocating memory, this function has to be called a second time to
 *	get all wanted data.
 *
 *	\param self EBL instance 
 *  \param in_curpix current position in the list
 *	\param out_url URL of the bookmark
 *	\param inout_urlLen Length of the url string
 *	\param out_title Title of the bookmark
 *	\param inout_titleLen Length of the title
 *	\param out_customValue Custom value of the bookmark, not used
 *	\param inout_customValueLen Length of the custom value, not used
 *
 *	\return ID of next history item or "0" if no history item exists or all
 *			items have been delivered.
 */
slim_int EBL_getNextHistoryItem(hEBL self, slim_pix in_curpix,slim_char* out_url,
								slim_int *inout_urlLen,
								slim_char* out_title,			
								slim_int* inout_titleLen,
								slim_char* out_customValue,
								slim_int* inout_customValueLen);

/*!
 *	\brief <h2>Getting the number of all history items.</h2>
 *
 *	By calling this function the number of saved history items will be
 *	returned. 
 *
 *	\param self EBL instance
 *
 *	\return Number of applied history items.
 */
slim_int EBL_getHistoryItemsCount(hEBL self);
/*@{*/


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
 *	\param self EBL instance
 *	\param in_mimetype Identifier of the MIME type registered with NetFront.
 *	\param in_extensions List of file extensions (separated by space).
 *
 *	\return slim_true if successful, slim_false otherwise.
 */
slim_bool EBL_addDownloadEntry(hEBL self, slim_int in_mimetype,
									slim_char* in_extensions);

/*!
 *	\brief <h2>Adding a download entry by user</h2>
 *
 *	By calling this function, a download entry is added, any MIMEType is 
 *  allowed
 *
 *	\param self EBL instance
 *	\param in_url link to download
 *	\param in_length url string length
 *  \param in_pix entry pix
 *
 *	\return slim_nil on failure
 */
slim_pix EBL_addDownloadEntryByUser(hEBL self, unsigned char* in_url, slim_int in_length, slim_pix in_pix);

/*!
 *	\brief <h2>Adding a download entry</h2>
 *
 *	By calling this function, a download entry is added, i.e. specification of
 *	data that is to be downloaded by NetFront, consisting of MIME type
 *	information and file extensions.
 *
 *	\param self EBL instance
 *	\param in_mimetype MIME type string that will be registered with NetFront.
 *	\param in_extensions List of file extensions (separated by space).
 *
 *	\return slim_true if successful, slim_false otherwise.
 */
slim_bool EBL_addDownloadEntryWithMIMERegistration(hEBL self,
													slim_char* in_mimetype,
													slim_char* in_extensions);

/*!
 *	\brief <h2>Getting the identifier of the first download entry.</h2>
 *	Used to enumerate all entries.
 *
 *	\param self EBL instance
 *
 *	\return identifier of the first download entry.
 *			 May be used to obtain entry data.
 */
slim_int EBL_getFirstDownloadEntry(hEBL self);

/*!
 *	\brief <h2>Getting the identifier of the next download entry
 *	Used to enumerate all entries.</h2>
 *
 * \param self EBL instance
 * \return identifier of the next download entry
 *		May be used to obtain entry data.
 */
slim_int EBL_getNextDownloadEntry(hEBL self);

/*!
 *	\brief <h2>Getting data associated with the download entry.</h2>
 *
 *	Download entry specifies what mimetype/suffix combinations
 *	will be downloaded by NetFront after selecting associated anchor.
 *
 *	\param self EBL instance
 *	\param out_mimetype buffer to be filled in with MIME type information
 *	\param inout_mimetypelen length of the buffer for MIME information
 *	\param out_suffix buffer to be filled in with suffix (file extension)
 *	\param inout_suffixlen length of the suffix buffer
 */
void EBL_getDownloadEntryData(hEBL self,
									 slim_char* out_mimetype,
									 slim_int* inout_mimetypelen,
									 slim_char* out_suffix,
									 slim_int* inout_suffixlen);

/*!
 *	\brief <h2>Getting the identifier of the first downloaded item.</h2>
 *
 *	Used to enumerate all items.
 *
 *	\param self EBL instance
 *
 *	\return identifier of the first downloaded item.
 *						May be used to obtain item data.
 */
slim_int EBL_getFirstDownloadItem(hEBL self);

/*!
 *	\brief <h2>Getting the identifier of the next downloaded item.</h2>
 *
 *	Used to enumerate all items.
 *
 *	\param self EBL instance
 *
 *	\return identifier of the next downloaded item.
 *		May be used to obtain item data.
 */
slim_int EBL_getNextDownloadItem(hEBL self);

/*!
 *	\brief <h2>Getting data associated with the downloaded item.</h2>
 *
 *	Download item specifies to what file the data is downloaded,
 *	what is the url where the data is retrieved from,
 *	what is the MIME type of the downloaded data,
 *	what are the total and current lengths.
 *
 *	\param self EBL instance
 *	\param out_url buffer to be filled in with URL information
 *	\param inout_urllen length of the buffer for URL information
 *	\param out_mimetype buffer to be filled in with MIME type information
 *	\param inout_mimetypelen length of the buffer for MIME information
 *	\param out_filename buffer to be filled in with filename
 *	\param inout_filenamelen length of the buffer for filename information
 *	\param out_totallength total length of the downloaded item
 *	\param out_currentlength currently downloaded length of the item
 */
void EBL_getDownloadItemData(hEBL self,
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
 *	\param self EBL instance
 *	\param in_downloaditem identifier of the item to be stopped.
 */
void EBL_stopDownloadItem(hEBL self, slim_int in_downloaditem);

/*!
 *	\brief <h2>Deleting the indicated item.</h2>
 *
 *	\param self EBL instance
 *	\param in_downloaditem identifier of the item to be deleted.
 */
void EBL_deleteDownloadItem(hEBL self, slim_int in_downloaditem);

/*!
 *	\brief <h2>Resuming download of the indicated item.</h2>
 *
 * \param self EBL instance
 * \param in_downloaditem identifier of the item to be downloaded.
 *
 * \return error code
 */
slim_int EBL_startDownloadItem(hEBL self, slim_int in_downloaditem);

/*!
 *	\brief <h2>Setting Download filename</h2>
 *
 *	By calling this function, the pointer is set to a filename where the
 *	current item is to be downloaded to.
 *	To be used only from the registered callback function!!!
 *
 *	\param self EBL instance
 *	\param in_filename filename where the item is to be stored to.
 *
 *	\return SLIM_E_OK if the filename has been set
 */
slim_int EBL_setDownloadFileName(hEBL self, slim_char* in_filename);

/*!
 *	\brief <h2>Getting filename where the current item is to be downloaded to.
 *		   </h2>
 *
 *	To be used only from the registered callback function!!!
 *
 *	\param self EBL instance
 *	\param out_filename buffer to be filled in with filename
 *	\param inout_filenamelen length of the buffer for filename information
 */
void EBL_getDownloadFileName(hEBL self, slim_char* out_filename,
								  slim_int* inout_filenamelen);

/*!
 *	\brief <h2>Getting filename where the current item is to be downloaded to.
 *		   </h2>
 *
 *	\param self EBL instance
 *	\param in_pix id of the download item
 *	\param out_filename buffer to be filled in with filename
 *	\param inout_filenamelen length of the buffer for filename information
 */
void EBL_getDownloadFileNameByPix(hEBL self, slim_pix in_pix,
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
 *	\param self EBL instance
 *	\param in_arg An argument to be passed to the in_proc when it is called.
 *	\param in_proc The callback procedure.
 *	\param in_scheme The scheme to be registered.
 *
 *	\return slim_true if successful, slim_false otherwise
 */
slim_bool EBL_addScheme(hEBL self, void* in_arg, EBL_onSchemeType in_proc,
						slim_char* in_scheme);

/*!
 *	\brief <h2>Unregistering an URL scheme.</h2>
 *
 * 	\param self EBL instance
 * 	\param in_scheme The scheme to be unregistered.
 *
 *	\return slim_true if successful, slim_false otherwise
 */
slim_bool EBL_removeScheme(hEBL self, slim_char* in_scheme);

/*!
 *	\brief <h2>Unregistering all URL schemes.</h2>
 *
 * 	\param self EBL instance
 *
 *	\return slim_true
 */
slim_bool EBL_removeAllScheme(hEBL self);

/*!
 *	\brief <h2>Getting scheme name by id.</h2>
 *
 * 	\param self EBL instance
 * 	\param in_id scheme id in scheme list
 * 	\param out_scheme output scheme name 
 *
 *	\return slim_true if the scheme name by id is existed and not null, slim_false otherwise
 */
slim_bool EBL_getSchemeNameByID(hEBL self, slim_int in_id, TString *out_scheme);
/*@{*/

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
 *	typedef void (*EBL_OnEnumCookiesType)
 *
 *	\param self EBL instance
 *	\param in_arg parameter passed for callback function
 *	\param in_proc callback function pointer
 */
void EBL_enumAllCookies(hEBL self, void* in_arg, EBL_onEnumCookiesType in_proc);

/*!
 *	\brief <h2>Getting the cookie buffer from the browser.</h2>
 *
 *	By calling this function all cookie data will be saved in a stream.
 *	Keep in mind that the buffer can only be filled if memory was allocated
 *	before. So it is necessary to call this function two times.
 *	First to find out the length of the buffer and second to fill the
 *	buffer with data.
 *
 * \param self EBL instance
 * \param out_buf outgoing buffer with string in TSV format
 * \param inout_bufLen Length of outgoing buffer
 */
void EBL_saveCookiesToBuffer(hEBL self, slim_char* out_buf,
							 slim_int* inout_bufLen);

/*!
 *	\brief <h2>Setting a cookie buffer.</h2>
 *
 *	By calling this function a string containing a cookie data stream
 *	in TSV format will be send to the browser core.
 *
 *	\param self EBL instance
 *	\param in_buf buffer with string in TSV format
 *	\param in_bufLen Length of buffer
 *
 *	\return slim_true if successful, slim_false otherwise
 */
slim_bool EBL_loadCookiesFromBuffer(hEBL self, slim_char* in_buf,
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
 *	\param self EBL instance
 *	\param in_filename optional filename
 */
void EBL_loadCookiesFromFile(hEBL self, slim_char* in_filename);

#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
/*!
 *	\brief <h2>Appends special(filtered without expiration date) cookies to the EBLList in fEBLCookieList</h2>
 *
 *	This function gets the cookie context from the browser core
 *	and appends the filtered cookies to the list.

 *
 *	\param self EBL instance
 *	\param in_url the domain where the cookies belong to.
 */

void EBLCookie_AppendSpecialCookiesToList(hEBL self, slim_char* in_domain);

/*!
 *	\brief <h2>get special(filtered without expiration date) cookies from the givrn URL and fills the array</h2>
 *
 *	This function gets the cookie context from the browser core
 *	and copies the cookies to the array.
 *	For initializing the array we need the amount of cookies. The cookie amount will be stored in out_cookie_amount
 *  Uage:  EBLCookie_GetSpecialCookieList( self, in_url, cookie_amount, slim_nil);
 *  Second call to fill array will be
 *  Uage:  EBLCookie_GetSpecialCookieList( self, in_url, cookie_amount, inout_cookie_array);
 *
 *	\param self EBL instance
 *	\param in_url the domain where the cookies belong to.
 *	\param out_cookie_amount the amount of cookies which can be passed.
 *	\param inout_cookie_array the array where the cookies are copied.
 */
void EBLCookie_GetSpecialCookieList(hEBL self, slim_char* in_url, slim_int* out_cookie_amount, TEBLCookiePairValue* inout_cookie_array[]);


#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/

void EBL_saveCookiesToFile(hEBL self, slim_char* in_filename);

/*!
 *	\brief <h2>Deleting one selected cookie.</h2>
 *
 *	By calling this function one selected cookie item will be deleted.
 *	To describe the cookie, all parameter have to be filled.
 *
 *	\param self EBL instance
 *	\param in_name name of the cookie
 *	\param in_value value of the cookie
 *	\param in_domain domain of the cookie
 *	\param in_path path of the cookie
 *
 *	\return count of deleted cookies
 */
slim_int EBL_deleteCookie(hEBL self, slim_char* in_name,
						  slim_char* in_value, slim_char* in_domain,
						  slim_char* in_path);

/*!
 *	\brief <h2>Deleting all handled cookies.</h2>
 *
 *	By calling this function all cookies handled by the browser are cleared.
 *
 *	\param self EBL instance
 */
void EBL_deleteAllCookies(hEBL self);

/*!
 *	\brief <h2>Deleting all handled cookies and delete file.</h2>
 *
 *	By calling this function all cookies handled by the browser are cleared.
 *	Also the file described in "in_filename" will be deleted.
 *	To clear the cooie buffer only, use "slim_nil" for the parameter
 *	"in_filename".
 *
 *	\param self EBL instance
 *	\param in_filename path inclusive filename
 */
void EBL_clearCookiesAndDeleteFile(hEBL self, slim_char* in_filename);
/*@{*/

#ifdef STB_PATCHES_127

/*!
 *	\brief <h2>Set focus outline color.</h2>
 *
 *	By calling this function the focus outline will use new color.
 *
 *	\param self EBL instance
 *	\param in_color color value
 */
void EBL_SetDrawFocusOutlineColor(hEBL self, TColor in_color);
#endif /* STB_PATCHES_127 */



/*void EBL_setFocusColor(hEBL self, TColor in_text_color, TColor in_bg_color);*/

/*@}*/

/*!
 *  By calling this function get the scrollbar's size.
 *  \param self EBL instance
 *	\brief <h2>By calling this function get the scrollbar's size</h2>
 *	\param self EBL instance
 *
 *	\return scrollbar's size
 */ 
slim_int EBL_getScrollbarSize(hEBL self);

#ifdef SLIM_CONFIG_USE_HBBTV
slim_handle EBL_getAppMgr(hEBL self);
void EBL_setAppMgr(hEBL self, slim_handle in_appmgr);
#endif /* SLIM_CONFIG_USE_HBBTV */

/*!
 *	\brief <h2>Set the currently window's size</h2>
 *
 *	\param self EBL instance
 *	\param in_fixedwindow fixed window mode
 *	\param in_width width of the fixed window
 *	\param in_height height of the fixed window
 */ 
void EBL_setCurrentVitualCanvas(hEBL self, slim_bool in_fixedwindow, slim_int in_width, slim_int in_height);

/*!
 *	\brief <h2>Get the currently window's size</h2>
 *
 *	\param self EBL instance
 *	\param out_width width of the fixed window
 *	\param out_height height of the fixed window
 *
 *	\return the fixed window mode
 */ 
slim_bool	EBL_getCurrentVitualCanvas(hEBL self, slim_int *out_width, slim_int *out_height);

/*!
 *	\brief <h2>Get the TWebDataManage struct</h2>
 *
 *	\param self EBL instance
 *
 *	\return pointer to the TWebDataManage sturct
 */ 
TWebDataManager* EBL_getWebDataManager(hEBL self);

/*!
 *	\brief <h2>Get the first visit url</h2>
 *
 *	\param self EBL instance
 *	\param out_buf a url string
 *	\param out_buflen a url string's length
 *
 *	\return pointer to the next node.
 */ 
slim_pix EBL_getFirstVisitString(hEBL self, slim_char *out_buf,
								 slim_int *out_buflen);

/*!
 *	\brief <h2>Get the next visit url</h2>
 *
 *	\param self EBL instance
 *	\param in_pix pointer to the currently node
 *	\param out_buf a url string
 *	\param out_buflen a url string's length
 *
 *	\return pointer to the next node.
 */
slim_pix EBL_getNextVisitString(hEBL self, slim_pix in_pix, slim_char *out_buf,
								slim_int *out_buflen);

/*!
 *	\brief <h2>Get a pointer to the TAWSControlInfo struct</h2>
 *
 *	\param self EBL instance
 *	\param in_control  pointer to TAWSControl
 *	\param out_info pointer to the TAWSControlInfo struct
 */
void EBLPanel_getControlInfo(hEBLPanel self, TAWSControl in_control,
							 TAWSControlInfo *out_info);

/*!
 *	\brief <h2>Get the config file's state of EBL instance</h2>
 *
 *	\param self EBL instance
 *
 *	\return the value of config file state
 */							 
slim_int EBL_GetIniState(hEBL self);

/*!
*	\brief switches browser into online or offline mode
*
*	\param in_ebl EBL instance
*	\param in_isOffline slim_true = offline, slim_false = online
*/
void EBL_setBrowserOnOfflineMode(hEBL in_ebl, slim_bool in_isOffline);

/*!
*	\brief switches browser into memory crisis handler mode
*
*	\param in_ebl EBL instance
*/
void EBL_setBrowserMemoryCrisisMode(hEBL in_ebl);

/*!
 *	\brief <h2>Get rectangle size of the desktop area</h2>
 *
 *	\param self EBL instance
 *	\param out_rect rectangle size of the desktop area 
 */
void EBL_getDesktopRect(hEBL self, TRect* out_rect);

/*!
 *	\brief <h2>Get rectangle size of the full screen area</h2>
 *
 *	\param self EBL instance
 *	\param out_r rectangle size of the full screen area 
 */
void EBL_getFullscreenRect(hEBL self, TRect* out_r);


#ifdef STB_PATCHES_SOP_WHITE_LIST
void EBL_addWhiteFile(hEBL self,slim_char *in_url_string);
slim_int EBL_whiteFilesListLenght(hEBL self);
void EBL_deleteWhiteFile(hEBL self,slim_char *in_url_string);
slim_pix EBL_getFirstWhiteFilePix(hEBL self);
slim_pix EBL_getLastWhiteFilePix(hEBL self);
slim_pix EBL_getNextWhiteFilePix(hEBL self,slim_pix in_pix);
slim_char* EBL_getWhiteFile(hEBL self,slim_pix in_pix);
void EBL_removeAllWhiteList(hEBL self);
#endif /*STB_PATCHES_SOP_WHITE_LIST*/

#ifdef STB_PATCHES_SOP_BLACK_LIST
void EBL_enableBlackList(hEBL self,slim_bool in_enable);
slim_bool EBL_isBlackListEnabled(hEBL self);
void EBL_addBlackFile(hEBL self,slim_char *in_url_string);
slim_int EBL_blackFilesListLenght(hEBL self);
void EBL_deleteBlackFile(hEBL self,slim_char *in_url_string);
slim_pix EBL_getFirstBlackFilePix(hEBL self);
slim_pix EBL_getLastBlackFilePix(hEBL self);
slim_pix EBL_getNextBlackFilePix(hEBL self,slim_pix in_pix);
slim_char* EBL_getBlackFile(hEBL self,slim_pix in_pix);
void EBL_removeAllBlackList(hEBL self);
#endif /*STB_PATCHES_SOP_BLACK_LIST*/

#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
void EBL_UpdateHistoryBlacklistMask(hEBL self);
#endif /*STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/

#ifdef SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST
void EBL_addExcludedExtension(hEBL self,slim_char *in_url_string);
void EBL_removeAllExcludedExtensions(hEBL self);
#endif /* SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST*/

#ifdef STB_PATCHES_DISABLE_APP_CONSUMING_KEY
void EBL_disableAppConsuming(hEBL self, slim_bool in_disable);
#endif /* EBL_DISABLE_APP_CONSUMING*/

#ifdef EBL_USE_DRAWATONCE

/*!
 * \name Draw at once
 * <b>Description:</b>
 */

/*@{*/

 /*!
 *	\brief <h2>enable draw at once feature</h2>
 *
 *	\param self EBL instance
 *	\param in_enable enable or disable this feature
 */
void EBL_enableDrawAtOnce(hEBL self,slim_bool in_enable);

#ifdef STB_PATCHES_CUSTOM_DAO_SYNC
/*!
 *	\brief Register Callback function type EBL_SyncCommand
 *
 *	This API will register the customer sync Callback.
 *
 *	\param self		HEBL engine.
 *	\param in_sync_CB	Customer synchronisation Callback.
 */

void EBL_SetSyncCommandCB(hEBL self, SyncCommandHandler in_sync_CB);
#endif /* STB_PATCHES_CUSTOM_DAO_SYNC */

/*@}*/
#endif /* EBL_USE_DRAWATONCE */

 /*!
 *	\brief <h2>Remove master key of the TWebDataManager struct</h2>
 *
 *	\param self EBL instance
 */
#ifdef EBL_USE_WEBDATA_MANAGER
void EBL_webdataRemoveMasterKey(hEBL self);
#endif /* EBL_USE_WEBDATA_MANAGER */

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
 /*!
 *	\brief <h2>Set value of the EBLSwiftNaviType enum</h2>
 *
 *	\param self EBL instance
 *	\param in_type value of the EBLSwiftNaviType enum
 */
void EBL_SetSwiftNaviType(hEBL self, EBLSwiftNaviType in_type);
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */

void EBL_OnfocusCB(hEBL self);
void EBL_OnblurCB(hEBL self);

#ifdef SLIM_CONFIG_USE_HBBTV
void EBL_ApplicationManager_OnLowMemoryCB(hEBL self);
void EBL_ApplicationManager_OnApplicationLoadedCB(hEBL self);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
void EBL_ApplicationManager_OnApplicationLoadErrorCB(hEBL self);
void EBL_SearchManager_OnMetadataUpdateCB(hEBL self);
void EBL_SearchManager_OnMetadataSearchCB(hEBL self);
#endif
void EBL_ApplicationManager_OnApplicationUnloadedCB(hEBL self);

void EBL_VideoBroadcast_OnFullScreenChangeCB(hEBL self);
void EBL_VideoBroadcast_OnChannelChangeErrorCB(hEBL self);
void EBL_VideoBroadcast_OnChannelChangeSucceededCB(hEBL self);
void EBL_VideoBroadcast_OnPlayStateChangeCB(hEBL self);
void EBL_VideoBroadcast_OnPlayStateChangeErrorCB(hEBL self);
void EBL_VideoBroadcast_OnPlaySpeedChangedCB(hEBL self);
void EBL_VideoBroadcast_OnPlayPositionChangedCB(hEBL self);
void EBL_VideoBroadcast_OnRecordingEventCB(hEBL self);
void EBL_VideoBroadcast_OnStreamEventCB(hEBL self);
void EBL_VideoBroadcast_OnProgrammesChangedCB(hEBL self);

void EBL_DownloadManager_OnDownloadStateChangeCB(hEBL self);

void EBL_VideoBroadcast_OnParentalRatingChangeCB(hEBL self);
void EBL_VideoBroadcast_OnParentalRatingErrorCB(hEBL self);
void EBL_OnDRMMessageResultCB(hEBL self);
void EBL_OnDRMRightsErrorCB(hEBL self);
void EBL_OnContentPurchaseCB(hEBL self);
void EBL_OnContentPurchaseMessageReceivedCB(hEBL self);

void EBL_AVControl_OnFullScreenChangeAvcCB(hEBL self);
void EBL_AVControl_OnPlayStateChangeAvcCB(hEBL self);
void EBL_AVControl_OnPlaySpeedChangedAvcCB(hEBL self);
void EBL_AVControl_OnPlayPositionChangedAvcCB(hEBL self);
#endif /* SLIM_CONFIG_USE_HBBTV */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */

/*APP_EVENT_EXT_OPENURI */
void EBL_OnEvent_OpenURI(hEBL self);
void EBL_OnEvent_3PN_MultiCast(hEBL self);
#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/

#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
/*APP_EVENT_EXT_TPM_TCPWRAPPER*/
void EBL_OnEvent_TPM_TcpWrapper(hEBL self,TEvent* e);
/*APP_EVENT_EXT_TPM_AVCONTROL*/
void EBL_OnEvent_TPM_AVControl(hEBL self, TEvent* e);
#endif /*SLIM_CONFIG_USE_TPLUGINMANAGER*/
/*!
 *	\brief <h2>Get Current Panel</h2>
 *
 *	\param self EBL instance
 *
 *	\return pointer to the current Panel 
 */
hEBLPanel EBL_GetCurrentPanel(hEBL self);
#ifdef STB_PATCHES_103
#ifdef EZB_USE_HEAP_INFO
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_MOD_MEMORY
slim_int EBL_heap_used(void);
slim_int EBL_heap_main(void);
slim_int EBL_heap_detail(TAttachTank in_tank);
#else /* slim memory */
#define EBL_heap_size ((SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBreak) - SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryHeapBase)) >> SLIM_MEMORY_BLOG)
#define EBL_heap_used() (((EBL_heap_size - SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryRemainingBlocks)) << SLIM_MEMORY_BLOG) / 1024)
#endif /* else SLIM_CONFIG_MOD_MEMORY */
#endif /* !SLIM_CONFIG_MEMORY_ALTERNATIVE */
#endif /* EZB_USE_HEAP_INFO */
#endif /* end of patch 103*/

#ifdef SLIM_CONFIG_USE_WIDGET
#ifdef STB_PATCHES_WIDGET
void EBLPanel_SetWidgetParameters(hEBLPanel in_panel, slim_int in_nodeid, slim_int minWidth, slim_int minHeight,
				      slim_int maxWidth, slim_int maxHeight);
void EBLPanel_GetMinWidthHeight(hEBLPanel in_panel, slim_int *minWidth, slim_int *minHeight);
void EBLPanel_GetMaxWidthHeight(hEBLPanel in_panel, slim_int *maxWidth, slim_int *maxHeight);
void EBLPanel_GetWidgetNodeID(hEBLPanel in_panel, slim_int *out_node_id);
#endif /* STB_PATCHES_WIDGET */

/*!
 *	\brief <h2>Get Current Panel by node id</h2>
 *
 *	\param self EBL instance
 *	\param in_nodeid WMStorage node id related to the opened widget
 *
 *	\return pointer to the current Panel, return slim_nil if no match
 */
hEBLPanel EBL_GetPanelByNodeID(hEBL self, slim_int in_nodeid);

/*!
 *	\brief <h2>Set the widget's rectangle</h2>
 *
 *	\param self EBL instance
 *	\param in_rect a rectangle size
 */
void EBLPanel_setWidgetRect (hEBLPanel self, TRect* in_rect);

/*!
 *	\brief <h2>Get the widget's rectangle</h2>
 *
 *	\param self EBL instance
 *	\param out_rect pointer to the TRect struct
 */
void EBLPanel_getWidgetRect (hEBLPanel self, TRect* out_rect);
#endif /* SLIM_CONFIG_USE_WIDGET */

#ifdef STB_PATCHES_152
slim_int EBL_registerPluginMIMEInfo(hEBL self, slim_char *in_mimetype, slim_char *in_suffixes,
				slim_int in_id);
#endif /*STB_PATCHES_152*/

/*!
 *	\brief <h2>Check Panel is full screen</h2>
 *	\param self current panel
 *
 *	\return slim_true if panel is fullscreen, otherwise slim_false
 */
slim_bool EBLPanel_IsFullscreen(hEBLPanel self);

/*!
 *	\brief <h2>Set Panel to full screen</h2>
 *
 *	\param self current panel
 *	\param in_fullscreen fullscreen or not
 */
void EBLPanel_SetFullscreen(hEBLPanel self, slim_bool in_fullscreen);

/*!
 *	\brief <h2>get panel count</h2>
 *
 *	By calling this function to know how many panels exist
 *
 *	\param self EBL instance
 *
 *	\return count of panels
 */
slim_int EBL_getPanelCount(hEBL self);

/*!
 *	\brief <h2>get panel by indicated index</h2>
 *
 *	By calling this function to get panel
 *
 *	\param self EBL instance
 *	\param in_index Index of the panel
 *
 *	\return panel
 */
hEBLPanel EBL_getPanelByIndex(hEBL self, slim_int in_index);

#if defined SLIM_CONFIG_WEB_MODE_IPLAYER || defined STB_PATCHES_191
/*!
 *	\brief <h2>Abort any command or event in progress for the current window</h2>
 *
 *	By calling this function. It also aborts the window itself.
 *
 *	\param self EBL instance
 *
 *	\returns nothing
 */
void EBL_abortCurrentWindow(hEBL self);
#endif /* SLIM_CONFIG_WEB_MODE_IPLAYER */

hEBLPanel EBL_getPanelByWindow(hEBL self,TBrowserWindow* in_window);

#ifdef EBL_USE_JS_DEBUGGER

void EBL_setJSDebuggerCB(hEBL self,void* in_arg, 
					  EBL_onJSSourceFileAddType in_addfileproc,
					  EBL_onJSSourceFileAppendType in_appenproc,
					  EBL_onJSSourceCreateTabType in_createtabproc,
					  EBL_onJSSourceRemoveTabType in_removetabproc,
					  EBL_onJSDebuggerErrorType    in_errorproc
					  );

TURLString EBLJSDebugger_FileEntry_getFileURL(hEBLJSDebuggerFileEntry in_fileentry);

TString EBLJSDebugger_FileEntry_getFileSource(hEBLJSDebuggerFileEntry in_fileentry);

slim_int EBLJSDebugger_PanelEntry_getEntriesCount(hEBLJSDebuggerPanelEntry in_panelentry);

slim_int EBLJSDebugger_PanelEntry_getErrorCount(hEBLJSDebuggerPanelEntry in_panelentry);

slim_bool EBLJSDebugger_PanelEntry_isScriptEmbedded(hEBLJSDebuggerPanelEntry in_panelentry,slim_pix in_scriptpix);

hEBLJSDebuggerPanelEntry EBLJSDebugger_findPanelEntry(hEBLJSDebugger self,TBrowserPane* in_pane);

hEBLJSDebuggerErrorEntry EBLJSDebugger_PanelEntry_getErrorEntry(hEBLJSDebuggerPanelEntry in_panelentry,slim_int in_entryIdx);

hEBLJSDebuggerFileEntry EBLJSDebugger_PanelEntry_getFileEntry(hEBLJSDebuggerPanelEntry in_panelentry,slim_int in_entryIdx);

TBrowserWindow* EBLJSDebugger_PanelEntry_GetBrowserWindow(hEBLJSDebuggerPanelEntry in_panelentry);

TJSDebugInfo* EBLJSDebugger_ErrorEntry_GetDebugInfo(hEBLJSDebuggerErrorEntry in_errorEntry);

slim_wchar* EBLJSDebugger_ErrorEntry_GeErrorMessege( hEBLJSDebuggerErrorEntry in_errorEntry,slim_int* out_messagelength );

#endif

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG
/*
void EBLConsumptionMemory_getAllocatedMemory(slim_int *out_allocatedMemory);
void EBLConsumptionMemory_getAllocatedCounter(slim_int *out_allocatedCounter);
void EBLConsumptionMemory_getAllAllocCounter(slim_int *out_allAllocCounter);
void EBLConsumptionMemory_getAllFreeCounter(slim_int *out_allFreeCounter);
void EBLConsumptionMemory_getAllReallocCounter(slim_int *out_allReallocCounter);
void EBLConsumptionMemory_getErrorCounter(slim_int *out_errorCounter);
*/
void EBLConsumptionMemory_getConsumptionMemory(slim_int *out_declaredMemory, slim_int *out_allocatedMemory, slim_int *out_allocatedCounter,
											   slim_int *out_allAllocCounter, slim_int *out_allFreeCounter, slim_int *out_allReallocCounter,
											   slim_int *out_errorCounter, slim_int *out_totalFree,
											   slim_int *out_tankTotalFreeWithoutHeaders, slim_int *out_tankLongestBlocks);
void EBLConsumptionMemory_getConsumptionMemoryTypes(hEBL self, slim_int *out_pixmaps_no, slim_int *out_pixmap, slim_int *out_content, slim_int *out_jsEngine, slim_int *out_layoutEngine, slim_int *out_defined);

void EBLConsumptionMemory_debugDisplay(hEBL in_self);
void EBLConsumptionMemory_exampleOfUse(hEBL in_self);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG */

SLIM_END_C_LINKAGE

#endif /* _EBL_H_ */
