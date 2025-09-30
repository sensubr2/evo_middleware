/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP agent config file (Apache-stylle format)
	Created		: 15/02/2010
******************************************************************************/

#ifndef _SNMP_CONF_FILE_H_
#define _SNMP_CONF_FILE_H_

#define SNMP_CONF_PARAM_NAME_MAX_SIZE		24
#define	SNMP_CONF_OP_TYPE_MAX_SIZE			3

typedef struct threshold {
	char 	param_name	[SNMP_CONF_PARAM_NAME_MAX_SIZE];
	char	op			[SNMP_CONF_OP_TYPE_MAX_SIZE];
	int		threshold;
} threshold_struct_t;

enum {
	OP_DO_NOT_CARE,			//0
	OP_EQUAL,				//1
	OP_NOT_EQUAL,			//2
	OP_GREATER_THAN,		//3
	OP_LESS_THAN,			//4
	OP_GREATER_OR_EQUAL,	//5
	OP_LESS_OR_EQUAL,		//6
	OP_END_ENUM				//7
};

extern char *snmp_cfg_file;

int		snmp_conf_parse_file					(void);
int 	snmp_conf_threshold_mode_active			(void);
int 	snmp_conf_threshold_mode_active			(void);
int 	snmp_conf_get_min_trap_interval			(void);
int 	snmp_conf_get_periodic_trap_interval	(void);
int 	snmp_conf_get_short_sampling_interval	(void);
int 	snmp_conf_get_qual_threshold_interval	(void);
char* 	snmp_conf_get_ip_addr					(void);
char* 	snmp_conf_get_fqdn						(void);
int		snmp_conf_get_read_file_interval 		(void);

void 	test_split_to_param_name_and_index	(void);
void 	test_handle_threshold_op			(void);
void 	test_snmp_conf_parse_line			(void);
void 	test_handle_setting					(void);


#endif /* _SNMP_CONF_FILE_H_ */
