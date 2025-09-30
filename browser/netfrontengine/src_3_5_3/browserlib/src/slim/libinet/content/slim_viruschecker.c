/*
	slim_viruschecker.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER

/* Log */
static slim_bool
TVirusCheckLog_Init(TVirusCheckLog *self, TVirusCheckLogClass *in_class, TVirusChecker *in_checker)
{
	self->fClass = in_class;
	if(self->fClass->fInit){
		return (*self->fClass->fInit)(self, in_checker);
	}
	return slim_false;
}

static void
VirusCheckLog_Initialize(TVirusCheckLogClass *in_class, slim_int in_type)
{
	in_class->fType = in_type;
	in_class->fInit = slim_nil;
	in_class->fTidy = slim_nil;
}

static void
VirusCheckLog_Finalize(TVirusCheckLogClass *in_class)
{
}

void
TVirusCheckLog_Tidy(TVirusCheckLog *self)
{
	if(self->fClass->fTidy){
		(*self->fClass->fTidy)(self);
	}
}

SLIM_API void
TVirusCheckLog_Delete(TVirusCheckLog *self)
{
	TVirusCheckLog_Tidy(self);
	slim_memory_free(self);
}

SLIM_API slim_int
TVirusCheckLog_Length(TVirusCheckLog *self)
{
	if(self->fClass->fLength){
		return (*self->fClass->fLength)(self);
	}else{
		return -1;
	}
}

SLIM_API slim_bool
TVirusCheckLog_GetRawData(TVirusCheckLog *self, slim_opaque *out_rawdata)
{
	if(self->fClass->fGetRawData){
		return (*self->fClass->fGetRawData)(self, out_rawdata);
	}else{
		return slim_false;
	}
}

/* URL log */
void
ContentVirusCheckLog_Initialize(TContentVirusCheckLogClass *in_class)
{
	VirusCheckLog_Initialize(&in_class->fBase, SLIM_VIRUSCHK_TYPE_CONTENT);
}

void
ContentVirusCheckLog_Finalize(TContentVirusCheckLogClass *in_class)
{
	VirusCheckLog_Finalize(&in_class->fBase);
}

void
URLVirusCheckLog_Initialize(TURLVirusCheckLogClass *in_class)
{
	VirusCheckLog_Initialize(&in_class->fBase, SLIM_VIRUSCHK_TYPE_URL);
}

void
URLVirusCheckLog_Finalize(TURLVirusCheckLogClass *in_class)
{
	VirusCheckLog_Finalize(&in_class->fBase);
}



/* Checker */
static slim_bool
TVirusChecker_Init(TVirusChecker *self, TVirusCheckerClass *in_class)
{
	self->fClass = in_class;
	self->fUserData = slim_nil;
	if(self->fClass->fInit){
		return (*self->fClass->fInit)(self);
	}else{
		return slim_false;
	}
}

static void
VirusChecker_Initialize(TVirusCheckerClass *in_class, slim_int in_type, TVirusCheckLogClass *in_log_class)
{
	in_class->fType = in_type;
	in_class->fLogClass = in_log_class;
	in_class->fInit = slim_nil;
	in_class->fTidy = slim_nil;
	in_class->fIgnoreVirus = slim_nil;
}

static void
VirusChecker_Finalize(TVirusCheckerClass *in_class)
{
}
	
