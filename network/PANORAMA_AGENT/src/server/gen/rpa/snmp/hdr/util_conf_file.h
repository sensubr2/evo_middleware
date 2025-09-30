/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Config file utilities
	Created		: 18/02/2009
******************************************************************************/

#ifndef _UTIL_CONF_FILE_H_
#define _UTIL_CONF_FILE_H_

#define CONF_FILE_MAX_LINE_SIZE				256
#define CONF_FILE_MAX_WORD_SIZE				64

typedef int (*conf_line_parser_t)(char* line);
int 	conf_file_parse		(char* file_name, conf_line_parser_t line_parser);

#endif /* _UTIL_CONF_FILE_H_ */
