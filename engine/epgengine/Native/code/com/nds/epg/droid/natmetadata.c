/******************************************************************************
*           Copyright (c) 2014       : CISCO
*                                                         
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in Cisco           
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*                                                                             
*  Project Name		:  EPGE                                
*  Task/Module Name	:  Native interface for IO operations
*  File Name			:  Natmetadata.c                                  
*  Author				:  Basawaraj B                                  
*  Originated			:                                                     
*                                                                            
*  Description			:  Interfaces for IO operations      
*                                                                           
******************************************************************************/


/* ANSI Includes */
#include <string.h>
#include <stdio.h>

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
#include "metadata.h"
#include "natmetadata.h"

#include "apitype.h"
#include "natxtvsi.h"


static STATUS Test_DeSerialiseReminderMetadata(NatEnv *env, 
													jobject jObjMetadataProperties,
        											REMINDER_METADATA *reminder_metadata);

static STATUS Test_DeSerialisePdlMetadata(NatEnv *env, 
										jobject jObjMetadataProperties,
										PDL_METADATA *pdl_metadata);

static STATUS Test_SerialiseReminderMetadata(NatEnv *env, 
												jobject jObjMetadataProperties,
												REMINDER_METADATA *reminder_metadata);

static STATUS Test_SerialisePdlMetadata(NatEnv *env, 
										jobject jObjMetadataProperties,
										PDL_METADATA *pdl_metadata);

static STATUS Test_DeSerialiseReminderMetadata(NatEnv *env, 
													jobject jObjMetadataProperties,
        											REMINDER_METADATA *reminder_metadata)
{
	STATUS status = ERROR;
	JNI_DROID_EVENT_METADATA_IMPL_OBJREF jni_droid_event_metadata_impl = NULLVAL;
	jstring jeventName = 0;
	jstring jeventChannelName = 0;
	jstring jsynopsis = 0;
	
	printf("Test_DeSerialiseReminderMetadata, start\n");
	jni_droid_event_metadata_impl = (JNI_DROID_EVENT_METADATA_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjMetadataProperties);
	if(jni_droid_event_metadata_impl != NULLVAL)
	{
		reminder_metadata->start_time = NAT_GET_LONG(env, jni_droid_event_metadata_impl, startTime);
		reminder_metadata->duration = NAT_GET_LONG(env, jni_droid_event_metadata_impl, duration);
		reminder_metadata->rating = NAT_GET_INT(env, jni_droid_event_metadata_impl, rating);
		reminder_metadata->channel_number = NAT_GET_INT(env, jni_droid_event_metadata_impl, channelNumber);
		reminder_metadata->reminder_status= NAT_GET_INT(env, jni_droid_event_metadata_impl, reminderStatus);

		/* event name */
		jeventName = NAT_GET_OBJECT(env, jni_droid_event_metadata_impl, eventName, NAT_SIG_JSTRING);
		if (0 != jeventName)
        {        		
			JavaStringToCUBYTEArray(env, jeventName, (UBYTE *)reminder_metadata->event_name, DROID_EVENT_NAME_LENGTH);
        }

		/* synopsis */
		jsynopsis = NAT_GET_OBJECT(env, jni_droid_event_metadata_impl, eventSynopsis, NAT_SIG_JSTRING);
		if (0 != jsynopsis)
        {        		
			JavaStringToCUBYTEArray(env, jsynopsis, (UBYTE *)reminder_metadata->synopsis, DROID_SYNOPSIS_LENGTH);
        }		

		/* channel name */
		jeventChannelName = NAT_GET_OBJECT(env, jni_droid_event_metadata_impl, channelName, NAT_SIG_JSTRING);
		if (0 != jeventChannelName)
        {        		
			JavaStringToCUBYTEArray(env, jeventChannelName, (UBYTE *)reminder_metadata->event_channel_name, DROID_CHANNEL_NAME_LENGHT);
        }

		status = OK;
	}	

	printf("Test_DeSerialiseReminderMetadata, status = %d\n", status);
    return status;	
}



