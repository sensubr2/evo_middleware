/*
	npp_jad_plugin.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/libbrow/brwlib.h>

#ifdef BROWSERLIB_CONFIG_USE_JAD

static NPError
jadNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], char* argv[], NPSavedData* saved)
{
	SLIM_ASSERT(slim_false);
	return NPERR_GENERIC_ERROR;
}

static NPError
jadNPP_Destroy(NPP instance, NPSavedData** save)
{
	SLIM_ASSERT(slim_false);
	return NPERR_NO_ERROR;
}

static NPError
jadNPP_SetWindow(NPP instance, NPWindow *window)
{
	SLIM_ASSERT(slim_false);
	return NPERR_NO_ERROR;
}

static NPError
jadNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	SLIM_ASSERT(slim_false);

	return NPERR_NO_ERROR;
}

static NPError
jadNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	SLIM_ASSERT(slim_false);
	return NPERR_NO_ERROR;
}

static int32
jadNPP_WriteReady(NPP instance, NPStream* stream)
{
	SLIM_ASSERT(slim_false);
	return -1;
}

static int32
jadNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	SLIM_ASSERT(slim_false);
	return -1;
}

static void
jadNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	SLIM_ASSERT(slim_false);
}

static int16
jadNPP_HandleEvent(NPP instance, void* event)
{
	SLIM_ASSERT(slim_false);
	return slim_true;
}


static NPError
jadNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	SLIM_ASSERT(slim_false);
	return NPERR_NO_ERROR;
}

static slim_bool
TNSPlugin_InitializeJadClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	return slim_true;
}

static void
TNSPlugin_FinalizeJadClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
}

slim_bool
TNSPlugin_RegisterJadClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeJadClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeJadClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = jadNPP_New;
	plugin_class.fNPPFuncs.destroy = jadNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = jadNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = jadNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = jadNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = jadNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = jadNPP_WriteReady;
	plugin_class.fNPPFuncs.write = jadNPP_Write;
	plugin_class.fNPPFuncs.event = jadNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = jadNPP_GetValue;
	plugin_class.fName = String_NewCS(JAD_PLUGIN_NAME);
	plugin_class.fDescription = String_NewCS(JAD_PLUGIN_DESC);
	/* TBD: should change suffix and openName */
	plugin_class.fClassID = String_NewCS(JAD_PLUGIN_CLASSID);
	plugin_class.fMIMEType = String_NewCS(JAD_PLUGIN_MIMETYPE);
	plugin_class.fSuffixes = String_NewCS(JAD_PLUGIN_SUFFIX);
	plugin_class.fFileOpenName = String_NewCS(JAD_PLUGIN_FILEOPENNAME);
	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fClassID &&
		plugin_class.fMIMEType && plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	return slim_false;
}

#endif /* BROWSERLIB_CONFIG_USE_JAD */
