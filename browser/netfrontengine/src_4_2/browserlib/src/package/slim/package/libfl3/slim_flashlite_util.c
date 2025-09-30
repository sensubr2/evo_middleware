/*
	slim_flashlite_util.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/slim.h>
#include <slim/libwww.h>
#include <slim/package/fl3/flapi.h>
#include <slim/package/fl3/slimfl.h>

#ifdef SLIM_CONFIG_USE_FLASHLITE
SLIM_API slim_bool
TBrowser_InitNSPluginIterator(TBrowser *self, TBrowserPane *in_pane, slim_int in_type, TNSPluginIterator *out_iterator)
{
	slim_split_ss	ss;
	slim_char		*mime;

	if (in_type == SLIM_MIME_UNKNOWN) {
		return slim_false;
	}

	mime = MIMEInfo_IDToCS(TBrowser_MIMEInfoClass(self), in_type);
	if (mime == slim_nil) {
		return slim_false;
	}
	
	out_iterator->fNSPlugin = &self->fNSPlugin;
	SLIM_SPLIT_SS_SET(ss, mime, slim_strlen(mime));
	out_iterator->fClassPix = TNSPlugin_FindClass(out_iterator->fNSPlugin, &ss, slim_nil, slim_nil, slim_nil);
	if (out_iterator->fClassPix == slim_pix_nil) {
		return slim_false;
	}
	out_iterator->fInstancePix = slim_pix_nil;
	out_iterator->fIsFirst = slim_true;
	out_iterator->fBrowserPane = in_pane;

	return slim_true;
}

SLIM_API slim_bool
TNSPluginIterator_Next(TNSPluginIterator *self)
{
	TNSPlugin_Instance	*instance;
	
	if (self->fIsFirst) {
		self->fInstancePix = TNSPlugin_FirstChild(self->fNSPlugin, self->fClassPix);
		if (self->fInstancePix == slim_pix_nil) {
			return slim_false;
		}
		self->fIsFirst = slim_false;
	} else {
		self->fInstancePix = TNSPlugin_NextItem(self->fNSPlugin, self->fInstancePix);
		if (self->fInstancePix == slim_pix_nil) {
			return slim_false;
		}
	}

	while (self->fInstancePix != slim_pix_nil) {
		instance = TNSPlugin_LocateItem(self->fNSPlugin, self->fInstancePix);
		if (self->fBrowserPane == instance->fBrowserPane) {
			TNSPlugin_UnlocateItem(self->fNSPlugin, self->fInstancePix);
			return slim_true;
		}
		TNSPlugin_UnlocateItem(self->fNSPlugin, self->fInstancePix);
		self->fInstancePix = TNSPlugin_NextItem(self->fNSPlugin, self->fInstancePix);
	}
	return slim_false;
}

SLIM_API NPP
TNSPluginIterator_NPP(TNSPluginIterator *self)

{
	TNSPlugin_Instance	*instance;
	NPP					npp;
	
	instance = TNSPlugin_LocateItem(self->fNSPlugin, self->fInstancePix);
	npp = instance->fNPInstance; 
	TNSPlugin_UnlocateItem(self->fNSPlugin, self->fInstancePix);
	return npp;
}
#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif/*SLIM_CONFIG_USE_FLASHLITE*/

