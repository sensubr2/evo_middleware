/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: File utilities
	Created		: 18/12/2009
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include "util_file.h"
#include "utils.h"
#include "util_trace.h"
#include "snmp_os_abs.h"
/**
 * Reads the content of a file and copies the content in a buffer.
 * The buffer is allocated by this functions, so it it the caller's
 * responsibility to call FREE.
 * @param file_name name of the file to be read
 * @param buf buffer where the contents of the file are to be stored
 * @param buf_size if different than 0, indicates the size of memory
 * to be allocated for the buffer; if 0 will be set to the the size
 * of the file
 * @return file-specific error code
 */
int file_read(char* file_name, char** buf, int* buf_size){
	FILE* 	f;
	int 	f_size;

	//Set to NULL in order to detect if malloc'd or not
	*buf = NULL;

	//Open file
	if ((f = fopen(file_name, "r")) == NULL){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File open error");
		return FILE_ERR_IO;
	}

	//Seek end
	if ( fseek(f, 0, SEEK_END) != 0){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File seek error");
		fclose(f);
		return FILE_ERR_IO;
	}

	//Get file size
	if ((f_size = ftell(f)) == -1){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File get size error");
		fclose(f);
		return FILE_ERR_IO;
	}


	if (*buf_size && (f_size > *buf_size-1)) {
			TRACE(TRACE_DEBUG, __FILE__, __LINE__, "File is larger than provided buffer and will be truncated");
	}

	//If buffer size wasn't specified, set to size of file
	if (*buf_size == 0)	{
		*buf_size = f_size;
	}

	//Allocate memory for buffer
	if ((*buf = (char*)abs_malloc(*buf_size+1)) == NULL){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "Not enough memory error");
		fclose(f);
		return FILE_ERR_MEM;
	}

	//Go to begining of file
	if (fseek(f, 0, SEEK_SET) != 0){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File seek error");
		abs_free(*buf);
		fclose(f);
		return FILE_ERR_IO;

	}

	//Read file
	if (fread(*buf, 1, *buf_size, f) != *buf_size){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File read error");
		abs_free(*buf);
		fclose(f);
		return FILE_ERR_IO;
	}

	//Close file
	if (fclose(f) != 0){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File close error");
		abs_free(*buf);
		return FILE_ERR_IO;
	}

	return FILE_NO_ERR;
}

