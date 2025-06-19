/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  NatFFS.c
*  Author              :  LatishG
*  Originated          :  05/05/06 15:22:44
*
*  Description         :  FFS module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   latishg  $$Date:   Jun 09 2006 11:24:44  $
*
******************************************************************************/

#ifdef FEATURE_FFS

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apigui.h"
#include "apisienq.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "jni.h"
#include "storage.h"
#include "natffs.h"
#include "nds_comm.h"
#include "natutil.h"
#include "natdata.h"
#include "api_cmm.h"

/* Convert the FFS_ERROR status to Java FFSException values */
static SHORT
	GetJNIStatusFromFFSStatus(FFS_ERROR ffs_error);

/* Opens the file with the given file name and returns the fileId */
static STATUS
	GetFileIDFromFileName(NatEnv * env, jstring jFileName, ULONG *fileId);

/* Function Definitions */

/* Delete a FFS File with the given name */
NATEXPORT jint NATCALL NATFFS_natDelete(NatEnv* env, jclass thisClass, jstring jFileName)
	{
		jint		retVal						= JNI_ERROR;
		UBYTE		fileName[FFS_MAX_FILENAME_LENGTH + 1] = {0};
		FFS_ERROR   status						= FFS_ERR_OK;

		if(fileName != NULL)
		{
			JavaStringToCUBYTEArray(env, jFileName, fileName, FFS_MAX_FILENAME_LENGTH);

			status = ENGAPIStorageDeleteFile(fileName);
		}

		retVal = GetJNIStatusFromFFSStatus(status);

		return retVal;
	}

/* Get the size of a FFS File	*/
NATEXPORT jint NATCALL NATFFS_natGetSize(NatEnv* env, jclass thisClass, jstring jFileName)
	{
		ULONG		size	= 0;
		ULONG		fileId	= 0;
		jint		jSize   = JNI_ERROR;
		FFS_ERROR	status	= FFS_ERR_FILE;

		status = GetFileIDFromFileName(env, jFileName, &fileId);

		if(status == FFS_ERR_OK)
		{
			status = ENGAPIStorageGetFileSize(fileId, &size);
			if(status == FFS_ERR_OK)
			{
				jSize = size;
			}
			ENGAPIStorageCloseFile(fileId);
		}
		return jSize;
	}

/* Read from a FFS File	*/
NATEXPORT jint NATCALL NATFFS_natRead(NatEnv* env, jclass thisClass, jstring jFileName, jbyteArray jData, jint jSize, jint jOffset)
{
	jint		retVal	=	JNI_ERROR;
	jbyte		*data  	=	NULL;
	FFS_ERROR   status  =	FFS_ERR_OK;
	ULONG		size    =   (ULONG)jSize;
	ULONG		fileId	=	0;

       if(jData != 0)
       {
            data  	=	NAT_GET_BYTEARRAY_ELEMENTS(env, jData);
            if(data)
            {
                status = GetFileIDFromFileName(env, jFileName, &fileId);

                if(status == FFS_ERR_OK)
                {
                	status = ENGAPIStorageReadFile(fileId, (ULONG)jOffset, data, &size);
                	status |= ENGAPIStorageCloseFile(fileId);
                }
                retVal = GetJNIStatusFromFFSStatus(status);

                if (retVal == JNI_OK)
                {
                	retVal = size;
                }
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env,jData, data);
            }
	}
	return retVal;
}

/* Write to a FFS file	*/
NATEXPORT jint NATCALL NATFFS_natWrite(NatEnv* env, jclass thisClass, jstring jFileName, jbyteArray jData, jint jSize, jint jOffset)
{
	jint		retVal	=	JNI_ERROR;
	UBYTE		*data  	=	NULL;
	UBYTE		fileName[FFS_MAX_FILENAME_LENGTH + 1] = {0};
	FFS_ERROR   status  =	FFS_ERR_OK;
	ULONG		fileId	=	0;

       if(jData != 0 && jFileName != 0)
       {
               data  	=	(UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jData);
        	if(data!= NULL )
        	{
        		JavaStringToCUBYTEArray(env, jFileName, fileName, FFS_MAX_FILENAME_LENGTH);

        		status = ENGAPIStorageGetFile(fileName, O_RDWR, 0, FALSE, &fileId);

        		/* File does not exist, need to create it to write */
        		if(status != FFS_ERR_OK)
        		{
        			status = ENGAPIStorageGetFile(fileName, O_RDWR, (ULONG)jSize, TRUE, &fileId);
        		}

        		if(status == FFS_ERR_OK)
        		{
        			status = ENGAPIStorageWriteFile(fileId, (ULONG)jOffset, data, (ULONG)jSize);
        			status |= ENGAPIStorageCloseFile(fileId);
        			retVal = GetJNIStatusFromFFSStatus(status);
        		}
        		NAT_RELEASE_BYTEARRAY_ELEMENTS(env,jData, data);
        	}
	}
	return retVal;
}


