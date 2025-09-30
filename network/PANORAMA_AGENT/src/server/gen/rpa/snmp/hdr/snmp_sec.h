/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP security utilities
	Created		: 25/02/2010
******************************************************************************/

#ifndef _SNMP_SEC_H_
#define _SNMP_SEC_H_

char* 	sec_secure_packet		(char* input, int input_size, char* output, int* output_size);
int 	sec_decrypt_packet		(char* input, int input_size, char* output, int* output_size);

void 	test_get_session_key	(void);
void 	test_encrypt_aes		(void);
void 	test_pub_encrypt_rsa	(void);
void 	test_sec_secure_packet	(void);

#endif /* _SNMP_SEC_H_ */
