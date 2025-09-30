/*
	eblsettings.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblsettings.h
*	\brief EBLSettings.h 
*/

#ifndef EBL_SETTINGS_H
#define EBL_SETTINGS_H


/*!
 *	\name Struct for additional and custom settings.
 *	<b>Description:</b>
 *	Two structures handle settings with additional and user defined data.
 *
 *	The two structures <b>sEBLPref</b> and <b>sEBLPrefFlag</b> are
 *	composing an EBL preference set.
 *	Both structures contain the same datafields with the different that
 *	one struct contains the real data which has to be actived as setting.
 *	The other one contains just flags to signal if these settings have been
 *	changed and have to be activated.
 *	When initializing a EBL pref set, all flags can be set to slim_false
 *	or to slim_true. If loading a pref set from file or buffer, it is useful
 *	to set all these flags to slim_true, so that all loaded data will be
 *	actived. Otherwise if setting some selected prefs, all flags have to be
 *	initalized to slim_false. By calling <b>EBL_setPrefSet</b> one 
 *	selected position is changed, and only the belonging flag is set to
 *	slim_true. In this way all other prefs will persist.
 *	On the other hand <b>sEBLPref</b> is used to get current setting data.
 *	Use <b>EBL_getSettingsSnapshot</b> to get a snapshot of currently
 *	used preferences.
 *
 *	\see EBL_initializeEBLPrefSet
 *	\see EBL_finalizeEBLPrefSet
 *	\see EBL_getSettingsSnapshot
 */
/*@{*/

/*!
 *	\brief <h2>EBL settings</h2>
 *
 *	The following structure contains all additional EBL settings.
 */
struct sEBLPref_
{
	slim_int	fHeapSize;					/*!< Memory size of the browser	*/
	slim_bool	fWirelessProfile;			/*!< Wireless profile enabled or disabled */
	slim_int	fWrapMode;					/*!< Default wrap mode. Each created
												 panel will get this mode as
												 default. Supported are
												 EBL_E_WRAP_AS_IS,
												 EBL_E_WRAP_JUSTFIT and
												 EBL_E_WRAP_SMARTFIT */
	slim_bool	fRapidRendering;			/*!< Enables or disabled rapid
												 rendering mode. This entry will be
												 used as default for each created
												 panel.*/
	slim_int	fDefaultBrowsingMode;		/*!< Default browsing mode. Each created 
												 panel will get this mode as
												 default.  Supported are
												 EBL_E_BROWSING_FULL,
												 EBL_E_BROWSING_TEXT and
												 EBL_E_BROWSING_RAPID */
	slim_int	fBlockPopup;				/*!< Sets the block popup mode.
												 Supported are
												 EBL_E_BLOCK_NO_POPUP,
												 EBL_E_BLOCK_ALL_POPUPS,
												 EBL_E_BLOCK_UNWANTED_POPUPS */
	slim_bool	fPanZoomMode;				/*!< Enables the Pan and Zoom mode */
	slim_bool	fEnableRedirectDialog;		/*!< Enables the redirect dialogs */
	slim_int	fDefaultPanelWidth;			/*!< Default width of created panels */
	slim_int 	fDefaultPanelHeight;		/*!< Default height of created panels */
	slim_int 	fScrollbarSize;				/*!< Sets the size of the scrollbars in
												 in each panel */
	slim_int	fInsideScrolbarsize;		/*!< Sets the size of the scrollbars in
												 in each framework*/
	slim_int 	fMaxNumberCategories;		/*!< Sets the default max number of
												 bookmark categories. The default
												 value is set to 2. If this value
												 is set "0", number of categories
												 is unlimited. By increasing
												 the number of categories, the
												 categories are extended
												 dynamically */
	slim_int 	fMaxNumberBookmarks;		/*!< Sets the max number of bookmarks.
												 The default value is set to 0,
												 which describes no limit of
												 handled bookmarks. Keep in mind
												 that it is not possible to set
												 the max number smaller than the
												 number of currently handled
												 bookmarks */
#ifdef STB_PATCHES_138
	slim_int 	fMaxNumberHistoryItems;	/*!< Sets the max number of history
											 items. The default value is set to
											 10. Keep in mind that it is not
											 possible to set the max number
											 smaller than the number of
											 currently handled history items */
#endif /* STB_PATCHES_138 */
	TString		fBookmarkPath;				/*!< This entry contains the current
												 path to the bookmark files.
												 This setting has to be set, if
												 the bookmarkmanager should save
												 the handled data to the
												 filesystem */
	TString		fCookiePath;				/*!< This entry contains the current
												 path to the cookie file. */
	TString		fWebDataPath;				/*!< This entry contains the path to
												 the webdata file */
	TString		fAuthDataPath;				/*!< If this path is set,
												 authentification will be saved */
	slim_bool	fEnableAutoSaveVisitList;	/*!< This flag enables auto save of
												 the input history */
	TString		fVisitDataPath;				/*!< This path contains the list of all
												 visited webpages */
	TString		fSourceViewerCmdLine;		/*!< This path points to an executable editor
												 for displaying the source code of a webpage */
	slim_int	fSwiftNaviStartMovePixel;	/*!< scroll will start if the mouse move pixel 
												 is more than that value */
	slim_int	fSwiftNaviAccelerateLimit;	/*!< value to decrease acceleration */
	slim_int	fSwiftNaviFriction;			/*!< the friction ratio */
	slim_int	fSwiftNaviProcessCycle;		/*!< the drawing interval of the scrolling process */
	slim_int	fSwiftNaviFirstVelocity;	/*!< the first velocity ratio */
	slim_int	fSmartNaviStartTime;		/*!< Swift Navi will start if the time gap between
												 mouse down and mouse up is less than that value */
	slim_bool	fScriptInhibitExecute;		/*!< Inhibit execution of some complicated
												 javascripts that are not supported completely */
	slim_bool	fScriptInhibitSrc;			/*!< Inhibit some complicated javascripts source
												 that are not supported completely */
	slim_int    fPanelMoveStep;             /*!< Move panel step. */	
	slim_int	fCustomValueInt0;			/*!< This entry is one of ten
												 possibilities to save an integer
												 which contains customized data. */
	slim_int	fCustomValueInt1;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt2;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt3;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt4;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt5;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt6;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt7;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt8;			/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt9;			/*!< see fCustomValueInt0 */

