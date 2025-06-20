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
*  Project Name		:  AppEngine                                
*  Task/Module Name	:  Engine interface declarations for IO operations
*  File Name			:  Metadata.h                                  
*  Author				:  Basawaraj B                                  
*  Originated			:                                                     
*                                                                            
*  Description			:  Interfaces declarations for IO operations      
*                                                                           
******************************************************************************/

#ifndef _FILE_METADATA_H_
#define _FILE_METADATA_H_

/* ANSI includes */
#include<stdio.h>

#define DROID_FILE_PATH_LENGHT			(60)
#define DROID_EVENT_NAME_LENGTH			(60)
#define DROID_SYNOPSIS_LENGTH			(60)
#define DROID_CHANNEL_NAME_LENGHT		(60)


typedef struct _EVENT_METADATA_
{
	char event_name[DROID_EVENT_NAME_LENGTH];
	int start_time;
	int duration;
	int rating;
	int type;
	/*char event_description[DROID_EVENT_DESCRIPTION_LENGTH];*/
} EVENT_METADATA;

typedef struct _REMINDER_METADATA_
{
	char event_name[DROID_EVENT_NAME_LENGTH];
	char synopsis[DROID_SYNOPSIS_LENGTH];
	char event_channel_name[DROID_CHANNEL_NAME_LENGHT];
	unsigned int start_time;
	unsigned int duration;
	int rating;
	int channel_number;
	int reminder_status;
	
} REMINDER_METADATA;

typedef struct _PDL_METADATA_
{
	char event_name[DROID_EVENT_NAME_LENGTH];
	char synopsis[DROID_SYNOPSIS_LENGTH];
	unsigned int duration;
	int genre_category;
	int download_status;
	
} PDL_METADATA;

/* function decleration */
int ENGAPIEventMetadataWrite(const char * file_path, const char *event_name, int start_time, int duration,
							int rating, int type);

int ENGAPIWriteMetadataToFile(const char * file_path, void *metadata, int size);

int ENGAPIReadMetadataFromFile(const char * file_path, void *metadata, int size);

#endif /* _FILE_METADATA_H_ */

