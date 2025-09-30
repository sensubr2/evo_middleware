/*
 * lighttpd_assert.h
 *
 *  Created on: 4 nov. 2011
 *      Author: melghazz
 */


#ifndef LIGHTTPD_ASSERT_H_
#define LIGHTTPD_ASSERT_H_

void lighttpd_assert (int exp);

#if defined (RELEASE)
#define lighttpd_assert(exp)
#else
#if defined (HTTPSERVER_TEST)
#define lighttpd_assert(exp)   \
do { \
	if(!exp) { \
		LIGHTTPD_DEBUG_ERROR(("assert failed in file: %s at line %d", __FILE__, __LINE__));\
		} \
   } while (0)
#else
typedef struct _JustForCore
{
	int NeverUsed;
} JustForCore;
#define lighttpd_assert(exp)   do { if(!(exp)){JustForCore *tmp=0; tmp->NeverUsed=10;} } while (0)
#endif /* HTTPSERVER_TEST */
#endif /* RELEASE */

#endif /* LIGHTTPD_ASSERT_H_ */
