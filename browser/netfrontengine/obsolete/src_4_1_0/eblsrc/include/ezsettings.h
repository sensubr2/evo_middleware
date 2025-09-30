/*
	ezsettings.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef EZFRONT_SETTINGS_H
#define EZFRONT_SETTINGS_H


/*!
 *	\name Struct for additional and custom settings.
 *	<b>Description:</b>
 *	Two structures handle settings with additional and user defined data.
 *
 *	The two structures <b>sEZBFrontPref</b> and <b>sEZBFrontPrefFlag</b> are
 *	composing an EZFront preference set.
 *	Both structures contain the same datafields with the different that
 *	one struct contains the real data which has to be actived as setting.
 *	The other one contains just flags to signal if these settings have been
 *	changed and have to be activated.
 *	When initializing a EZFront pref set, all flags can be set to slim_false
 *	or to slim_true. If loading a pref set from file or buffer, it is useful
 *	to set all these flags to slim_true, so that all loaded data will be
 *	actived. Otherwise if setting some selected prefs, all flags have to be
 *	initalized to slim_false. By calling <b>EZBFront_PrefSet_set</b> one 
 *	selected position is changed, and only the belonging flag is set to
 *	slim_true. In this way all other prefs will persist.
 *	On the other hand <b>sEZBFrontPref</b> is used to get current setting data.
 *	Use <b>EZBFront_Settings_getSnapshot</b> to get a snapshot of currently
 *	used preferences.
 *
 *	\see EZBFront_PrefSet_initialize
 *	\see EZBFront_PrefSet_finalize
 *	\see EZBFront_Settings_getSnapshot
 */
/*@{*/

/*!
 *	\brief <h2>EZFront settings</h2>
 *
 *	The following structure contains all additional EZFront settings.
 */
struct sEZBFrontPref_
{
	slim_int	fHeapSize;				/*!< Memory size of the browser	*/
	slim_bool	fWirelessProfile;		/*!< Wireless profile enabled or disabled */
	slim_int	fWrapMode;				/*!< Default wrap mode. Each created
											 panel will get this mode as
											 default. Supported are
											 EZB_E_WRAP_AS_IS,
											 EZB_E_WRAP_JUSTFIT and
											 EZB_E_WRAP_SMARTFIT */
	slim_bool	fRapidRendering;		/*!< Enables or disabled rapid
											 rendering mode. This entry will be
											 used as default for each created
											 panel.*/
	slim_int	fDefaultBrowsingMode;	/*!< Default browsing mode. Each created 
											 panel will get this mode as
											 default.  Supported are
											 EZB_E_BROWSING_FULL,
											 EZB_E_BROWSING_TEXT and
											 EZB_E_BROWSING_RAPID */
	slim_int	fBlockPopup;			/*!< Sets the block popup mode.
											 Supported are
											 EZB_E_BLOCK_NO_POPUP,
											 EZB_E_BLOCK_ALL_POPUPS,
											 EZB_E_BLOCK_UNWANTED_POPUPS */
	slim_bool	fPanZoomMode;			/*!< Enables the Pan and Zoom mode */

