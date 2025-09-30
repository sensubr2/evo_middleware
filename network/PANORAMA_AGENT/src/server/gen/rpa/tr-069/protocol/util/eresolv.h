/* LICENSE_CODE JUNGO */

/* pkg/util/eresolv.h: */

#ifndef _ERESOLV_H_
#define _ERESOLV_H_

#include <rg_def.h>
#include <netdb.h>

#define ERESOLV_CANCELLED -2

typedef enum {
	/* Detects DNS spoof attempts, and returns NULL (HOST_NOT_FOUND) in those
	 * cases.
	 */
	ERESOLV_FLAG_SPOOF = 1,

	/* Logs detected DNS spoof attempts. */
	ERESOLV_FLAG_SPOOFALERT = 2,

	/* In case of multiple addresses in answer, reorders them so that the 1st
	 * one will most probably be on a network we are on.
	 */
	ERESOLV_FLAG_REORDER = 4,
} eresolv_flags_t;

/* The callback receives the following parameters:
 * - context: the context passed to eresolv_gethostby...() function;
 * - ret: return value, dynamically allocated by the resolver, and freed
 *   by it immediately after the callback returns; this means callback
 *   implementation may assume nothing about the validity of this pointer
 *   after the callback returns;
 * - herrno: resolver error code, as h_errno is described in gethostbyname(3)
 *   and gethostbyaddr(3) manpages;
 *   it is suggested to be called herrno and not h_errno because the latter
 *   one collides with various other definitions;
 */
typedef void (*egethostby_callback_t)(void *context, struct hostent *ret,
	int herrno);

struct eresolv_pending_async_call_t;
typedef struct eresolv_pending_async_call_t eresolv_pending_async_call_t;

/* substitutes gethostbyname() */
eresolv_pending_async_call_t *eresolv_gethostbyname(char *name,
	egethostby_callback_t cb, void *context);

/* substitutes gethostbyaddr() */
eresolv_pending_async_call_t *eresolv_gethostbyaddr(char *addr, int len,
	int type, egethostby_callback_t cb, void *context);

/* cancels one pending request */
void eresolv_cancel(eresolv_pending_async_call_t *pending);

/* Resolver is not really a task, and there cannot be multiple instances of it.
 * its initialization merely substitutes global/static initialization.
 * therefore its init/uninit functions do not work with any eresolv_t.
 */

/* Initializes resolver data.
 * No eresolv calls are allowed before this functions is called.
 * name_server_ip is the 32 bit IP address of the name server we work with.
 * search is the domain name search string (e.g. "home.krftech.com"). It is
 * copied by this function, and can be freed/reused by the caller right after
 * it returns.
 */
void eresolv_init(struct in_addr name_server_ip, char *search,
	eresolv_flags_t flags);

/* Reconfigures resolver data.
 * Parameters are the same as in eresolv_init().
 * Pending requests are not cancelled, and are affected by the reconfiguration
 * from this point on.
 */
void eresolv_reconf(struct in_addr name_server_ip, char *search, 
	eresolv_flags_t flags);

/* Uninitializes resolver. Cancels resolv_init and all pending requests.
 * No eresolv calls are allowed after this function is called.
 */
void eresolv_uninit(void);

#endif
