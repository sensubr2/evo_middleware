/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP packet structure
	Created		: 20/01/2010
******************************************************************************/

#ifndef _SNMP_PACK_STRUCT_H_
#define _SNMP_PACK_STRUCT_H_

enum {
	TRAP_USER,		//0
	TRAP_THRESHOLD,	//1
	TRAP_PERIODIC,	//2
	TRAP_BOOT		//3
};

int 	snmp_struct_init						();
int 	snmp_struct_get_first_param_index		();
int 	snmp_struct_get_next_param_index		(int id);
void 	snmp_struct_send_trap					(int trap_type_index);
void 	snmp_struct_set_oid_value				(int tlv_oid_id, 	char data_type, char* src_buf);
void 	snmp_struct_deactivate_varbind			(int oid_id);
int		init_dest_host							(void);

void 	test_init_dest_dns						();
void 	test_init_dest_ip						();

#endif /* _SNMP_PACK_STRUCT_H_ */