/* Get a FFS file, i.e. open it	*/
NATEXPORT jint NATCALL NATFFS_natGetFile(NatEnv* env, jclass thisClass, jstring jFileName, jbyte jFileMode, jint jSize)
{
	jint		retVal						= JNI_ERROR;
	ULONG		file_id						= 0;
	FFS_ERROR   status						= FFS_ERR_OK;
	UBYTE		fileName[FFS_MAX_FILENAME_LENGTH + 1] = {0};

    JavaStringToCUBYTEArray(env, jFileName, fileName, FFS_MAX_FILENAME_LENGTH);


	if (CollapseJavaStringToANSI(env, jFileName) > 0)
	{
		status = ENGAPIStorageGetFile(tempStringBuffer, (UBYTE)jFileMode, (ULONG)jSize, FALSE, &file_id);

		if(status == FFS_ERR_OK)
		{
			status = ENGAPIStorageCloseFile(file_id);
		}
        else if(jFileMode != O_RDONLY)
		{
			status = ENGAPIStorageGetFile(tempStringBuffer, (UBYTE)jFileMode, (ULONG)jSize, TRUE, &file_id);
			if(status == FFS_ERR_OK)
			{
				status = ENGAPIStorageCloseFile(file_id);
			}
		}


		retVal = GetJNIStatusFromFFSStatus(status);

		if (JNI_OK == retVal)
		{
			retVal = file_id;
		}
	}
	return retVal;
}

