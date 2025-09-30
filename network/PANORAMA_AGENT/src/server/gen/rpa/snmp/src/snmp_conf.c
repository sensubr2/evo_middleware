/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP agent config file (Apache-style format)
	Created		: 15/02/2010
******************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "utils.h"
#include "util_conf_file.h"
#include "util_str.h"
#include "util_trace.h"
#include "snmp_data_m.h"
#include "snmp_main.h"
#include "snmp_platf_abs.h"
#include "snmp_conf.h"
#include "snmp_platf_abs.h"

#ifdef _PANORAMA_
#include "pan_main.h"
#endif

#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

#ifndef SNMP_CONF_FILE_NAME
#define SNMP_CONF_FILE_NAME 				"/NDS/config/conf.txt"
#endif
#define SNMP_CONF_FILE_MAX_WORDS_PER_LINE	3
#define	SNMP_THRESHOLD_OP_NAME_SIZE			3

typedef char snmp_conf_file_word_t [CONF_FILE_MAX_WORD_SIZE+1];

typedef struct op_type {
	char*	name;
	char	id;
}op_type_t;

char *snmp_cfg_file = NULL;

static char 	s_snmp_community_str	[CONF_FILE_MAX_WORD_SIZE+1] = "public";
static char 	s_dst_dns				[CONF_FILE_MAX_WORD_SIZE+1] = "0";
static char 	s_dst_ip				[CONF_FILE_MAX_WORD_SIZE+1] = "127.0.0.1";
//Time (seconds) between 2 checks for threshold crossing (s). If 0, threshold mode is deactivated
static int		s_qual_threshold_interval	= 0;
//Time (minutes) between 2 periodic traps
static int 		s_qual_sched_interval		= 30;
// ???
static int		s_qual_trap_interval		= 0;
//Minimum time between 2 traps (s)
static int 		s_qual_trap_rate_max		= 3;

//Time between 2 reads of the conf file (hours)
static int		s_read_conf_file_interval	= 24;

/**
 * The values are limited at CONF_FILE_MAX_WORD_SIZE-1 characters
 */
static tag_het_value_t 	s_snmp_static_conf_tab[] = {
//	TAG								DATA_TYPE				VALUE
	{"v2_snmp_community", 			DATA_TYPE_STRING,		s_snmp_community_str		},
	{"snmp_trap_receiver_1_dns", 	DATA_TYPE_STRING,		s_dst_dns					},
	{"snmp_trap_receiver_2_ip", 	DATA_TYPE_STRING, 		s_dst_ip					},
	{"quality_threshold_interval", 	DATA_TYPE_INT,			&s_qual_threshold_interval	},
	{"quality_scheduled_interval", 	DATA_TYPE_INT,			&s_qual_sched_interval		},
	{"quality_trap_interval", 		DATA_TYPE_INT,			&s_qual_trap_interval		},
	{"quality_trap_rate_max", 		DATA_TYPE_INT,			&s_qual_trap_rate_max		},
	{NULL, 							0,						NULL						}
};

static op_type_t 	s_op_tab[] = {
//	op name			op id
	{"-dc",			OP_DO_NOT_CARE		},
	{"-eq",			OP_EQUAL			},
	{"-ne",			OP_NOT_EQUAL		},
	{"-gt",			OP_GREATER_THAN		},
	{"-lt",			OP_LESS_THAN		},
	{"-ge",			OP_GREATER_OR_EQUAL	},
	{"-le",			OP_LESS_OR_EQUAL	},
	{NULL,			OP_END_ENUM			}
};

static int 		snmp_conf_parse_line			(char* line);
static int 		handle_setting					(char* key, char* value);
static int	 	handle_threshold				();
static char 	handle_threshold_op				(char* op_as_str);
static int 		split_to_param_name_and_index	(char* param_with_index, char* param, int* index);

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * @brief Parses the SNMP config file
 */
