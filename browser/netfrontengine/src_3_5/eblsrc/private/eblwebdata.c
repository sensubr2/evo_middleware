/*
	eblwebdata.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/



#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/brwlib.h>
#include "ebl.h"
#include "eblsettings.h"
#include "eblwebdata.h"
#include "eblprivate.h"
#include "eblsecurefilemanager.h"
#include "eblsettingsmanager.h"

#ifdef EBL_USE_WEBDATA_MANAGER

slim_int EBL_webdataHashProc(slim_byte *in_key, slim_int in_key_len, slim_byte *out_buf)
{
	TMD ctx;
	slim_byte tmp[SLIM_CRYPT_MD5_DIGESTSIZE];
	slim_char *salt = SLIM_T("ACCESS. ");
	slim_int i;

	TMD_Initialize(&ctx, SLIM_CRYPT_MD_ALGO_MD5);

	TMD_BeginCtx(&ctx);
	for (i = 0; i < 5; i++)
	{
		TMD_UpdateCtx(&ctx, salt, 8);
		TMD_UpdateCtx(&ctx, in_key, in_key_len);
	}
	TMD_EndCtx(&ctx, tmp);
	TMD_Finalize(&ctx);

	if(out_buf)
		slim_memcpy(out_buf, tmp, SLIM_CRYPT_MD5_DIGESTSIZE);
	return SLIM_CRYPT_MD5_DIGESTSIZE;
}

slim_int EBL_webdataEncodeProc(slim_byte *in_str, slim_int in_str_len, slim_byte *in_key, slim_int in_key_len, slim_byte *out_buf)
{
#ifdef SLIM_CONFIG_USE_PKCS5
	TPBESInfo *info;
	TPBESParams params;
	slim_int result;
	slim_byte *salt = (slim_byte *)SLIM_T("ACCESS. ");

	info = slim_pbes_lookup_info(SLIM_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC);
	if(out_buf == slim_nil)
		return info->fBlkSize;
	result = slim_pbes_set_params(info,  slim_true, in_key, in_key_len, salt, 8, 1, &params);
	if(result != SLIM_E_OK)
		return 0;
	return slim_pbes_update(&params, in_str, in_str_len, out_buf);
#else
	return 0;
#endif /* SLIM_CONFIG_USE_PKCS5 */
}

TString EBL_webdataDecodeProc(slim_byte *in_str, slim_int in_len, slim_byte *in_key, slim_int in_key_len)
{
#ifdef SLIM_CONFIG_USE_PKCS5
	TPBESInfo *info;
	TPBESParams params;
	slim_byte *salt = (slim_byte *)SLIM_T("ACCESS. ");
	slim_byte *tmp_buf;
	slim_int result;
	TString ts = slim_nil;

	tmp_buf = (slim_byte *)slim_memory_alloc(in_len);
	if(!tmp_buf)
		return slim_nil;

	info = slim_pbes_lookup_info(SLIM_A1OID_pkcs_5_3_pbeWithMD5AndDES_CBC);
	result = slim_pbes_set_params(info,  slim_false, in_key, in_key_len, salt, 8, 1, &params);
	if(result != SLIM_E_OK)
		goto exit;
	result = slim_pbes_update(&params, in_str, in_len, tmp_buf);
	if(result < 0)
		goto exit;

	tmp_buf[result] = '\0'; /* for safety */
	ts = String_NewSS(tmp_buf, in_len);
exit:
	slim_memory_free(tmp_buf);
	return ts;
#else
	return slim_nil;
#endif /* SLIM_CONFIG_USE_PKCS5 */
}

