/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: File utilities
	Created		: 18/12/2009
******************************************************************************/

#ifndef _UTIL_FILE_H_
#define _UTIL_FILE_H_

enum {
	FILE_NO_ERR,
	FILE_ERR_IO,
	FILE_ERR_MEM
};

int file_read(char* file_name, char** buf, int* buf_size);

#endif /* _UTIL_FILE_H_ */
