/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP data model definitions
	Created		: 20/01/2010
******************************************************************************/

#ifndef _OID_H_
#define _OID_H_

//used as default index in the datamodel table
enum {
	PARAM_ERROR_CODE,
	PARAM_HARD_DISK_CONNECTED,
	PARAM_ACCOUNT_ID,
	PARAM_CURRENT_TIME,
	PARAM_HARD_DISK_USAGE,
	PARAM_TRAP_SEND_REASON,
};

void 	snmp_data_m_init				(void);
char* 	snmp_data_m_get_oid				(int i);
const char*	snmp_data_m_get_name		(int i);
char 	snmp_data_m_get_data_type		(int i);
int 	snmp_data_m_get_nb_params		(void);
int 	snmp_data_m_find_param_id_by_name	(char* param_name);
int 	snmp_data_m_oid_get_param_index		(int param_id);
int		snmp_data_m_param_in_boot_trap		(int param_index);

void 	test_oid_get_param_index	(void);

#ifdef _PANORAMA_

#include "dcf.h"

typedef enum SNMP_AGG_FUNC_Tag{
	SNMP_AGG_UNDEF = -1,
	SNMP_AGG_MIN,
	SNMP_AGG_MAX,
	SNMP_AGG_AVG,
	SNMP_AGG_LAST
} SNMP_AGG_FUNC;

#define SNMP_AGG_PARAM_FUNC_MASK	(0xfU)
#define SNMP_AGG_PARAM_FUNC_OFFSET	(PAN_PARAM_GROUP_ID_OFFSET-4U)
#define SNMP_AGG_PARAM_MASK(func)	(((DCF_DS_ID_PROJ & DCF_PARAM_ID_MASK) << PAN_PARAM_GROUP_ID_OFFSET) | (func<<SNMP_AGG_PARAM_FUNC_OFFSET))
#define PARAM_2_FUNC(p) (SNMP_AGG_PARAM_FUNC_MASK&((p)>>SNMP_AGG_PARAM_FUNC_OFFSET))

/* patch for handling virtual parameters */
#define SNMP_VIRTAUL_PARAM_SEND_REASON	(1U|SNMP_AGG_PARAM_MASK(SNMP_AGG_LAST))
#define SNMP_VIRTAUL_PARAM_ERROR_DESC	(2U|SNMP_AGG_PARAM_MASK(SNMP_AGG_LAST))
#define SNMP_VIRTAUL_PARAM_ERROR_CODE	(3U|SNMP_AGG_PARAM_MASK(SNMP_AGG_LAST))

#endif

#endif /* _OID_H_ */
