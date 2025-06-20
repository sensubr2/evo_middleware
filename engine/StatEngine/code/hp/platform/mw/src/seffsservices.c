/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  seffsservices.c									  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of HP FFS persistent store module	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <time.h>
/* Core Includes */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "apitype.h"
#include "apiinit.h"
#include "api_ffs.h"

#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "seffsservices.h"

_PUBLIC_ SE_BOOLEAN
	IsFileAvailableOnFFS(void)
	{
		SE_BOOLEAN 	file_found	= SE_FALSE;
		FFS_ERROR	ffs_status	= FFS_ERR_PARAMETER;
		ULONG		file_id 	= 0;

		ffs_status = APIFFS_Open(FFS_SE_STORAGE_FILE, O_RDONLY, 0, FALSE, &file_id, 0);

		if(FFS_ERR_OK == ffs_status)
		{
			ffs_status = APIFFS_Close(file_id);
		}

		file_found = (ffs_status == FFS_ERR_OK)? SE_TRUE : SE_FALSE;

		return file_found;
	}

_PUBLIC_ SESTATUS
	FFSOpen(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size, 
		_in_ BOOLEAN create, _out_ ULONG* file_id)
	{
		SESTATUS  se_status = SESTATUS_ERROR;
		FFS_ERROR status = FFS_ERR_PARAMETER;

		if(file_name != NULL && file_id != NULL)
		{
			status = APIFFS_Open((const UBYTE*)file_name, file_open_mode, file_size, create, file_id, 0);
			se_status = (status == FFS_ERR_OK) ? SESTATUS_OK : SESTATUS_ERROR;
		}
		
		return se_status;
	}

_PUBLIC_ SESTATUS 
	FFSRead(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size)
	{
		SESTATUS  se_status = SESTATUS_ERROR;
		FFS_ERROR	status = FFS_ERR_PARAMETER;

		if(data != NULL && size != NULL)
		{
			status = APIFFS_Read((const ULONG)file_id, (const ULONG)offset, data, size);
			se_status = (status == FFS_ERR_OK) ? SESTATUS_OK : SESTATUS_ERROR;
		}
		return se_status;
	}

_PUBLIC_ SESTATUS
	FFSWrite(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
	{
		SESTATUS  se_status = SESTATUS_ERROR;
		FFS_ERROR	status = FFS_ERR_PARAMETER;

		if(data != NULL && size > 0)
		{
			status = APIFFS_Write((const ULONG)file_id, (const ULONG)offset, (const UBYTE*)data, (const ULONG)size, 0);
			se_status = (status == FFS_ERR_OK) ? SESTATUS_OK : SESTATUS_ERROR;
		}
		return se_status;
	}

_PUBLIC_ SESTATUS
	FFSCloseFile(_in_ ULONG file_id)
	{
		SESTATUS  se_status = SESTATUS_ERROR;
		FFS_ERROR	status = FFS_ERR_PARAMETER;

		status = APIFFS_Close((const ULONG)file_id);
		se_status = (status == FFS_ERR_OK) ? SESTATUS_OK : SESTATUS_ERROR;
		
		return se_status;
	}

