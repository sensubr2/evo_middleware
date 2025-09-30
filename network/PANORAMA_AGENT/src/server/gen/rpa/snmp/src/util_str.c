/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP agent config file (Apache-style format)
	Created		: 15/02/2010
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "util_str.h"
#include "utils.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

/**
 * Copies a string to another ensuring that a nul termination is added.
 * @param [out] dest destination buffer
 * @param [in] src source buffer
 * @param [in] string_length actual number of character to be copied
 * 			(EXCLUDING the nul termination)
 * @return 0 if successful, -1 otherwise
 */
int str_nul_term_strncpy(char* dest, char* src, int string_length){
	strncpy(dest, src, string_length);
	*(dest + string_length) = 0;
	return 0;
}

/**
 * Extracts a word from a string.
 * @param [in] word_start_search pointer to string from where the word must be extracted
 * @param [in] word_max_size maximum size acceptable for the word. If real the size of the word exceeds
 * 				this value, the word will be truncated.
 * @param [out] word buffer where the word will be copied to. The caller is responsible for
 * 				memory allocation.
 * @param [out] word_end indicates the end of the word. If NULL, the end of the string was reached.
 * @return 0 if a valid word was found, -1 otherwise
 */
int str_extract_word_from_string(char* word_start_search, int word_max_size, char* word, char** word_end){
	char* 	w_end = NULL;
	int		word_len;
	int		rc;

	//skip whitespace
	while (isspace(*word_start_search)){
		word_start_search++;
	}
	//check if end of file was not reached
	if(!*word_start_search){
		*word_end = NULL;
		return -1;
	}

	w_end = word_start_search;
	//search the end of the word
	while (*w_end && !isspace(*w_end)) {
		w_end++;
	}
	word_len = w_end - word_start_search;
	word_len = (word_len > word_max_size) ? word_max_size : word_len;
	rc = str_nul_term_strncpy(word, word_start_search, word_len);

	//skip trailing spaces
	while(isspace(*w_end)){
		w_end++;
	}
	//if end of string, set word_end to NULL
	if (!*w_end){
		*word_end = NULL;
	}
	else {
		*word_end = w_end;
	}
	return rc;
}



/**
 * Sets a var to a value provided by in a string using a type-specific
 * (polymorphic) mechanism.
 * @param [in] value_as_str var value
 * @param [out] dst var to be set
 * @param [in] data_type var's data type
 * @return 0 if successful, -1 otherwise
 * Unit tested
 */
int str_set_typed_value(char* value_as_str, void* dst, int data_type){
	switch (data_type){
		case DATA_TYPE_STRING 	: strcpy((char*)dst, value_as_str); 	break;
		case DATA_TYPE_INT		: *((int*)dst) = atoi(value_as_str); 	break;
		default :
			printf("Unsupported data type \n");
			return -1;
	}
	return 0;
}

/**
 * @brief Simplistic implementation of itoa
 * @note for now handles only positive 10-based numbers
 */
void str_itoa (int input, char* buffer, int radix){
	char	rev_digits[sizeof(int)];
	char* 	p;
	int 	nb_digits = 0;
	int 	i;

	if (!input){
		strcpy(buffer, "0");
		return;
	}

	p = rev_digits;
	while(input){
		*p =  (input%10) | 0x30;
		input /= 10;
		p++;
		nb_digits++;
	}

	for(i=nb_digits-1; i>=0; i--){
		*buffer = rev_digits[i];
		buffer++;
	}
	//add nul termination
	*buffer = 0;
}

#ifdef _TEST_

/**
 *
 */
void test_str_extract_word_from_string(void){
	char	line[64];
	char	word[16];
	char*	word_end = NULL;
	int 	rc;

	//Normal cases
	strcpy(line, "test");
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(word, "test");
	CU_ASSERT_PTR_EQUAL(word_end, NULL);

	strcpy(line, "test string");
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(word, "test");
	CU_ASSERT_PTR_EQUAL(word_end, line+5);

	strcpy(line, "   test");
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(word, "test");
	CU_ASSERT_PTR_EQUAL(word_end, NULL);

	//Exceptions
	//Empty string
	strcpy(line, "   ");
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, -1);
	CU_ASSERT_PTR_EQUAL(word_end, NULL);

	//Word too big, check if truncated
	strcpy(line, "testtesttesttest");	//4 times
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(word, "testtestte");
	CU_ASSERT_PTR_EQUAL(word_end, NULL);

	//Word too big, check if truncated and valid word end
	strcpy(line, "testtesttesttest testtesttesttest");	//4 times test
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, 0);
	CU_ASSERT_STRING_EQUAL(word, "testtestte");
	CU_ASSERT_PTR_EQUAL(word_end, line+17);

	//Check if \n is considered as a word
	strcpy(line, "\n");
	rc = str_extract_word_from_string(line, 10, word, &word_end);
	CU_ASSERT_EQUAL(rc, -1);
	CU_ASSERT_PTR_EQUAL(word_end, NULL);
}

/**
 *
 */
void test_str_set_typed_value (void){
	char 	string_param[32];
	int		int_param;
	int		rc;

	//Typical cases
	rc = str_set_typed_value("test", (void*)string_param, DATA_TYPE_STRING);
	CU_ASSERT_STRING_EQUAL(string_param, "test");
	CU_ASSERT_EQUAL(rc, 0);

	rc = str_set_typed_value("100", (void*)&int_param, DATA_TYPE_INT);
	CU_ASSERT_EQUAL(int_param, 100);
	CU_ASSERT_EQUAL(rc, 0);

	//Exceptional cases
	rc = str_set_typed_value("100", (void*)&int_param, -1);
	CU_ASSERT_EQUAL(rc, -1);

}

/**
 *
 */
void test_str_itoa(void){
	char buf [8];

	str_itoa(0, buf, 10);
	CU_ASSERT_NSTRING_EQUAL(buf, "0\0", 2);

	str_itoa(1, buf, 10);
	CU_ASSERT_NSTRING_EQUAL(buf, "1\0", 2);

	str_itoa(8, buf, 10);
	CU_ASSERT_NSTRING_EQUAL(buf, "8\0", 2);

	str_itoa(10, buf, 10);
	CU_ASSERT_NSTRING_EQUAL(buf, "10\0", 3);

	str_itoa(16, buf, 10);
	CU_ASSERT_NSTRING_EQUAL(buf, "16\0", 3);

	str_itoa(100, buf, 10);
	CU_ASSERT_NSTRING_EQUAL(buf, "100\0", 4);
}

#endif // _TEST_
