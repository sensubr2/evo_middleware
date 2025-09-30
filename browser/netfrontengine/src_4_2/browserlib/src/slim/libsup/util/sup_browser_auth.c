/*
	sup_browser_auth.c
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/brauth.h>

void
TBrowser_Sup_SetMaxAuthCacheEntries(TBrowser *self, slim_int in_max)
{
	SLIM_ASSERT(in_max >= 0);
	(&(&(&self->fHTTPChannelClass)->fStreamClass)->fAuthCache)->fMaxEntries = in_max;
}
