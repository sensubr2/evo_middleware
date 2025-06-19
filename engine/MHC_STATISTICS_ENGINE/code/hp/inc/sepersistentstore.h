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
*  File Name           :  sepersistentstore.h								  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface HP persistent store module				  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_PERSISTENT_STORE_H_
#define _SE_PERSISTENT_STORE_H_

typedef enum 
	_STORAGE_LOCATION_
	{
		UNDEF = 0,
		NVRAM,
		FFS,
		DISK
	}STORAGE_LOCATION;

typedef enum
	{
	   SE_O_RDONLY = 0,
	   SE_O_WRONLY ,
	   SE_O_RDWR,
	   SE_O_NONE
	 }SE_FILE_OPEN_MODE;

SE_BOOLEAN
	SEHPFS_IsFileAvailable(_in_ STORAGE_LOCATION location);

SESTATUS
    SEHPFS_OpenFile( STORAGE_LOCATION location, SE_FILE_OPEN_MODE file_open_mode, _in_ SEULONG file_size, 
        _in_ SE_BOOLEAN create, _out_ SEULONG* file_handle);

SESTATUS
	SEHPFS_CloseFile(_in_ SEULONG file_handle);

SESTATUS 
	SEHPFS_Write(_in_ const SEULONG file_handle, _in_ const SEULONG offset, _in_ const SEUBYTE *data, _in_ const SEULONG length);

SESTATUS 
	SEHPFS_Read(_in_ const SEULONG file_handle, _in_ const SEULONG offset, _in_ const SEUBYTE *data, _in_out_ const SEULONG *length);

#endif
