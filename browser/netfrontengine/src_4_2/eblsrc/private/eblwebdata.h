/*
	eblwebdata.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblwebdata.h
*	\brief EBLWebData.h
*/

#include "eblprivate.h"

#ifndef EBL_WEBDATA_H
#define EBL_WEBDATA_H

#ifdef EBL_USE_WEBDATA_MANAGER

slim_int EBL_webdataHashProc(slim_byte *in_key, slim_int in_key_len,
								  slim_byte *out_buf);

slim_int EBL_webdataEncodeProc(slim_byte *in_str, slim_int in_str_len,
									slim_byte *in_key, slim_int in_key_len, slim_byte *out_buf);

TString EBL_webdataDecodeProc(slim_byte *in_str, slim_int in_len,
								   slim_byte *in_key, slim_int in_key_len);

void EBL_webdataSerialize(hEBL self);

void EBL_webdataDeserialize(hEBL self);


void EBL_authcacheDeserialize(hEBL self);

void EBL_authcacheSerialize(hEBL self);

void EBL_webdataChangedProc(TWebDataManager* self);

void EBL_RemoveMasterKey(hEBL self);


#endif

void EBL_visitSerialize(hEBL self);

void EBL_visitDeserialize(hEBL self);


#endif