slim_int
TVirusChecker_NewLog(TVirusChecker *self, TVirusCheckLog **out_log)
{
	TVirusCheckLog *log;
	slim_int size, err;

	*out_log = slim_nil;
	switch(TVirusChecker_Type(self)){
	case SLIM_VIRUSCHK_TYPE_CONTENT:
		size = sizeof(TContentVirusCheckLog);
		break;
	case SLIM_VIRUSCHK_TYPE_URL:
		size = sizeof(TURLVirusCheckLog);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	log = slim_memory_zeroalloc(size);
	if(!log)
		return SLIM_E_NOMEM;
	err = TVirusCheckLog_Init(log, self->fClass->fLogClass, self);
	if(err != SLIM_E_OK){
		slim_memory_free(log);
		return err;
	}
	*out_log = log;
	return SLIM_E_OK;
}

void
TVirusChecker_IgnoreVirus(TVirusChecker *self, slim_int in_method)
{
	if(self->fClass->fIgnoreVirus){
		(*self->fClass->fIgnoreVirus)(self, in_method);
	}
}

void
TVirusChecker_Tidy(TVirusChecker *self)
{
	if(self->fClass->fTidy){
		(*self->fClass->fTidy)(self);
	}
}

void
TVirusChecker_Delete(TVirusChecker *self)
{
	TVirusChecker_Tidy(self);
	slim_memory_free(self);
}

/* content checker */
void
TContentVirusChecker_SetMIMEType(TContentVirusChecker *self, slim_int in_mimetype)
{
	TContentVirusCheckerClass *myclass = TContentVirusChecker_Class(self);
	if(myclass->fSetMIMEType){
		(*myclass->fSetMIMEType)(self, in_mimetype);
	}
}

void
TContentVirusChecker_SetCharSet(TContentVirusChecker *self, slim_int in_charset)
{
	TContentVirusCheckerClass *myclass = TContentVirusChecker_Class(self);
	if(myclass->fSetCharSet){
		(*myclass->fSetCharSet)(self, in_charset);
	}
}

slim_int
TContentVirusChecker_Analyze(TContentVirusChecker *self, slim_byte *in_data, slim_int in_len, slim_bool in_eof, slim_int *out_safelen)
{
	TContentVirusCheckerClass *myclass = TContentVirusChecker_Class(self);
	if(myclass->fAnalyze){
		return (*myclass->fAnalyze)(self, in_data, in_len, in_eof, out_safelen);
	}
	return SLIM_E_OK;
}

slim_int
TContentVirusChecker_SafeLength(TContentVirusChecker *self)
{
	TContentVirusCheckerClass *myclass = TContentVirusChecker_Class(self);
	if(myclass->fSafeLength){
		return (*myclass->fSafeLength)(self);
	}
	return -1;
}

slim_int
TContentVirusChecker_InitLog(TContentVirusChecker *self, TContentVirusCheckLog *out_log)
{
	return TVirusCheckLog_Init(&out_log->fBase, self->fBase.fClass->fLogClass, &self->fBase);
}

void
ContentVirusChecker_Initialize(TContentVirusCheckerClass *in_class, TContentVirusCheckLogClass *in_log_class)
{
	VirusChecker_Initialize(&in_class->fBase, SLIM_VIRUSCHK_TYPE_CONTENT, &in_log_class->fBase);
	in_class->fSetMIMEType = slim_nil;
	in_class->fSetCharSet = slim_nil;
	in_class->fAnalyze = slim_nil;
	in_class->fSafeLength = slim_nil;
}

void
ContentVirusChecker_Finalize(TContentVirusCheckerClass *in_class)
{
	VirusChecker_Finalize(&in_class->fBase);
}

/* URL checker */
slim_int
TURLVirusChecker_Analyze(TURLVirusChecker *self, slim_char *in_url, slim_int in_len, slim_int in_charset)
{
	TURLVirusCheckerClass *myclass = TURLVirusChecker_Class(self);
	if(myclass->fAnalyze){
		return (*myclass->fAnalyze)(self, in_url, in_len, in_charset);
	}
	return SLIM_E_OK;
}

slim_int
TURLVirusChecker_InitLog(TURLVirusChecker *self, TURLVirusCheckLog *out_log)
{
	return TVirusCheckLog_Init(&out_log->fBase, self->fBase.fClass->fLogClass, &self->fBase);
}

void
URLVirusChecker_Initialize(TURLVirusCheckerClass *in_class, TURLVirusCheckLogClass *in_log_class)
{
	VirusChecker_Initialize(&in_class->fBase, SLIM_VIRUSCHK_TYPE_URL, &in_log_class->fBase);
	in_class->fAnalyze = slim_nil;
}

void
URLVirusChecker_Finalize(TURLVirusCheckerClass *in_class)
{
	VirusChecker_Finalize(&in_class->fBase);
}
	

/* factory */

slim_int
TVirusCheckerFactory_InitContentChecker(TVirusCheckerFactory *self, TContentVirusChecker *out_checker)
{
	return TVirusChecker_Init(&out_checker->fBase, &self->fContentCheckerClass->fBase);
}

slim_int
TVirusCheckerFactory_InitURLChecker(TVirusCheckerFactory *self, TURLVirusChecker *out_checker)
{
	return TVirusChecker_Init(&out_checker->fBase, &self->fURLCheckerClass->fBase);
}

slim_int
TVirusCheckerFactory_NewChecker(TVirusCheckerFactory *self, slim_int in_type, TVirusChecker **out_chcker)
{
	TVirusChecker *checker;
	TVirusCheckerClass *chkclass;
	slim_int size, err;

	*out_chcker = slim_nil;
	switch(in_type){
	case SLIM_VIRUSCHK_TYPE_CONTENT:
		chkclass = &self->fContentCheckerClass->fBase;
		size = sizeof(TContentVirusChecker);
		break;
	case SLIM_VIRUSCHK_TYPE_URL:
		chkclass = &self->fURLCheckerClass->fBase;
		size = sizeof(TURLVirusChecker);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	checker = slim_memory_zeroalloc(size);
	if(!checker)
		return SLIM_E_NOMEM;;
	
	err = TVirusChecker_Init(checker, chkclass);
	if(err != SLIM_E_OK){
		slim_memory_free(checker);
		return err;
	}
	*out_chcker = checker;
	return SLIM_E_OK;
}


void
TVirusCheckerFactory_Initialize(TVirusCheckerFactory *self, TContentVirusCheckerClass *in_content_class, TURLVirusCheckerClass *in_url_class)
{
	self->fContentCheckerClass = in_content_class;
	self->fURLCheckerClass = in_url_class;
}

void
TVirusCheckerFactory_Finalize(TVirusCheckerFactory *self)
{

}

#endif
