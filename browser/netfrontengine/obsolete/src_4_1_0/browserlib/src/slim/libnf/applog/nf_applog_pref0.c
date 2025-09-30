/*
	nf_applog_pref0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/nf/applog/pref0.h>

void
TAppLogManagerPref_Set(TAppLogManagerPref *self, TAppLogManagerPrefSet *in_set)
{
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fChunkPost);
	SLIM_PREF_TEST_AND_SET_SCALAR(self,in_set,fQueueQuota);
}

void
TAppLogManagerPref_Initialize(TAppLogManagerPref *self)
{
	slim_memset(self, 0, sizeof(TAppLogManagerPref));
}

void
TAppLogManagerPref_Finalize(TAppLogManagerPref *self)
{
}

void
TAppLogManagerPrefSet_SetDefaultValue(TAppLogManagerPrefSet *self)
{
	TAppLogManagerPrefSet_Set(self, fChunkPost, slim_true);
	TAppLogManagerPrefSet_Set(self, fQueueQuota, -1);
}

SLIM_API void
TAppLogManagerPrefSet_Initialize(TAppLogManagerPrefSet *self, slim_bool in_default)
{
	TAppLogManagerPref_Initialize(&self->fPref);
	slim_memset(&self->fFlag, in_default ? 1 : 0, sizeof(TAppLogManagerPrefFlag));
}

SLIM_API void
TAppLogManagerPrefSet_Finalize(TAppLogManagerPrefSet *self)
{
	TAppLogManagerPref_Finalize(&self->fPref);
}


#endif /* SLIM_CONFIG_USE_APPLOG */