int snmp_conf_parse_file(void){
	
	if(snmp_cfg_file == NULL)
	{
		snmp_cfg_file = SNMP_CONF_FILE_NAME;
		TRACE(TRACE_INFO, __FILE__, __LINE__, "No config file is set using default: %s", snmp_cfg_file);
	}

	snmp_platf_pre_conf_file_parse();
	TRACE(TRACE_INFO, __FILE__, __LINE__, "Parsing config file");
	if(conf_file_parse(snmp_cfg_file, snmp_conf_parse_line))
	{
		TRACE(TRACE_FATAL, __FILE__, __LINE__, "Parsing config file failed");
		return -1;
	}
	snmp_platf_post_conf_file_parse();
	return 0;
}

/**
 * @brief Threshold mode activation accessor
 * @return TRUE if threshold mode activated, FALSE otherwise
 */
int snmp_conf_threshold_mode_active(){
	if (s_qual_threshold_interval == 0){
		return FALSE;
	}
	return TRUE;
}

/**
 * @brief Minimum time between 2 traps accessor
 * @return minimum time between 2 traps
 */
int snmp_conf_get_min_trap_interval(){
	return s_qual_trap_rate_max;
}

/**
 * @brief Accessor for interval between 2 periodic traps
 * @return interval between 2 periodic traps (in minutes)
 */
int snmp_conf_get_periodic_trap_interval(){
	return s_qual_sched_interval;
}

int snmp_conf_get_short_sampling_interval(){
	return s_qual_trap_interval;
}

/**
 * @brief Accessor for interval between 2 threshold checks
 * @return interval between 2 threshold checks (in seconds)
 */
int snmp_conf_get_qual_threshold_interval(void){
	return s_qual_threshold_interval;
}

/**
 * @brief SNMP server IP address accessor
 * @return SNMP server IP address
 */
char* 	snmp_conf_get_ip_addr	(){
	return s_dst_ip;
}

/**
 * @brief SNMP server IP FQDN accessor
 * @return SNMP server IP FQDN
 */
char* 	snmp_conf_get_fqdn	(){
	return s_dst_dns;
}

/**
 * @brief Accessor for interval between 2 reads of the conf file
 * @return interval between 2 reads of the conf file (hours)
 */
