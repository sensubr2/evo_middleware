/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Network utilities
	Created		: 21/01/2010
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "util_net.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

static char adjust_hex_letter_digit(char c);

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * @brief Converts an integer to the most compact byte representation possible.
 * @param [in] value positive integer to be converted
 * @param [out] buf buffer where to put the byte representation of the number
 * @return number of bytes needed to represent the number
 * @note resulting byte representation is in BIG ENDIAN format!
 * Unit tested
 */
int net_conv_int_to_bytes_var_size(int value, char* buf){
	int		nb_bytes;
	char	byte;
	char 	revers_buf[sizeof(int)];
	char*	p 		= revers_buf;

	byte = value & 0xFF;
	do {
		*p = byte;
		value >>= 8;
		p++;
		byte = value & 0xFF;
	}
	while(value);

	nb_bytes = p - revers_buf;

	//reverse bytes (to obtain a BIG ENDIAN representation)
	p--;				//point to last byte in the reversed buffer
	while (p >= revers_buf){
		*buf = *p;
		buf++;
		p--;
	}

	return nb_bytes;
}

/**
 * @brief Converts an integer to a byte representation of a specified length.
 * @param [in] value positive integer to be converted
 * @param [out] buf buffer where to put the byte representation of the number
 * @param [in] length nb of bytes required to represent the number. If too small,
 * this parameter is ignored and the number is encoded on the most compact format.
 * @return number of bytes needed to represent the number
 * @note resulting byte representation is in BIG ENDIAN format!
 * Unit tested
 */
int net_conv_int_to_bytes_fix_size(int value, char* buf, int length){
	int		nb_bytes;
	char	byte;
	char 	revers_buf[sizeof(int)];
	char*	p 		= revers_buf;

	byte = value & 0xFF;
	do {
		*p = byte;
		value >>= 8;
		p++;
		byte = value & 0xFF;
		length--;
	}
	while(value || (length > 0));

	nb_bytes = p - revers_buf;

	//reverse bytes (to obtain a BIG ENDIAN representation)
	p--;				//point to last byte in the reversed buffer
	while (p >= revers_buf){
		*buf = *p;
		buf++;
		p--;
	}
	return nb_bytes;
}

/**
 * Converts a string representation of a byte stream to a byte stream representation
 * Example : the string "12" which is represented as 0x31 0x32" is converted to "0x12"
 * @param [in] str_buf string representation of buffer (nul terminated)
 * @param [out] bytes_buf byte stream representation of buffer
 * @param [in] bytes_buf_size max size of the buffer where the bytes will be stored
 * @param [out] nb_bytes number of bytes used to represent the number
 * @return O if no errors, -1 if bytes representation is too large for the buffer provided
 * Unit tested
 */
int net_conv_str_to_bytes(char* str_buf, char* bytes_buf, int bytes_buf_size, int* nb_bytes){
	char 	lo, hi;
	char* 	p = bytes_buf;
	int 	i = 0;

	if (strlen(str_buf)%2 != 0){
		//there is an odd number of digits so the MSB must be padded with 0
		hi = 0;
		lo = adjust_hex_letter_digit(*str_buf);
		*p = (hi << 4) + (lo & 0x0F);
		str_buf++;
		p++;
	}
	while (*str_buf){
		if (i%2 == 0){
			hi = adjust_hex_letter_digit(*str_buf);
		}
		else {
			lo = adjust_hex_letter_digit(*str_buf);
			*p = (hi << 4) + (lo & 0x0F);
			p++;
		}
		i++;
		str_buf++;
		if (p - bytes_buf + 1 > bytes_buf_size){
			*nb_bytes = bytes_buf_size;
			return -1;
		}
	}
	*nb_bytes = p - bytes_buf;	//hex_buf size
	return 0;
}

/**
 * Unit tested
 */
int net_conv_bytes_to_int(char* byte_rep, int nb_bytes){
	int 	i;
	int		val = 0;

	for (i=0; i<nb_bytes; i++){
		val = (val << 8) + ((unsigned char)*byte_rep);
		byte_rep++;
	}
	return val;
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

/**
 * Returns the value of a hexadecimal letter digit in the lower part of the byte
 * Algorithm : Uses the ASCII table - add 9 to the ASCII value of a hexadecimal
 * digit to obtain the value of the hex digit in the 4 least significant bits.
 * Caller must strip the highest part of the byte to obtain the actual value!
 * Example : hex digit 'a' == 0x61, 0x61 + 9 = 0x6a
 * @param c hex digit which is a letter
 * @return value of the hex digit
 */
static char adjust_hex_letter_digit(char c){
	char ascii_num_prefix = 0x30;		//ASCII codes for numeric digits start from 0x30

	if ( (c & ascii_num_prefix) != ascii_num_prefix){
		c += 9;
	}
	return c;
}

/******************************************************************************
 * Unit tests
 *****************************************************************************/

#ifdef _TEST_

/**
 * Unit test for net_conv_str_to_bytes function
 */
void test_net_conv_str_to_bytes(void){
	char	buf[8];
	int		nb_bytes;
	int		rc;

	//Typical cases
	rc = net_conv_str_to_bytes("1", buf, 8, &nb_bytes);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, (char)0x01);

	rc = net_conv_str_to_bytes("12", buf, 8, &nb_bytes);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, (char)0x12);

	rc = net_conv_str_to_bytes("123", buf, 8, &nb_bytes);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x23);

	rc = net_conv_str_to_bytes("1234", buf, 8, &nb_bytes);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x12);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x34);

	rc = net_conv_str_to_bytes("12345", buf, 8, &nb_bytes);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_EQUAL(nb_bytes, 3);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x23);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x45);

	//Exceptions
	rc = net_conv_str_to_bytes("12345", buf, 2, &nb_bytes);
	CU_ASSERT_EQUAL(rc, -1);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x23);
}

