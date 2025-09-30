/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Generic string functionality
	Created		: 18/02/2010
******************************************************************************/

#ifndef _UTIL_STR_H_
#define _UTIL_STR_H_

int 	str_extract_word_from_string		(char* word_start_search, int word_max_size, char* word, char** word_end);
int 	str_nul_term_strncpy				(char* dest, char* src, int strlen);
int 	str_set_typed_value					(char* value_as_str, void* dst, int data_type);
void 	str_itoa 							(int input, char* buffer, int radix);

void 	test_str_extract_word_from_string	(void);
void 	test_str_set_typed_value 			(void);
void 	test_str_itoa						(void);

#endif /* _UTIL_STR_H_ */
