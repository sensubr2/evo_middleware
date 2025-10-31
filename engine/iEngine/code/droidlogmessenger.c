/******************************************************************************
*           Copyright (c) 2009       : NDS             				*
*                                                                             		*
*            P R O P R I E T A R Y       C O N F I D E N T I A L        	*
*           Test line pls. ignore this                                        	*
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                            
*  Project Name        	:  iEngine              				*
*  Task/Module Name	:  droidlogmessenger          			*
*  File Name           	:  droidlogmessenger.c       			*
*  Author              	:  basavantak                   			*
*                                                                             
*  Description         	:  Interface to collect and print EpgEngine logs  	*
*                                                                            	*
*                                                                             	*
*******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "apitype.h"
#include "droidlogmessenger.h"
#include "api_cmm.h"

#define MAX_STRING_LEN	(512)
#define MAX_LOG_COUNT	  (10000)
#define LOG_HEADER_LENGTH  (100)
#define LOG_BUFFER_LENGTH  (512)
#define MAX_FILE_SIZE      (128 * 1024)

static char *f_log_buffer = NULL;
static char *f_log_buffer_write = NULL; 
static ULONG f_log_buffer_size; /* allocated mem size */
static BOOLEAN f_isInitialized = FALSE;
static STREAM_TYPE f_targetStream = STREAM_NONE;
static FILE *f_fileHandle = NULL;
/* This function allocates the dynamic memory requested(cacheSize) by droid applicaion and
     do some startup initialization. Application informs during the initialization where to
     write the logs using stream parameter.
*/

STATUS APIDroidLogMessenger_Init(int stream, int cacheSize, char* fileName, BOOLEAN isReboot)
{
    STATUS status = 1;
	
    if(!f_isInitialized)
    {
		switch(stream) {
			
			case STREAM_COM:
				
				
			case STREAM_FILE:
				
				if (-1 == cacheSize)
				{
					f_log_buffer_size = MAX_FILE_SIZE;
				}
				else
				{
					f_log_buffer_size = cacheSize;
				}
				if ((f_log_buffer = (char *) APIMalloc(f_log_buffer_size)) != NULL)
				{
				    f_isInitialized = TRUE;
				    f_log_buffer_write = (char *) memset(f_log_buffer, '\0', f_log_buffer_size);
				}

				if(stream > STREAM_NONE && stream < STREAM_MAX)
				{
				    f_targetStream = stream;
				   if(STREAM_FILE == stream)
				   {				   	
                        if(isReboot)
                        {
                            /*open the file in append mode if reboot scenario and cache the handle*/
                            f_fileHandle = fopen(fileName ,"a+");
                        }
                        else
                        {
                            /*open the file and cache the handle*/
                            f_fileHandle = fopen(fileName, "w+");
                        }
                        if (NULL != f_fileHandle)
                        {
                            if (chmod(fileName, 0644) != 0)
                            {
                                perror("chmod failed");
                            }
                            // Line-buffered mode (Output is flushed whenever a newline ('\n') is written.)
                            setvbuf(f_fileHandle, NULL, _IOLBF, 0);
                        }
                    }
				    status = 0;
				}
				break;
			default:
				break;
	    }
    }
    return status;
}

/*
   This function flush the logs. If f_targetStream is
   STREAM_COM output to comport
   STREAM_IP output to TCPIP stream
   STREAM_FILE output to a file

*/
void APIDroidLogMessenger_Write(int stream)
{
	if (f_isInitialized)
    {
		switch(stream)
		{
		    case STREAM_COM:
                       	printf ("%s\n", f_log_buffer);
			break;
			
		    case STREAM_FILE:
				/*write to file*/
				if(f_fileHandle)
                {
                    fprintf(f_fileHandle, f_log_buffer);
                    /* to  support both file and terminal logging*/
                    printf(f_log_buffer);
                    fflush(stdout);
                }
			break;

		    default:
				break;
		}
    }
}

/*
   Clears the logbuffer 
 */
void APIDroidLogMessenger_Clear(int stream)
{
	switch(stream) {
		case STREAM_COM:
			/*COM has nothing to clear*/
			
		case STREAM_FILE:
    		if (f_isInitialized) 
			f_log_buffer_write = (char *) memset(f_log_buffer, '\0', f_log_buffer_size);
			break;
	}
}

/* Free the memory allocated during init. Droid application should make call to this function, 
   if it had called ENGAPIDroidLogMessenger_Init priviously
 */
