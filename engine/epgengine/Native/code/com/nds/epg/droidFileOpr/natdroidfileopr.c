/******************************************************************************
*           Copyright (c) 2014       : CISCO            					  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO.       					  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGE                                          	  *
*  Task/Module Name    :  Native part of File Module                 		  *
*  File Name           :  natdroidfileopr.c                           		  *
*  Author              :  Sunil H                                       	  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with file                		  *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <stdio.h>

#ifdef FEATURE_GENIE_SUPPORT
/* General Includes */
#include"type.h"

/* Intermodule includes */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "jni.h"
#include "nat.h"
#include "natdata.h"

/* Intramodule includes */

#include "natdroidfileopr.h"

NATEXPORT jint NATCALL NATFILE_natfopen(NatEnv *env,
                                        jclass thisClass,
                                        jstring jpath,
                                        jstring jmode)
{
    jlong data = {0};
    jint ret =-1;
    UBYTE path[DROID_MAX_FILE_NAME_LENGTH] = {0};
    UBYTE mode[DROID_MAX_MODE_LENGHT] = {0};
    if((jpath != 0) && (jmode != 0))
    {
        JavaStringToUTF8ByteArray(env, jpath, path, DROID_MAX_FILE_NAME_LENGTH);
        JavaStringToUTF8ByteArray(env, jmode, mode, DROID_MAX_MODE_LENGHT);
        ret = ENGAPIfopen(path, mode);
    }
    return(ret);
}




NATEXPORT jint NATCALL NATFILE_natfwrite(NatEnv* env,
                                        jclass thisClass,
                                        jbyteArray jdata,
                                        jint jsize,
                                        jint jnmemb)
{
    jint num_items_written = JNI_ERROR;
    jbyte *ptr = NULL;
    if((jdata != 0))
    {
        ptr = NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);

        if(ptr != NULL)
        {
            num_items_written = ENGAPIfwrite(ptr, jsize, jnmemb);
        }
        NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, ptr);
    }
    return(num_items_written);
}




NATEXPORT jint NATCALL NATFILE_natfread(NatEnv* env, 
										jclass thisClass,
										jbyteArray jdata, 
										jint jsize, 
										jint jnmemb)
{
	unsigned int num_items_read = JNI_ERROR;
	jbyte *ptr = NULL;
    if(jdata != 0)
	{
		ptr = NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);//todo:
		if(ptr != NULL)
		{
			num_items_read = ENGAPIfread(ptr, jsize, jnmemb);
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, ptr);
		
		}
	}
	return(num_items_read);
}




NATEXPORT jint NATCALL NATFILE_natfseek(NatEnv *env,
										jclass thisClass,
										jlong joffset,
										jint jwhence)
{
	jint status	= JNI_ERROR;
	status = ENGAPIfseek( joffset, jwhence);
	return(status);
}



NATEXPORT jint NATCALL NATFILE_natfclose(NatEnv *env, 
										jclass thisClass) 
{
	int status = JNI_ERROR;
	status = ENGAPIfclose();
	return(status);
}



NATEXPORT jint NATCALL NATFILE_natremove(NatEnv *env, 
										jclass thisClass, 
										jstring jpath)
{
	jint status	= JNI_ERROR;
	UBYTE filepath[DROID_MAX_FILE_NAME_LENGTH] = {0};

	if (jpath != 0) 
	{
		JavaStringToUTF8ByteArray(env, 
								jpath, 
								filepath, 
								DROID_MAX_FILE_NAME_LENGTH);
		status = ENGAPIremove(filepath);
	}		
	return(status);
}

#endif /* FEATURE_GENIE_SUPPORT */
