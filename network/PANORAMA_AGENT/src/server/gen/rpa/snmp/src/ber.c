/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: BER encoding
	Created		: 20/01/2010
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include "util_dump.h"
#include "util_net.h"
#include "util_trace.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

static int 	ber_encode_oid_item	(int number, char* ber_int);

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * Encode OID from string to BER format
 * @param [IN] oid_str OID in string format
 * @param [OUT] oid_ber OID in BER format (NOT nul terminated!)
 * @param [IN] ber_buf_size size of BER buffer
 * @param [OUT] ber_bytes nb of bytes used for the BER representation
 * @return O if no errors, -1 if BER representation is too large for the buffer provided
 */
int ber_encode_oid(char* oid_str, char* oid_ber, int ber_buf_size, int*	ber_bytes){
	char* 	token = ".";
	char	*part;
	int 	num;
	char*	p_ber = oid_ber;
	char	tmp[2];
	int 	bytes_to_add;
	char	tmp_buf[strlen(oid_str) + 3];
	//reserve space for ".0" and for '\0'

	//strtok workaround
	strcpy(tmp_buf, oid_str);
	//add trailing .0
	strcat(tmp_buf, ".0");
	//initial .1.3 is always encoded as 0x2b
	*p_ber = 0x2b; p_ber++;

	part = strtok(&tmp_buf[4], token);
	while(part != NULL) {
		num = atoi(part);
		bytes_to_add = ber_encode_oid_item(num, tmp);
		memcpy(p_ber, tmp, bytes_to_add);
		p_ber += bytes_to_add;
		//check if we've overrun the buffer
		if (p_ber - oid_ber > ber_buf_size){
			*ber_bytes = ber_buf_size;
			TRACE(TRACE_ERROR, __FILE__, __LINE__, "OID %s too large (will be truncated)", oid_str);
			return -1;
		}
		part = strtok(NULL, token);
	}
	*ber_bytes = p_ber - oid_ber;
	return 0;
}

/**
 * @ brief Encodes an INTEGER according to BER specifications.
 * The algorithm specifies that if the most significant bit of the
 * number is set (the number is bigger than 0x7F), a supplementary byte must
 * be used indicating the number of bytes used to encode the number. The most significant
 * bit of this supplementary byte must be set.
 * Example : 0x80 is to be encoded as 0x81 0x80 and 0x100 is to be encoded as 0x82 0x01 0x00.
 * @param [in] value integer to be encoded
 * @param [out] ber_int buffer to store the byte representation
 * @return the number of bytes used to encode the value
 */