void EBL_webdataSerialize(hEBL self)
{
#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_handle			bufHandle;
	slim_byte			*mng_buf = slim_nil;
	slim_int			filehandle = -1;
	slim_int			ret;
	slim_int			iWritten = 0;
	slim_char			*filename = slim_nil;
	sEBL			*iself = slim_handle_lock(self);
	slim_int			mng_len = TWebDataManager_Serialize
						(&iself->fWebDataManager, slim_nil, 0);
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings;

	isettings = slim_handle_lock(iself->fSettingsManager);
	if (isettings->fEBLSettings.fWebDataPath)
	{
		filename = TString_Lock(isettings->fEBLSettings.fWebDataPath);
		TString_Unlock(isettings->fEBLSettings.fWebDataPath);
	}
	slim_handle_unlock(iself->fSettingsManager);

#endif

	if (filename != slim_nil)
	{
		bufHandle = slim_handle_alloc(mng_len);

		if (bufHandle)
		{
			mng_buf = (slim_byte *)slim_handle_lock(bufHandle);

			TWebDataManager_Serialize(&iself->fWebDataManager, mng_buf, mng_len);

			filehandle = slimFileOpenPeer(filename,
										  SLIM_STREAM_CREATE | SLIM_STREAM_WRITE | SLIM_STREAM_TRUNCATE);

			if (filehandle != -1)
			{
				ret = EBLSecureFileManager_saveBuf(filehandle, mng_len, mng_buf,
												   &iWritten, -1, slim_nil);
					slimFileClosePeer(filehandle);
			}

			slim_handle_unlock(bufHandle);
			slim_handle_free(bufHandle);
		}
	}

	slim_handle_unlock(self);
#endif
}

void EBL_webdataDeserialize(hEBL self)
{
#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_int		filehandle = -1;
	slim_vhandle	bufHandle;
	slim_int		bufSize = 1024;
	slim_int		iRead = 0;
	slim_int		iPartRead = 1;
	sEBL		*iself = slim_handle_lock(self);
	slim_char		*filename = slim_nil;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings;

	isettings = slim_handle_lock(iself->fSettingsManager);
	if (isettings->fEBLSettings.fWebDataPath)
	{
		filename = TString_Lock(isettings->fEBLSettings.fWebDataPath);
		TString_Unlock(isettings->fEBLSettings.fWebDataPath);
	}
	slim_handle_unlock(iself->fSettingsManager);

#endif

	if (filename != slim_nil)
	{
		filehandle = slimFileOpenPeer(filename, SLIM_STREAM_READ);

		if (filehandle != -1)
		{
			bufHandle = slim_vhandle_alloc(bufSize);

			if (bufHandle)
			{
				while (iPartRead > 0)
				{
					iPartRead = slimFileReadPeer
								(filehandle,
								(slim_byte *)slim_vhandle_lock(bufHandle)
								+ iRead, bufSize - iRead);

					slim_vhandle_unlock(bufHandle);
				
					if (iPartRead <= 0)
					{
						break;
					}
					iRead += iPartRead;
			
					if (iRead == bufSize)
					{
						bufSize += 1024;
						slim_vhandle_realloc(bufHandle, bufSize);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
						if (!bufHandle)
						{
							break;
						}
#endif
					}
				}

				/* Check error */
				if (iRead > 0 && bufHandle)
				{	
					TWebDataManager_Deserialize(&iself->fWebDataManager,
												slim_vhandle_lock(bufHandle), iRead);
					slim_vhandle_unlock(bufHandle);
				}

				if (bufHandle)
				{
					slim_vhandle_free(bufHandle);
				}
			}
		
			slimFileClosePeer(filehandle);
		}
	}
	
	slim_handle_unlock(self);

#endif
}

#endif /*EBL_USE_WEBDATA_MANAGER*/

void EBL_authcacheDeserialize(hEBL self)
{
#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_int		filehandle = -1;
	slim_vhandle	bufHandle;
	slim_int		bufSize = 1024;
	slim_int		iRead = 0;
	slim_int		iPartRead = 1;
	sEBL		*iself = slim_handle_lock(self);
	slim_char		*filename = slim_nil;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings;

	isettings = slim_handle_lock(iself->fSettingsManager);
	if (isettings->fEBLSettings.fAuthDataPath)
	{
		filename = TString_Lock(isettings->fEBLSettings.fAuthDataPath);
		TString_Unlock(isettings->fEBLSettings.fAuthDataPath);
	}
	slim_handle_unlock(iself->fSettingsManager);

#endif

	if (filename != slim_nil)
	{
		filehandle = slimFileOpenPeer(filename, SLIM_STREAM_READ);

		if (filehandle != -1)
		{
			bufHandle = slim_vhandle_alloc(bufSize);

			if (bufHandle)
			{
				while (iPartRead > 0)
				{
					iPartRead = slimFileReadPeer
								(filehandle,
								(slim_byte *)slim_vhandle_lock(bufHandle)
								+ iRead, bufSize - iRead);

					slim_vhandle_unlock(bufHandle);
				
					if (iPartRead <= 0)
					{
						break;
					}
					iRead += iPartRead;
			
					if (iRead == bufSize)
					{
						bufSize += 1024;
						slim_vhandle_realloc(bufHandle, bufSize);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
						if (!bufHandle)
						{
							break;
						}
#endif
					}
				}
			}

			/* Check error */
			if (iRead > 0 && bufHandle)
			{	
				TBrowser_DeserializeAuthInfo(iself->browserLib->fBrowser,
											 slim_vhandle_lock(bufHandle),
											 iRead, slim_nil);
				slim_vhandle_unlock(bufHandle);

				
			}

			if (bufHandle)
			{
				slim_vhandle_free(bufHandle);
			}
		
			slimFileClosePeer(filehandle);
		}
	}

	slim_handle_unlock(self);
#endif
}

