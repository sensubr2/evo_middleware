/******************************************************************************
*           Copyright (c) 2014       : CISCO            					  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco    						  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for EPG for file operations        *
*  File Name           :  droid_fileopr.c                                     *
*  Author              :  Sunil h                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interfaces for file operations to EPG				  *
*                      :                                                      *
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

#ifdef FEATURE_GENIE_SUPPORT 

/* Intramodule includes */
#include "droid_fileopr.h"



/*
path -- This is the C string containing the name of the file to be opened.
mode -- This is the C string containing a file access mode.It includes:
"r"  Open a file for reading. The file must exist.  
"w"  Create an empty file for writing. If a file with the same name already 
	 exists its content is erased and the file is considered as a new empty file.  
"a"  Append to a file. Writing operations append data at the end of the file. 
	 The file is created if it does not exist. 
"r+"  Open a file for update both reading and writing. The file must exist.  
"w+"  Create an empty file for both reading and writing.  
"a+"  Open a file for reading and appending.  
*/
FILE* ENGAPIfopen(const char *path, const char *mode)
{
	FILE *fp;
	fp = fopen(path, mode);
	return(fp);
}


/*
ptr -- This is the pointer to the array of elements to be written.
size -- This is the size in bytes of each element to be written.
nmemb -- This is the number of elements, each one with a size of size bytes.
fhandler -- This is the pointer to a FILE object that specifies an output stream.
*/
size_t ENGAPIfwrite(const void *ptr, size_t size, size_t nmemb, FILE* fhandler)
{
	size_t num_items_written = 0;
	num_items_written = fwrite(ptr, size, nmemb, fhandler);
	return(num_items_written);
}


/*
ptr -- This is the pointer to a block of memory with a minimum size of size
*nmemb bytes.
size -- This is the size in bytes of each element to be read.
nmemb -- This is the number of elements, each one with a size of size bytes.
fhandler -- This is the pointer to a FILE object that specifies an input stream.
*/
size_t ENGAPIfread(void *ptr, size_t size, size_t nmemb, FILE* fhandler)
{
	size_t num_items_read = 0;
	num_items_read = fread(ptr, size, nmemb, fhandler);
	return(num_items_read);
}


/*
fhandler -- This is the pointer to a FILE object that identifies the stream.
offset -- This is the number of bytes to offset from whence
whence -- This is the position from where offset is added. 
It is specified by one of the following constants:
SEEK_SET Beginning of file 
SEEK_CUR Current position of the file pointer 
SEEK_END End of file 
*/	
int ENGAPIfseek(FILE* fhandler, long offset, int whence)
{
	int status = -1;
	status =fseek(fhandler, offset, whence);
	return(status);
}


int ENGAPIfclose(FILE* fhandler)
{
	int status = -1;
	status = fclose(fhandler);
	return(status);
}


int ENGAPIremove(const char *path)
{
	int status = -1;
	status = remove(path);
	return(status);		
}

#endif /*FEATURE_GENIE_SUPPORT */




