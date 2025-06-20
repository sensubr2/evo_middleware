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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Pinyin IME                                          *
*  File Name           :  ChinesePinyinOSSupport.c                            *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Definitions of OS abstraction layer of Pinyin       *
*                           IME module                                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#include <string.h>

#ifndef WIN32_VC
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apigui.h"
#include "apixdbg.h"
#include "applog.h"
#endif
#include "ChinesePinyinCfg.h"
#include "ChinesePinyinOSSupport.h"


#ifdef FEATURE_CHINESE_INPUT_METHOD

#ifdef EPG_PINYIN_IME_DBG
#define EPGE_DBG(param)	EPGE_PINYIN_DBG(param)
#else
#define EPGE_DBG(param)
#endif

#ifdef WIN32_VC
BOOLEAN PinyinOS_Strcmp( UBYTE *pszString1, UBYTE *pszString2 )
{
	return strcmp( pszString1, pszString2 );
}

T_PINYIN_SIZE PinyinOS_Strlen( UBYTE *pszString )
{
	return strlen( pszString );
}

void PinyinOS_Strcpy( UBYTE *pszStrDest, UBYTE *pszStrSrc )
{
	strcpy( pszStrDest, pszStrSrc );
}

T_PINYIN_STATUS PinyinOS_MemoryAlloc( T_PINYIN_SIZE uSize, void **ppReturn )
{
	if ( uSize == 0 || ppReturn == NULL )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	*ppReturn = ( void * )malloc( uSize );

	memset( *ppReturn, 0, uSize );

	return ( D_PINYIN_STATUS_OK );
}

T_PINYIN_STATUS PinyinOS_MemoryFree( void *pFree )
{
	if ( pFree == NULL )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	free( pFree );

	return ( D_PINYIN_STATUS_OK );
}

T_PINYIN_STATUS PinyinOS_FileOpenForRead(
    const UBYTE *pszFileName,
    T_PINYIN_FILE_HANDLE *pHandle,
    PINYIN_IME_SIZE_TYPE *pFileLen )
{
	if ( pszFileName == NULL || pHandle == NULL )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	*pHandle = fopen( pszFileName, "r" );

	if ( fseek( *pHandle, 0, SEEK_END ) )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	*pFileLen = ftell( *pHandle );

	return ( D_PINYIN_STATUS_OK );
}

T_PINYIN_STATUS PinyinOS_FileRead( T_PINYIN_FILE_HANDLE *pHandle, void *pBuf, T_PINYIN_SIZE uOffset, T_PINYIN_SIZE uLength, T_PINYIN_SIZE *pActualSize )
{
	if ( pHandle == NULL || pBuf == NULL || uLength == 0 || pActualSize == NULL )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	if ( fseek( *pHandle, uOffset, SEEK_SET ) )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	*pActualSize = (T_PINYIN_SIZE)fread( pBuf, 1, uLength, *pHandle );

	return ( D_PINYIN_STATUS_OK );
}

T_PINYIN_STATUS PinyinOS_FileClose( T_PINYIN_FILE_HANDLE *pHandle )
{
	if ( pHandle == NULL )
	{
		return ( D_PINYIN_STATUS_INVALID_ARG );
	}

	fclose( *pHandle );

	return ( D_PINYIN_STATUS_OK );
}
#else
PINYIN_IME_SIZE_TYPE PinyinOS_Strlen( UBYTE *string )
{
    USHORT ret = 0;
    APIStrLen( string, &ret );
	/* APIStrLen() returns string length including terminating NULL. */
    return ( ret - 1 );
}

PINYIN_IME_STATUS PinyinOS_Strcmp( UBYTE *string1, UBYTE *string2 )
{
    BOOLEAN is_same = FALSE;

    APIStrCmp( string1, string2, &is_same );

    if ( is_same == TRUE )
    {
        return PINYIN_IME_STATUS_OK;
    }
    else
    {
        return PINYIN_IME_STATUS_INTERNAL_ERR;
    }
}