static STATUS Test_DeSerialisePdlMetadata(NatEnv *env, 
										jobject jObjMetadataProperties,
										PDL_METADATA *pdl_metadata)
{
	STATUS status = ERROR;
	JNI_DROID_EVENT_METADATA_IMPL_OBJREF jni_droid_event_metadata_impl = NULLVAL;
	jstring jeventName = 0;
	jstring jsynopsis = 0;		
		
	printf("Test_DeSerialisePdlMetadata, start\n");
	jni_droid_event_metadata_impl = (JNI_DROID_EVENT_METADATA_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjMetadataProperties);
	if(jni_droid_event_metadata_impl != NULLVAL)
	{
		pdl_metadata->duration = NAT_GET_INT(env, jni_droid_event_metadata_impl, duration);
		pdl_metadata->genre_category= NAT_GET_INT(env, jni_droid_event_metadata_impl, genreCategory);		
		pdl_metadata->download_status= NAT_GET_INT(env, jni_droid_event_metadata_impl, downloadStatus);

		/* event name */
		jeventName = NAT_GET_OBJECT(env, jni_droid_event_metadata_impl, eventName, NAT_SIG_JSTRING);		
		if (0 != jeventName)
        {        		
			JavaStringToCUBYTEArray(env, jeventName, (UBYTE *)pdl_metadata->event_name, DROID_EVENT_NAME_LENGTH);
        }

		/* synopsis */
		jsynopsis = NAT_GET_OBJECT(env, jni_droid_event_metadata_impl, eventSynopsis, NAT_SIG_JSTRING);
		if (0 != jsynopsis)
        {        		
			JavaStringToCUBYTEArray(env, jsynopsis, (UBYTE *)pdl_metadata->synopsis, DROID_SYNOPSIS_LENGTH);
        }
		status = OK;
	}	

	printf("Test_DeSerialisePdlMetadata, status = %d\n", status);
    return status;	
}

static STATUS Test_SerialiseReminderMetadata(NatEnv *env, 
												jobject jObjMetadataProperties,
												REMINDER_METADATA *reminder_metadata)
{
	STATUS status = ERROR;
	JNI_DROID_EVENT_METADATA_IMPL_OBJREF jni_droid_event_metadata_impl = NULLVAL;
	jstring jeventName = 0;
	jstring jeventChannelName = 0;
	jstring jsynopsis = 0;

	printf("Test_SerialiseEventMetadataObj start\n");
	jni_droid_event_metadata_impl = (JNI_DROID_EVENT_METADATA_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjMetadataProperties);
	if(jni_droid_event_metadata_impl != NULLVAL)
	{
		NAT_SET_INT(env, jni_droid_event_metadata_impl, startTime, reminder_metadata->start_time);
		NAT_SET_INT(env, jni_droid_event_metadata_impl, duration, reminder_metadata->duration);
		NAT_SET_INT(env, jni_droid_event_metadata_impl, rating, reminder_metadata->rating);
		NAT_SET_INT(env, jni_droid_event_metadata_impl, channelNumber, reminder_metadata->channel_number);
		NAT_SET_INT(env, jni_droid_event_metadata_impl, reminderStatus, reminder_metadata->reminder_status);
	
		/* event name */
		jeventName = JavaStringFromCByteArray(env, (UBYTE *)reminder_metadata->event_name);
		NAT_SET_OBJECT(env, jni_droid_event_metadata_impl, eventName, "Ljava/lang/String;", jeventName);

		/* synopsis */
		jsynopsis = JavaStringFromCByteArray(env, (UBYTE *)reminder_metadata->synopsis);
		NAT_SET_OBJECT(env, jni_droid_event_metadata_impl, eventSynopsis, "Ljava/lang/String;", jsynopsis);

		/* channel name */
		jeventChannelName = JavaStringFromCByteArray(env, (UBYTE *)reminder_metadata->event_channel_name);
		NAT_SET_OBJECT(env, jni_droid_event_metadata_impl, channelName, "Ljava/lang/String;", jeventChannelName);

		status = OK;
	}

	printf("Test_SerialiseEventMetadataObj status = %d\n", status);
	return status;
}