NATEXPORT jint NATCALL NATFFS_natCreateDirectory(NatEnv* env, jclass thisClass, jstring jDirName)
{
    jint        retVal = JNI_ERROR;
    FFS_ERROR   status = FFS_ERR_OK;
    UBYTE       dirName[FFS_MAX_FILENAME_LENGTH + 1] = {0};

    if (NULLVAL != env)
    {
        /* Core internally checks FFS_MAX_FILENAME_LENGTH for Path*/
        JavaStringToCUBYTEArray(env, jDirName, dirName, FFS_MAX_FILENAME_LENGTH);
        if (CollapseJavaStringToANSI(env, jDirName) > 0)
        {
            status = ENGAPIStorageCreateDirectory(tempStringBuffer);
            retVal = GetJNIStatusFromFFSStatus(status);
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATFFS_natDeleteDirectory(NatEnv* env, jclass thisClass, jstring jDirName)
{
    jint        retVal = JNI_ERROR;
    FFS_ERROR   status = FFS_ERR_OK;
    UBYTE       dirName[FFS_MAX_FILENAME_LENGTH + 1] = {0};

    if (NULLVAL != env)
    {
        JavaStringToCUBYTEArray(env, jDirName, dirName, FFS_MAX_FILENAME_LENGTH);
        if (CollapseJavaStringToANSI(env, jDirName) > 0)
        {
            status = ENGAPIStorageDeleteDirectory(tempStringBuffer);
            retVal = GetJNIStatusFromFFSStatus(status);
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATFFS_natGetNumOfFiles(NatEnv* env, jclass thisClass, jstring jDirName)
{
    jint numOfFiles  = 0;
    UBYTE dirName[FFS_MAX_FILENAME_LENGTH + 1] = {0};

    if (NULLVAL != env)
    {
        JavaStringToCUBYTEArray(env, jDirName, dirName, FFS_MAX_FILENAME_LENGTH);
        if (CollapseJavaStringToANSI(env, jDirName) > 0)
        {
            numOfFiles = ENGAPIStorageGetNumOfFiles(tempStringBuffer);
        }
    }
    return numOfFiles;
}

NATEXPORT jint NATCALL NATFFS_natGetFileNames(NatEnv* env,
                jclass thisClass, jstring jDirName, jint jNumOfFiles, jobjectArray jObjArray)
{
    jint                    retVal      = JNI_ERROR;
    jstring                 jTempString = 0;
    ULONG                   numOfFiles  = 0;
    FFS_ERROR               status = FFS_ERR_OK;
    FFS_ACTIVE_FILES_INFO   active_files_info = {0};
    UBYTE       dirName[FFS_MAX_FILENAME_LENGTH + 1] = {0};

    active_files_info.no_of_active_files = (ULONG)jNumOfFiles;

    if ((NULLVAL != env) && (0 != active_files_info.no_of_active_files))
    {
        active_files_info.p_active_file_names = (FFS_ACTIVE_FILE_NAMES *)APIMalloc(sizeof(FFS_ACTIVE_FILE_NAMES) * active_files_info.no_of_active_files);

        if (NULL != active_files_info.p_active_file_names)
        {
            memset(active_files_info.p_active_file_names, 0, (active_files_info.no_of_active_files * sizeof(FFS_ACTIVE_FILE_NAMES)));
            JavaStringToCUBYTEArray(env, jDirName, dirName, FFS_MAX_FILENAME_LENGTH);

            if (CollapseJavaStringToANSI(env, jDirName) > 0)
            {
                status = ENGAPIStorageGetFileNames(tempStringBuffer, &active_files_info);

                if (FFS_ERR_OK == status)
                {
                    for(numOfFiles = 0; numOfFiles < active_files_info.no_of_active_files ; numOfFiles++)
                    {
                        jTempString = JavaStringFromCDataArray(env,
                                      active_files_info.p_active_file_names[numOfFiles].file_name,
                                      FFS_MAX_FILENAME_LENGTH);
                        NAT_SET_OBJECTARRAY_ELEMENT(env, jObjArray, numOfFiles, jTempString);
                    }
                }
            }
            APIFree(active_files_info.p_active_file_names);
        }
        retVal = GetJNIStatusFromFFSStatus(status);
    }
    return retVal;
}

/* Convert the status received from infrastructure into JNI return code	*/
static SHORT GetJNIStatusFromFFSStatus(FFS_ERROR ffs_error)
{
	SHORT ret = (SHORT)JNI_ERROR;

	switch(ffs_error)
	{
	case FFS_ERR_OK:
		ret = (SHORT)JNI_OK;
		break;

	case FFS_ERR_OUT_OF_SPACE:
		ret = (SHORT)JNI_FLASH_NO_SPACE;
		break;

	case FFS_ERR_FILE_NOT_FOUND:
		ret = (SHORT)JNI_FILE_NOT_FOUND;
		break;

	case FFS_ERR_END_OF_FILE:
		ret = (SHORT)JNI_END_OF_FILE;
		break;

	case FFS_ERR_OPEN_MODE:
		ret = (SHORT)JNI_INVALID_MODE;
		break;

	case FFS_ERR_FILE:
		ret = (SHORT)JNI_FILE_CORRUPT;
		break;

	case FFS_ERR_MAX_OPEN_FILES_REACHED:
		ret = (SHORT)JNI_MANY_FILES_OPENED;
		break;

	case FFS_ERR_FILE_ALLREADY_OPENED:
		ret = (SHORT)JNI_FILE_ALREADY_OPENED;
		break;

    case FFS_ERR_DIR_ALREADY_EXISTS:
        ret = (SHORT)JNI_DIR_ALREADY_EXISTS;
        break;

    case FFS_ERR_DIR_PATH_NOT_FOUND:
    case FFS_ERR_NOT_A_DIR:
        ret = (SHORT)JNI_DIR_PATH_INVALID;
        break;

	default:
		break;
	}
	return ret;
}

/* Opens the file in O_RDWR mode (assuming that the file exists) and returns the fileId */
static STATUS
	GetFileIDFromFileName(NatEnv * env, jstring jFileName, ULONG *fileId)
	{
		FFS_ERROR	status						= FFS_ERR_FILE;
		UBYTE		fileName[FFS_MAX_FILENAME_LENGTH + 1] = {0};

		if(jFileName != 0 && fileId != NULL)
		{
			JavaStringToCUBYTEArray(env, jFileName, fileName, FFS_MAX_FILENAME_LENGTH);

			status = ENGAPIStorageGetFile(fileName, O_RDONLY, 0, FALSE, fileId);
		}
			return status;
	}
#endif /* FEATURE_FFS */
