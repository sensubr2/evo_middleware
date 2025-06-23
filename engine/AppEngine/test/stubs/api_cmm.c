/*
 * =====================================================================================
 *
 *       Filename:  api_cmm.c
 *
 *    Description:  stub api cmm
 *
 *        Version:  1.0
 *        Created:  08/07/2013 01:20:11 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (), 
 *   Organization:  
 *
 * =====================================================================================
 */

#include <stdio.h>
#include <stdlib.h>

void *APIMalloc(size_t size)
{
	return malloc(size);
}

void APIFree(void *p)
{
	free(p);
}