static STATUS Test_SerialisePdlMetadata(NatEnv *env, 
										jobject jObjMetadataProperties,
										PDL_METADATA *pdl_metadata)
{
	STATUS status = ERROR;
	JNI_DROID_EVENT_METADATA_IMPL_OBJREF jni_droid_event_metadata_impl = NULLVAL;
	jstring jeventName = 0;
	jstring jsynopsis = 0;

	printf("Test_SerialisePdlMetadata start\n");
	jni_droid_event_metadata_impl = (JNI_DROID_EVENT_METADATA_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjMetadataProperties);
	if(jni_droid_event_metadata_impl != NULLVAL)
	{
		NAT_SET_INT(env, jni_droid_event_metadata_impl, duration, pdl_metadata->duration);
		NAT_SET_INT(env, jni_droid_event_metadata_impl, genreCategory , pdl_metadata->genre_category);
		NAT_SET_INT(env, jni_droid_event_metadata_impl, downloadStatus , pdl_metadata->download_status);
	
		/* event name */
		jeventName = JavaStringFromCByteArray(env, (UBYTE *)pdl_metadata->event_name);
		NAT_SET_OBJECT(env, jni_droid_event_metadata_impl, eventName, "Ljava/lang/String;", jeventName);
		/* synopsis */
		jsynopsis = JavaStringFromCByteArray(env, (UBYTE *)pdl_metadata->synopsis);
		NAT_SET_OBJECT(env, jni_droid_event_metadata_impl, eventSynopsis, "Ljava/lang/String;", jsynopsis);
		status = OK;
	}

	printf("Test_SerialisePdlMetadata status = %d\n", status);
	return status;
}

NATEXPORT jint NATCALL NATMETADATA_nateventMetadata(NatEnv *env, 
													jclass thisClass,
													jstring jfilePath,
													jstring jeventName,
													jint jstartTime,
													jint jduration,
													jint jrating,
													jint jtype)
{
	jint status	= JNI_ERROR;	
	UBYTE file_path[DROID_FILE_PATH_LENGHT] = {0};
	UBYTE event_name[DROID_EVENT_NAME_LENGTH] = {0};

	if((jfilePath != NULL) && (jeventName != NULL) && 
		(jstartTime != 0) && (jduration != 0)){
		JavaStringToUTF8ByteArray(env, jfilePath, file_path, DROID_FILE_PATH_LENGHT);
		JavaStringToUTF8ByteArray(env, jeventName, event_name, DROID_EVENT_NAME_LENGTH);

		status = ENGAPIEventMetadataWrite(file_path, event_name, jstartTime, 
									jduration, jrating, jtype);
	}
	
	return(status);
}

NATEXPORT jint NATCALL NATMETADATA_natwriteReminderMetadataToFile(
													NatEnv *env, 
													jclass thisClass,
													jstring jfilePath,
													jobject jObjMetadataProperties)
{
	STATUS status = ERROR;
	UBYTE file_path[DROID_FILE_PATH_LENGHT] = {0};
	REMINDER_METADATA reminder_metadata = {0};

	printf("NATMETADATA_natwriteReminderMetadataToFile, start\n");
	if((env == 0) || (jfilePath == NULLVAL) || (jObjMetadataProperties == 0))
    {
    	printf("NATMETADATA_natwriteReminderMetadataToFile, problem either in env or jfilePath or jObjMetadataProperties\n");
        return status;
    }

	/* file path */
	printf("NATMETADATA_natwriteReminderMetadataToFile, file path copy done\n");
	JavaStringToUTF8ByteArray(env, jfilePath, file_path, DROID_FILE_PATH_LENGHT);

	printf("NATMETADATA_natwriteReminderMetadataToFile, Test_DeSerialiseReminderMetadata called\n");
	status = Test_DeSerialiseReminderMetadata(env, jObjMetadataProperties, &reminder_metadata);
	if(status == OK)
	{
#if 0 /* enable it for debugging */
		printf("NATMETADATA_natwriteReminderMetadataToFile, file_path = %s\n", file_path);
		
		printf("NATMETADATA_natwriteReminderMetadataToFile, event_name = %s\n", reminder_metadata.event_name);
		printf("NATMETADATA_natwriteReminderMetadataToFile, synopsis = %s\n", reminder_metadata.synopsis);
		printf("NATMETADATA_natwriteReminderMetadataToFile, event_channel_name = %s\n", reminder_metadata.event_channel_name);
		printf("NATMETADATA_natwriteReminderMetadataToFile, start_time = %d\n", reminder_metadata.start_time);
		printf("NATMETADATA_natwriteReminderMetadataToFile, duration = %d\n", reminder_metadata.duration);
		printf("NATMETADATA_natwriteReminderMetadataToFile, rating = %d\n", reminder_metadata.rating);
		printf("NATMETADATA_natwriteReminderMetadataToFile, channel_number = %d\n", reminder_metadata.channel_number);
		printf("NATMETADATA_natwriteReminderMetadataToFile, reminder_status = %d\n", reminder_metadata.reminder_status);
#endif		
		printf("NATMETADATA_natwriteReminderMetadataToFile, ENGAPIWriteMetadataToFile called\n");
		status = ENGAPIWriteMetadataToFile(file_path,
						(void *)&reminder_metadata, sizeof(REMINDER_METADATA));
	}	

	printf("NATMETADATA_natwriteReminderMetadataToFile, status = %d\n", status );
	return (jint)((status == OK) ? JNI_OK : JNI_ERROR);
}


