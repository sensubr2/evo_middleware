/**
 * @file    utils_xget_directory_lnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project     $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author      $author $
 * @version     $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief   Convert request/response objects into byte array buffer
 *             Convert byte array buffer into request/response objects
 */

/********************************************************************************/
/*** I N C L U D E S *********************************************************/
/********************************************************************************/

#include<errno.h>
#include <nds/xstore.h> 
#include<nds/xdirectory.h>
#include <utils_priv_int.h>

#if defined(__linux__)
#include <fcntl.h>
#include <unistd.h>
#include<string.h>


#define FIFO_DIRECTORY "/fifo/"
#define TEMP_DIRECTORY "/tmp/"
#define MNT_DIRECTORY "/mnt/nds/"
#define DEVICE_DIRECTORY "/dev/"
#define FOS_CLIENT_DIRECTORY "/NDS/bin/"


/*******************************************************************************/
/*** S T A T I C **************************************************************/
/*******************************************************************************/

/*******************************************************************************/
/*** P U B L I C  I N T E R F A C E ***************************************/
/*******************************************************************************/

/**
 *******************************************************************************************
 *
 *  @brief brief The xdirectory API provides a method for determining the path to a directory 
 *  where these operations may be performed, and in addition to determine the path to the root of 
 *  the device tree and the path to where the middleware binaries are stored. 
 *
 * @param[in]      usage     Specifiesthe directory path to return. 
 * @param[out]     path      Pointer to an arraywhere the function shall write the requested path
 * @param[in/out]  pathSize  On input, pointer to the length of the path array in bytes. 
 *                           On output, pointer to the length of the string that would be written into the patharray
 * @see
 *
 * @return 0/-1.
 * @return 0 indicates success and -1 indicates error with the errno set to one of
 * following error conditions:
 * @return ENOTSUP : The function is not implemented, and the static paths defined in FOS-ICD-009-MediaHighway
 * Fusion-OS Operating Systems Interface POSIX Subset should be used instead.
 * EINVAL: The function is implemented, but the value of the usage parameter is not recognised.
 *
 *******************************************************************************************
 */
int xget_directory(uint32_t usage, uint8_t *path, uint32_t *pathSize)
{
	int retval = 0;
	
	OSI_UTILITIES_ENTER();
	OSI_UTILITIES_INFO(("usage parameter passed:%d\n",usage));
	
	if( usage == XDIRECTORY_USAGE_FIFO ) {
		strncpy((char *) path,FIFO_DIRECTORY, *pathSize-1);
		path[*pathSize] = '\0';
		*pathSize = strlen(FIFO_DIRECTORY)+1;
	}
	
	else if( usage == XDIRECTORY_USAGE_TEMP_FILES ) {
		strncpy((char *)path,TEMP_DIRECTORY, *pathSize-1);
		path[*pathSize] = '\0';
		*pathSize = strlen(TEMP_DIRECTORY)+1;
	}
	
	else if( usage == XDIRECTORY_USAGE_DEVICES ) {
		strncpy((char *)path,DEVICE_DIRECTORY, *pathSize-1);
		path[*pathSize] = '\0';
		*pathSize = strlen(DEVICE_DIRECTORY)+1;
	}
	
	else if( usage == XDIRECTORY_USAGE_MOUNT ) {
		strncpy((char *)path, MNT_DIRECTORY, *pathSize-1);
		path[*pathSize] = '\0';
		*pathSize = strlen(MNT_DIRECTORY)+1;
	}

	else if( usage == XDIRECTORY_USAGE_FOS_CLIENT ) {
		strncpy((char *)path, FOS_CLIENT_DIRECTORY, *pathSize-1);
		path[*pathSize] = '\0';
		*pathSize = strlen(FOS_CLIENT_DIRECTORY)+1;
	}

	else {
		retval = -1;
		errno = EINVAL;
	}
	
	return retval;
}
	
#else

int xget_directory(uint32_t usage, uint8_t *path, uint32_t *pathSize)
{
   OSI_UTILITIES_ENTER();
   OSI_UTILITIES_INFO(("Using the STUB version."));
   errno = ENOTSUP;
   OSI_UTILITIES_EXIT(-1);
}

#endif

