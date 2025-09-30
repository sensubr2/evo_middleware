/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: BER encoding
	Created		: 20/01/2010
******************************************************************************/

#ifndef _BER_H_
#define _BER_H_

//BER
#define BER_INTEGER					0x02
#define	BER_OCTET_STR				0x04
#define BER_NULL					0x05
#define	BER_OBJ_ID					0x06
#define BER_SEQ						0x30

//SNMP
#define SNMP_PDU_TRAP				0xa7

int 	ber_encode_oid_item		(int unsig_int, char* ber_int);
int 	ber_encode_oid			(char* oid_str, char* oid_ber, int ber_buf_size, int* ber_bytes);
int 	ber_encode_int			(int value, char* ber_int);

void 	test_ber_encode_oid_item(void);
void 	test_ber_encode_oid		(void);
void 	test_ber_encode_int		(void);

#endif /* _BER_H_ */