NATEXPORT jint NATCALL NATMETADATA_natwritePdlMetadataToFile(
													NatEnv *env, 
													jclass thisClass,
													jstring jfilePath,
													jobject jObjMetadataProperties)
{
	STATUS status = ERROR;
	UBYTE file_path[DROID_FILE_PATH_LENGHT] = {0};
	PDL_METADATA pdl_metadata = {0};

	printf("NATMETADATA_natwritePdlMetadataToFile, start\n");
	if((env == 0) || (jfilePath == NULLVAL) || (jObjMetadataProperties == 0))
    {
    	printf("NATMETADATA_natwritePdlMetadataToFile, problem either in env or jfilePath or jObjMetadataProperties\n");
        return status;
    }

	/* file path */
	printf("NATMETADATA_natwritePdlMetadataToFile, file path copy done\n");
	JavaStringToUTF8ByteArray(env, jfilePath, file_path, DROID_FILE_PATH_LENGHT);
	printf("NATMETADATA_natwritePdlMetadataToFile, file_path1 = %s\n", file_path);

	printf("NATMETADATA_natwritePdlMetadataToFile, Test_DeSerialisePdlMetadata called\n");
	status = Test_DeSerialisePdlMetadata(env, jObjMetadataProperties, &pdl_metadata);
	if(status == OK)
	{
#if 0 /* enable it for debugging */
		printf("NATMETADATA_natwritePdlMetadataToFile, file_path = %s\n", file_path);
		
		printf("NATMETADATA_natwritePdlMetadataToFile, event_name = %s\n", pdl_metadata.event_name);
		printf("NATMETADATA_natwritePdlMetadataToFile, synopsis = %s\n", pdl_metadata.synopsis);
		printf("NATMETADATA_natwritePdlMetadataToFile, duration = %d\n", pdl_metadata.duration);
		printf("NATMETADATA_natwritePdlMetadataToFile, genre_category = %d\n", pdl_metadata.genre_category);
		printf("NATMETADATA_natwritePdlMetadataToFile, download_status = %d\n", pdl_metadata.download_status);		
#endif		
		printf("NATMETADATA_natwritePdlMetadataToFile, ENGAPIWriteMetadataToFile called\n");
		status = ENGAPIWriteMetadataToFile(file_path,
						(void *)&pdl_metadata, sizeof(PDL_METADATA));
	}
	printf("NATMETADATA_natwritePdlMetadataToFile, status = %d\n", status );
	return (jint)((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATMETADATA_natreadReminderMetadataFromFile(
													NatEnv *env, 
													jclass thisClass,
													jstring jfilePath,
													jobject jObjMetadataProperties)
{
	STATUS status = ERROR;
	UBYTE file_path[DROID_FILE_PATH_LENGHT] = {0};
	REMINDER_METADATA reminder_metadata = {0};
	
	printf("NATMETADATA_natreadReminderMetadataFromFile, start\n");
	if((env == 0) || (jfilePath == NULLVAL) || (jObjMetadataProperties == 0))
    {
    	printf("NATMETADATA_natreadReminderMetadataFromFile, problem either in env or jfilePath or jObjMetadataProperties\n");
        return status;
    }

	/* file path */
	printf("NATMETADATA_natreadReminderMetadataFromFile, file path copy done\n");
	JavaStringToUTF8ByteArray(env, jfilePath, file_path, DROID_FILE_PATH_LENGHT);

	printf("NATMETADATA_natreadReminderMetadataFromFile, ENGAPIReadMetadataFromFile called\n");
	status = ENGAPIReadMetadataFromFile(file_path, (void *)&reminder_metadata, sizeof(REMINDER_METADATA));
	if(status == OK)
	{	
#if 0 /* enable it for debugging */	        
		printf("NATMETADATA_natreadReminderMetadataFromFile, event_name = %s\n", reminder_metadata.event_name);
		printf("NATMETADATA_natreadReminderMetadataFromFile, synopsis = %s\n", reminder_metadata.synopsis);
		printf("NATMETADATA_natreadReminderMetadataFromFile, event_channel_name = %s\n", reminder_metadata.event_channel_name);
		printf("NATMETADATA_natreadReminderMetadataFromFile, start_time = %d\n", reminder_metadata.start_time);
		printf("NATMETADATA_natreadReminderMetadataFromFile, duration = %d\n", reminder_metadata.duration);
		printf("NATMETADATA_natreadReminderMetadataFromFile, rating = %d\n", reminder_metadata.rating);
		printf("NATMETADATA_natreadReminderMetadataFromFile, channel_number = %d\n", reminder_metadata.channel_number);
		printf("NATMETADATA_natreadReminderMetadataFromFile, reminder_status = %d\n", reminder_metadata.reminder_status);
#endif				

		printf("NATMETADATA_natreadReminderMetadataFromFile, Test_SerialiseReminderMetadata called\n");
		status = Test_SerialiseReminderMetadata(env, jObjMetadataProperties, &reminder_metadata);
	}


	printf("NATMETADATA_natreadReminderMetadataFromFile, status = %d\n", status );
	return (jint)((status == OK) ? JNI_OK : JNI_ERROR);
}


NATEXPORT jint NATCALL NATMETADATA_natreadPdlMetadataFromFile(
													NatEnv *env, 
													jclass thisClass,
													jstring jfilePath,
													jobject jObjMetadataProperties)
{
	STATUS status = ERROR;
	UBYTE file_path[DROID_FILE_PATH_LENGHT] = {0};
	PDL_METADATA pdl_metadata = {0};
	
	printf("NATMETADATA_natreadPdlMetadataFromFile, start\n");
	if((env == 0) || (jfilePath == NULLVAL) || (jObjMetadataProperties == 0))
    {
    	printf("NATMETADATA_natreadPdlMetadataFromFile, problem either in env or jfilePath or jObjMetadataProperties\n");
        return status;
    }

	/* file path */
	printf("NATMETADATA_natreadPdlMetadataFromFile, file path copy done\n");
	JavaStringToUTF8ByteArray(env, jfilePath, file_path, DROID_FILE_PATH_LENGHT);

	printf("NATMETADATA_natreadPdlMetadataFromFile, ENGAPIReadMetadataFromFile called\n");
	status = ENGAPIReadMetadataFromFile(file_path, (void *)&pdl_metadata, sizeof(PDL_METADATA));
	if(status == OK)
	{	
#if 0 /* enable it for debugging */	        
		printf("NATMETADATA_natreadPdlMetadataFromFile, event_name = %s\n", pdl_metadata.event_name);
		printf("NATMETADATA_natreadPdlMetadataFromFile, synopsis = %s\n", pdl_metadata.synopsis);
		printf("NATMETADATA_natreadPdlMetadataFromFile, duration = %d\n", pdl_metadata.duration);
		printf("NATMETADATA_natreadPdlMetadataFromFile, download_status = %d\n", pdl_metadata.download_status);
		printf("NATMETADATA_natreadPdlMetadataFromFile, genre_category = %d\n", pdl_metadata.genre_category);
#endif				

		printf("NATMETADATA_natreadPdlMetadataFromFile, Test_SerialiseReminderMetadata called\n");
		status = Test_SerialisePdlMetadata(env, jObjMetadataProperties, &pdl_metadata);
	}
	printf("NATMETADATA_natreadPdlMetadataFromFile, status = %d\n", status );
	return (jint)((status == OK) ? JNI_OK : JNI_ERROR);
}

