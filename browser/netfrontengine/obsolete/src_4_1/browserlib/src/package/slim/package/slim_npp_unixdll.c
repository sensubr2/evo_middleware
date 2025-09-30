/*
	slim_npp_unixdll.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* This file is only for UN*X */

#include <dlfcn.h>
#include <slim/libwww.h>
#include <slim/www/npglue.h>

typedef NPError (*slim_np_init_proc)(const NPNetscapeFuncs* npn_funcs, NPPluginFuncs* npp_funcs);
typedef NPError (*slim_np_shut_proc)(void);

static slim_bool
TNSPlugin_InitializeDLLClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	void *dll;
	slim_np_init_proc init_proc;

	dll = dlopen(TFixedString_Lock(in_class->fDLLName), RTLD_LAZY);
	TFixedString_Unlock(in_class->fDLLName);
	if (!dll)
		goto file_err;
	in_class->fDLL = dll;

	init_proc = dlsym(dll, "NP_Initialize");
	in_class->fNPShutProc = (slim_opaque)dlsym(dll, "NP_Shutdown");

	if (!init_proc || !in_class->fNPShutProc)
		goto init_err;

	if (init_proc(&gSlim_NPNFuncs, &in_class->fNPPFuncs) != NPERR_NO_ERROR)
		goto init_err;

	return slim_true;

init_err:
	dlclose(dll);
file_err:
	return slim_false;
}

static void
TNSPlugin_FinalizeDLLClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	slim_np_shut_proc shut_proc;
	NPError err;

	shut_proc = (slim_np_shut_proc)in_class->fNPShutProc;
	err = (*shut_proc)();
	dlclose(in_class->fDLL);
}

slim_bool
TNSPlugin_RegisterDLLClass(TNSPlugin *self, slim_char *in_mimetype, slim_char *in_ext,
						   slim_char *in_dllname, slim_char *in_name, slim_char *in_description)
{
	TNSPlugin_Class plugin_class;
	TFixedString dllname = slim_nil;
	TString name = slim_nil, description = slim_nil;

	dllname = FixedString_NewCS(in_dllname);
	if (!dllname)
		goto memory_error;
	name = String_NewCS(in_name);
	if (!name)
		goto memory_error;
	description = String_NewCS(in_description);
	if (!description)
		goto memory_error;

	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fName = name;
	plugin_class.fDescription = description;
	plugin_class.fMIMEType = String_NewCS(in_mimetype);
	plugin_class.fSuffixes = String_NewCS(in_ext);
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("description"));
	plugin_class.fDLLName = dllname;
	plugin_class.fClassInitProc = TNSPlugin_InitializeDLLClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeDLLClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	if (!TNSPlugin_RegisterClass(self, &plugin_class))
		goto memory_error;

	return slim_true;
 memory_error:
	if (dllname)
		TFixedString_Delete(dllname);
	if (name)
		TString_Delete(name);
	if (description)
		TString_Delete(description);
	return slim_false;
}