int ber_encode_int(int value, char* ber_int){
	char	buf[sizeof(int)];
	int		nb_bytes;
	int		i;

	if (value & 0xFFFFFF80){
		//we must use an extra-byte to indicate the size of the int
		nb_bytes = net_conv_int_to_bytes_var_size(value, buf);
		//set first byte
		*ber_int = (0x80 + nb_bytes);
		for (i=0; i<nb_bytes; i++){
			ber_int[i+1] = buf[i];
		}
		return (nb_bytes + 1);
	}
	else{
		//value is smaller than 0x7F, using one byte
		*ber_int = value;
		return 1;
	}
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

/**
 * @brief Encodes an OID item in BER format.
 * The algorithm is similar to signed chars : least significant 7 bits of a byte
 * represent value, the MSb indicates if this is the last (least significant) byte when 0
 * @param [in] num number to be encoded
 * @param [ou] ber_num number encoded in BER format
 * @return number of bytes needed to encode this particle
 * Unit tested
 */
static int ber_encode_oid_item(int number, char* ber_oid_item){
	char 			bytes[sizeof(int)];
	char*			p = ber_oid_item;
	int				i = 0;
	int				nb_bytes;

	if (number == 0){
		*ber_oid_item = 0;
		return 1;
	}
	//extract bytes
	while(number){
		bytes[i] = number & 0x7F;
		if (i>0){
			//set first bit on all bytes but last
			bytes[i] |= 0x80;
		}
		number >>= 7;
		i++;
	}
	nb_bytes = i;

	for(i=nb_bytes-1; i>=0; i--, p++){
		*p = bytes[i];
	}

	return nb_bytes;
}

#ifdef _TEST_

/**
 *
 */
void test_ber_encode_oid(void){
	int 	nb_bytes;
	char	oid_ber[32];
	int 	rc;

	//Typical cases
	rc = ber_encode_oid(".1.3.6.1.4.1", oid_ber, 16, &nb_bytes);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(*oid_ber, 		(char)0x2b);
	CU_ASSERT_EQUAL(*(oid_ber+1), 	(char)0x06);
	CU_ASSERT_EQUAL(*(oid_ber+2), 	(char)0x01);
	CU_ASSERT_EQUAL(*(oid_ber+3), 	(char)0x04);
	CU_ASSERT_EQUAL(nb_bytes, 6);		//count trailing .0

	rc = ber_encode_oid(".1.3.6.1.4.7.133.7", oid_ber, 16, &nb_bytes);	//133 = 0x85
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(*(oid_ber+4), 	(char)0x07);
	CU_ASSERT_EQUAL(*(oid_ber+5), 	(char)0x81);
	CU_ASSERT_EQUAL(*(oid_ber+6), 	(char)0x05);
	CU_ASSERT_EQUAL(*(oid_ber+7), 	(char)0x07);
	CU_ASSERT_EQUAL(nb_bytes, 9);		//count trailing .0

	rc = ber_encode_oid(".1.3.6.1.4.9.4240.9", oid_ber, 16, &nb_bytes);	//4240 = 0x1090
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(*(oid_ber+4), 	(char)0x09);
	CU_ASSERT_EQUAL(*(oid_ber+5), 	(char)0xa1);
	CU_ASSERT_EQUAL(*(oid_ber+6), 	(char)0x10);
	CU_ASSERT_EQUAL(*(oid_ber+7), 	(char)0x09);
	CU_ASSERT_EQUAL(nb_bytes, 9);		//count trailing .0

	//Exceptions
	rc = ber_encode_oid(".1.3.6.1.4.9.4240.9", oid_ber, 6, &nb_bytes);
	CU_ASSERT_EQUAL(rc, -1);
	CU_ASSERT_EQUAL(nb_bytes, 6);
}

/**
 *
 */
void test_ber_encode_oid_item(void){
	char 	ber[8];
	int		nb_bytes;

	nb_bytes = ber_encode_oid_item(0x00, ber);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*ber, (char)0x00);

	nb_bytes = ber_encode_oid_item(0x01, ber);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*ber, (char)0x01);

	nb_bytes = ber_encode_oid_item(0x7F, ber);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*ber, (char)0x7F);

	nb_bytes = ber_encode_oid_item(0x88, ber);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*ber, 		(char)0x81);
	CU_ASSERT_EQUAL(*(ber+1), 	(char)0x08);

	nb_bytes = ber_encode_oid_item(4240, ber);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*ber, 		(char)0xa1);
	CU_ASSERT_EQUAL(*(ber+1), 	(char)0x10);

	nb_bytes = ber_encode_oid_item(16383, ber);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*ber, 		(char)0xFF);
	CU_ASSERT_EQUAL(*(ber+1), 	(char)0x7F);

	nb_bytes = ber_encode_oid_item(16384, ber);
	CU_ASSERT_EQUAL(nb_bytes, 3);
	CU_ASSERT_EQUAL(*ber, 		(char)0x81);
	CU_ASSERT_EQUAL(*(ber+1), 	(char)0x80);
	CU_ASSERT_EQUAL(*(ber+2), 	(char)0x00);
}

/**
 *
 */
void test_ber_encode_int(void){
	char 	buf[sizeof(int) + 1];
	int		nb_bytes;

	nb_bytes = ber_encode_int(0, buf);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, (char)0x0);

	nb_bytes = ber_encode_int(1, buf);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, (char)1);

	nb_bytes = ber_encode_int(0x7F, buf);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, (char)0x7F);

	nb_bytes = ber_encode_int(0x80, buf);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x81);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x80);

	nb_bytes = ber_encode_int(0xFF, buf);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x81);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0xFF);

	nb_bytes = ber_encode_int(0x100, buf);
	CU_ASSERT_EQUAL(nb_bytes, 3);
	CU_ASSERT_EQUAL(*buf, 		(char)0x82);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x01);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);

	nb_bytes = ber_encode_int(0xFFFF, buf);
	CU_ASSERT_EQUAL(nb_bytes, 3);
	CU_ASSERT_EQUAL(*buf, 		(char)0x82);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0xFF);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0xFF);

	nb_bytes = ber_encode_int(0x10000, buf);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x83);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x01);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x00);
}

#endif // _TEST_