	slim_int	fDefaultPanelWidth;		/*!< Default width of created panels */
	slim_int 	fDefaultPanelHeight;	/*!< Default height of created panels */
	slim_int 	fScrollbarSize;			/*!< Sets the size of the scrollbars in
											 in each panel */
	slim_int	fInsideScrolbarsize;	/*Sets the size of the scrollbars in
											 in each framework*/
	slim_int 	fMaxNumberCategories;	/*!< Sets the default max number of
											 bookmark categories. The default
											 value is set to 2. If this value
											 is set "0", number of categories
											 is unlimited. By increasing
											 the number of categories, the
											 categories are extended
											 dynamically */
	slim_int 	fMaxNumberBookmarks;	/*!< Sets the max number of bookmarks.
											 The default value is set to 0,
											 which describes no limit of
											 handled bookmarks. Keep in mind
											 that it is not possible to set
											 the max number smaller than the
											 number of currently handled
											 bookmarks */
	TString		fBookmarkPath;			/*!< This entry contains the current
											 path to the bookmark files.
											 This setting has to be set, if
											 the bookmarkmanager should save
											 the handled data to the
											 filesystem */
	TString		fCookiePath;			/*!< This entry contains the current
											 path to the cookie file. */
	TString		fWebDataPath;			/*!< This entry contains the path to
											 the webdata file */
	TString		fAuthDataPath;			/*!< If this path is set,
											 authentification will be saved */
	slim_bool	fEnableAutoSaveVisitList;/*!< This flag enables auto save of
											 the input history */
	TString		fVisitDataPath;			/*!< This path contains the list of all
											 visited webpages */
	TString		fSourceViewerCmdLine;	/*!< This path points to an executable editor
											for displaying the source code of a webpage */
#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER											 
	TString		fPlayerCap;			/*!< stream content*/
#endif
	slim_int	fCustomValueInt0;		/*!< This entry is one of ten
											 possibilities to save an integer
											 which contains customized data. */
	slim_int	fCustomValueInt1;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt2;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt3;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt4;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt5;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt6;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt7;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt8;		/*!< see fCustomValueInt0 */
	slim_int	fCustomValueInt9;		/*!< see fCustomValueInt0 */

	TString		fCustomValueChar0;		/*!< This entry is one of five
											 possibilities to save a string
											 which contains customized data. */
	TString 	fCustomValueChar1;		/*!< see fCustomValueChar0 */
	TString		fCustomValueChar2;		/*!< see fCustomValueChar0 */
	TString		fCustomValueChar3;		/*!< see fCustomValueChar0 */
	TString		fCustomValueChar4;		/*!< see fCustomValueChar0 */
	slim_bool	fActiveMemoryHandler;
	slim_bool	fMemoryHandlerInfo;
};
typedef struct sEZBFrontPref_ sEZBFrontPref;

/*!
 *	\brief <h2>EZFront pref flags</h2>
 *
 *	Equivalent to the structure above, this one contains all flags
 *	that signal if the setting data has to be changed.
 */
struct sEZBFrontPrefFlag_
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
	slim_bool	fDefaultPanelWidth;
	slim_bool 	fDefaultPanelHeight;
	slim_bool 	fScrollbarSize;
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
#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
	slim_bool	fPlayerCap;
#endif
	slim_int    fPanelMoveStep;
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
};
typedef struct sEZBFrontPrefFlag_ sEZBFrontPrefFlag;

/*!
 *	\brief <h2>EZFront preference set</h2>
 *
 *	The structure <b>sEZBFrontPrefSet</b> shows the combination of both
 *	EZFront pref structures. Together these struct build an EZFront pref set.
 */
struct sEZBFrontPrefSet_
{
	sEZBFrontPref			fPref;
	sEZBFrontPrefFlag		fFlag;
};
typedef struct sEZBFrontPrefSet_ sEZBFrontPrefSet;

/*@}*/

/*!
 * \name Macros for handling settings
 * <b>Description:</b> Macros to set browser and EZFront settings.
 */
/*@{*/

/*!
 *	\brief <h2>This macro is used to set a browser setting.</h2>
 *
 *	\param set a set of preferences
 *	\param in_name name of the setting element
 *	\param in_value value to set
 */
#define EZBFront_BrowserPrefSet_set(set, in_name, in_value) \
		TBrowserPrefSet_Set(set, in_name, in_value)

/*!
 *	\brief <h2>This macro is used to set a custom setting.</h2>
 *
 *	\param set browser instance
 *	\param in_name name of the setting element
 *	\param in_value value to set
 */

#define EZBFront_PrefSet_set(set, in_name, in_value) \
{ \
	((set)->fPref.in_name = (in_value)); \
	((set)->fFlag.in_name = slim_true); \
}

/*@}*/


#endif
