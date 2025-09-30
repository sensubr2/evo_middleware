/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: OS abstraction layer
	Created		: 03/03/2010
******************************************************************************/

#ifndef _SNMP_OS_ABS_H_
#define _SNMP_OS_ABS_H_

void* 	abs_malloc	(size_t size);
void	abs_free	(void* ptr);

#endif /* _SNMP_OS_ABS_H_ */
