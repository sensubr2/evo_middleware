/*
	eblcertificatemanager.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblcertificatemanager.h
*	\brief EBLCertificateManager.h
*/

#ifndef EBL_CERTIFICATEMANAGER_H
#define EBL_CERTIFICATEMANAGER_H

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"

void EBLCertificateManager_InitCertificateStruct(hEBL self,
	 sEBLCertificate* out_cert);

slim_bool EBLCertificateManager_WrapCertificate(hEBL self,
		  TCert* in_cert, sEBLCertificate* out_cert);

slim_int EBLCertificateManager_GetAllCertificates(hEBL self, void* in_arg,
												  slim_int in_certType,
												  EBL_onEnumCertificateType in_proc);

void EBLCertificateManager_GetCertificateBuffer(hEBL self,
											slim_byte* out_certBuffer,
											slim_int* inout_certBufferLength);

void EBLCertificateManager_SetCertificateBuffer(hEBL self,
											 slim_byte* in_certBuffer);

void EBLCertificateManager_ImportCertificate(hEBL self,
											 TCertListImportInfo* in_certInfo,
											 slim_bool in_overwrite);


#endif