STATUS APIDroidLogMessenger_UnInit(int stream)
{
    STATUS status = 1;
switch(stream) {
	
	case STREAM_COM:
	
	case STREAM_FILE:
	    if (f_isInitialized)
	    {
			f_targetStream = STREAM_NONE;
			f_isInitialized = FALSE;
			if (f_log_buffer)
			{
			    APIFree(f_log_buffer);
				f_log_buffer = NULL;
				f_log_buffer_write = NULL;
			}
			status = 0;
	    }

        if(f_fileHandle){
			fflush(f_fileHandle);
            sync();
			fclose(f_fileHandle);
        }
		break;
}
    return status;
}

static void WriteBuffer(const char* logs)
{
	USHORT length = 0;
	if(f_isInitialized && ((f_log_buffer_size - (f_log_buffer_write - f_log_buffer)) >= MAX_STRING_LEN))
    {
		length = sprintf(f_log_buffer_write, "%s", logs);
		f_log_buffer_write += length;
    }
}

/* This function collects all the logs generated by AppEngine  */

void DroidLogMessenger_CacheLogs(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG flags, const char *logs, ...)

{	
    USHORT length = 0;
	char log_buffer[LOG_BUFFER_LENGTH] = {0};
    USHORT header_length = 0;
    ULONG severity = (flags & 0x0000FFFF);
    static USHORT msg_no;
    short maxsize;
    char *xmlbegintag = "<D d=\'";
    char *xmlendtag = "\'/>";
    UBYTE openanglebracket = '<';
    UBYTE closeanglebracket = '>';
    UBYTE opensquarebracket = '[';
	UBYTE closesquarebracket = ']';
	UBYTE ampersand = '&';
	UBYTE andreplacement = 'N';
	UBYTE *pdest = NULL;
			
    UBYTE *DBG_levels[] = {
	(UBYTE *)"FTL",	 /* SEVERITY_FATAL 		 */
	(UBYTE *)"ERR",	 /* SEVERITY_CRITICAL		 */
	(UBYTE *)"WRN",	 /* SEVERITY_WARNING		 */
	(UBYTE *)"CTN",	 /* SEVERITY_CAUTION		 */
	(UBYTE *)"MIL",	 /* SEVERITY_MILESTONE 	 */
	(UBYTE *)"LOW",	 /* SEVERITY_LOW_REPORT	 */
	(UBYTE *)"HI ",	 /* SEVERITY_HIGH_REPORT	 */
	(UBYTE *)"OLD",	 /* SEVERITY_LEVEL_ALL_OLD  */
	(UBYTE *)"MSG",	 /* SEVERITY_LEVEL_MSG 	 */
	(UBYTE *)"API",	 /* SEVERITY_LEVEL_API 	 */
	(UBYTE *)"EVN" 	 /* SEVERITY_LEVEL_EVN 	 */
    };

    header_length = snprintf(log_buffer, LOG_HEADER_LENGTH,
	    "\n %s %04u !%s [M: %s F: %s L: %ld] %s\n", xmlbegintag, msg_no,
	    DBG_levels[severity], file_name, func_name, line, xmlendtag);
            msg_no += 1;
            if(msg_no == MAX_LOG_COUNT)
            {
                msg_no = 0;
            }

    maxsize = LOG_BUFFER_LENGTH - header_length;
	
	/* Search '>' and '<' in logs and replace them with '['  and  ']'. 
	     This change is required for xml log file.
	*/
	pdest = (UBYTE*)strchr(logs, openanglebracket);
	while (pdest)
	{
		*pdest = opensquarebracket;
		pdest = (UBYTE*)strchr((const char*)pdest, openanglebracket);
	}

	pdest = (UBYTE*)strchr(logs, closeanglebracket);
	while (pdest)
	{
		*pdest = closesquarebracket;
		pdest = (UBYTE*)strchr((const char*)pdest, closeanglebracket);
	}

	/* Search and replace '&' with 'N'.This change is required for xml log file.*/
	pdest = (UBYTE*)strchr (logs, ampersand);
	while (pdest)
	{
		*pdest = andreplacement;
		pdest = (UBYTE*)strchr((const char*)pdest, ampersand);
	}	

    snprintf(log_buffer + header_length, maxsize, "%s %s %s",xmlbegintag, logs, xmlendtag);

	WriteBuffer(log_buffer);
	
}

void APIDroidLogMessenger_Log(int stream, UBYTE* msg)
{
	switch(stream) 
	{
		case STREAM_COM:
			printf(msg);
			printf("\n");
			break;
		case STREAM_FILE:
			if(f_fileHandle)
            {
			 	fprintf(f_fileHandle, msg);
                fprintf(f_fileHandle, "\n");
				/* to  support both file and terminal logging*/
				printf(msg);
				printf("\n");
				fflush(stdout);
            }
			break;
		default:
			break;
	}
}


