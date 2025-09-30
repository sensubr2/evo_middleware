/******************************************************************************
	Copyright 	: NDS 2009. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Config file utilities
	Created		: 18/02/2009
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "util_file.h"
#include "util_str.h"
#include "util_conf_file.h"
#include "util_trace.h"
#include "snmp_os_abs.h"

/**
 * @brief Parses a config file
 * @param [in] file_name name of the config file
 * @param [in] line_parser function defining the parsing rules for a line
 * @return 0 if file could be parsed, -1 otherwise
 */
int conf_file_parse(char* file_name, conf_line_parser_t line_parser){
	char* 	file_buf;
	char*	p_start;
	char*	p_end;
	char*	buf_last_char;
	int 	file_buf_size = 0;
	char	line [CONF_FILE_MAX_LINE_SIZE+1];
	int 	line_length;

	//must free file_buf
	if (file_read(file_name, &file_buf, &file_buf_size) != FILE_NO_ERR){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "File=%s IO error! Using defaults", file_name);
		return -1;
	}
	//add a trailing '\n' to the end of the buffer
	buf_last_char = file_buf + file_buf_size;
	*buf_last_char = '\n';
	//do parsing line by line
	p_start = file_buf;
	while ((p_end = strstr(p_start, "\n"))){
		line_length = p_end - p_start;
		line_length = (line_length > CONF_FILE_MAX_LINE_SIZE) ? CONF_FILE_MAX_LINE_SIZE : line_length;
		str_nul_term_strncpy(line, p_start, line_length);
		line_parser(line);
		p_start = p_end + 1;
		if (p_start >= buf_last_char){
			break;
		}
	}
	abs_free(file_buf);
	return 0;
}