void PinyinOS_Strcpy( UBYTE *dest, UBYTE *src )
{
    APIStrCpy( dest, src );
}

PINYIN_IME_STATUS PinyinOS_MemoryAlloc( PINYIN_IME_SIZE_TYPE memory_block_size, void **new_memory_block )
{
    if ( memory_block_size == 0 || new_memory_block == NULL )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

	*new_memory_block = APIPseudoMalloc( (size_t)memory_block_size );

	memset( *new_memory_block, 0, memory_block_size );

	return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinOS_MemoryFree( void *memory_block )
{
	if ( memory_block == NULL )
	{
		return ( PINYIN_IME_STATUS_INVALID_ARG );
	}

	APIPseudoFree( memory_block );

	return ( PINYIN_IME_STATUS_OK );
}

#ifdef PINYIN_MODULE_USE_OFS
/* Open a file in read-only mode */
PINYIN_IME_STATUS PinyinOS_FileOpenForRead(
    const UBYTE *file_name,
    PINYIN_FILE_HANDLE *file_handle,
    PINYIN_IME_SIZE_TYPE *file_length )
{
    STATUS status = NOT_OK;
    PINYIN_IME_STATUS ret = PINYIN_IME_STATUS_END;

    EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinOS_FileOpenForRead()"));

    if ( ( file_name == NULL ) ||
        ( file_handle == NULL ) ||
        ( file_length == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    status = APIOfsObjectOpenSync(
        file_name,
        (UBYTE*)"r",
        &file_handle->file_content_start,
        file_length,
        &file_handle->file_handle );

    if ( status != OK )
    {
        EPGE_DBG(("[PINYIN][ERROR] APIFFS_Open(%s,%d) returned %d\n", file_name, *file_handle, status ));
        ret = PINYIN_IME_STATUS_INVALID_ARG;
    }
    else
    {
        ret = PINYIN_IME_STATUS_OK;
    }

    EPGE_EXIT_DBG(("[PINYIN][ENTRY] PinyinOS_FileOpenForRead()"));

    return ( ret );

}


/* Read file content */
PINYIN_IME_STATUS PinyinOS_FileRead(
    PINYIN_FILE_HANDLE *file_handle,
    void *read_buffer,
    PINYIN_IME_SIZE_TYPE file_read_offset,
    PINYIN_IME_SIZE_TYPE file_read_length,
    PINYIN_IME_SIZE_TYPE *file_read_actual )
{
    PINYIN_IME_STATUS ret = PINYIN_IME_STATUS_OK;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinOS_FileRead()"));

    if ( ( file_handle == NULL ) ||
        ( read_buffer == NULL ) ||
        ( file_read_length == 0 ) ||
        ( file_read_actual == NULL ) ||
        ( file_handle->file_content_start == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Memory copy */
    memcpy( read_buffer,
        (UBYTE*)( (ULONG)file_handle->file_content_start + file_read_offset ),
        file_read_length );

    *file_read_actual = file_read_length;

    EPGE_EXIT_DBG(("[PINYIN][ENTRY] PinyinOS_FileRead()"));

    return ( ret );
}

/* Close a file */
PINYIN_IME_STATUS PinyinOS_FileClose(
    PINYIN_FILE_HANDLE *file_handle )
{
    STATUS status = NOT_OK;
    PINYIN_IME_STATUS ret = PINYIN_IME_STATUS_OK;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinOS_FileClose()"));

    if ( file_handle == NULL )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    status = APIOfsObjectClose( file_handle->file_handle );

    if ( status == OK )
    {
        ret = PINYIN_IME_STATUS_OK;
    }
    else
    {
        EPGE_DBG(("[PINYIN][ERROR] APIFFS_Close(%d) returned %d\n", *file_handle, status ));
        ret = PINYIN_IME_STATUS_INVALID_ARG;
    }

	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinOS_FileClose()"));

    return ( ret );

}

#else
PINYIN_IME_STATUS PinyinOS_FileOpenForRead(
    const UBYTE *file_name,
    PINYIN_FILE_HANDLE *file_handle,
    PINYIN_IME_SIZE_TYPE *file_length )
{
	FFS_ERROR status = FFS_ERR_PARAMETER;
	PINYIN_IME_STATUS ret = PINYIN_IME_STATUS_OK;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinOS_FileOpenForRead()"));

    if ( ( file_name == NULL ) ||
        ( file_handle == NULL )  ||
        ( file_length == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    status = APIFFS_Open(
        file_name ,
        O_RDONLY ,  /* Read only mode */
        0,          /* Not used for opening files */
        FALSE,      /* Don't create new files */
        file_handle,
        0 );         /* Don't use this param currently */

    if ( status == FFS_ERR_OK )
    {
        ret = PINYIN_IME_STATUS_OK;
    }
    else
    {
        EPGE_DBG(("[PINYIN][ERROR] APIFFS_Open(%s,%d) returned %d\n", file_name, *file_handle, status ));
        ret = PINYIN_IME_STATUS_INVALID_ARG;
    }

    status = APIFFS_GetFileSize(
        *file_handle,
        file_length );

    if ( status == FFS_ERR_OK )
    {
        ret = PINYIN_IME_STATUS_OK;
    }
    else
    {
        EPGE_DBG(("[PINYIN][ERROR] APIFFS_GetFileSize(%d) returned %d\n", *file_handle, status ));
        ret = PINYIN_IME_STATUS_INVALID_ARG;
    }


	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinOS_FileOpenForRead()"));

    return ( ret );
}


PINYIN_IME_STATUS PinyinOS_FileRead(
    PINYIN_FILE_HANDLE *file_handle,
    void *read_buffer,
    PINYIN_IME_SIZE_TYPE file_read_offset,
    PINYIN_IME_SIZE_TYPE file_read_length,
    PINYIN_IME_SIZE_TYPE *file_read_actual )
{
    FFS_ERROR status = FFS_ERR_PARAMETER;
    PINYIN_IME_STATUS ret = PINYIN_IME_STATUS_OK;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinOS_FileRead()"));

    if ( ( file_handle == NULL ) ||
        ( read_buffer == NULL ) ||
        ( file_read_length == 0 ) ||
        ( file_read_actual == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    status = APIFFS_Read(
        *file_handle,
        file_read_offset,
        read_buffer,
        &file_read_length );

    /* CORE will use 4th param of APIFFS_Read() as both input/output */
    *file_read_actual = file_read_length;

    if ( status == FFS_ERR_OK )
    {
        ret = PINYIN_IME_STATUS_OK;
    }
    else
    {
        EPGE_DBG(("[PINYIN][ERROR] APIFFS_Read(%d, %d, %d) returned %d\n",  *file_handle, file_read_offset, file_read_length, status ));
        ret = PINYIN_IME_STATUS_INVALID_ARG;
    }

	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinOS_FileRead()"));

    return ( ret );
}

PINYIN_IME_STATUS PinyinOS_FileClose(
    PINYIN_FILE_HANDLE *file_handle )
{
    FFS_ERROR status = FFS_ERR_PARAMETER;
    PINYIN_IME_STATUS ret = PINYIN_IME_STATUS_OK;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinOS_FileClose()"));

    if ( file_handle == NULL )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    status = APIFFS_Close( *file_handle );

    if ( status == FFS_ERR_OK )
    {
        ret = PINYIN_IME_STATUS_OK;
    }
    else
    {
        EPGE_DBG(("[PINYIN][ERROR] APIFFS_Close(%d) returned %d\n", *file_handle, status ));
        ret = PINYIN_IME_STATUS_INVALID_ARG;
    }

	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinOS_FileClose()"));

    return ( ret );
}
#endif

#endif

#endif

