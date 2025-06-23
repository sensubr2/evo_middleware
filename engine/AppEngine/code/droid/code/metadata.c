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
*  Task/Module Name	:  Engine interface IO operations
*  File Name			:  Metadata.c                                   
*  Author				:  Basawaraj B                                  
*  Originated			:                                                     
*                                                                            
*  Description			:  Interfaces for IO operations      
*                                                                           
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include "string.h"

/* Intramodule includes */
#include "metadata.h"


int ENGAPIEventMetadataWrite(const char * file_path, const char *event_name, int start_time, int duration,
                            int rating, int type)
{
    int status = -1;
    EVENT_METADATA wevent_data[1] = {0};
    EVENT_METADATA revent_data[1] = {0};
    FILE *fp = NULL;
    int bytes_written = 0;
    int bytes_read = 0;
    int fseek_status = -1;
    int i;

    printf("ENGAPIEventMetadataWrite, file_path = %s\n", file_path);
    
    printf("ENGAPIEventMetadataWrite, event_name = %s\n", event_name);
    printf("ENGAPIEventMetadataWrite, start_time = %d\n", start_time);
    printf("ENGAPIEventMetadataWrite, duration = %d\n", duration);
    printf("ENGAPIEventMetadataWrite, rating = %d\n", rating);
    printf("ENGAPIEventMetadataWrite, type = %d\n", type);


    if(event_name != NULL)
    {
        strcpy(&(wevent_data[0].event_name[0]), event_name);
    }   
    wevent_data[0].start_time = start_time;
    wevent_data[0].duration = duration;
    wevent_data[0].rating = rating;
    wevent_data[0].type = type;

    printf("ENGAPIEventMetadataWrite, wb event_name = %s\n", wevent_data[0].event_name);
    printf("ENGAPIEventMetadataWrite, wb start_time = %d\n", wevent_data[0].start_time);
    printf("ENGAPIEventMetadataWrite, wb duration = %d\n", wevent_data[0].duration);
    printf("ENGAPIEventMetadataWrite, wb rating = %d\n", wevent_data[0].rating);
    printf("ENGAPIEventMetadataWrite, wb type = %d\n", wevent_data[0].type);

        
    fp = fopen(file_path, "w+");    
    if(fp != NULL)
    {
        printf("ENGAPIEventMetadataWrite, fopen fp = %d\n", fp);
        
        bytes_written = fwrite(&wevent_data[0], sizeof(wevent_data[0]), 1, fp);
        printf("ENGAPIEventMetadataWrite, fwrite bytes_written = %d\n", bytes_written);

        fseek_status = fseek(fp, 0, 0);
        printf("ENGAPIEventMetadataWrite, fseek fseek_status = %d\n", fseek_status);

        bytes_read = fread(&revent_data[0], sizeof(revent_data[0]), 1, fp);
        printf("ENGAPIEventMetadataWrite, fread bytes_read = %d\n", bytes_read);
        if(bytes_read != 0)
        {
            printf("ENGAPIEventMetadataWrite, rb event_name = %s\n", revent_data[0].event_name);
            printf("ENGAPIEventMetadataWrite, rb start_time = %d\n", revent_data[0].start_time);
            printf("ENGAPIEventMetadataWrite, rb duration = %d\n", revent_data[0].duration);
            printf("ENGAPIEventMetadataWrite, rb rating = %d\n", revent_data[0].rating);
            printf("ENGAPIEventMetadataWrite, rb type = %d\n", revent_data[0].type);
        }           

        status = fclose(fp);
        printf("ENGAPIEventMetadataWrite, fclose status = %d\n", status);
        
    }
    else
    {
        printf("fopen failed\n");
    }
    
    return status;
}


int ENGAPIWriteMetadataToFile(const char * file_path,
									void *metadata, 
									int size)
{
    int status = -1;
    FILE *fp = NULL;
    int bytes_written = 0;

	if(file_path != NULL)
	{
	    fp = fopen(file_path, "w+");	
	    if(fp != NULL)
	    {
	        printf("ENGAPIWriteMetadataToFile, fopen fp = 0x%x\n", fp);
	        
	        bytes_written = fwrite(&metadata[0], size, 1, fp);
	        printf("ENGAPIWriteMetadataToFile, fwrite bytes_written = %d\n", bytes_written);
			
	        status = fclose(fp);
	        printf("ENGAPIWriteMetadataToFile, fclose status = %d\n", status);	        
	    }
	    else
	    {
	        printf("ENGAPIWriteMetadataToFile, fopen failed, status = %d\n", status);
	    }
	}
	else
	{
		printf("ENGAPIWriteMetadataToFile, file_path is NULL, status = %d\n", status);
	}
    
    return status;
}

int ENGAPIReadMetadataFromFile(const char * file_path,
										void *metadata, 
										int size)
{
    int status = -1;    
    FILE *fp = NULL;    
    int bytes_read = 0;
    int fseek_status = -1;

    printf("ENGAPIReadMetadataFromFile, file_path = %s\n", file_path);

	if(file_path != NULL)
	{
	    fp = fopen(file_path, "r");	
	    if(fp != NULL)
	    {
	        printf("ENGAPIReadMetadataFromFile, fopen fp = 0x%x\n", fp);

	        fseek_status = fseek(fp, 0, 0);
	        printf("ENGAPIReadMetadataFromFile, fseek fseek_status = %d\n", fseek_status);

			memset(metadata, 0x00, size);
	        bytes_read = fread(metadata, size, 1, fp);
	        printf("ENGAPIReadMetadataFromFile, fread bytes_read = %d\n", bytes_read);
	        status = fclose(fp);
	        printf("ENGAPIReadMetadataFromFile, fclose status = %d\n", status);	        
	    }
	    else
	    {
	        printf("ENGAPIReadMetadataFromFile, fopen failed, status = %d\n", status);
	    }
	}
	else
	{
		printf("ENGAPIReadMetadataFromFile, file_path is NULL, status = %d\n", status);
	}
	
    return status;
}