void EBL_authcacheSerialize(hEBL self)
{
#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_handle		bufHandle;
	slim_byte		*auth_buf;
	slim_int		filehandle = -1, ret, iWritten;
	slim_int		auth_len;
	sEBL		*iself = slim_handle_lock(self);
	slim_char		*filename = slim_nil;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings;

	isettings = slim_handle_lock(iself->fSettingsManager);
	if (isettings->fEBLSettings.fAuthDataPath)
	{
		filename = TString_Lock(isettings->fEBLSettings.fAuthDataPath);
		TString_Unlock(isettings->fEBLSettings.fAuthDataPath);
	}
	slim_handle_unlock(iself->fSettingsManager);

#endif

	if (filename != slim_nil)
	{
		auth_len = TBrowser_SerializeAuthInfo(iself->browserLib->fBrowser,
											  slim_nil, 0, slim_nil);

		bufHandle = slim_handle_alloc(auth_len);

		if(bufHandle)
		{
			auth_buf = (slim_byte *)slim_handle_lock(bufHandle);

			TBrowser_SerializeAuthInfo(iself->browserLib->fBrowser, auth_buf,
									   auth_len, slim_nil);

			filehandle = slimFileOpenPeer(filename,
										  SLIM_STREAM_CREATE | SLIM_STREAM_WRITE);

			if (filehandle != -1)
			{
				ret = EBLSecureFileManager_saveBuf(filehandle, auth_len, auth_buf,
												   &iWritten, -1, slim_nil);
					slimFileClosePeer(filehandle);
			}

			slim_handle_unlock(bufHandle);
			slim_handle_free(bufHandle);
		}
	}
	slim_handle_unlock(self);
#endif
}



void EBL_visitSerialize(hEBL self)
{
#if 0
// #ifdef EBL_USE_SECUREFILE_MANAGER
// 	slim_handle		bufHandle;
// 	slim_byte		*buf;
// 	slim_int		filehandle = -1, ret, iWritten;
// 	sEBL		*iself = slim_handle_lock(self);
// 	slim_int		visit_len = 0;
// 	slim_char		*filename = slim_nil;
// #ifdef EBL_USE_SETTINGS_MANAGER
// 	sEBLSettingsManager	*isettings;
// 
// 	isettings = slim_handle_lock(iself->fSettingsManager);
// 	if (isettings->fEBLSettings.fVisitDataPath)
// 	{
// 		filename = TString_Lock(isettings->fEBLSettings.fVisitDataPath);
// 		TString_Unlock(isettings->fEBLSettings.fVisitDataPath);
// 	}
// 	slim_handle_unlock(iself->fSettingsManager);
// 
// #endif
// 
// 	if (filename != slim_nil)
// 	{
// 		visit_len = TBrowser_VisitSerialize(iself->browserLib->fBrowser, slim_nil,0);
// 
// 		bufHandle = slim_handle_alloc(visit_len);
// 
// 		if (bufHandle)
// 		{
// 			buf = (slim_byte *)slim_handle_lock(bufHandle);
// 
// 			TBrowser_VisitSerialize(iself->browserLib->fBrowser, buf, visit_len);
// 
// 			filehandle = slimFileOpenPeer(filename,
// 										  SLIM_STREAM_CREATE | SLIM_STREAM_WRITE);
// 
// 			if (filehandle != -1)
// 			{
// 				ret = EBLSecureFileManager_saveBuf(filehandle, visit_len, buf,
// 												   &iWritten, -1, slim_nil);
// 					slimFileClosePeer(filehandle);
// 			}
// 
// 			slim_handle_unlock(bufHandle);
// 			slim_handle_free(bufHandle);
// 		}
// 	}
// 
// 	slim_handle_unlock(self);
// #endif
///////////////////////////////////////////
//	Bug 731 try call browserlib function
//////////////////////////////////////////
#endif /*0*/
	sEBL		*iself = slim_handle_lock(self);
	TBrowserLib_SaveVisitList(iself->browserLib);
	slim_handle_unlock(self);
}

