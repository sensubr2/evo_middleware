/*
	eblcookiemanager.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*#include <stdio.h>*/
#include "ebl.h"
#include "eblprivate.h"
#include "eblcookiemanager.h"
#include "eblsettingsmanager.h"

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_getCookieBuffer(hEBL self, slim_char* out_buf,
									  slim_int* inout_bufLen)
{
	TString		tStr = 0;
	slim_int	len;
	sEBL		*iself;
	slim_char	*str;

	iself = slim_handle_lock(self);
	tStr = TBrowser_SaveCookieEntries(iself->browserLib->fBrowser, &len);

	if (*inout_bufLen > 0 && out_buf)
	{
		if (len > 0)
		{
			str = TString_Lock(tStr);
			slim_memcpy(out_buf, str, len);
			TString_Unlock(tStr);
		}
	}

	*inout_bufLen = len;
	TString_Delete(tStr);
	slim_handle_unlock(self);
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
slim_bool EBLCookieManager_setCookieBuffer(hEBL self, slim_char* in_buf,
										   slim_int in_bufLen)
{
	slim_bool	ret = slim_false;
	sEBL		*iself;

	iself = slim_handle_lock(self);
	ret = TBrowser_LoadCookieEntries(iself->browserLib->fBrowser, in_buf,
									 in_bufLen);
	slim_handle_unlock(self);

	return ret;
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_clearCookieBuffer(hEBL self)
{
	sEBL*	iself;

	iself = slim_handle_lock(self);
	TBrowser_ClearCookieEntries(iself->browserLib->fBrowser);
	slim_handle_unlock(self);
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_RemoveEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{

	THTTPCookieEntry prev, next;
	iTHTTPCookieEntry *ientry;

	ientry = THTTPCookieEntry_Locate(in_entry);
	prev = ientry->fPrev;
	next = ientry->fNext;
	THTTPCookieEntry_Unlocate(in_entry);

	if (prev != slim_nil) { /* in_entry is not head */
		ientry = THTTPCookieEntry_Locate(prev);
		ientry->fNext = next;
		THTTPCookieEntry_Unlocate(prev);
	} else { /* in_entry is head */
		self->fHead = next;
		if (next != slim_nil) {
			ientry = THTTPCookieEntry_Locate(next);
			ientry->fPrev = slim_nil;
			THTTPCookieEntry_Unlocate(next);
		}
	}
	if (next != slim_nil) { /* in_entry is not tail */
		ientry = THTTPCookieEntry_Locate(next);
		ientry->fPrev = prev;
		THTTPCookieEntry_Unlocate(next);
	} else { /* in_entry is tail */
		self->fTail = prev;
		if (prev != slim_nil) {
			ientry = THTTPCookieEntry_Locate(prev);
			ientry->fNext = slim_nil;
			THTTPCookieEntry_Unlocate(prev);
		}
	}
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER

static slim_bool EBLCookiesManager_CompareCookieString(slim_char *in_str, TString in_tstr)
{
	slim_bool	ret = slim_false;

	if (in_tstr)
	{
		if (in_str == slim_nil)
		{
			ret = slim_true;
		}
		else
		{
			if (slim_strcmp(in_str, TString_Lock(in_tstr)) == 0)
			{
				ret = slim_true;
			}
			TString_Unlock(in_tstr);
		}
	}

	return ret;
}

slim_int EBLCookieManager_deleteCookie(hEBL self, slim_char* in_name,
								   slim_char* in_value, slim_char* in_domain,
								   slim_char* in_path)
{
	slim_int			ret = 0;
	THTTPCookies*		cookies;
	sEBL*			iself;
	THTTPCookieEntry	entry, nextentry;
	iTHTTPCookieEntry*	ientry;
	slim_bool			nameMatch = slim_false;
	slim_bool			valueMatch = slim_false;
	slim_bool			domainMatch = slim_false;
	slim_bool			pathMatch = slim_false;

	iself = slim_handle_lock(self);
	cookies = &TBrowser_HTTPStreamClass(iself->browserLib->fBrowser)->fCookie;

	entry = cookies->fHead;
	while (entry != slim_nil)
	{
		ientry = THTTPCookieEntry_Lock(entry);

		nameMatch = EBLCookiesManager_CompareCookieString(in_name, ientry->fName);
		valueMatch = EBLCookiesManager_CompareCookieString(in_value, ientry->fValue);
		domainMatch = EBLCookiesManager_CompareCookieString(in_domain, ientry->fDomain);
		pathMatch = EBLCookiesManager_CompareCookieString(in_path, ientry->fPath);

		nextentry = ientry->fNext;

		THTTPCookieEntry_Unlock(entry);

		if (nameMatch && valueMatch && domainMatch && pathMatch)
		{
			ientry = THTTPCookieEntry_Lock(entry);

			/* Delete data of cookie */
			if (ientry->fName != slim_nil)
			{
				TString_Delete(ientry->fName);
			}
			if (ientry->fValue != slim_nil)
			{
				TString_Delete(ientry->fValue);
			}
			if (ientry->fDomain != slim_nil)
			{
				TString_Delete(ientry->fDomain);
			}
			if (ientry->fPath != slim_nil)
			{
				TString_Delete(ientry->fPath);
			}

			THTTPCookieEntry_Unlock(entry);

			/* Remove cookie in buffer */
			EBLCookieManager_RemoveEntry(cookies, entry);

			THTTPCookieEntry_Delete0(entry);
			ret++;
		}

		entry = nextentry;
	}

	slim_handle_unlock(self);

	return ret;
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_clearAndDeleteAllCookies
	 (hEBL self, slim_char* in_filename)
{
	sEBL*					iself;
	slim_int				ret = -1;
	slim_char*				filename = slim_nil;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager		*isettings = slim_nil;
#endif


	iself = slim_handle_lock(self);

	if (in_filename != slim_nil)
	{
		filename = in_filename;
	}
#ifdef EBL_USE_SETTINGS_MANAGER
	else
	{
		isettings = slim_handle_lock(iself->fSettingsManager);
		if (isettings->fEBLSettings.fCookiePath)
		{
			filename = TString_Lock(isettings->fEBLSettings.fCookiePath);
		}
	}
#endif
	
	/* Delete cookie file */
	if (filename)
	{
		ret = slimFileDeletePeer(filename);
	}

	/* Clear cookie buffer */
	EBLCookieManager_clearCookieBuffer(self);

#ifdef EBL_USE_SETTINGS_MANAGER
	if (in_filename == slim_nil)
	{
		if (isettings->fEBLSettings.fCookiePath)
		{
			TString_Unlock(isettings->fEBLSettings.fCookiePath);
		}
		slim_handle_unlock(iself->fSettingsManager);
	}
#endif

	slim_handle_unlock(self);
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_getAllCookies
	 (hEBL self, void* in_arg, EBL_onEnumCookiesType in_proc)
{
	THTTPCookies*		cookies;
	sEBL*			iself;
	THTTPCookieEntry	entry;
	iTHTTPCookieEntry*	ientry;
	slim_char*			domain = slim_nil;
	slim_char*			path = slim_nil;
	slim_char*			name = slim_nil;
	slim_char*			value = slim_nil;
	slim_time*			expires = slim_nil;

	iself = slim_handle_lock(self);
	cookies = &TBrowser_HTTPStreamClass(iself->browserLib->fBrowser)->fCookie;

	entry = cookies->fHead;
	while (entry != slim_nil)
	{
		ientry = THTTPCookieEntry_Lock(entry);

		name = TString_Lock(ientry->fName);
		path = TString_Lock(ientry->fPath);
		domain = TString_Lock(ientry->fDomain);
		value = TString_Lock(ientry->fValue);
		expires = &ientry->fExpires;
		
		if (in_proc)
		{
			(*in_proc)(self, in_arg, name, value, domain, path, expires);
		}

		TString_Unlock(ientry->fName);
		TString_Unlock(ientry->fPath);
		TString_Unlock(ientry->fDomain);
		TString_Unlock(ientry->fValue);
		THTTPCookieEntry_Unlock(entry);

		entry = ientry->fNext;
	}
	
	slim_handle_unlock(self);
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_loadCookiesFromFile(hEBL self, slim_char* in_filename)
{
	sEBL*				iself;
	slim_int				filehandle = -1;
	slim_int				bufSize = 1024;
	slim_int				iRead = 0;
	slim_int				iPartRead = 1;
	slim_vhandle			dataHandle = 0;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager*		isettings = slim_nil;
#endif
	slim_char*				filename = slim_nil;

	iself = slim_handle_lock(self);

	if (in_filename != slim_nil)
	{
		filename = in_filename;
	}
#ifdef EBL_USE_SETTINGS_MANAGER
	else
	{
		isettings = slim_handle_lock(iself->fSettingsManager);
		if (isettings->fEBLSettings.fCookiePath)
		{
			filename = TString_Lock(isettings->fEBLSettings.fCookiePath);
		}
	}
#endif

	if (filename)
	{
		filehandle = slimFileOpenPeer(filename, SLIM_STREAM_READ);
		
		if (filehandle != -1)
		{
			dataHandle = slim_vhandle_alloc(bufSize);

			if (dataHandle)
			{
				while (iPartRead > 0)
				{
					iPartRead = slimFileReadPeer
								(filehandle,
								(slim_byte *)slim_vhandle_lock(dataHandle)
								+ iRead, bufSize - iRead);

					slim_vhandle_unlock(dataHandle);
			
					if (iPartRead <= 0)
					{
						break;
					}
					iRead += iPartRead;
		
					if (iRead == bufSize)
					{
						bufSize += 1024;
						slim_vhandle_realloc(dataHandle, bufSize);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
						if (!dataHandle)
						{
							break;
						}
#endif
					}
				}

				/* Check error */
				if (iRead > 0 && dataHandle)
				{	
					/* Load cookies into TBrowser */
					TBrowser_LoadCookieEntries(iself->browserLib->fBrowser,
											   slim_vhandle_lock(dataHandle),
											   iRead);
					slim_vhandle_unlock(dataHandle);
				}

				if (dataHandle)
				{
					slim_vhandle_free(dataHandle);
				}
			}
			slimFileClosePeer(filehandle);
		}
	}

#ifdef EBL_USE_SETTINGS_MANAGER
	if (in_filename == slim_nil)
	{
		if (isettings->fEBLSettings.fCookiePath)
		{
			TString_Unlock(isettings->fEBLSettings.fCookiePath);
		}
	}
	/*fSettingsManager of hEBL should be unlocked in last of EBLSettingsManager_SetPref*/
	/*slim_handle_unlock(iself->fSettingsManager);*/
#endif
	slim_handle_unlock(self);
}
#endif

#ifdef EBL_USE_COOKIE_MANAGER
void EBLCookieManager_saveCookiesToFile(hEBL self, slim_char* in_filename)
{
	sEBL*				iself;
	TString				tStr = slim_nil;
	slim_int			len = 0;
	slim_int			filehandle = -1;
	slim_byte*			buf;
	slim_int			iToWrite = 0;
	slim_int			iPartWritten = 0;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings = slim_nil;
#endif
	slim_char*			filename = slim_nil;

	iself = slim_handle_lock(self);

	if (in_filename != slim_nil)
	{
		filename = in_filename;
	}
#ifdef EBL_USE_SETTINGS_MANAGER
	else
	{
		isettings = slim_handle_lock(iself->fSettingsManager);
		if (isettings->fEBLSettings.fCookiePath)
		{
			filename = TString_Lock(isettings->fEBLSettings.fCookiePath);
		}
	}
#endif

	if (filename)
	{
		tStr = TBrowser_SaveCookieEntries(iself->browserLib->fBrowser, &len);
		if (tStr)
		{
			slimFileDeletePeer(filename);
			
			if (len > 0)
			{
				filehandle = slimFileOpenPeer(filename, SLIM_STREAM_WRITE |
					SLIM_STREAM_CREATE);
				
				if (filehandle != -1)
				{
					buf = (slim_byte *)TString_Lock(tStr);
					
					while (iToWrite < len)
					{
						iPartWritten = slimFileWritePeer(filehandle, &buf[iToWrite],
							len-iToWrite);
						
						/* An error occured... may be disc is full */
						if (iPartWritten < 0)
						{
							break;
						}
						iToWrite += iPartWritten;  
					}
				}
				slimFileClosePeer(filehandle);
#ifdef STB_PATCHES_199
				TString_Unlock(tStr);
#endif
			}
#ifdef STB_PATCHES_199
			TString_Delete(tStr);
#else
			TString_Unlock(tStr);
#endif
		}
	}

#ifdef EBL_USE_SETTINGS_MANAGER
	if (in_filename == slim_nil)
	{
		if (isettings->fEBLSettings.fCookiePath)
		{
			TString_Unlock(isettings->fEBLSettings.fCookiePath);
		}
		slim_handle_unlock(iself->fSettingsManager);	
	}
#endif

	slim_handle_unlock(self);
}
#endif
