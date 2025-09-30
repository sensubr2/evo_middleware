/*
	eblsettingsmanager.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef EBL_SETTINGSMANAGER_H
#define EBL_SETTINGSMANAGER_H

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblsettings.h"
#include "eblprivate.h"

typedef enum SettingsTags
{
	EBL_E_SETTINGS_BEGIN_TAG = 1,
	EBL_E_SETTINGS_BROWSER_STRUCT_TAG,
	EBL_E_SETTINGS_CUSTOM_STRUCT_TAG,
	EBL_E_SETTINGS_DNS_PRIMARY_TAG,
	EBL_E_SETTINGS_DNS_SECONDARY_TAG,
	EBL_E_SETTINGS_DEFAULT_STYLE_SHEET_TAG,
	EBL_E_SETTINGS_NAVIGATOR_APP_CODE_NAME_TAG,
	EBL_E_SETTINGS_NAVIGATOR_APP_NAME_TAG,
	EBL_E_SETTINGS_NAVIGATOR_APP_VERSION_TAG,
	EBL_E_SETTINGS_NAVIGATOR_LANGUAGE_TAG,
	EBL_E_SETTINGS_NAVIGATOR_PLATFORM_TAG,
	EBL_E_SETTINGS_NAVIGATOR_USER_AGENT_TAG,
	EBL_E_SETTINGS_NO_PROXY_HOSTS_TAG,
	EBL_E_SETTINGS_PROXY_HOSTS_TAG,
	EBL_E_SETTINGS_START_PAGE_TAG,
	EBL_E_SETTINGS_USER_STYLE_SHEET_TAG,
	EBL_E_SETTINGS_BOOKMARK_PATH_TAG,
	EBL_E_SETTINGS_CATEGORY_PATH_TAG,
	EBL_E_SETTINGS_COOKIES_PATH_TAG,
	EBL_E_SETTINGS_WEBDATA_PATH_TAG,
	EBL_E_SETTINGS_AUTHDATA_PATH_TAG,
	EBL_E_SETTINGS_VISITDATA_PATH_TAG,
	EBL_E_SETTINGS_SOURCEVIEWER_PATH_TAG,
	EBL_E_SETTINGS_CACHE_PATH_TAG,
#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
	EBL_E_SETTINGS_PLAYER_CAP_TAG,
#endif
	EBL_E_SETTINGS_CUSTOM_CHAR_ONE_TAG,
	EBL_E_SETTINGS_CUSTOM_CHAR_TWO_TAG,
	EBL_E_SETTINGS_CUSTOM_CHAR_THREE_TAG,
	EBL_E_SETTINGS_CUSTOM_CHAR_FOUR_TAG,
	EBL_E_SETTINGS_CUSTOM_CHAR_FIVE_TAG,
	EBL_E_SETTINGS_USERSCRIPT_URL_TAG,
#ifdef STB_PATCHES_131
        /* Some compilers might issue a warning otherwise */
	EBL_E_SETTINGS_CHECKSUM_TAG = SLIM_INT_MAX
#else
	EBL_E_SETTINGS_CHECKSUM_TAG = 0xffffffff
#endif
} EBL_E_SETTINGS_TAGS;

#define	EBL_C_SETTINGS_FILE_VALID		0x0005
#define	EBL_C_SETTINGS_FILE_CORRUPT		0x0006

#define EBL_readBufAndFillBrowserPref(in_set, in_mode, in_buf, \
										   inout_lenToRead) \
{ \
	slim_int tmpLength = *(slim_int *)in_buf; \
	in_buf += sizeof(slim_int); \
	EBL_setBrowserPrefSet(in_set, in_mode, \
								String_NewSS(in_buf, tmpLength)); \
	in_buf += calculateAlignedBufferLen(tmpLength);\
	(*inout_lenToRead) -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int)); \
}

#define EBL_readBufAndFillPref(in_set, in_mode, in_buf, inout_lenToRead) \
{ \
	slim_int tmpLength = *in_buf; \
	in_buf += sizeof(slim_int); \
	EBL_setEBLPrefSet(in_set, in_mode, \
						 String_NewSS(in_buf, tmpLength)); \
	in_buf += calculateAlignedBufferLen(tmpLength);\
	(*inout_lenToRead) -= (calculateAlignedBufferLen(tmpLength) + sizeof(slim_int)); \
}

struct sEBLSettingsManager_
{	
	slim_int				fID;
#ifdef EBL_USE_SECUREFILE_MANAGER
	hEBLSecureFileManager	fSecureFileManager;
#endif
	sEBLPref				fEBLSettings;
};
typedef struct sEBLSettingsManager_ sEBLSettingsManager;

void EBLSettingsManager_initialize(hEBLSettingsManager* self, hEBL ebl);

void EBL_setBookmarkCategoryPath(hEBL self, slim_char* in_filename);
void EBL_Settings_setCookiePath(hEBL self, slim_char* in_filename);

slim_bool EBLSettingsManager_Register(hEBLSettingsManager in_settingsmanager,
									  hEBL self);

slim_bool EBLSettingsManager_DeserializeSettings
		  (hEBL self, slim_byte* in_buffer, slim_int in_bufferLen,
		  sEBLPrefSet* inout_EBLSet,
		  TBrowserPrefSet* inout_browserSet);

slim_bool EBLSettingsManager_SerializeSettings(hEBL self,
											   slim_byte* in_buffer,
											   slim_int* in_bufferLen,
											   sEBLPref* inout_EBLSet,
											   TBrowserPref* inout_browserSet);

slim_bool EBLSettingsManager_loadFromFile(hEBL self, slim_char* in_filename,
										  sEBLPrefSet* inout_eblPref,
										  TBrowserPrefSet* inout_browserPref);

slim_bool EBLSettingsManager_saveToFile(hEBL self, slim_char* in_filename,
										sEBLPref* inout_EBLPref,
										TBrowserPref* inout_browserPref);

slim_bool EBLSettingsManager_loadFromBuffer(hEBL self, slim_byte* in_buffer,
											slim_int in_bufferLen,
											sEBLPrefSet* inout_EBLPref,
											TBrowserPrefSet* inout_browserPref);

slim_bool EBLSettingsManager_saveToBuffer(hEBL self,
										  slim_byte* inout_buffer,
										  slim_int* inout_bufferLen,
										  sEBLPref* in_EBLPref,
										  TBrowserPref* in_browserPref);

#ifdef SLIM_CONFIG_USE_HBBTV
void EBLSettingsManager_SetPref(hEBLSettingsManager self, hEBL ebl, sEBLPrefSet* in_set, hEBLPanel in_panel);
#else
void EBLSettingsManager_SetPref(hEBLSettingsManager self, hEBL ebl, sEBLPrefSet* in_set);
#endif

#ifdef STB_PATCHES_140
void EBLSettingsManager_UnsetPref(hEBLSettingsManager self, hEBL ebl,
								sEBLPrefSet* in_set);
#endif /* STB_PATCHES_140 */

slim_bool EBLSettingsManager_finalize(hEBL self);

#endif
