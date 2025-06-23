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
*  File Name           :  seffsservices.h									  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface internal HP FFS persistent store module	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_FFS_SERVICES_H_
#define _SE_FFS_SERVICES_H_

#define FFS_SE_STORAGE_FILE "FFSSE.bin"

SE_BOOLEAN
	IsFileAvailableOnFFS(void);

SESTATUS
	FFSOpen(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size, 
		_in_ BOOLEAN create, _out_ ULONG* file_id);

SESTATUS 
	FFSRead(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size);

SESTATUS
	FFSWrite(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size);

SESTATUS
	FFSCloseFile(_in_ ULONG file_id);

#endif

