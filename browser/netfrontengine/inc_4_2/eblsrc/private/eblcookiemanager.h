/*
	eblcookiemanager.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblcookiemanager.h
*	\brief EBLCookieManager.h
*/

#ifndef EBL_COOKIEMANAGER_H
#define EBL_COOKIEMANAGER_H

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"

void EBLCookieManager_getCookieBuffer(hEBL self, slim_char* out_buf,
									  slim_int* inout_bufLen);
slim_bool EBLCookieManager_setCookieBuffer(hEBL self, slim_char* in_buf,
										   slim_int in_bufLen);
void EBLCookieManager_clearCookieBuffer(hEBL self);
slim_int EBLCookieManager_deleteCookie(hEBL self, slim_char* in_name,
									   slim_char* in_value, slim_char* in_domain,
									   slim_char* in_path);
void EBLCookieManager_deleteAllCookies(hEBL self);
void EBLCookieManager_getAllCookies(hEBL self, void* in_arg,
									EBL_onEnumCookiesType in_proc);
void EBLCookieManager_loadCookiesFromFile(hEBL self,
										  slim_char* in_filename);
void EBLCookieManager_saveCookiesToFile(hEBL self, slim_char* in_filename);
void EBLCookieManager_clearAndDeleteAllCookies(hEBL self,
											   slim_char* in_filename);
#endif
