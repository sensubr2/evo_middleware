
#if 0

#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "eresolv.h"

typedef struct HOST_RESOLUTION_DATA_Tag{
	char *name;
	egethostby_callback_t cb;
	void *context;
} HOST_RESOLUTION_DATA;


static void async_resolv(void *p);

static void async_resolv(void *p){
	struct hostent *host;
	HOST_RESOLUTION_DATA data;

	PANOS_DECLARE_FUNCTION("async_resolv");

	memcpy(&data, p, sizeof(data));
	/* This implementation calls gethostbyname directly, thus blocking PAN's thread until
	response. This may prove erroneous and may be changed into more sophisticated resolution.
	In the meanwhile to detect long waiting periods the call is monitored by debug prints. */
	PANOS_LOG_INFO("gethostbyname called to resolve:%s", data.name);
	host = gethostbyname(data.name);
	PANOS_LOG_INFO("gethostbyname returned");
	data.cb(data.context, host, 0);

	PANOS_VFree(data.name);
}

void eresolv_cancel(eresolv_pending_async_call_t *pending){}

eresolv_pending_async_call_t *eresolv_gethostbyname(char *name, egethostby_callback_t cb, void *context){
	HOST_RESOLUTION_DATA data;
	data.cb = cb;
	data.context = context;
	data.name = PANOS_StrDup(name);
	PAN_MT_CallByVal(async_resolv, &data, sizeof(data));
	return NULL;
}
#endif