	TString		fCustomValueChar0;			/*!< This entry is one of five
												 possibilities to save a string
												 which contains customized data. */
	TString 	fCustomValueChar1;			/*!< see fCustomValueChar0 */
	TString		fCustomValueChar2;			/*!< see fCustomValueChar0 */
	TString		fCustomValueChar3;			/*!< see fCustomValueChar0 */
	TString		fCustomValueChar4;			/*!< see fCustomValueChar0 */
	slim_bool	fActiveMemoryHandler;		/*!< Memory handler which is active */
	slim_bool	fMemoryHandlerInfo;			/*!< Info about the memory handler */
#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
	slim_bool	fCookieAllowProtocols;		/*!< Custom protocol expansion.Accept cookies using other protocols */
#endif /*STB_PATCHES_COOKIE_ALLOW_PROTOCOLS */
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	slim_int	fCookieListLength;		/*!< list lenght */
#endif /*STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING */
};
typedef struct sEBLPref_ sEBLPref;

/*!
 *	\brief <h2>EBL pref flags</h2>
 *
 *	Equivalent to the structure above, this one contains all flags
 *	that signal if the setting data has to be changed.
 */
struct sEBLPrefFlag_
{
	slim_bool	fHeapSize;
	slim_bool	fWirelessProfile;
	slim_bool	fWrapMode;
	slim_bool	fRapidRendering;
	slim_bool	fDefaultBrowsingMode;
	slim_bool	fBlockPopup;
	slim_bool	fActiveMemoryHandler;
	slim_bool	fMemoryHandlerInfo;
	slim_bool	fPanZoomMode;
	slim_bool	fEnableRedirectDialog;
	slim_bool	fDefaultPanelWidth;
	slim_bool	fDefaultPanelHeight;
	slim_bool	fScrollbarSize;
	slim_bool	fInsideScrolbarsize;
	slim_bool	fMaxNumberCategories;
	slim_bool	fMaxNumberBookmarks;
	slim_bool	fBookmarkPath;
	slim_bool	fCookiePath;
	slim_bool	fWebDataPath;
	slim_bool	fAuthDataPath;
	slim_bool	fEnableAutoSaveVisitList;
	slim_bool	fVisitDataPath;
	slim_bool	fSourceViewerCmdLine;
	slim_bool	fSwiftNaviStartMovePixel;
	slim_bool	fSwiftNaviAccelerateLimit;
	slim_bool	fSwiftNaviFriction;
	slim_bool	fSwiftNaviProcessCycle;
	slim_bool	fSwiftNaviFirstVelocity;
	slim_bool	fSmartNaviStartTime;
	
	slim_bool	fScriptInhibitExecute;
	slim_bool	fScriptInhibitSrc;
	slim_bool	fPanelMoveStep;

	slim_bool	fCustomValueInt0;
	slim_bool	fCustomValueInt1;
	slim_bool	fCustomValueInt2;
	slim_bool	fCustomValueInt3;
	slim_bool	fCustomValueInt4;
	slim_bool	fCustomValueInt5;
	slim_bool	fCustomValueInt6;
	slim_bool	fCustomValueInt7;
	slim_bool	fCustomValueInt8;
	slim_bool	fCustomValueInt9;
	slim_bool	fCustomValueChar0;
	slim_bool	fCustomValueChar1;
	slim_bool	fCustomValueChar2;
	slim_bool	fCustomValueChar3;
	slim_bool	fCustomValueChar4;
#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
	slim_bool	fCookieAllowProtocols;
#endif /* STB_PATCHES_COOKIE_ALLOW_PROTOCOLS*/
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	slim_bool	fCookieListLength;		
#endif /*STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING */

};
typedef struct sEBLPrefFlag_ sEBLPrefFlag;

/*!
 *	\brief <h2>EBL preference set</h2>
 *
 *	The structure <b>sEBLPrefSet</b> shows the combination of both
 *	EBL pref structures. Together these struct build an EBL pref set.
 */
struct sEBLPrefSet_
{
	sEBLPref			fPref;	/*!< EBLPref structure */
	sEBLPrefFlag		fFlag;	/*!< EBLPrefFlag structure */
};
typedef struct sEBLPrefSet_ sEBLPrefSet;

/*@}*/

/*!
 * \name Macros for handling settings
 * <b>Description:</b> Macros to set browser and EBL settings.
 */
/*@}*/

/*!
 *	\brief <h2>This macro is used to set a browser setting.</h2>
 *
 *	\param set a set of preferences
 *	\param in_name name of the setting element
 *	\param in_value value to set
 */
#define EBL_setBrowserPrefSet(set, in_name, in_value) \
		TBrowserPrefSet_Set(set, in_name, in_value)

/*!
 *	\brief <h2>This macro is used to set a custom setting.</h2>
 *
 *	\param set browser instance
 *	\param in_name name of the setting element
 *	\param in_value value to set
 */

#define EBL_setEBLPrefSet(set, in_name, in_value) \
{ \
	((set)->fPref.in_name = (in_value)); \
	((set)->fFlag.in_name = slim_true); \
}

/*@}*/


#endif
