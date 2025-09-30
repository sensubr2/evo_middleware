/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP main
	Created		: 22/01/2010
******************************************************************************/

#ifndef _SNMP_MAIN_H_
#define _SNMP_MAIN_H_

#define SNMP_PACKET_MAX_SIZE				4096
#define SNMP_TLV_VALUE_MAX_SIZE 			16		/* size of "value" fields of a TLV sequence,
													which can contain parameter values or OIDs  */
#define SNMP_TRAP_PORT						162
#define	SNMP_SECURE_TRAP_PORT				16216
#define	SNMP_SECURE_TRAP_PORT_STR			"16216"

#endif /* _SNMP_MAIN_H_ */