/**
 *
 */
void test_net_conv_int_to_bytes_var_size(void){
	char 	buf[sizeof(int)];
	int 	nb_bytes;

	nb_bytes = net_conv_int_to_bytes_var_size(0, buf);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, 		(char)0x0);

	nb_bytes = net_conv_int_to_bytes_var_size(0x80, buf);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, 		(char)0x80);
	CU_ASSERT_NOT_EQUAL(nb_bytes, -1);

	nb_bytes = net_conv_int_to_bytes_var_size(0xFF, buf);
	CU_ASSERT_EQUAL(nb_bytes, 1);
	CU_ASSERT_EQUAL(*buf, 		(char)0xFF);

	nb_bytes = net_conv_int_to_bytes_var_size(0x100, buf);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);

	nb_bytes = net_conv_int_to_bytes_var_size(0xFFFF, buf);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0xFF);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0xFF);

	nb_bytes = net_conv_int_to_bytes_var_size(0x10000, buf);
	CU_ASSERT_EQUAL(nb_bytes, 3);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);

	nb_bytes = net_conv_int_to_bytes_var_size(0x1000000, buf);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x00);
}

/**
 *
 */
void test_net_conv_int_to_bytes_fix_size(void){
	char 	buf[sizeof(int)];
	int 	nb_bytes;

	nb_bytes = net_conv_int_to_bytes_fix_size(0, buf, 4);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x00);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x00);

	nb_bytes = net_conv_int_to_bytes_fix_size(0x80, buf, 4);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x00);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x80);

	nb_bytes = net_conv_int_to_bytes_fix_size(0xFF, buf, 2);
	CU_ASSERT_EQUAL(nb_bytes, 2);
	CU_ASSERT_EQUAL(*buf, 		(char)0x00);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0xFF);

	nb_bytes = net_conv_int_to_bytes_fix_size(0x100, buf, 4);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x00);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x01);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x00);

	nb_bytes = net_conv_int_to_bytes_fix_size(0xFFFF, buf, 3);
	CU_ASSERT_EQUAL(nb_bytes, 3);
	CU_ASSERT_EQUAL(*buf, 		(char)0x00);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0xFF);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0xFF);

	nb_bytes = net_conv_int_to_bytes_fix_size(0x10000, buf, 4);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x00);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x01);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x00);

	nb_bytes = net_conv_int_to_bytes_fix_size(0x1000000, buf, 4);
	CU_ASSERT_EQUAL(nb_bytes, 4);
	CU_ASSERT_EQUAL(*buf, 		(char)0x01);
	CU_ASSERT_EQUAL(*(buf+1), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+2), 	(char)0x00);
	CU_ASSERT_EQUAL(*(buf+3), 	(char)0x00);
}

/**
 *
 */
void test_net_conv_bytes_to_int(void){
	int		nb;
	char	buf[16];

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x00;
	*(buf+2) 	= (char)0x00;
	*(buf+3) 	= (char)0x00;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0);

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x00;
	*(buf+2) 	= (char)0x00;
	*(buf+3) 	= (char)0x01;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 1);

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x00;
	*(buf+2) 	= (char)0x00;
	*(buf+3) 	= (char)0x10;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0x10);

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x00;
	*(buf+2) 	= (char)0x00;
	*(buf+3) 	= (char)0x80;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0x0080);

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x00;
	*(buf+2) 	= (char)0x01;
	*(buf+3) 	= (char)0x02;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0x0102);

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x00;
	*(buf+2) 	= (char)0x10;
	*(buf+3) 	= (char)0x00;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0x1000);

	*buf 		= (char)0x00;
	*(buf+1) 	= (char)0x80;
	*(buf+2) 	= (char)0x80;
	*(buf+3) 	= (char)0x80;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0x00808080);

	*buf 		= (char)0x01;
	*(buf+1) 	= (char)0x80;
	*(buf+2) 	= (char)0x80;
	*(buf+3) 	= (char)0x80;
	nb = net_conv_bytes_to_int(buf, 4);
	CU_ASSERT_EQUAL(nb, 0x01808080);
}



#endif // _TEST_