void EBL_visitDeserialize(hEBL self)
{
#if 0
// #ifdef EBL_USE_SECUREFILE_MANAGER
// 
// 	slim_int		filehandle = -1;
// 	slim_vhandle	bufHandle;
// 	slim_int		bufSize = 1024;
// 	slim_int		iRead = 0;
// 	slim_int		iPartRead = 1;
// 	sEBL		*iself = slim_handle_lock(self);
// 	slim_char		*filename = slim_nil;
// #ifdef EBL_USE_SETTINGS_MANAGER
// 	sEBLSettingsManager	*isettings;
// 
// 	isettings = slim_handle_lock(iself->fSettingsManager);
// 	if (isettings->fEBLSettings.fVisitDataPath)
// 	{
// 		filename = TString_Lock(isettings->fEBLSettings.fVisitDataPath);
// 		TString_Unlock(isettings->fEBLSettings.fVisitDataPath);
// 	}
// 	slim_handle_unlock(iself->fSettingsManager);
// 
// #endif
// 
// 	if (filename != slim_nil)
// 	{
// 		filehandle = slimFileOpenPeer(filename, SLIM_STREAM_READ );
// 
// 		if (filehandle != -1)
// 		{
// 			bufHandle = slim_vhandle_alloc(bufSize);
// 
// 			if (bufHandle)
// 			{
// 				while (iPartRead > 0)
// 				{
// 					iPartRead = slimFileReadPeer
// 								(filehandle,
// 								(slim_byte *)slim_vhandle_lock(bufHandle)
// 								+ iRead, bufSize - iRead);
// 
// 					slim_vhandle_unlock(bufHandle);
// 				
// 					if (iPartRead <= 0)
// 					{
// 						break;
// 					}
// 					iRead += iPartRead;
// 			
// 					if (iRead == bufSize)
// 					{
// 						bufSize += 1024;
// 						slim_vhandle_realloc(bufHandle, bufSize);
// 					}
// 				}
// 
// 				/* Check error */
// 				if (iRead > 0 && bufHandle)
// 				{	
//  					TBrowser_VisitDeserialize(iself->browserLib->fBrowser,
//  											  slim_vhandle_lock(bufHandle), iRead);
//  					slim_vhandle_unlock(bufHandle);
// 				}
// 
// 				if (bufHandle)
// 				{
// 					slim_vhandle_free(bufHandle);
// 				}
// 			}
// 		
// 			slimFileClosePeer(filehandle);
// 		}
// 	}
// 
// 	slim_handle_unlock(self);
// #endif
///////////////////////////////////////////
//	Bug 731 try call browserlib function
//////////////////////////////////////////
#endif /*0*/
	sEBL		*iself = slim_handle_lock(self);
	TBrowserLib_LoadVisitList(iself->browserLib); 
	slim_handle_unlock(self);

}

#ifdef EBL_USE_WEBDATA_MANAGER
void EBL_webdataChangedProc(TWebDataManager* self)
{
	 EBL_authcacheSerialize((hEBL)self->fApp);
	EBL_webdataSerialize((hEBL)self->fApp);

}

void EBL_RemoveMasterKey(hEBL self)
{
	TWebDataManager *webdata = EBL_getWebDataManager(self);
	webdata->fWebdataPwdValid = slim_false;
	if(webdata->fMasterKey)
	{
		TString_Delete(webdata->fMasterKey);
		webdata->fMasterKey = slim_nil;
	}	
	if (webdata->fMasterHash)
	{
		slim_handle_free(webdata->fMasterHash);
		webdata->fMasterHash = slim_nil;
	}	
	
	EBL_webdataSerialize((hEBL)self);

}
#endif
