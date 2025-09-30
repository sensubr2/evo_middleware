/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP generic utilities
	Created		: 20/01/2010
******************************************************************************/

#ifndef _UTILS_H_
#define _UTILS_H_

#ifndef TRUE
	#define FALSE 	0
	#define TRUE 	(!FALSE)
#endif

#ifndef NULL
	#define NULL 	0
#endif

typedef struct int_tag_str_val {
	int		tag;
	char*	value;
} int_tag_str_val_t;

typedef struct tag_str_value {
	char*	tag;
	char* 	value;
}tag_str_val_t;

typedef struct tag_het_value {
	char*	tag;
	char	data_type;
	void*	value;
}tag_het_value_t;


enum {
	DATA_TYPE_INT,
	DATA_TYPE_STRING
};

/**
 * This macro can be used to replace long series of if ... else statements
 * used to verify function return codes.
 * @param FUNC a function call (with parentheses and arguments).
 * 			Example : f(x,y).
 * @param OK expected function return code. If the function returns
 * 			this code, execution continues.
 * @param RET_ERR code returned by the function CALLING this macro
 */
#define TRY_EXPECT(FUNC, OK, RET_ERR) 	if (FUNC != OK) return RET_ERR;
/**
 * This macro can be used to replace long series of if ... else statements
 * used to verify function return codes.
 * @param FUNC a function call (with parentheses and arguments).
 * 			Example : f(x,y).
 * @param NOT_OK unexpected function return code. If the function returns
 * 			this code, execution will abort.
 * @param RET_ERR code returned by the function CALLING this macro
 */
#define TRY_NOT_EXPECT(FUNC, NOT_OK, RET_ERR) 	if (FUNC == NOT_OK) return RET_ERR;

//Used for debugging
#define SHOW_LINE 	printf("%s:%d\n", __FILE__, __LINE__);

#endif /* _UTILS_H_ */
