/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Network utilities
	Created		: 21/01/2010
******************************************************************************/

#ifndef _UTIL_NET_H_
#define _UTIL_NET_H_

int 	net_conv_str_to_bytes				(char* str_buf, char* bytes_buf,
													int bytes_buf_size, int* nb_bytes);
int 	net_conv_int_to_bytes_var_size		(int value, char* buf);
int 	net_conv_bytes_to_int				(char* byte_rep, int nb_bytes);
int 	net_conv_int_to_bytes_fix_size		(int value, char* buf, int length);

void 	test_net_conv_str_to_bytes			(void);
void 	test_net_conv_int_to_bytes_var_size	(void);
void 	test_net_conv_int_to_bytes_fix_size	(void);
void 	test_net_conv_bytes_to_int			(void);

#endif /* _UTIL_NET_H_ */