int		snmp_conf_get_read_file_interval () {
	return s_read_conf_file_interval;
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

/**
 * @brief Parses a config file line
 * @param [in] line config file line
 * @return the number of words found on the line (if line if valid) or -1 if line is
 * a comment or has an invalid number of words
 * Unit tested
 */
static int snmp_conf_parse_line(char* line) {
	char*	word_start;
	char*	word_end 		= NULL;
	int		i 				= 0;
	int		valid_word_flag	= 0;
	snmp_conf_file_word_t 	words[SNMP_CONF_FILE_MAX_WORDS_PER_LINE];

	//skip initial whitespace
	while (*line==' ' || *line=='\t'){
		line++;
	}
	//check if comment line
	if (*line == '#'){
		return -1;
	}
	word_start = line;
	do {
		//check is too many words and prevent buffer overflow
		if (i >= SNMP_CONF_FILE_MAX_WORDS_PER_LINE){
			return -1;
		}
		valid_word_flag = str_extract_word_from_string(word_start, CONF_FILE_MAX_WORD_SIZE, words[i], &word_end);
		if (valid_word_flag == 0){
			word_start = word_end;
			i++;
		}
	} while(word_end);
	switch(i) {
		case 2 : 	handle_setting	(words[0], words[1]); 			break;
		case 3 : 	handle_threshold(words[0], words[1], words[2]); break;
		default : 	return -1;
	}
	return i;	//for testing purposes
}

/**
 * @brief Handles an agent setting
 * @param [in] key agent parameter name
 * @param [in] value agent parameter value
 * @return 0 if handling succeded, -1 otherwise
 */
static int handle_setting(char* key, char* value){
	int	rc;
	tag_het_value_t* snmp_setting = s_snmp_static_conf_tab;

	//find key
	while(snmp_setting->tag){
		if (strcmp(key, snmp_setting->tag) == 0){
			TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Setting param '%s' to '%s'", key, value);
			rc = str_set_typed_value(value, snmp_setting->value, snmp_setting->data_type);
			if (rc == 0 && strcmp(key, "quality_threshold_interval") == 0){
				if((*(int*)snmp_setting->value <= 10) && (*(int*)snmp_setting->value != 0))
					*(int*)snmp_setting->value = 10;
				snmp_platf_set_threshold_interval(*(int*)snmp_setting->value);
			}
			return rc;
		}
		snmp_setting++;
	}
	return -1;
}

/**
 * @brief Handles a parameter threshold
 * @param [in] parameter parameter name
 * @param [in] operator conditional relation
 * @param [in] threshold parameter value that should trigger an action
 * @return 0 if handling succeded, -1 otherwise
 */
static int handle_threshold(char* parameter, char* operator, char* threshold){
	char 	param_name[CONF_FILE_MAX_WORD_SIZE+1];
	int		index = 0;
	char 	op;
	int		th_val;
	int		rc;
	int		param_id;

	//check if threshold mode active
	if (!snmp_conf_threshold_mode_active()){
		TRACE(TRACE_TRACE, __FILE__, __LINE__, "Threshold mode inactive. Ignoring threshold value");
		return -1;
	}

	//handle threshold value
	th_val = atoi(threshold);
	//handle op
	op = handle_threshold_op(operator);
	if (op == -1){
		TRACE(TRACE_WARN, __FILE__, __LINE__, "Unrecognized operator");
		return -1;
	}
	//handle param name
	rc = split_to_param_name_and_index(parameter, param_name, &index);
	if (rc != 0){
		printf("ERROR invalid threshold format! \n");
		TRACE(TRACE_WARN, __FILE__, __LINE__, "Invalid threshold name and index");
		return -1;
	}
	param_id = snmp_data_m_find_param_id_by_name(param_name);
	if (param_id == -1){
		TRACE(TRACE_WARN, __FILE__, __LINE__, "Invalid parameter name");
		return -1;
	}
	rc = snmp_platf_set_threshold(param_id, index-1, op, th_val);
	return 0;
}

/**
 * Translates a string representation of an operation to the corresponding
 * code. Example : "-eq" to OP_EQUAL.
 * @param [IN] op_as_str string representation of the operation
 * @return if the string matches an operation, returns the operation's code,
 * otherwise returns -1
 * Unit tested
 */
static char handle_threshold_op(char* op_as_str){
	op_type_t*	op = s_op_tab;

	while (op->name){
		if ( strcmp(op_as_str, op->name) == 0){
			return op->id;
		}
		op++;
	}
	return -1;
}

/**
 * @brief Splits a string of the form "paramName_index" into the 2 components.
 * Example : Param_1 is splitted in "Param" and 1.
 * @param [IN] param_with_index string to be splitted
 * @param [OUT] param name of the parameter. Caller is responsible for allocating (enough) memory.
 * @param [OUT] index index for the parameter
 * @return 0 if successful, -1 otherwise
 * @note Memory for "param" must be allocated by caller. Index is a single-digit index.
 * Unit tested
 */
static int split_to_param_name_and_index(char* param_with_index, char* param, int* index){
	char*	p;
	char	p1[2];
	int		param_length;
	int 	rc;

	//Check is single word
	p = param_with_index;
	while(*p){
		if (isspace(*p)){
			return -1;
		}
		p++;
	}
	//Search for underscore
	p = strchr(param_with_index, '_');
	if (!p){
		return -1;
	}
	param_length = p - param_with_index;
	//skip to index
	p++;
	//check that the index exists and is a digit
	if (!(*p) || !isdigit(*p)){
		return -1;
	}
	//CUnit workaround (segfault)
	strncpy(p1, p, 1);
	//set OUT params
	rc = str_nul_term_strncpy(param, param_with_index, param_length);
	//discard all characters after the 1-digit index
	*index = atoi(p1);
	return rc;
}



#ifdef _TEST_

/**
 * Unit test for "handle_threshold_op" function
 */
void test_handle_threshold_op(void){
	int rc;

	//Regular cases
	rc = handle_threshold_op("-eq");
	CU_ASSERT_EQUAL(rc, OP_EQUAL);

	rc = handle_threshold_op("-le");
	CU_ASSERT_EQUAL(rc, OP_LESS_OR_EQUAL);

	//Misspelled op name
	rc = handle_threshold_op("-eql");
	CU_ASSERT_EQUAL(rc, -1);

	rc = handle_threshold_op("--eq");
	CU_ASSERT_EQUAL(rc, -1);
}

/**
 * Unit test for "split_to_param_name_and_index" function
 *
 */
void test_split_to_param_name_and_index(void){
	char 	param[32];
	int 	index;
	int		rc;

	//Regular case
	rc = split_to_param_name_and_index("Param_1", param, &index);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(param, "Param");
	CU_ASSERT_EQUAL(index, 1);

	//Exceptions
	//2-digit index
	rc = split_to_param_name_and_index("Param_10", param, &index);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(param, "Param");
	CU_ASSERT_EQUAL(index, 1);

	//Missing underscore
	rc = split_to_param_name_and_index("Param1", param, &index);
	CU_ASSERT_EQUAL(rc, -1);

	//Missing index
	rc = split_to_param_name_and_index("Param_", param, &index);
	CU_ASSERT_EQUAL(rc, -1);

	//Missing index
	rc = split_to_param_name_and_index("Param__", param, &index);
	CU_ASSERT_EQUAL(rc, -1);

	//2 words
	rc = split_to_param_name_and_index("Param_ 1", param, &index);
	CU_ASSERT_EQUAL(rc, -1);
}

/**
 * Unit test for "snmp_conf_parse_line" function
 */
void test_snmp_conf_parse_line(void){
	int rc;

	//Typical cases
	rc = snmp_conf_parse_line("v2_snmp_community iptv ");
	CU_ASSERT_EQUAL(rc, 2);

	rc = snmp_conf_parse_line("errorCode_1 -lt 10");
	CU_ASSERT_EQUAL(rc, 3);

	rc = snmp_conf_parse_line("# usage:");
	CU_ASSERT_EQUAL(rc, -1);

	//whitespace at begining of the line
	rc = snmp_conf_parse_line(" errorCode_1 -lt 10");
	CU_ASSERT_EQUAL(rc, 3);

	rc = snmp_conf_parse_line(" # usage:");
	CU_ASSERT_EQUAL(rc, -1);

	//Error cases
	//one word
	rc = snmp_conf_parse_line("errorCode_1 ");
	CU_ASSERT_EQUAL(rc, -1);

	//4 words
	rc = snmp_conf_parse_line("errorCode_1 # -lt 10");
	CU_ASSERT_EQUAL(rc, -1);
}

/**
 *
 */
void test_handle_setting(void){
	int rc;

	//Typical cases
	rc = handle_setting("v2_snmp_community", "test");		//index 0
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL((char*)s_snmp_static_conf_tab[0].value, "test");
	CU_ASSERT_STRING_EQUAL(s_snmp_community_str, "test");

	rc = handle_setting("quality_trap_interval", "33");		//index 5
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(* (int*)s_snmp_static_conf_tab[5].value, 33);
	CU_ASSERT_EQUAL(s_qual_trap_interval, 33);

	//Exceptions
	rc = handle_setting("undefined_param", "test");
	CU_ASSERT_EQUAL(rc, -1);

}

#endif //_TEST_
