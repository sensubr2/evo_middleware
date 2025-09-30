/*
	ebllib.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* Core related header files*/
#include <slim/slim.h>
#include <slim/libcore.h>
#include <slim/libwave.h>
#include <slim/libnf.h>
#include <wmlspprt.h>
#include "slim/wave/wvpeer.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include <libwww/dom/slim_dom_ext_private.h>
#include <slim/sup/supplug.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#endif

#ifdef STB_PATCHES_106
#include "slim/package/wave/wave_compo_window.h"
#endif

#ifdef SLIM_CONFIG_USE_SVG
#include <slim/www/ml/svg/svgnpp.h>
#endif

#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#include <slim/plate/pwspatch.h>
#endif
/* EBL related header files */
#include "ebl.h"
#include "eblprivate.h"

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#include "StdBrowser/windw3pn.h"
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

#ifdef EBL_USE_SCHEMEMANAGER
#include "eblschememanager.h"
#endif

#ifdef EBL_USE_DOWNLOADER
#include "ebldownloader.h"
#endif

#ifdef EBL_USE_SCHEME_MANAGER
#include "eblschememanager.h"
#endif

#ifdef EBL_USE_SECUREFILE_MANAGER
#include "eblsecurefilemanager.h"
#endif

#ifdef EBL_USE_BOOKMARK_MANAGER
#include "eblbookmarkmanager.h"

#ifdef STB_PATCHES_133
#include "eblhistorymanager.h"
#endif /*STB_PATCHES_133*/

#endif /*EBL_USE_BOOKMARK_MANAGER*/

#ifdef EBL_USE_COOKIE_MANAGER
#include "eblcookiemanager.h"
#endif

#ifdef EBL_USE_CERTIFICATE_MANAGER
#include "eblcertificatemanager.h"
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
#include "eblwebdata.h"
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
#include "eblfileupload.h"
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
#include "eblsettingsmanager.h"
#endif

#ifdef EBL_USE_HARDCODED_CERTIFICATES
#include <x509cert/x509cert.h>
#endif

#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
#include <slim/package/wave/wavepws.h>
#include <slim/nf/browser/brwfocus.h>
#include <wave_compo_window.h>
#include "eblfocushandler.h"
#endif

#if defined STB_PATCHES_132
#include "../browserlib/src/slim/sdk/sup/supplug.h"
#endif /* STB_PATCHES_132 || STB_PATCHES_135 */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
#include <slim/app/plginmgr.h>
#include <slim/cehtml/cehtml.h>
#include <custom/cehtml/custom_cehtml.h>
#endif /* CE-HTML Extension */
/* Forward Declarations */
void EBL_WakeUpCallback(TBrowserLib *lib);

#ifdef SLIM_CONFIG_USE_WML
void TPaneCompo_SetWMLSupport(TWnd self, TWMLSupport in_support);
TWMLSupport TPaneCompo_WMLSupport(TWnd self);
#endif


#ifdef EBL_USE_HARDCODED_CERTIFICATES

/* select required certificates */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1		/* Class 1 Public Primary Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2		/* Class 2 Public Primary Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3		/* Class 3 Public Primary Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_SECURESERVER	/* Secure Server Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_TIMESTAMPCA	/* VeriSign Time Stamping Authority CA */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G2		/* Class 1 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G2		/* Class 2 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G2		/* Class 3 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G2		/* Class 4 Public Primary Certification Authority - G2 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G3		/* VeriSign Class 1 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G3		/* VeriSign Class 2 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G3		/* VeriSign Class 3 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G3		/* VeriSign Class 4 Public Primary Certification Authority - G3 */
#define SLIM_CONFIG_USE_X509CERT_ENTRUST_2048			/* Entrust.net Certification Authority (2048) */
#define SLIM_CONFIG_USE_X509CERT_ENTRUST_SSLCPS			/* Entrust.net Secure Server Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_ENTRUST_CPS			/* Entrust.net Secure Server Certification Authority */
#define SLIM_CONFIG_USE_X509CERT_THAWTE					/* Thawte Server CA */
#define SLIM_CONFIG_USE_X509CERT_THAWTE_PREMIUM			/* Thawte Premium Server CA */
#define SLIM_CONFIG_USE_X509CERT_BALTIMORE_GLOBAL		/* GTE Cybertrust Global Root */
#define SLIM_CONFIG_USE_X509CERT_BALTIMORE				/* GTE CyberTrust Root */
#define SLIM_CONFIG_USE_X509CERT_BALTIMORE_CYBERTRUST	/* Baltimore CyberTrust Root */
#define SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBALEBUSINESS	/* GeoTrust Equifax Secure Global eBusiness CA-1 */
#define SLIM_CONFIG_USE_X509CERT_GEOTRUST_EBUSINESS		/* GeoTrust Equifax Secure eBusiness CA-1 */
#define SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBAL		/* GeoTrust GeoTrust Global CA */
#define SLIM_CONFIG_USE_X509CERT_SECOM_CLASS1           /* Secom ValiCert Class 1 Policy Validation Authority */
#define SLIM_CONFIG_USE_X509CERT_SECOM_ROOTCA1          /* Security Communication RootCA1 */


SLIM_ROM TCertListImportInfo * SLIM_ROM cSlim_X509CertificateInfos[] = {
#ifdef SLIM_CONFIG_USE_SSL
#ifdef SLIM_CONFIG_SSL_DEBUG
	PROTO_TEST_512_ROOTCA_EXPERIMENTAL,
	PROTO_TEST_1024_ROOTCA_EXPERIMENTAL,
	PROTO_TEST_2048_ROOTCA_EXPERIMENTAL,
	PROTO_TEST_512_CLIENT_EXPERIMENTAL,
	PROTO_TEST_1024_CLIENT_EXPERIMENTAL,	
	PROTO_TEST_2048_CLIENT_EXPERIMENTAL,
	DCM_512_ROOTCA_EXPERIMENTAL,
	DCM_1024_ROOTCA_EXPERIMENTAL,
	DCM_2048_ROOTCA_EXPERIMENTAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1
	X509CERT_INFO_VERISIGN_CLASS1,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2
	X509CERT_INFO_VERISIGN_CLASS2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3
	X509CERT_INFO_VERISIGN_CLASS3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_SECURESERVER
	X509CERT_INFO_VERISIGN_SECURESERVER,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_TIMESTAMPCA
	X509CERT_INFO_VERISIGN_TIMESTAMPCA,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G2
	X509CERT_INFO_VERISIGN_CLASS1G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G2
	X509CERT_INFO_VERISIGN_CLASS2G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G2
	X509CERT_INFO_VERISIGN_CLASS3G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G2
	X509CERT_INFO_VERISIGN_CLASS4G2,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS1G3
	X509CERT_INFO_VERISIGN_CLASS1G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS2G3
	X509CERT_INFO_VERISIGN_CLASS2G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS3G3
	X509CERT_INFO_VERISIGN_CLASS3G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_VERISIGN_CLASS4G3
	X509CERT_INFO_VERISIGN_CLASS4G3,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_2048
	X509CERT_INFO_ENTRUST_2048,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_SSLCPS
	X509CERT_INFO_ENTRUST_SSLCPS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_ENTRUST_CPS
	X509CERT_INFO_ENTRUST_CPS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_THAWTE
	X509CERT_INFO_THAWTE,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_THAWTE_PREMIUM
	X509CERT_INFO_THAWTE_PREMIUM,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE_GLOBAL
	X509CERT_INFO_BALTIMORE_GLOBAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE
	X509CERT_INFO_BALTIMORE,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_BALTIMORE_CYBERTRUST
	X509CERT_INFO_BALTIMORE_CYBERTRUST,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBALEBUSINESS
	X509CERT_INFO_GEOTRUST_GLOBALEBUSINESS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_EBUSINESS
	X509CERT_INFO_GEOTRUST_EBUSINESS,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_GEOTRUST_GLOBAL
	X509CERT_INFO_GEOTRUST_GLOBAL,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_SECOM_CLASS1
	X509CERT_INFO_SECOM_CLASS1,
#endif
#ifdef SLIM_CONFIG_USE_X509CERT_SECOM_ROOTCA1
	X509CERT_INFO_SECOM_ROOTCA1,
#endif
#endif
	slim_nil
};
#endif /* EBL_USE_HARDCODED_CERTIFICATES */

/* Extern Variables */
#ifdef SLIM_CONFIG_USE_WAP_EFI
extern hEBL EBLefi;
#endif

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
static const TPaneCompoStyle cSlim_PaneCompoStyle =
{
	    0,
		SLIM_COLOR_WHITE,
		SLIM_COLOR_WHITE
};
#endif

#ifdef STB_JS_DEBUG_MSG_IN_EBLLIB
#include <slim/libcore.h>
#include <stdarg.h>
#include <stdio.h>

#include <stdlib.h>
#include <peer/peer.h>
#include <peer/wv_peer.h>
#include <slim/js/jsconfig.h>
#include <slim/js/js.h>
#ifdef SLIM_CONFIG_DOM
# include <slim/js/jsparse.h>
# include <slim/private/www/dom.h>
# include <slim/private/www/dombind.h>
#endif /*SLIM_CONFIG_DOM*/

static void
logit_infile(char* in_str, char* in_filename) 
{
#if 0
	FILE *fp;
	if ( (fp = fopen(in_filename,"a+")) != NULL ) {  
		if (fwrite(in_str, sizeof(char), strlen(in_str),fp ) != strlen(in_str)) {
			printf("Error by writing into %s.\n", in_filename);
			fclose(fp);
			return;
		}
/*		fwrite("\n", sizeof(char), 1,fp );*/
		fclose(fp);
	} else {
		printf("Error by opening  %s.\n", in_filename);
	}
#endif
	if ('h' == in_filename[0])
		printf("%s", in_str);
	else
	{
	    if ((in_str[0]=='T') ||
	      (in_str[0]=='S') ||
	      (in_str[0]=='E') ||
	      (in_str[0]=='L') ||
	      (in_str[0]=='*'))
			printf("[%d]", slimGetTickCountPeer());
	    printf("%s", in_str);
	}
}

static slim_int
nf3_format_jsfunctionobject_name(slim_char *in_s, TJSClass *in_class, TJSObject in_object)
{
	TJSFunction func = TJSFunctionObject_TJSFunction(in_class, in_object);
	TFixedString name = TJSFunction_FuncName(func);
	slim_char *name_s, name_len;
	slim_char *s = in_s;

	if (!name) {
		iTJSObject *iobj;
		iobj = TJSObject_Locate(in_class, in_object);
/*		name = iobj->fDebugObjectName;*/
		TJSObject_Unlocate(in_class, in_object);
	}

	if (name) {
		name_s = TFixedString_Lock(name);
		name_len = TFixedString_Length(name);
		if (name_len > 32)
			name_len = 32;
	} else {
		name_s = SLIM_T("anonymous");
		name_len = 9;
	}
	s += slim_format_char(s, SLIM_C('['));
	s += slim_format_ss(s, name_s, name_len);
	s += slim_format_char(s, SLIM_C(']'));
	if (name) {
		TFixedString_Unlock(name);
	}
	return s - in_s;
}

static slim_int
nf3_format_jsobject_name(slim_char *in_s, TJSClass *in_class, TJSObject in_object)
{
	TFixedString name;
	slim_char *name_s, name_len;
	iTJSObject *iobj;
	slim_char *s = in_s;

	iobj = TJSObject_Locate(in_class, in_object);
	name = iobj->fDebugObjectName;
	TJSObject_Unlocate(in_class, in_object);

	if (name) {
		name_s = TFixedString_Lock(name);
		name_len = TFixedString_Length(name);
		if (name_len > 32)
			name_len = 32;
	} else {
		return 0;
	}
	s += slim_format_char(s, SLIM_C('['));
	s += slim_format_ss(s, name_s, name_len);
	s += slim_format_char(s, SLIM_C(']'));
	if (name) {
		TFixedString_Unlock(name);
	}
	return s - in_s;
}

static char *
nf3_jsvalue_make_string(TJSValue *self)
{
	int len;
	char *str;

	len = TJSValue_Format(self, slim_nil);
	str = (char*)slim_memory_alloc(len + 1 + 40 + 20);
	if (str) {
		len = TJSValue_Format(self, (slim_char*)str);
		if (len > 64)
			len = 64;
		if (TJSValue_IsObj(self)) {
			TJSClass *classe = TJSValue_ObjClass(self);
			TJSObject obj = TJSValue_Obj(self);
			slim_char *ptr = (slim_char*)str;
			if (TDOMObj_IsDOMObj(classe, obj)) {
				TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(classe);
				slim_int objiftype = TDOMObj_GetInterface(classe, obj);
				TNetDoc *netdoc;
				slim_pix tree_pix;
				if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, objiftype) ||
					DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Text, objiftype)) {
					TDOMObj_GetNetDocPix(classe, obj, &netdoc, &tree_pix);
					len += slim_format_char(ptr + len, SLIM_C('('));
					len += slim_format_int_radix_lower(ptr + len, (slim_int)tree_pix, 16);
					len += slim_format_char(ptr + len, SLIM_C(')'));
				} else if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, objiftype)) {
					TDOMObj_GetNetDocPix(classe, obj, &netdoc, &tree_pix);
					len += slim_format_char(ptr + len, SLIM_C('('));
					len += slim_format_int_radix_lower(ptr + len, (slim_int)netdoc, 16);
					len += slim_format_char(ptr + len, SLIM_C(')'));
				}
			} else if (TJSObject_Class(classe, obj)->fID == SLIM_OBJCLASS_JS_FUNCTION) {
				len += nf3_format_jsfunctionobject_name(ptr + len, classe, obj);
			} else if (TJSObject_Class(classe, obj)->fID == SLIM_OBJCLASS_JS_OBJECT) {
				len += nf3_format_jsobject_name(ptr + len, classe, obj);
			}
			len += slim_format_char(ptr + len, SLIM_C('['));
			len += slim_format_int_radix_lower(ptr + len, (slim_int)obj, 16);
			len += slim_format_char(ptr + len, SLIM_C(']'));
		}
		str[len] = 0;
	}
	return str;
}

static void
nf3_jsvalue_free_string(char *in_str)
{
	slim_memory_free(in_str);
}

static char *
nf3_jstoken_make_string(TJSToken *self)
{
	int len;
	char *str;

	len = js_format_jstoken(slim_nil, self);
	str = (char*)slim_memory_alloc(len + 1);
	if (str) {
		len = js_format_jstoken((slim_char*)str, self);
		if (len > 64)
			len = 64;
		str[len] = 0;
	}
	return str;
}

static void
nf3_jstoken_free_string(char *in_str)
{
	slim_memory_free(in_str);
}

static void
nf3_js_debug_notify_error(TJSDebugInfo_NotifyError *in_info)
{
	TJSToken *token;
	char tmp[1000];
	char *token_str, *value_str, *format;
	char *filename = "jserror_logfile.txt"; 


	sprintf(tmp, "Line %d: ", in_info->fLine);
	logit_infile(tmp, filename);

	switch(in_info->u.Common.fMessageType) {
	case SLIM_JSERRMES_SYNTAXERROR:
		logit_infile("syntax error.",filename);
		break;
	case SLIM_JSERRMES_BADSYMBOL:
		if (in_info->u.BadSymbol.fExpectedSymbol >= 0) {
			if (in_info->u.BadSymbol.fExpectedSymbol == JS_PRM_ID)
				logit_infile("missing id. ",filename);
			else
				sprintf(tmp, "missing %s. \n", JSToken_IDToCS(in_info->u.BadSymbol.fExpectedSymbol));
				logit_infile(tmp, filename);
		}
		token = in_info->u.BadSymbol.fToken;
		if (token) {
			token_str = nf3_jstoken_make_string(token);
			if (token_str) {
				sprintf(tmp, "unexpected %s. \n", token_str);
				logit_infile(tmp, filename);
				nf3_jstoken_free_string(token_str);
			}
		} else {
			logit_infile("unexpected source end. ", filename);
		}
		break;
	case SLIM_JSERRMES_INVALIDASSIGN:
		logit_infile("invalid assign", filename);
		break;
	case SLIM_JSERRMES_BADCORRESPOND:
		sprintf(tmp, "no match for %s\n",JSToken_IDToCS(in_info->u.BadCorrespond.fSymbol));
		logit_infile(tmp, filename);
		break;
	case SLIM_JSERRMES_NOEXPRESSION:
		logit_infile("no expression", filename);
		break;
	case SLIM_JSERRMES_INVALIDRETURN:
		logit_infile("invalid return", filename);
		break;
	case SLIM_JSERRMES_DUPLICATELABEL:
		logit_infile("duplicate label", filename);
		break;
	case SLIM_JSERRMES_NOLABEL:
		sprintf(tmp,"invalid %s. ", JSToken_IDToCS(in_info->u.NoLabel.fSymbol));
		logit_infile(tmp, filename);
		if (in_info->u.NoLabel.fName) {
			sprintf(tmp,"invalid %s. \n", JSToken_IDToCS(in_info->u.NoLabel.fSymbol));
			logit_infile(tmp, filename);
			TFixedString_Unlock(in_info->u.NoLabel.fName);
		}
		break;
	case SLIM_JSERRMES_TYPEERROR:
		logit_infile("type error.", filename);
		break;
	case SLIM_JSERRMES_NOT_FUNCTION:
	case SLIM_JSERRMES_NOT_CONSTRUCTOR:		
		if (in_info->u.Common.fMessageType == SLIM_JSERRMES_NOT_FUNCTION)
			format = "%s is not function.\n";
		else
			format = "%s is not constructor.\n";
		if (in_info->u.NotFunction.fID) {
			sprintf(tmp, format, TFixedString_Lock(in_info->u.NotFunction.fID));
			logit_infile(tmp, filename);
			TFixedString_Unlock(in_info->u.NotFunction.fID);
		} else {
			SLIM_ASSERT(in_info->u.NotFunction.fValue);
			value_str = nf3_jsvalue_make_string(in_info->u.NotFunction.fValue);
			if (value_str) {
				sprintf(tmp, format, value_str);
				logit_infile(tmp, filename);
				nf3_jsvalue_free_string(value_str);
			}
		}
		break;
	case SLIM_JSERRMES_FAIL_TOOBJECT:
		value_str = nf3_jsvalue_make_string(in_info->u.FailToObject.fValue);
		if (value_str) {
			sprintf(tmp, "fail to convert %s to object.\n", value_str);
			logit_infile(tmp, filename);
			nf3_jsvalue_free_string(value_str);
		}
		break;
	case SLIM_JSERRMES_NULL_ACCESS:
		value_str = nf3_jsvalue_make_string(in_info->u.NullAccess.fLeftValue);
		if (value_str) {
			sprintf(tmp, "%s doesn't have \n", value_str);
			logit_infile(tmp, filename);
			nf3_jsvalue_free_string(value_str);
		}
		value_str = nf3_jsvalue_make_string(in_info->u.NullAccess.fRightValue);
		if (value_str) {
			sprintf(tmp,"%s.\n", value_str);
			logit_infile(tmp, filename);
			nf3_jsvalue_free_string(value_str);
		}
		break;
	case SLIM_JSERRMES_IN_NOT_OBJECT:
		logit_infile("The operand of 'in' is not an object.", filename);
		break;
	case SLIM_JSERRMES_INSTANCEOF_NOT_FUNCTION:
		logit_infile("The operand of 'instanceof' is not a function.", filename);
		break;
	case SLIM_JSERRMES_NOT_GENERIC_METHOD:
		value_str = (char *)TJSObject_InvokeNameProc(in_info->fClass, in_info->u.NotGenericMethod.fThis);
		sprintf(tmp, "The operand of 'instanceof' %s is not a function.\n", value_str);
		logit_infile(tmp, filename);
		break;
	case SLIM_JSERRMES_RANGEERROR:
		logit_infile("range error.", filename);
		break;
	case SLIM_JSERRMES_OVER_ARRAY_LENGTH:
		logit_infile("bad array length.", filename);
		break;
	case SLIM_JSERRMES_REFERENCEERROR:
		logit_infile("reference error.", filename);
		break;
	case SLIM_JSERRMES_VARIABLE_NOT_DEFINED:
		sprintf(tmp, "%s is not defined\n", TFixedString_Lock(in_info->u.VariableNotDefined.fID));
		logit_infile(tmp, filename);
		TFixedString_Unlock(in_info->u.VariableNotDefined.fID);
		break;
	case SLIM_JSERRMES_URIERROR:
		logit_infile("uri error.", filename);
		break;
	case SLIM_JSERRMES_EVALERROR:
		logit_infile("eval error.", filename);
		break;
	default:
		logit_infile("script error", filename);
		break;
	}
}

void 
nf3_js_debug_printf(char *in_format, ...)
{
#if 1
/*  	If more information than those provided in nf3_js_debug_notify_error is needed */
	static char msg[32*1024];
	va_list ap;

	va_start(ap, in_format);
	vsprintf(msg, in_format, ap);
	va_end(ap);
	logit_infile(msg, "jserror_logfile.txt");
#else
	SLIM_UNUSED(in_format);
#endif
}

static void
nf3_js_dump_call(TJSDebugInfo_Call *in_info)
{
	TJSValue *vp;
	TJSRegArray *reg;
	char str[1000], tmp[1000];
	char *filename = "jserror_logfile.txt"; 
	char *name, *val_str, *this_str;
	int i;
	TJSValue v;

	str[0]=0;

	if ((in_info->fUsage))
		strcat(str, (char*)(in_info->fUsage));
	else
		strcat(str, " ");
	for(i = 0; i < in_info->fStackDepth; i++)
		strcat(str, "|=");
	TJSValue_SetObj(&v, in_info->fClass, in_info->fCalleeFrame->fThis);
	this_str = nf3_jsvalue_make_string(&v);
	if (!this_str)
		return;
	if (in_info->fFuncName) {
		name = (char *)TFixedString_Lock(in_info->fFuncName);
		sprintf(tmp, ("> %d: call %s . %s "), in_info->fLine, this_str, name);
		TFixedString_Unlock(in_info->fFuncName);
	} else {
		sprintf(tmp, ("> %d: call %s . "), in_info->fLine, (this_str));
	}
	nf3_jsvalue_free_string(this_str);
	strcat(str, tmp);
	if (in_info->fCalleeFrame->fFObj && (TJSObject_Class(in_info->fClass, in_info->fCalleeFrame->fFObj)->fID == SLIM_OBJCLASS_JS_FUNCTION)) {
		TJSValue_SetObj(&v, in_info->fClass, in_info->fCalleeFrame->fFObj);
		this_str = nf3_jsvalue_make_string(&v);
		if (!this_str)
			return;
		sprintf(tmp, ("%s "), (this_str));
		nf3_jsvalue_free_string(this_str);
		strcat(str, tmp);
	}
	strcat(str, "(");

	reg = &in_info->fFrame->fReg;
	for(i = TJSRegArray_Length(reg) - TJSRegArray_Argc(reg); i < TJSRegArray_Length(reg); i++) {
		vp = TJSRegArray_LockItem(reg, i);
		val_str = nf3_jsvalue_make_string(vp);
		TJSRegArray_UnlockItem(reg, i);
		if (val_str) {
			strcat(str, val_str);
			nf3_jsvalue_free_string(val_str);
		}
		if (i < TJSRegArray_Length(reg) - 1)
			strcat(str, ", ");
	}
	strcat(str, ")");

	sprintf(tmp, "%s\n", (unsigned char *)(str));
	logit_infile(tmp, filename);
}


static void
nf3_js_dump_return(TJSDebugInfo_Return *in_info)
{
	char str[1000], tmp[1000];
	char *val_str, *name;
	int i;
	char *filename = "jserror_logfile.txt"; 

	str[0]=0;

	if ((in_info->fUsage))
		strcat(str, (char*)(in_info->fUsage));
	else
		strcat(str, " ");
	for(i = 0; i < in_info->fStackDepth; i++)
		strcat(str, "|=");
	if (in_info->fFuncName) {
		name = (char*)TFixedString_Lock(in_info->fFuncName);
		sprintf(tmp, ("> %d: return %s "), in_info->fLine, (name));
		TFixedString_Unlock(in_info->fFuncName);
	} else {
		sprintf(tmp, ("> %d: return "), in_info->fLine);
	}
	strcat(str, tmp);
	val_str = nf3_jsvalue_make_string(in_info->fValue);
	if (val_str) {
		strcat(str, val_str);
		nf3_jsvalue_free_string(val_str);
	}

	sprintf(tmp, "%s\n", (unsigned char *)(str));
	logit_infile(tmp, filename);
}


static void
nf3_js_notify_object_get(TJSDebugInfo_ObjectGet *in_info)
{
	slim_char *prop_str;
	char *obj_str;
	char tmp[1000];
	char *filename = "jserror_logfile.txt"; 
	TJSValue value;
	TJSValue_SetObj(&value, in_info->fClass, in_info->fObject);
	obj_str = nf3_jsvalue_make_string(&value);
	if (!obj_str)
		return;
	prop_str = TFixedString_Lock(in_info->fProp);

	sprintf(tmp, "******** JS Warning(ObjectGet): %s.%s is undefined ********\n", obj_str, prop_str);
	logit_infile(tmp, filename);

	TFixedString_Unlock(in_info->fProp);
	nf3_jsvalue_free_string(obj_str);
}

#define _T (char*)

static void
nf3_js_debug_notify_execute(TJSDebugInfo_NotifyExecute *in_info)
{
	char str[2000], tmp[1000];
	char *value_str, *id_str, *object_str;
	char *bool_str;
	char *filename = "jserror_logfile.txt"; 
	slim_int i;
	TJSValue value;

	str[0]=0;

	if ((in_info->fUsage))
		strcat(str, (char*)(in_info->fUsage));

	else
		strcat(str, (" "));
	for(i = 0; i < in_info->fStackDepth + 1; i++)
		strcat(str, ("|="));
	sprintf(tmp, ("> %d: "), in_info->fLine);
	strcat(str, tmp);
	logit_infile(str, filename);

	switch(in_info->fCodeType) {
	case JS_OPRTR_ASSIGN: /* conflict with SLIM_JSDEBUG_NOTIFY_ASSIGN */
	case JS_OPRTR_ADDITIONASSIGN:
	case JS_OPRTR_SUBTRACTIONASSIGN:
	case JS_OPRTR_MULTIPLICATIONASSIGN:
	case JS_OPRTR_DIVISIONASSIGN:
	case JS_OPRTR_REMAINDERASSIGN:
	case JS_OPRTR_LEFTSHIFTASSIGN:
	case JS_OPRTR_RIGHTSHIFTASSIGN:
	case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
	case JS_OPRTR_BITWISEXORASSIGN:
	case JS_OPRTR_BITWISEORASSIGN:
	case JS_OPRTR_BITWISEANDASSIGN:
	case JS_OPRTR_PREINCREMENT: case JS_OPRTR_PREDECREMENT:
	case JS_OPRTR_POSTINCREMENT: case JS_OPRTR_POSTDECREMENT:
		if (in_info->fObject) {
			TJSValue_SetObj(&value, in_info->fClass, in_info->fObject);
			object_str = nf3_jsvalue_make_string(&value);
			if (!object_str)
				break;
			sprintf(tmp, "%s . ", object_str);
			logit_infile(tmp, filename);
			nf3_jsvalue_free_string(object_str);
		}
		if (in_info->fID) {
			id_str = (char*)TFixedString_Lock(in_info->fID);
			sprintf(tmp, "%s", id_str);
			TFixedString_Unlock(in_info->fID);
		} else {
			sprintf(tmp, "[invalid reference]");
		}
		logit_infile(tmp, filename);
		value_str = nf3_jsvalue_make_string(in_info->fValue);
		if (!value_str)
			break;
		sprintf(tmp, "<- %s\n", value_str);
		logit_infile(tmp, filename);
		nf3_jsvalue_free_string(value_str);
		break;
	case JS_RSRV_RETURN:
		value_str = nf3_jsvalue_make_string(in_info->fValue);
		if (!value_str)
			break;
		sprintf(tmp, "return %s\n", value_str);
		logit_infile(tmp, filename);
		nf3_jsvalue_free_string(value_str);
		break;
	case JS_INST_JF:
	case JS_INST_JT:
		bool_str = in_info->fBool ? _T("true") : _T("false");
		if (in_info->fCodeFlag & SLIM_JSCODE_DEBUG_FLAG_IF) {
			sprintf(tmp, "if (%s)\n", bool_str);
			logit_infile(tmp, filename);
		} else if (in_info->fCodeFlag & SLIM_JSCODE_DEBUG_FLAG_WHILE) {
			sprintf(tmp, "while (%s)\n", bool_str);
			logit_infile(tmp, filename);
		} else if (in_info->fCodeFlag & SLIM_JSCODE_DEBUG_FLAG_DO) {
			sprintf(tmp, "do (%s)\n", bool_str);
			logit_infile(tmp, filename);
		} else {
			sprintf(tmp, "j (%s)\n", bool_str);
			logit_infile(tmp, filename);
		}
		break;
	case JS_INST_J:
		if (in_info->fCodeFlag & SLIM_JSCODE_DEBUG_FLAG_CONTINUE) {
			sprintf(tmp, "continue\n");
			logit_infile(tmp, filename);
		} else if (in_info->fCodeFlag & SLIM_JSCODE_DEBUG_FLAG_BREAK) {
			sprintf(tmp, "break\n");
			logit_infile(tmp, filename);
		} else if (in_info->fCodeFlag & SLIM_JSCODE_DEBUG_FLAG_DEFAULT) {
			/* line of 'default' is NOT correct. line specifies the end position of switch. */
			sprintf(tmp, "default\n");
			logit_infile(tmp, filename);
		} else {
			sprintf(tmp, "j\n");
			logit_infile(tmp, filename);
		}
		break;
	case JS_RSRV_WITH:
		sprintf(tmp, "with start\n");
		logit_infile(tmp, filename);
		break;
	case JS_INST_POPWITH:
		sprintf(tmp, "with end\n");
		logit_infile(tmp, filename);
		break;
	case JS_RSRV_CASE:
		bool_str = in_info->fBool ? _T("true") : _T("false");
		sprintf(tmp, "case (%s)\n", bool_str);
		logit_infile(tmp, filename);
		break;
	case JS_RSRV_FOR:
		sprintf(tmp, "for\n");
		logit_infile(tmp, filename);
		break;
	case JS_RSRV_VAR:
		id_str = (char*)TFixedString_Lock(in_info->fID);
		sprintf(tmp, "var %s\n", id_str);
		TFixedString_Unlock(in_info->fID);
		logit_infile(tmp, filename);
		break;
	default:
		sprintf(tmp, "\n");
		logit_infile(tmp, filename);
		break;
	}
}

void 
nf3_js_debug_info(TJSDebugInfo *in_info)
{
	char tmp[1000];
	char *filename = "jserror_logfile.txt"; 

	switch(in_info->uBase.fType) {
	case SLIM_JSDEBUG_DUMP_CURRENT_SOURCE:
		/*nf3_js_dump_current_source(&in_info->uSource);*/
		sprintf(tmp, "source: %.50s\n", (char*)(&in_info->uSource)->fScriptSrc);
		break;
	case SLIM_JSDEBUG_DUMP_SCOPE:
 		/*nf3_js_dump_all_thread(&in_info->uScope);*/
		break;
	case SLIM_JSDEBUG_DUMP_ASSIGN: {
		slim_char *obj_str, *prop_str;
		char *val_str;
		obj_str = TJSObject_InvokeNameProc(in_info->uAssign.fClass, in_info->uAssign.fObject);
		prop_str = TFixedString_Lock(in_info->uAssign.fProp);
		val_str = nf3_jsvalue_make_string(in_info->uAssign.fValue);
		if (val_str) {
			sprintf(tmp, "%s . %s = %s", obj_str, prop_str, val_str);
			logit_infile(tmp, filename);
			nf3_jsvalue_free_string(val_str);
		}
		TFixedString_Unlock(in_info->uAssign.fProp); }
		break;
	case SLIM_JSDEBUG_NOTIFY_ASSIGN: {
		slim_char *prop_str;
		prop_str = TFixedString_Lock(in_info->uAssign.fProp);
/*		SLIM_DP(("%s", prop_str));*/
		TFixedString_Unlock(in_info->uAssign.fProp); }
		break;
	case SLIM_JSDEBUG_NOTIFY_BREAKPOINT: {
		slim_char *prop_str;
		prop_str = TFixedString_Lock(in_info->uBreakPoint.fUsage);
/*		SLIM_DP(("%s", prop_str));*/
		TFixedString_Unlock(in_info->uBreakPoint.fUsage); }
		break;
	case SLIM_JSDEBUG_NOTIFY_CALL:
		nf3_js_dump_call(&in_info->uCall);
		break;
	case SLIM_JSDEBUG_NOTIFY_RETURN:
		nf3_js_dump_return(&in_info->uReturn);
		break;
	case SLIM_JSDEBUG_NOTIFY_OBJECT_GET:
		nf3_js_notify_object_get(&in_info->uObjectGet);
		break;
	case SLIM_JSDEBUG_NOTIFY_ERROR:
		nf3_js_debug_notify_error(&in_info->uNotifyError);
		break;
	case SLIM_JSDEBUG_NOTIFY_EXECUTE:
		nf3_js_debug_notify_execute(&in_info->uNotifyExecute);
		break;
	default:
		/* Ignore */
		break;
	}
}

#endif /*STB_JS_DEBUG_MSG_IN_EBLLIB*/



/*****************************************************************************
 *	Static Functions
 *****************************************************************************/
static slim_bool
EBL_ConnectCallback(TBrowser *self, THTTPChannel in_channel, TURLString in_url, slim_int in_method,
							TPostData in_post_data, slim_opaque in_aux)
{
	return slim_false; /* Call TBrowser_PostConnectDialog() always */
}

static void NotifyUiGuidanceProc(TBrowserLib *self,
						  TBrowserLibNotifyUIGuidance* in_notify)
{}

#ifdef EBL_USE_PAN_ZOOM
static void CheckRectRangeByPosition(TRect* self, TRect* in_ref, slim_int in_stepsize)
{
	if (self->fX < 0)
	{
		self->fX = 0;
	}
	if (self->fY < 0)
	{
		self->fY = 0;
	}
	if (self->fX+self->fWidth > in_ref->fX+in_ref->fWidth)
	{
		self->fX = in_ref->fX+in_ref->fWidth-self->fWidth;
	}
	if (self->fY+self->fHeight > in_ref->fY+in_ref->fHeight)
	{
		self->fY = in_ref->fY+in_ref->fHeight-self->fHeight;
	}
}
#endif

#ifdef EBL_USE_HARDCODED_CERTIFICATES
static slim_bool WirelessSystem_CertificatesSetup(TBrowser *in_browser)
{
	slim_bool ret = slim_false;

	TCertListImportInfo **info;
	TCertList list;
	slim_int a, b;

	if (TBrowser_OpenCertDB(in_browser, &list) == SLIM_E_OK)
	{	
		info = (TCertListImportInfo **)cSlim_X509CertificateInfos;
	
		a = SLIM_SSL_ROMSTORE_LIMIT_RECORDS + 1;
		b = SLIM_ARRAYSIZE(cSlim_X509CertificateInfos);
		if (b <= a)
		{
			ret = slim_true;
			while (*info)
			{				
				if (TCertList_ImportCert(list, *info, slim_false) < 0)
				{
					ret = slim_false;
					break;
				}
				info++;
			}
		}
		TBrowser_CloseCertDB(in_browser, list);
	}

	return ret;
}
#endif

static void EBL_NotifyScrollPosition(hEBLPanel self, slim_int in_scroll_type,
									 slim_int in_view_begin, slim_int in_view_length,
									 slim_int in_content_length)
{
	sEBLPanel					*iself = slim_handle_lock(self);
	sEBL						*iEBL = slim_handle_lock(iself->ebl);
	EBL_onScrollInfoType		proc = slim_nil;
	void						*proc_arg;

	proc = iEBL->scrollinfoproc;
	proc_arg = iEBL->scrollinfoproc_arg;

	if (proc)
	{
		(*proc)(self, proc_arg, in_scroll_type, in_view_begin, in_view_length,
				in_content_length);
	}
	
	slim_handle_unlock(iself->ebl);
	slim_handle_unlock(self);
}

static void EBL_NotifyFocus(TAWSWindow in_focused_window, TAWSPane in_focused_pane,
							TAWSControl in_focused_control, TAWSWindow in_blur_window,
							TAWSPane in_blur_pane, TAWSControl in_blur_control)
{
	sEBL				*iebl = slim_nil;
	TWindowCompo		*windowCompoFocused = slim_nil;
	TWindowCompo		*windowCompoPrevious = slim_nil;
	EBL_onFocusInfoType		proc = slim_nil;

	hEBLPanel			panelFocused = 0;
	sEBLPanel			*ipanelFocused = slim_nil;
	hEBLPanel			panelPrevious = 0;

	if (in_focused_window)
	{
		windowCompoFocused = TAWSWindow_GetWindowCompo(in_focused_window);
		panelFocused = (hEBLPanel)TWindowCompo_UserData(windowCompoFocused);
	}

	if (in_blur_window)
	{
		windowCompoPrevious = TAWSWindow_GetWindowCompo(in_blur_window);
		panelPrevious = (hEBLPanel)TWindowCompo_UserData(windowCompoPrevious);
	}

	if (panelFocused)
	{
		ipanelFocused = slim_handle_lock(panelFocused);
		iebl = (sEBL *)slim_handle_lock(ipanelFocused->ebl);

		proc = iebl->focusinfoproc;

		if (proc)
		{
/* If we use numpad the number of arguments of this callback is different from the case we don't use it */
#ifdef STB_PATCHES_101
#ifdef EZB_USE_NUMPAD_ENTRY
			hEBL self = slim_nil;
			self = ipanelFocused->ebl;
			(*proc)(self, iebl->focusinfoproc_arg, in_focused_window, in_focused_pane, in_focused_control, in_blur_window, in_blur_pane, in_blur_control);
#else
			(*proc)(iebl->focusinfoproc_arg, panelFocused, panelPrevious);
#endif
#else
			(*proc)(iebl->focusinfoproc_arg, panelFocused, panelPrevious);
#endif /* end of patch */
		}
		
		slim_handle_unlock(ipanelFocused->ebl);
		slim_handle_unlock(panelFocused);
	}
}

#ifdef WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR
static void EBL_SetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
{
	hEBLPanel					panel = 0;
	sEBLPanel					*iself;
	sEBL					*iebl;
	EBL_onSetMouseCursorType	proc = slim_nil;
	void						*proc_arg;
	TWindowCompo				*windowCompoFocused = slim_nil;

	if (in_window)
	{
		windowCompoFocused = TAWSWindow_GetWindowCompo(in_window);
		panel = (hEBLPanel)TWindowCompo_UserData(windowCompoFocused);

		if (panel)
		{
			iself = slim_handle_lock(panel);
			iebl = slim_handle_lock(iself->ebl);

			proc = iebl->setmousecursorproc;
			proc_arg = iebl->setmousecursorproc_arg;

			if (proc)
			{
				(*proc)(panel, proc_arg, in_window, in_pane, in_info);
			}

			slim_handle_unlock(iself->ebl);
			slim_handle_unlock(panel);
		}
	}
}
#endif

static slim_bool EBL_PlateFileSelectControl(TAWSControl in_control, slim_opaque in_arg)
{
	sEBL*							iself;
	slim_bool							ret = slim_false;
	EBL_onFileControlBrowseType		proc;
	void*								proc_arg;

	if (in_arg)
	{
		iself = (sEBL *)slim_handle_lock((slim_handle)in_arg);
		proc = iself->filecontrolbrowseproc;
		proc_arg = iself->filecontrolbrowseproc_arg;
		
		TBrowserLib_Suspend(iself->browserLib);

		if (proc)
		{
			ret = (*proc)((slim_handle)in_arg, proc_arg, in_control);
		}
		if (ret == slim_false)
		{
			TBrowserLib_Resume(iself->browserLib);
		}

		slim_handle_unlock((slim_handle)in_arg);
	}
	
	return ret;
}

static void EBL_getFocusColorFocus(TPageEditor *self, slim_pix in_inline_pix,
										TColor *out_text_color, TColor *out_bg_color)
{}

static slim_bool EBL_WMLDoButtonAdd(TAWSPane in_pane, slim_char *in_label,
										 slim_int in_len, slim_int in_charset,
										 slim_int in_type, slim_bool in_optional,
										 slim_pix in_target)
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support = 0;
	sEBL* iself;
	hEBL self;
	TWave* wave;
	TWnd desktop;
	EBL_onWMLButtonsType proc;
	void* proc_arg;
	sEBLWMLButtonEvent event;

	wave = TWnd_Wave((TWnd)in_pane);
	desktop = TWave_ActiveDesktopWnd(wave);
	self = (hEBL)TWnd_UserData(desktop);

	iself = (sEBL *)slim_handle_lock(self);
	proc = iself->wmlbuttonsproc;
	proc_arg = iself->wmlbuttonsproc_arg;
	iself->fWMLButtonsCount++;
	slim_handle_unlock(self);

	if (in_optional)
	{	
		return slim_true;
	}

	support = TPaneCompo_WMLSupport(in_pane);

	if(!support){
		support = WMLSupport_New(in_pane);
		if(!support)
			return slim_false;
		TPaneCompo_SetWMLSupport(in_pane, support);
	}
	if (proc)
	{
		event.fID = EBL_E_WML_BUTTONS_ADD;
		event.fLabel = in_label;
		event.fLen = in_len;
		event.fType = in_type;
		event.fArg = (slim_int)in_pane;
		event.fOptional = in_optional;
		(*proc)(self, proc_arg, &event);
	}
	return TWMLSupport_DoButtonAdd(support, in_pane, in_label, in_len, in_charset, in_type, in_optional, in_target);
#else
	return slim_false;
#endif
}

static void EBL_WMLDoButtonRemoveAll(TAWSPane in_pane)
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support;
	sEBL* iself;
	hEBL self;
	TWave* wave;
	TWnd desktop;
	EBL_onWMLButtonsType proc;
	void* proc_arg;
	sEBLWMLButtonEvent event;

	wave = TWnd_Wave((TWnd)in_pane);
	desktop = TWave_ActiveDesktopWnd(wave);
	self = (hEBL)TWnd_UserData(desktop);

	iself = (sEBL *)slim_handle_lock(self);
	proc = iself->wmlbuttonsproc;
	proc_arg = iself->wmlbuttonsproc_arg;
	iself->fWMLButtonsCount = 0;
	slim_handle_unlock(self);

	support = TPaneCompo_WMLSupport(in_pane);
	if(support){
		TWMLSupport_Delete(support);
		TPaneCompo_SetWMLSupport(in_pane, slim_nil);
	}
	if (proc)
	{
		event.fID = EBL_E_WML_BUTTONS_DELETEALL;
		event.fArg = (slim_int)in_pane;
		(*proc)(self, proc_arg, &event);
	}
#endif
}

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
static slim_bool EBL_ScrollBarIsDragging(hEBL self, slim_int in_x, slim_int in_y)
{
	sEBL *iself = slim_nil;
	TPLPlate target = slim_nil;
	slim_bool ret = slim_false;
	TPL *pl = slim_nil;
	TAWSEventListener listener;

	sEBLPanel *ipanel = slim_nil;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
#ifdef SLIM_CONFIG_USE_PLATE

	slim_memset(&listener, 0, sizeof(TAWSEventListener));

#ifdef EBL_USE_EVENTLISTENER
	slim_memcpy(&listener, &ipanel->fAWSEventListenerMouse, sizeof(TAWSEventListener));
#else
	TAWSPaneEventListener_Initialize(&listener, TBrowserWindow_RootPane(ipanel->bw));
#endif
	pl = PLEvent_GetPL(&listener);
	target = TPL_GetMouseTargettingCompo(pl);

	if (slim_nil != target)
	{
		ret = TPLScrollBar_IsDragging(target);
	}
#endif
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return ret;
}

static slim_bool EBL_ScrollBarIsMouseDown(hEBL self, slim_int in_x, slim_int in_y)
{
	sEBL *iself = slim_nil;
	sEBLPanel *ipanel = slim_nil;
#ifdef SLIM_CONFIG_USE_PLATE
#ifdef EBL_USE_EVENTLISTENER
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TBrowserPane *brpane = slim_nil;*/
#else
	TBrowserPane *brpane = slim_nil;
#endif
#endif
#endif
	TPWSContext *pws_context = slim_nil;
	TAWSPane pws_pane;
	TPLPlate capturing, target_parent;
	TPLPlate target = slim_nil;
	slim_bool ret;
	TAWSEventListener listener;
	slim_bool is_child_pane;

	ret = slim_false;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	slim_memset(&listener, 0, sizeof(TAWSEventListener));
	
#ifdef SLIM_CONFIG_USE_PLATE
	pws_context = TBrowserWindow_GetPWSContext(ipanel->bw);
	pws_pane = TPWSContext_GetPWSPaneByXY(pws_context, in_x, in_y);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPWSPane_GetBrowserPane(pws_pane);
#else
	brpane = TPWSPane_GetBrowserPane(pws_pane);
#endif
#else
	brpane = TBrowserWindow_RootPane(ipanel->bw)
#endif

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef EBL_USE_EVENTLISTENER
	slim_memcpy(&listener, &ipanel->fAWSEventListenerMouse, sizeof(TAWSEventListener));
#else
	TAWSPaneEventListener_Initialize(&listener, brpane);
#endif
	capturing = PLEvent_GetCapturing(&listener);
	if (capturing)
	{
		if (TPLPlate_IsPane(capturing))
		{
			target_parent = capturing;
			target = slim_nil;
		}
		else
		{
			target_parent = TPLPlate_GetParent(capturing);
			target = capturing;
		}
		SLIM_ASSERT(TPLPlate_IsClassId(target_parent, PLATE_CLASSID_PANE));
		is_child_pane = (TPLPane_IsRoot(target_parent)) ? slim_false : slim_true;
	}
	else
	{
		is_child_pane = slim_false;
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
		target = PLEvent_GetTargetByXY(&listener, in_x, in_y, slim_false);
#else
		target = PLEvent_GetTargetByXY(&listener, in_x, in_y);
#endif
		SLIM_ASSERT(target);
		if (TPLPlate_IsPane(target)) 
		{
			if (!TPLPane_IsRoot(target)) 
			{
				is_child_pane = slim_true;
			}
		}
	}
	if(!is_child_pane)
	{
		if(target && (PLATE_CLASSID_SCROLLBAR == TPLPlate_GetClassId(target)))
			ret = slim_true;
	}
	TAWSEventListener_Finalize(&listener);
#endif

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

	return ret;
}


static void 
EBL_HandleSwiftNavi(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI

	sEBL		*iself;
	sEBLPanel	*ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if ((in_x) || (in_y > 0))
	{
		switch (in_event_type)
		{
			case SLIM_EVENT_MOUSEDOWN:
			{
				iself->swiftX = in_x;
				iself->swiftY = in_y;
				if(EBL_ScrollBarIsMouseDown(self, in_x, in_y))
				{
					iself->fSwiftActive = slim_false;
				}
				else
				{
					iself->fSwiftActive = slim_true;
				}
				break;
			}
			case SLIM_EVENT_MOUSEUP:
			case SLIM_EVENT_MOUSEMOVE:
			{
				if (iself->fSwiftActive )/*&& !EBL_ScrollBarIsDragging(self, in_x, in_y))*/
				{
					slim_int dx = 0, dy = 0;
					slim_int acclerate_limit = 0;
					
					dx = iself->swiftX - in_x;
					dy = iself->swiftY - in_y;
					acclerate_limit = iself->fAcclerateLimit;

					if (acclerate_limit <= 0)
					{
						acclerate_limit = EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;
					}
					
					if (SLIM_ABS(dx) > iself->fStartMovePix || SLIM_ABS(dy) > iself->fStartMovePix)
					{
						TBrowserLib_SwiftNaviAccelerate(iself->browserLib, ipanel->bw, dx/acclerate_limit, dy/acclerate_limit);
					}
					else
					{
						if (TBrowserLib_SwiftNaviIsActive(iself->browserLib))
						{
							TBrowserLib_SwiftNaviBrake(iself->browserLib);
						}
					}	
				}

				if (SLIM_EVENT_MOUSEUP == in_event_type)
				{
					iself->fSwiftActive = slim_false;
				}
				break;
			}
			default:
			{
				break;
			}
		}
	}

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

#endif
}

static void 
EBL_HandleSmoothDrag(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI

	sEBL	*iself;

	iself = slim_handle_lock(self);

	switch (in_event_type)
	{
		case SLIM_EVENT_MOUSEMOVE:
		{
			slim_int dx, dy;
			
			if (iself->fSmoothDragActive)/* && !EBL_ScrollBarIsDragging(self, in_x, in_y))*/
			{
				if (iself->fSmoothDragActive)
				{
					dx = iself->fSmoothDragStartX - in_x;
					dy = iself->fSmoothDragStartY - in_y;
					iself->fSmoothDragStartX = in_x;
					iself->fSmoothDragStartY = in_y;

					if (iself->fSmoothDragDestX != in_x || iself->fSmoothDragDestY != in_y)
					{
						sEBLPanel	*sPanel;

						sPanel = slim_handle_lock(iself->currentpanel);
						iself->fSmoothDragDestX = in_x;
						iself->fSmoothDragDestY = in_y;
						SLIM_DP(("smooth drag in_x=%d, in_y=%d, dx=%d, dy=%d", in_x, in_y, dx, dy));
						EBLPanel_scrollBy(iself->currentpanel, dx, dy);
#ifdef SLIM_CONFIG_USE_PLATE
						if (TBrowserWindow_IsPlateMode(sPanel->bw)) {
							TPWSContext_NotifyUpdate(sPanel->bw->fPlateWindowContext);
						}
#endif
						slim_handle_unlock(iself->currentpanel);
					}
				}
			}
			/*
			else
			{
				iself->fSmoothDragActive = slim_false;
			}*/

			break;
		}
		case SLIM_EVENT_MOUSEDOWN:
		{
			if(EBL_ScrollBarIsMouseDown(self, in_x, in_y))
			{
				iself->fSmoothDragActive = slim_false;
			}
			else
			{
				iself->fSmoothDragActive = slim_true;
			}
			iself->fSmoothDragStartX = in_x;
			iself->fSmoothDragStartY = in_y;
			iself->fSmoothDragDestX = in_x;
			iself->fSmoothDragDestY = in_y;

			break;
		}
		case SLIM_EVENT_MOUSEUP:
		{
			iself->fSmoothDragActive = slim_false;
			break;
		}
		default:
			break;
	}

	slim_handle_unlock(self);

#endif
}

static void 
EBL_HandleSmartNavi(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI

	slim_int dx = 0;
	slim_int dy = 0;
	sEBL		*iself;
	sEBLPanel	*ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	switch (in_event_type)
	{
		case SLIM_EVENT_MOUSEMOVE:
		{
			if (iself->fSmoothDragActive)/*&& !EBL_ScrollBarIsDragging(self, in_x, in_y))*/
			{
				if (iself->fSmoothDragActive)
				{
					dx = iself->fSmoothDragStartX - in_x;
					dy = iself->fSmoothDragStartY - in_y;
					iself->fSmoothDragStartX = in_x;
					iself->fSmoothDragStartY = in_y;

					if (iself->fSmoothDragDestX != in_x || iself->fSmoothDragDestY != in_y)
					{
						sEBLPanel	*sPanel;


						iself->fSmoothDragDestX = in_x;
						iself->fSmoothDragDestY = in_y;

						if (!iself->fSwiftActive)
						{
							sPanel = slim_handle_lock(iself->currentpanel);
							EBLPanel_scrollBy(iself->currentpanel, dx, dy);
	#ifdef SLIM_CONFIG_USE_PLATE
							if (TBrowserWindow_IsPlateMode(sPanel->bw)) {
								TPWSContext_NotifyUpdate(sPanel->bw->fPlateWindowContext);
							}
	#endif					slim_handle_unlock(iself->currentpanel);
						}
					}
				}
			}
			else
			{
				iself->fSmoothDragActive = slim_false;
				iself->fSwiftActive = slim_false;
			}
			break;
		}
		case SLIM_EVENT_MOUSEDOWN:
		{
			if(EBL_ScrollBarIsMouseDown(self, in_x, in_y))
			{
				iself->fSmoothDragActive = slim_false;
			}
			else
			{
				iself->fSmoothDragActive = slim_true;
			}
			iself->fSmoothDragStartX = in_x;
			iself->fSmoothDragStartY = in_y;
			iself->fSmoothDragDestX = in_x;
			iself->fSmoothDragDestY = in_y;

			iself->swiftX = in_x;
			iself->swiftY = in_y;

			iself->fSmartNaviTickTime = slimGetTickCountPeer();

			if (iself->fSwiftActive)
			{
				if (TBrowserLib_SwiftNaviIsActive(iself->browserLib))
				{
					TBrowserLib_SwiftNaviBrake(iself->browserLib);
				}
				iself->fSwiftActive = slim_false;
			}
			break;
		}
		case SLIM_EVENT_MOUSEUP:
		{
			slim_int time_count = slimGetTickCountPeer();
			slim_int time_gap = time_count - iself->fSmartNaviTickTime;
			slim_int acclerate_limit = 0;

			if (iself->fSmartNaviStartTime <= 0)
			{
				iself->fSmartNaviStartTime = EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME;
			}
	
			if (time_gap < iself->fSmartNaviStartTime && !EBL_ScrollBarIsDragging(self, in_x, in_y))
			{
				/* start swift navigation */
				dx = iself->swiftX - in_x;
				dy = iself->swiftY - in_y;
				acclerate_limit = (iself->fAcclerateLimit>0) ? iself->fAcclerateLimit : EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;

				if (0 != dx || 0 != dy)
				{
					TBrowserLib_SwiftNaviAccelerate(iself->browserLib, ipanel->bw, dx/acclerate_limit, dy/acclerate_limit);
					iself->fSwiftActive = slim_true;
				}
			}
			else
			{
				iself->fSwiftActive = slim_false;
			}

			iself->fSmoothDragActive = slim_false;
			break;
		}
		default:
			break;
	}

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);

#endif
}
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */

#ifdef SLIM_CONFIG_USE_SVG

static TSVGTextDrawFont NFTextDraw_FindFontProc(TSVGTextDraw* self,
												TSVGTextDrawContext in_ctx,
												slim_char* in_family,
												TFontStyle* in_style,
												slim_int in_charset,
												slim_int *out_actual_font_size)
{
#ifdef SLIM_CONFIG_USE_PLATE
	TBrowserPane* pane;
	TBrowserWindow* window;
	TFontDatabase *db;
	TFontDatabaseFont* db_font;
	slim_int sz;
	pane   = (TBrowserPane*)in_ctx;

	window  = TBrowserPane_BrowserWindow(pane);
	db = TBrowserPane_AWSFontDatabase(pane);
	sz = TFontDatabase_GetActualFontSize(db, pane, in_style->fFontSize);
	db_font = TFontDatabase_FindFont(db, in_family, in_style, sz, in_charset);
	*out_actual_font_size = sz;
	return (TSVGTextDrawFont)TBrowserPane_AWSFindFont(pane, db_font, sz, in_family, in_style, in_charset);
#else
	TBrowserPane* pane;
	TBrowserWindow* window;
	TFontDatabaseFont* db_font;
	slim_int sz;
	pane   = (TBrowserPane*)in_ctx;

	window  = TBrowserPane_BrowserWindow(pane);
	sz = TFontDatabase_GetActualFontSize(window->fAWSInterface->fFontDatabase, pane, in_style->fFontSize);
	db_font = TFontDatabase_FindFont(window->fAWSInterface->fFontDatabase, in_family, in_style, sz, in_charset);
	*out_actual_font_size = sz;
	return (TSVGTextDrawFont)TBrowserPane_AWSFindFont(pane, db_font, sz, in_family, in_style, in_charset);
#endif
}

static void 
NFTextDraw_ForgetFontProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font)
{
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	TBrowserPane_AWSForgetFont(pane, (TAWSFont)in_font);
}

static void
NFTextDraw_GetFontMetricsProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_int in_actual_font_size, TFontMetrics *out_metrics)
{
	TFontMetricsInfo info;
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	TBrowserPane_AWSGetFontMetricsInfo(pane, (TAWSFont)in_font, &info);

	out_metrics->fAscent  = info.fAscent;
	out_metrics->fDescent = info.fDescent;
	if (info.fHeight >= 0)
		out_metrics->fHeight = info.fHeight;
	else
		out_metrics->fHeight = in_actual_font_size;
	/* SVG does not use these */
	out_metrics->fMinWidth = out_metrics->fMaxWidth = 0; 
}



static slim_int
NFTextDraw_GetTextWidthProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TSVGTextDrawFont in_font, slim_char* in_s, slim_int in_len, slim_int in_charset)
{
	TBrowserPane* pane;
	pane = (TBrowserPane*)in_ctx;

	return TBrowserPane_AWSGetCharsWidth(pane, (TAWSFont)in_font, in_s, in_len, in_charset);
}

void nf3_DrawScreenText(TAWSPane in_pane, void* out_bitmap, slim_int in_rowbytes, slim_int in_pixmap_type, slim_int in_x, slim_int in_y, slim_char* in_text, slim_int in_len, TColor in_color, TAWSFont in_font, TRect *in_clip_rect, slim_int in_charset);

static void
NFTextDraw_DrawTextToPixelMapProc(TSVGTextDraw* self, TSVGTextDrawContext in_ctx, TWWWPixelMap *out_pixmap, TSVGTextDrawFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{
	TBrowserPane	*pane;
	TRect			r, dest_r;
	void			*bitmap;
	slim_int		rowbytes;
	slim_int		pixmap_type;
	slim_opaque		context = (slim_opaque)1;

	pane = (TBrowserPane*)in_ctx;

#ifdef SLIM_CONFIG_USE_PLATE

	pixmap_type = out_pixmap->fPixelMapType;
	TRect_SetXYWH(&r, in_x, in_y, in_width, in_height);
	TRect_SetXYWH(&dest_r, 0, 0, out_pixmap->fWidth, out_pixmap->fHeight);
	TRect_IntersectRect(&r, &dest_r, &r);
	rowbytes = out_pixmap->fRowBytes;
	bitmap = TWWWPixelMap_LockPixel(out_pixmap, slim_nil, slim_nil);

	waveDrawScreenTextPeer(context, bitmap, rowbytes, in_x, in_y, in_s, in_len, in_color, WAVE_PWS_AWSFONT_TO_WAVEFONT(in_font), &r);
 
	TWWWPixelMap_UnlockPixel(out_pixmap);
#else
	/* SMIL_DrawTextToPixelMap(TBrowserPane_AWSPane(pane), out_pixmap, (TAWSFont)in_font, in_s, in_len, in_charset, in_x, in_y, in_width, in_height, in_color); */
#endif
}

void EBL_setSVGCallbacks(hEBL self)
{
	sEBL	*iself;

	iself = slim_handle_lock(self);

	slim_memset(&iself->fSVGPref, 0, sizeof(TNFTextDraw));
	iself->fSVGTextDraw.fBase.fFindFontProc = NFTextDraw_FindFontProc;
	iself->fSVGTextDraw.fBase.fForgetFontProc = NFTextDraw_ForgetFontProc;
	iself->fSVGTextDraw.fBase.fGetTextWidthProc = NFTextDraw_GetTextWidthProc;
	iself->fSVGTextDraw.fBase.fGetFontMetricsProc = NFTextDraw_GetFontMetricsProc;
	iself->fSVGTextDraw.fBase.fDrawTextToPixelMapProc = NFTextDraw_DrawTextToPixelMapProc;

	slim_handle_unlock(self);
}

#endif /* SLIM_CONFIG_USE_SVG */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
static void
EBL_externalAddFavorite(slim_opaque in_userdata, slim_char *in_url, slim_int in_url_len, slim_char *in_title, slim_int in_title_len, slim_int in_charset)
{
}

static slim_int
EBL_externalBindNotifyNew(TBrowser *in_browser, TBrowserPane *in_pane, slim_opaque *out_userdata)
{
	return SLIM_E_OK;
}

static void
EBL_externalBindNotifyDelete(slim_opaque in_userdata)
{
}

static void 
EBL_setDOMExternalInterface(TDOMBindExternalInterface *out_external_if)
{
	slim_memset(out_external_if, 0, sizeof(TDOMBindExternalInterface));
	out_external_if->fNotifyNewProc = EBL_externalBindNotifyNew;
	out_external_if->fNotifyDeleteProc = EBL_externalBindNotifyDelete;
	out_external_if->fAddFavoriteProc = EBL_externalAddFavorite;
}
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */


static void EBL_notifyVPState(TBrowserLib *self, TBrowserWindow *in_window,
								   slim_int in_x, slim_int in_y, slim_int in_shape,
								   slim_bool in_show)
{
	hEBL								ebl = 0;
	sEBL								*iebl = slim_nil;
	hEBLPanel							panel = 0;
	EBL_onVirtualPointerStateInfoType	proc = 0;

	ebl = (hEBL)self->fUserData;
	panel = (hEBLPanel)in_window->fUserData;

	if (ebl)
	{
		iebl = slim_handle_lock(ebl);
		proc = iebl->virtualpointerproc;

		if (proc)
		{
				(*proc)(panel, iebl->virtualpointerproc_arg, in_window, in_x, in_y, in_shape, in_show);	
		}

		slim_handle_unlock(ebl);
	}
}

void EBL_recoverMemory(TBrowserMain *in_self, slim_int in_flag)
{
	sEBL* iself;
	EBL_onRecoverMemoryType proc;
	void* proc_arg;
	TBrowserLib *lib;

	lib = (TBrowserLib *)in_self->fUserData;
	iself = (sEBL *)slim_handle_lock((slim_handle)lib->fUserData);
	proc = iself->recoveryproc;
	proc_arg = iself->recoveryproc_arg;
	if (proc)
	{
		(*proc)(proc_arg,in_flag);
	}

	slim_handle_unlock((slim_handle)lib->fUserData);
}

#ifdef STB_PATCHES_123
slim_int EBL_loadFileToBuffer(hEBL self, slim_char* in_file,
											slim_char *out_buffer,
											slim_int *inout_buffer_len)
{
	slim_int		ret = SLIM_E_OK;
	slim_int		filehandle;
	slim_int		iPartRead = -1, bufSize = 512, iRead = 0;
	slim_byte		*buffer = slim_nil;
	slim_byte		*buffer2 = slim_nil;
	slim_bool		allocated = slim_false;

	filehandle = slimFileOpenPeer(in_file, SLIM_STREAM_READ);
	if (filehandle != 0)
	{
		if (out_buffer)
		{
			/* buffer was already allocated */
			buffer = out_buffer;
			bufSize = *inout_buffer_len;
		}
		else
		{
			/* buffer was not allocated, just deliver length of file */
			buffer = (slim_char *)slim_memory_alloc(bufSize);
			allocated = slim_true;
		}

		if (buffer)
		{
			iPartRead = 1;
			while (iPartRead > 0)
			{
				iPartRead = slimFileReadPeer(filehandle, buffer + iRead, bufSize - iRead);
				iRead += iPartRead;

				if (iRead == bufSize && allocated)
				{
					bufSize += 1024;
					buffer2 = slim_memory_realloc(buffer, bufSize);
					buffer = buffer2;

					if (!buffer)
					{
						/* no memory */
						ret = SLIM_E_GENERIC;
						break;
					}
				}
			}

			/* Free memory if allocted */
			if (allocated && buffer)
			{
				slim_memory_free(buffer);
			}
		}

		slimFileClosePeer(filehandle);
	}

	if (inout_buffer_len)
	{
		*inout_buffer_len = iRead;
	}
	
	return ret;
}

slim_int EBL_getFileLength(hEBL self, slim_char *in_file)
{
	slim_int	length = 0;

#if 0/*ifdef SLIM_CONFIG_ENABLE_FILESYSTEM_PEER*/

	slim_stat		fileStat;
	slim_memset(&fileStat, 0, sizeof(slim_stat));
	slimFileSystemStatPeer(in_file, &fileStat);

	if (fileStat.fSize > 0)
	{
		length = fileStat.fSize;
	}

#else
	
	slim_int ret = SLIM_E_OK;

	ret = EBL_loadFileToBuffer(self, in_file, slim_nil, &length);

	if (ret != SLIM_E_OK)
	{
		/* error occurs */
		length = 0;
	}

#endif	

	return length;
}

#else /* !STB_PATCHES_123 */
slim_int EBL_Settings_loadFileToBuffer(hEBL self, slim_char* in_file,
											slim_char *out_buffer,
											slim_int *inout_buffer_len)
{
	slim_int		ret = SLIM_E_OK;
	slim_int		filehandle;
	slim_int		iPartRead = -1, bufSize = 512, iRead = 0;
	slim_byte		*buffer = slim_nil;
	slim_byte		*buffer2 = slim_nil;
	slim_bool		allocated = slim_false;

	filehandle = slimFileOpenPeer(in_file, SLIM_STREAM_READ);
	if (filehandle != 0)
	{
		if (out_buffer)
		{
			/* buffer was already allocated */
			buffer = out_buffer;
			bufSize = *inout_buffer_len;
		}
		else
		{
			/* buffer was not allocated, just deliver length of file */
			buffer = (slim_char *)slim_memory_alloc(bufSize);
			allocated = slim_true;
		}

		if (buffer)
		{
			iPartRead = 1;
			while (iPartRead > 0)
			{
				iPartRead = slimFileReadPeer(filehandle, buffer + iRead, bufSize - iRead);
				iRead += iPartRead;

				if (iRead == bufSize && allocated)
				{
					bufSize += 1024;
					buffer2 = slim_memory_realloc(buffer, bufSize);
					buffer = buffer2;

					if (!buffer)
					{
						/* no memory */
						ret = SLIM_E_GENERIC;
						break;
					}
				}
			}

			/* Free memory if allocted */
			if (allocated && buffer)
			{
				slim_memory_free(buffer);
			}
		}

		slimFileClosePeer(filehandle);
	}

	if (inout_buffer_len)
	{
		*inout_buffer_len = iRead;
	}
	
	return ret;
}

slim_int EBL_getFileLength(hEBL self, slim_char *in_file)
{
	slim_int	length = 0;

#ifdef SLIM_CONFIG_ENABLE_FILESYSTEM_PEER

	slim_stat		fileStat;
	slim_memset(&fileStat, 0, sizeof(slim_stat));
	slimFileSystemStatPeer(in_file, &fileStat);

	if (fileStat.fSize > 0)
	{
		length = fileStat.fSize;
	}

#else
	
	slim_int ret = SLIM_E_OK;

	ret = EBL_Settings_loadFileToBuffer(self, in_file, slim_nil, &length);

	if (ret != SLIM_E_OK)
	{
		/* error occurs */
		length = 0;
	}

#endif	

	return length;
}
#endif /* STB_PATCHES_123 */

#ifdef STB_PATCHES_132
void EBL_SetPluginsFocusable( hEBL self )
{
	TBrowser* browser = NULL;
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	if ( iself && iself->browserLib )	
		browser = iself->browserLib->fBrowser;

	if ( browser )
	{ 
#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH
#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES
		/*	This Flag has to be set after the Plug-in registration: TNSPlugin_RegisterXXXXClass() */
		browser->fPageDepotClass.fFlag |= SLIM_DEPOT_ENABLE_PLUGIN_TABBABLE;
#else
		TBrowser_Sup_EnablePluginFocus(browser);
		TBrowser_Sup_EnableUnsupportedPluginNotification(browser);

#endif /* SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES */
#endif /* SLIM_CONFIG_USE_CUSTOM_PLUGINFH */ 
	}
	slim_handle_unlock(self);
}
#endif /* STB_PATCHES_132 */


#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
slim_bool TDOMExt_RegisterPlugins(TNSPlugin *self);
#endif
#endif /* SLIM_CONFIG_USE_HBBTV */

/*****************************************************************************
 *	API
 *****************************************************************************/
hEBL EBL_initialize(void* pd, EBL_onSetTimerType timerproc,
							 void* timerprocarg,
							 EBL_onCommandType precommandproc,
							 EBL_onCommandType postcommandproc,
							 sEBLEnvironmentPrefs in_envPrefs,
							 void* in_arg)
{
	sEBL					*iself;
	hEBL					self = slim_nil;
	void						*heap = slim_nil;
	TRect						rect;
	TWnd						desktop;
	slim_int					pixelmap_type, pixelmap_typeA;
	TPWSGlobalContext			*pws_gctx;
	slim_bool					wirelessprofile = slim_false;
	TBrowserPrefSet				browserSet;
	sEBLPrefSet			EBLSet;
	slim_int					retIni = SLIM_E_GENERIC;
	slim_int					retInit = SLIM_E_GENERIC;
	slim_bool					ret = slim_false;
	slim_bool					heapAllocated = slim_false;
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	TDOMBindExternalInterface external_if;
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
#ifdef STB_PATCHES_172
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	TBrowserPref	pref;
#endif /*SLIM_CONFIG_USE_USERSCRIPT*/
#endif /*STB_PATCHES_172*/
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE

	if (in_envPrefs.heap)
	{
		if (in_envPrefs.heapSize > 0)
		{
			heap = in_envPrefs.heap;
		}
	}
	else
	{
		if (in_envPrefs.heapSize <= 0)
		{
			in_envPrefs.heapSize = 5 * 1024 * 1024;
		}
		if (in_envPrefs.mallocProc)
		{
			heap = in_envPrefs.mallocProc(in_envPrefs.heapSize);
			heapAllocated = slim_true;
		}
	}

	if (slim_nil != heap)
	{
#endif
		wirelessprofile = in_envPrefs.wirelessProfile;

		ret = EBL_initSlimWave(heap, in_envPrefs);
		if (ret)
		{
			self = slim_handle_alloc(sizeof(sEBL));
		}

		if (slim_nil != self)
		{
			iself = (sEBL *)slim_handle_lock(self);

			/* Tidy up EBL structure */
			slim_memset((void *)iself, 0, sizeof(sEBL));

			slim_memcpy((void *)&iself->envSettings, (void *)&in_envPrefs, sizeof(sEBLEnvironmentPrefs));
			iself->fEBLState = EBL_E_STATE_RUNNING;
			iself->fBrowserHeap = heap;
			iself->fHeapAllocated = heapAllocated;

			/* initialization of platform dependent stuff */
			EBLPorting_initialize(pd);
			waveGetPixelMapTypePeer((void *)1, &pixelmap_type, &pixelmap_typeA);

			iself->iIsMemmapOptional = in_envPrefs.memmap_optional;

			retInit = EBL_initInstance(self, pixelmap_type, pixelmap_typeA);
			if (SLIM_E_OK == retInit)
			{
				/* Change WML functions to use EBL WML procs */
#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_PWSPATCH
				iself->fAWSInterface.fWMLDoButtonAddProc = EBL_WMLDoButtonAdd;
				iself->fAWSInterface.fWMLDoButtonRemoveAllProc
														 = EBL_WMLDoButtonRemoveAll;

				/* set static EBL functions */
				iself->fAWSInterface.fNotifyFocusProc = EBL_NotifyFocus;
#ifdef WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR
				iself->fAWSInterface.fSetCursorProc = EBL_SetCursor;
#endif /* WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR */
#endif /* SLIM_CONFIG_USE_PWSPATCH */
#endif /* SLIM_CONFIG_USE_PLATE */
				iself->fScrollPositionProc = EBL_NotifyScrollPosition;

				iself->mallocproc = in_envPrefs.mallocProc;
				iself->freeproc = in_envPrefs.freeProc;
#ifdef SLIM_CONFIG_MOD_MEMORY
				iself->reallocproc = in_envPrefs.reallocProc;
#endif
				iself->settimerproc = timerproc;
				iself->settimerprocarg = timerprocarg;
				iself->precallback = precommandproc;
				iself->postcallback = postcommandproc;
				iself->callback_arg = in_arg;
				iself->fWirelessProfile = wirelessprofile;
				iself->fUpdateURLTitle = slim_false;
				iself->fSaveProgress = 0;

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
				iself->fSwiftNaviType = EBL_E_SWIFTNAVI_TYPES;
				iself->fSwiftActive = slim_false;
				iself->fSmoothDragActive = slim_false;
#endif

#ifdef EBL_USE_JAVASCRIPT_EXT
				iself->fNF3JSExtClassFactory.fClassArray = slim_nil;
#endif

				/* Initialize EBL event queue list */
				EBLList_initialize(&iself->fEBLEventQueueList, sizeof(TEvent));
				
				/* Initialize EBL white files list */
				EBLList_initialize(&iself->fEBLWhiteFilesPagesList, sizeof(TURLString));

				/* Initialize EBL panel list */
				EBLList_initialize(&iself->fEBLPanelList, sizeof(hEBLPanel));

				TWave_PaneCompo_SetClassStyle(&iself->fWave,
											  (TPaneCompoStyle *)&cSlim_PaneCompoStyle);


				/* create BrowserLib */
				iself->browserLib = EBL_createBrowserLib
									(self, &iself->browserView,
									 &(iself->browserFrame));
				
				if (iself->browserLib)
				{
					/* registering focus color callback */
					iself->browserLib->fBrowser->fPageEditorClass.fGetFocusColor
												= EBL_getFocusColorFocus;
#ifdef STB_PATCHES_102	/*use fix for NF 3.5*/
#ifdef EZB_USE_SDK_COMMON
					/* Load wave compo resources and skins */
					CommonUtil_LoadResources(&iself->fWave);
#endif
#ifdef EZB_USE_SDK_SOFTKEY
					TSoftkey_Initialize(&gSoftKey, &iself->fWave);
#endif
#ifdef EZB_USE_SDK_POPUP
					/* initializing dialogboxes pool : java alert/confirm etc. */
					TDialogBoxPool_Initialize(&(iself->fDialogBoxList), iself->browserLib);
#endif
#endif				/* end use fix for NF 3.5 */

					/* Set BrowserLib properties and callback functions */
					TBrowserLib_SetWakeUpCallBackProc(iself->browserLib,
													  EBL_WakeUpCallback);
					TBrowserLib_SetUIGuidanceProc(iself->browserLib,
												  NotifyUiGuidanceProc);

					iself->browserLib->fBrowser
						 ->fPageDepotClass.fCheckSpecialFileControlValueCallBack
						 = EBL_FileUploadCheckSpecialFile;
					
#ifdef SLIM_CONFIG_OBJECT_FOCUS		/*(wildcat 20100316)*/

#ifdef SDK_CONFIG_USE_POLYGON_FOCUS
					TBrowser_Sup_EnableFocusHighlight(iself->browserLib->fBrowser, slim_false);
#else /* SDK_CONFIG_USE_POLYGON_FOCUS */
	/*TBrowser_Sup_EnableFocusHighlight(iself->browserLib->fBrowser, slim_true);*/
	/*TBrowser_Sup_SetFocusColor(iself->browserLib->fBrowser, SDK_CONFIG_FOCUS_TEXT_COLOR, SDK_CONFIG_FOCUS_BACKGROUND_COLOR);*/
#endif /* SDK_CONFIG_USE_POLYGON_FOCUS */

#ifdef SDK_CONFIG_USE_UNSUPPORTED_PLUGIN
					TBrowser_Sup_EnableUnsupportedPluginNotification(iself->browserLib->fBrowser);
#endif
#ifdef SDK_CONFIG_USE_PLUGIN_FOCUS
#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH
#ifndef SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES
					TBrowser_Sup_EnablePluginFocus(iself->browserLib->fBrowser);
#endif /* !SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES */
#endif /* SLIM_CONFIG_USE_CUSTOM_PLUGINFH */
#endif
#ifdef SDK_CONFIG_USE_NETTV
					TBrowser_Sup_UseNetTV(iself->browserLib->fBrowser);
#endif

#endif  /*SLIM_CONFIG_OBJECT_FOCUS*/

#ifdef EBL_USE_DRAWATONCE
					iself->browserLib->fBrowser->fApp = self;
					iself->browserLib->fBrowser->fSyncCommandhandler = EBL_SyncCommand; 
#endif

#ifdef EBL_USE_JAVASCRIPT_EXT
					iself->browserLib->fBrowser->fStartJsExthandler = EBL_StartJSExtCommand;
#endif
					pws_gctx = iself->browserLib->fBrowser->fPlateGlobalContext;
					TPWSGlobalContext_FileSelectControl_SetEnterProc
					(pws_gctx, EBL_PlateFileSelectControl, (slim_opaque)self);

					TBrowserLib_SetProperty(iself->browserLib,
											BROWSERLIB_PROPERTY_MOVE_PAGE_SCROLL,
											(slim_opaque)50);
					TBrowserLib_SetProperty(iself->browserLib,
											BROWSERLIB_PROPERTY_MOVE_SCROLL, 
											(slim_opaque)50);

					TBrowserLib_SetUserData(iself->browserLib,
											(slim_opaque)self);
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
					TBrowserLib_PlateVP_SetNotifyPointerStatesProc(iself->browserLib,
																   EBL_notifyVPState);
#endif
					/* Avoid automatically opening of editor line
					   when getting focus */
					iself->browserLib->fBrowser->fJavaScriptClass.fDOMBindClass.fFlag
											|= SLIM_DOMBIND_NOENTERCONTROL_WHEN_FOCUS;

					/* Setup command handler */
					
					TBrowserCommandHandler_Initialize
					(&iself->browserLib->fBrowserCommandHandler,
					 iself->browserLib->fBrowser, EBL_coreCommandHandler,
					 (slim_opaque)self);

					TBrowserMain_SetDefaultCommandHandler
					(&iself->browserLib->fBrowserMain,
					 &iself->browserLib->fBrowserCommandHandler);

					/* Register memory recovery callback function */
					TBrowserMain_SetRecoverMemoryProc
					(&iself->browserLib->fBrowserMain, EBL_recoverMemory);

					/* Prepare progress functions */

					TBrowserMain_SetPreProgressProc
					(&iself->browserLib->fBrowserMain, EBL_preProgress);
					TBrowserMain_SetPostProgressProc
					(&iself->browserLib->fBrowserMain, EBL_postProgress);

					/* Enable horizontal scrollbars */
					TFocusHandler_SetNoHScroll
					((TFocusHandler *)&iself->browserLib->fDefaultFocusHandler,
					 slim_false);

					/* Redirect MAX Refresh Size */
					iself->browserLib->fMaxRefresh = 3;

					/* Push EBL handle into WAVE desktop for later use */
					desktop = TWave_ActiveDesktopWnd(&iself->fWave);
					TWnd_SetUserData(desktop,(slim_opaque)self);
					
#ifdef EBL_USE_WML
					/* Initialize WML functionality */
					if (wirelessprofile)
					{
						TBrowser_WP_Initialize(iself->browserLib->fBrowser,
											   slim_nil);
						TBrowser_SetWMLMaxLoopCount(iself->browserLib->fBrowser,
													10);
						WMLParser_IgnoreUnknowns
						(&iself->browserLib->fBrowser->fWMLParserClass, slim_true);
					}
#endif

					/* Enable window progress info */
					iself->browserLib->fBrowser->fBrowserFlag |=
					SLIM_BROWSER_FLAG_NOTIFY_WINDOWPROGRESSINFO;

					/* Register schemes */
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_HTTP,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fHTTPChannelClass);

					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_HTTPS,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fHTTPChannelClass);

					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_FILEP,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fFilepChannelClass);

					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_ABOUT,
					(TContentChannelClass *)&iself->browserLib->fBrowser->fAboutChannelClass);

#ifdef SLIM_CONFIG_USE_PICTP
					PictpChannel_SetDefaultPictogram(&iself->browserLib->fBrowser->fPictpChannelClass);
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_PICTP, 
					(TContentChannelClass *)&iself->browserLib->fBrowser->fPictpChannelClass);
#endif
					
#ifdef SLIM_CONFIG_USE_DATAP
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_DATAP, 
					(TContentChannelClass *)&iself->browserLib->fBrowser->fDatapChannelClass);
#endif

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
					TBrowser_RegisterChannel
						(iself->browserLib->fBrowser, SLIM_URL_SCHEME_DVB,
						(TContentChannelClass *)&iself->browserLib->fBrowser->fDVBChannelClass);
#endif

#ifdef SLIM_CONFIG_USE_WAP_EFI
					TBrowser_RegisterChannel
					(iself->browserLib->fBrowser, SLIM_URL_SCHEME_EFI,
					(TContentChannelClass *)&iself->browserLib->fBrowser
																.fEFIChannelClass);
#endif

#ifdef SLIM_CONFIG_USE_WAP_WTAI
					URLSchemeInfo_Register
					(&iself->browserLib->fBrowser->fURLSchemeInfoClass,
					 SLIM_T("wtai:"), SLIM_URL_SCHEMEFLAG_CONVERT_CHSET);
#endif

					/* Set pixelmap types */
					TBrowser_SetNativePixelMapType(iself->browserLib->fBrowser,
												   SLIM_WWWPIXMAP_RGB32, pixelmap_type);
					TBrowser_SetNativePixelMapType(iself->browserLib->fBrowser,
												   SLIM_WWWPIXMAP_ARGB32, pixelmap_typeA);
					
					/* Set JavaScript to standard mode */
					JS_SetStandardMode(&iself->browserLib->fBrowser->fJavaScriptCoreClass);

#ifdef EBL_USE_HARDCODED_CERTIFICATES
					/* Enable hardcoded certificates */
					WirelessSystem_CertificatesSetup(iself->browserLib->fBrowser);
#endif

					/* Select commands that will be sent to Browser Application */
					TBrowser_EnableRedirectDialog(iself->browserLib->fBrowser);
					TBrowser_EnableConnectDialog(iself->browserLib->fBrowser, EBL_ConnectCallback, (slim_opaque)TBrowserLib_Browser(iself->browserLib));
					TBrowser_EnableAuthDialog(iself->browserLib->fBrowser);
					TBrowser_EnableServerCertConfirmDialog(iself->browserLib->fBrowser);
					TBrowser_EnableClientCertSelectDialog(iself->browserLib->fBrowser);

					/* Initialize EBL modules */
#ifdef EBL_USE_DOWNLOADER
					EBLDownloader_initialize(&iself->fDownloader, self);
#endif
#ifdef EBL_USE_SCHEMEMANAGER
					EBLSchemeManager_initialize(&iself->fSchemeManager, self);
#endif
#ifdef SLIM_CONFIG_USE_SVG

					EBL_setSVGCallbacks(self);

					TNFSVGPluginPref_Initialize(&iself->fSVGPref);
					TNFSVGPluginPref_Set(&iself->fSVGPref, fSystemLanguage, String_NewSS(SLIM_T("ja,en"), 5));

					TNSPlugin_RegisterSVGClass(&iself->browserLib->fBrowser->fNSPlugin,
											   &iself->fSVGTextDraw.fBase, &iself->fSVGPref);

#endif
#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
					TDOMExt_RegisterPlugins(&iself->browserLib->fBrowser->fNSPlugin);/* TODO: #ifdef */
#endif
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef EBL_USE_SECUREFILE_MANAGER
					EBLSecureFileManager_initialize(self);
#endif
#ifdef EBL_USE_SETTINGS_MANAGER
					EBLSettingsManager_initialize(&iself->fSettingsManager, self);
#endif
#ifdef EBL_USE_BOOKMARK_MANAGER
					EBLBookmarkCategoryManager_initialize(&iself->fBookmarkManager, self);
#ifdef STB_PATCHES_138
 #ifdef EZB_USE_HISTORY_MANAGER
					iself->fHistoryManager = iself->fBookmarkManager;
 #endif /* EZB_USE_HISTORY_MANAGER */
#endif /* STB_PATCHES_138 */
#endif /*  EBL_USE_BOOKMARK_MANAGER */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
					if (!TStandardBrowser_3PN_Initialize((slim_opaque)self)) {
						TPluginManager_Finalize((TPluginManager *)(iself->fTpluginMgr));
						
					}
					if ( !Standard3PNPolling_Initialize((slim_opaque)self)) {
						Standard3PNPolling_Finalize((slim_opaque)self);
					}
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
					TBrowserLib_HookBrowserCommand(iself->browserLib, SLIM_BRCOMMAND_3PN_QUERY_SUBSCRIPTION, 
														(TBrowserLib_HookBrCmdProc)(StandardBrowser_CommandProc),
														(slim_opaque)self);
#endif

					/* Set preferences */
					TBrowserPrefSet_Initialize(&browserSet, 0);

					/* Default values */
#ifdef STB_PATCHES_139
					TBrowserPrefSet_Set(&browserSet, fMaxActiveDecoders, 2);
#else
					TBrowserPrefSet_Set(&browserSet, fMaxActiveDecoders, 1);
#endif
					TBrowserPrefSet_Set(&browserSet, fCanvasMarginWidth, 10);
					TBrowserPrefSet_Set(&browserSet, fCanvasMarginHeight, 15);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_top, 19);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_right, 30);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_bottom, 19);
					TBrowserPrefSet_Set(&browserSet, fBlockquoteMargin_left, 30);
					TBrowserPrefSet_Set(&browserSet, fMaxImageWidth, 0); /* 0 means don't resize */
					TBrowserPrefSet_Set(&browserSet, fMaxImageHeight, 0); /* 0 means don't resize */
					TBrowserPrefSet_Set(&browserSet, fI18NRequestedCharSet, SLIM_CHARSET_UNKNOWN);
					TBrowserPrefSet_Set(&browserSet, fI18NArchLangSet, SLIM_I18N_LANGSET_UNIVERSAL);
					TBrowserPrefSet_Set(&browserSet, fI18NAutoDetectLangSet, SLIM_I18N_LANGSET_JAPANESE);
					TBrowserPrefSet_Set(&browserSet, fSingleSelectDefaultSize, 1);
					TBrowserPrefSet_Set(&browserSet, fMultipleSelectDefaultSize, 4);
					TBrowserPrefSet_Set(&browserSet, fTextareaRows, 4);
					TBrowserPrefSet_Set(&browserSet, fTextareaCols, 20);
					TBrowserPrefSet_Set(&browserSet, fRunJavaScript, slim_true);
					TBrowserPrefSet_Set(&browserSet, fFocusOutlineWidth, 3);
					TBrowserPrefSet_Set(&browserSet, fFocusOutlineWidthForControl, 3);
					TBrowserPrefSet_Set(&browserSet, fFocusOutlineWidthForIFrame, 3);
					TBrowserPrefSet_Set(&browserSet, fQueryRequestInclMask, SLIM_FLAG_NONE);
					TBrowserPrefSet_Set(&browserSet, fUseProxy, slim_false);
					TBrowserPrefSet_Set(&browserSet, fRunJavaScript, slim_true);

					EBL_initializeEBLPrefSet(&EBLSet, 0);

					/* Load Ini-File */
#ifdef EBL_LOAD_INI_FILE_AUTOMATICALLY
					if (in_envPrefs.iniPath)
					{
						TBrowserPrefSet_Initialize(&browserSet, 0);
						retIni = EBL_readIniFile(self, &browserSet, &EBLSet,
													  in_envPrefs.iniPath);	
					}
#endif
#ifdef SLIM_CONFIG_OBJECT_FOCUS 	/*wildcat 20100309 for object & plugin inclusion set*/
					if(0 == browserSet.fPref.fQueryRequestInclMask)
						TBrowserPrefSet_Set(&browserSet, fQueryRequestInclMask, 
											SLIM_BRWIN_QUERY_REQINCL_IMAGE 
											| SLIM_BRWIN_QUERY_REQINCL_EXT_CSS 
											| SLIM_BRWIN_QUERY_REQINCL_EXT_SCRIPT 
											| SLIM_BRWIN_QUERY_REQINCL_NSP_STREAM 
											| SLIM_BRWIN_QUERY_REQINCL_OBJECT);

#endif


#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
#ifdef EBL_USE_SETTINGS_MANAGER
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_PROCESSCYCLE, (slim_opaque)EBLSet.fPref.fSwiftNaviProcessCycle);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FIRSTVELOCITY, (slim_opaque)EBLSet.fPref.fSwiftNaviFirstVelocity);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FRICTION, (slim_opaque)EBLSet.fPref.fSwiftNaviFriction);
					iself->fStartMovePix = EBLSet.fPref.fSwiftNaviStartMovePixel;
					iself->fAcclerateLimit = EBLSet.fPref.fSwiftNaviAccelerateLimit;
					iself->fSmartNaviStartTime = EBLSet.fPref.fSmartNaviStartTime;
#else
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_PROCESSCYCLE, EBL_C_SWIFTNAVI_DEFAULT_PROCESSCYCLE);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FIRSTVELOCITY, EBL_C_SWIFTNAVI_DEFAULT_FIRST_VELOCITY);
					TBrowserLib_SetProperty(iself->browserLib, BROWSERLIB_PROPERTY_SWIFTNAVI_FRICTION, EBL_C_SWIFTNAVI_DEFAULT_FRICTION);
					iself->fStartMovePix = EBL_C_SWIFTNAVI_DEFAULT_START_MOVE_PIX;
					iself->fAcclerateLimit = EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT;
					iself->fSmartNaviStartTime = EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME;
#endif					
#endif
					

#ifdef EBL_USE_WEBDATA_MANAGER
					TWebDataManager_Initialize(&iself->fWebDataManager);
					WebDataManager_SetDataChangedProc(&iself->fWebDataManager,(slim_opaque)self,EBL_webdataChangedProc);
					WebDataManager_SetCryptProc(&iself->fWebDataManager,
						EBL_webdataHashProc,
						EBL_webdataEncodeProc,
						EBL_webdataDecodeProc);
					
					EBL_webdataDeserialize(self);
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
                                        EBL_activatePrefSets(self, &browserSet, &EBLSet, slim_nil);
#else                                        
					EBL_activatePrefSets(self, &browserSet, &EBLSet);
#endif /*SLIM_CONFIG_USE_HBBTV*/
					EBL_finalizeEBLPrefSet(&EBLSet);
					TBrowserPrefSet_Finalize(&browserSet);
					/* Activate browser frame */
					TBrowserCompo_Activate(iself->browserFrame);

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
					EBL_setDOMExternalInterface(&external_if);
					TBrowser_SetDOMExternalInterface(EBL_getBrowser(self), &external_if);
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
					/* LP_DEBUG: if set the browser will delete also the content not only the decoded pixmaps
					for the swapped images i.e. images that are not used anywhere on the page anymore */
					EBL_getBrowser(self)->fPageDepotClass.fFlag |= SLIM_DEPOT_DELETE_IMAGE_CONTENT;
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
					StandardBrowser_InquiryCapability();
					StandardBrowser_CEAChangeUserAgent(iself->browserLib,slim_nil);
#endif /* CE-HTML Extension */

					/* Start main loop */
					TBrowserMain_Run(&iself->browserLib->fBrowserMain);

					slim_handle_unlock(self);
					TRect_SetXYXY(&rect,0,0,0,0);
					EBL_setPanZoomInfo(self,slim_false,&rect);

#ifdef STB_PATCHES_132
					EBL_SetPluginsFocusable( self );
#endif /* STB_PATCHES_132 */
#ifdef STB_PATCHES_172
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	EBL_getSettingsSnapshot(self, &pref, slim_nil);
	if (pref.fUserScriptURL)
	{
		slim_char* url = TString_Lock(pref.fUserScriptURL);
		if (url){
			TBrowser_SetUserScriptURL(EBL_getBrowser(self), url, slim_strlen(url), SLIM_CHARSET_US_ASCII, SLIM_FLAG_NONE);
		}
		TString_Unlock(pref.fUserScriptURL);
	}
#endif /* SLIM_CONFIG_USE_USERSCRIPT */
#endif /*STB_PATCHES_172*/
				} /* create BrowserLib successful*/
				else
				{
					EBL_finalize(self, slim_nil);
					self = slim_nil;
				}
			
			} /* EBL_initInstance successful*/
			else
			{
				EBL_finalize(self, slim_nil);
				self = slim_nil;
			}
		}

#ifdef SLIM_CONFIG_USE_WAP_EFI
		EBLefi = self;
#endif

#ifdef STB_JS_DEBUG_MSG_IN_EBLLIB
	{
	(&(EBL_getBrowser(self))->fJavaScriptCoreClass)->fPrintfProc = nf3_js_debug_printf;
	(&(EBL_getBrowser(self))->fJavaScriptCoreClass)->fDebugProc = nf3_js_debug_info;
	}
#endif /*STB_JS_DEBUG_MSG_IN_EBLLIB*/

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	}
#endif

	return self;
}

#ifdef SLIM_CONFIG_USE_HBBTV
void EBL_deleteAllPanels(hEBL self)
{
	sEBL			*iself = slim_nil;
	slim_pix			pix = 0;
	hEBLPanel			panel = 0;
	iself = slim_handle_lock(self);
	while (EBLList_isEmpty(&iself->fEBLPanelList) == slim_false)
	{
		pix = EBLList_first(&iself->fEBLPanelList);
		if (pix)
		{
			EBLList_getItem(&iself->fEBLPanelList, pix, &panel);

			/* pix will be removed in EBLPanel_delete */
			EBLPanel_delete(panel);
			pix = 0;
		}
	}
	slim_handle_unlock(self);

}
#endif

void EBL_finalize(hEBL self, void* pd)
{
	EBL_onFreeType		freeproc = 0;
#ifndef SLIM_CONFIG_USE_HBBTV
	hEBLPanel			panel = 0;
#endif
	sEBL				*iself = slim_nil;
	slim_bool			heapAllocated = slim_false;

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	void				*heap = slim_nil;
#endif

#ifndef SLIM_CONFIG_USE_HBBTV
	slim_pix			pix = 0;
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager *settingsmanager = slim_nil;
	sEBLPref		*EBLSettings = slim_nil;
#endif

	slim_char	tempStack[256];
	iself = slim_handle_lock(self);
	iself->fEBLState = EBL_E_STATE_STOPPING;
	heapAllocated = iself->fHeapAllocated;

	if (heapAllocated)
	{
		freeproc = iself->freeproc;

#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
		heap = iself->fBrowserHeap;
#endif

	}

#ifdef EBL_SAVE_INI_FILE_AUTOMATICALLY
#ifdef EBL_USE_SETTINGS_MANAGER
	settingsmanager = slim_handle_lock(iself->fSettingsManager);
	EBLSettings = &settingsmanager->fEBLSettings;
#endif

	EBL_writeIniFile(self, &iself->browserLib->fBrowser->fPref,
						  EBLSettings, iself->envSettings.iniPath);
	slim_strcpy(tempStack, iself->envSettings.iniPath);
	slim_strcat(tempStack, (slim_char *)".bak");
	EBL_writeIniFile(self, &iself->browserLib->fBrowser->fPref,
						  EBLSettings, tempStack);

	
	EBL_removeAllWhiteList(self);
	EBLList_finalize(&iself->fEBLWhiteFilesPagesList);

#ifdef EBL_USE_SETTINGS_MANAGER
	slim_handle_unlock(iself->fSettingsManager);
#endif
#endif

	/* Delete all EBL panels */
#ifdef SLIM_CONFIG_USE_HBBTV
		EBL_deleteAllPanels(self);
#else
	while (EBLList_isEmpty(&iself->fEBLPanelList) == slim_false)
	{
		pix = EBLList_first(&iself->fEBLPanelList);
		if (pix)
		{
			EBLList_getItem(&iself->fEBLPanelList, pix, &panel);

			/* pix will be removed in EBLPanel_delete */
			EBLPanel_delete(panel);
			pix = 0;
		}
	}
#endif /*SLIM_CONFIG_USE_HBBTV*/
#ifdef STB_PATCHES_140
#ifdef EZB_USE_SETTINGS_MANAGER
          EBLSettingsManager_UnsetPref(iself->fSettingsManager, 0, 0);
#endif
#endif /* STB_PATCHES_140 */

	EBLList_finalize(&iself->fEBLPanelList);


	/* Get infos collected by the webdata manager*/
	
	EBL_visitSerialize(self);
#ifdef EBL_USE_WEBDATA_MANAGER
	if (((&iself->fWebDataManager)->fMasterHash && (&iself->fWebDataManager)->fWebdataPwdValid)
		|| !((&iself->fWebDataManager)->fMasterHash))
	{
		EBL_authcacheSerialize(self);
		EBL_webdataSerialize(self);
	}
	TWebDataManager_Finalize(&iself->fWebDataManager);
#endif

/* Finalize EBL modules */

#ifdef EBL_USE_BOOKMARK_MANAGER
	EBLBookmarkCategoryManager_finalize(iself->fBookmarkManager);
#endif
#ifdef EBL_USE_DOWNLOADER
	EBLDownloader_finalize(iself->fDownloader);
#endif
#ifdef EBL_USE_SCHEMEMANAGER
	EBLSchemeManager_finalize(iself->fSchemeManager);
#endif
#ifdef EBL_USE_WML
	/* Finalize WML */
	if (iself->fWirelessProfile)
	{
		TBrowser_WP_Finalize(iself->browserLib->fBrowser);
	}
#endif

#ifdef SLIM_CONFIG_USE_SVG
	TNFSVGPluginPref_Finalize(&iself->fSVGPref);
#endif
#ifdef EBL_USE_SETTINGS_MANAGER
	EBLSettingsManager_finalize(self);
#endif
#ifdef EBL_USE_SECUREFILE_MANAGER
	EBLSecureFileManager_finalize(iself->fSecureFileManager);
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	TStandardBrowser_3PN_Finalize((slim_opaque)self);
	Standard3PNPolling_Finalize( (slim_opaque)self);
#endif
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
	TPluginManager_Finalize((TPluginManager *)(iself->fTpluginMgr));
#endif	/* SLIM_CONFIG_USE_TPLUGINMANAGER	*/

	/* Finalization of platform dependent stuff */
	EBLPorting_finalize(pd);

	EBL_deleteBrowserLib(self);
	EBL_finalizeInstance(self);

	slim_handle_unlock(self);
#ifdef EBL_USE_JAVASCRIPT_EXT
	{
		if (iself->fUserRegisteredExtClass == slim_true)
		{
			EBL_JSExt_finalize(self);
		}
	}
#endif

	EBLList_finalize(&iself->fEBLEventQueueList);
	slim_handle_free(self);

	wave_tidy_global_variables();
	slim_lib_finalize();
	
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	if(heap && freeproc && heapAllocated)
	{
		freeproc(heap);
	}
#endif
}

hEBLPanel EBL_createPanel(hEBL self)
{
	sEBLPanel				*panel;
	sEBLSettingsManager		*isettings;
	hEBLPanel				pnel = slim_false;
	sEBL				*iself = slim_handle_lock(self);
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
/*	TWnd					desktop;
	TRect					r;*/
	TWave					*in_wave = &iself->fWave;
#endif
	TBrowserWindow			*bw = slim_nil;
	slim_int				pos = 0;
	EBL_onUIUpdateType		uiproc = slim_nil;
	sEBLUIEvent				uievent;
#ifdef SLIM_CONFIG_USE_PLATE
	TPLPlate				right_scrollbar, bottom_scrollbar;
	TPLPlate				root_pane;
	TPL						*pwscontext;
#endif
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
	TWindowCompoContext		*windowCompoCtx;
	TWindowCompoAuxData		*auxdata;
#endif

	pnel = slim_handle_alloc(sizeof(sEBLPanel));
	if (pnel != slim_nil)
	{
		panel = (sEBLPanel*)slim_handle_lock(pnel);
		panel->ebl = self;
		panel->currentbookmarkhistoryid = -1;
		panel->presentinbookmarkhistory = slim_false;
		panel->currentProgress = 100;
		panel->fAlreadySthOpened = slim_false;
		panel->lastURLByUser = 0;
		panel->fPaneFirstOpen = slim_true;
#ifdef EBL_USE_PAN_ZOOM
		panel->fPanZoomMode = slim_false;
		panel->fZoomed = slim_false;
		panel->fNumeratorZoomed = 1;
		panel->fDenominatorZoomed = 1;
		panel->fPanZoomMinPercentage = 100;
		panel->fPanZoomStepSize = 1;
		panel->fNumerator = 1;
		panel->fDenominator = 1;
		panel->fDocWidth = 1;
		panel->fDocHeight = 1;
		panel->fScrollRequested = slim_false;
		panel->fScrollRequestedWithRect = slim_false;
		panel->fScrollX = 0;
		panel->fScrollY = 0;
		panel->fOriginal = slim_true;
#endif
		panel->fFixedWindowMode = slim_false;
		panel->fVirtualWidth = -1;
		panel->fVirtualHeight = -1;
		
		/*
		desktop = TWave_ActiveDesktopWnd(in_wave);
		TWnd_ContentRect(desktop, &r);
		*/

#ifdef EBL_USE_SETTINGS_MANAGER

		isettings = slim_handle_lock(iself->fSettingsManager);
		/*
		r.fWidth = isettings->fEBLSettings.fDefaultPanelWidth;
		r.fHeight = isettings->fEBLSettings.fDefaultPanelHeight;
		*/
		slim_handle_unlock(iself->fSettingsManager);

#endif
		panel->fCurrentZoom = 100;
		panel->fCurrentZoomDenom = 100;
		panel->m_window = EBL_NewWindowCompo(self, &pos);

		if(!panel->m_window)
		{
			slim_handle_free(pnel);
			return slim_nil;
		}

#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
		/* Adapt custom focus handler */
		windowCompoCtx = (TWindowCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW);

		auxdata = TWindowCompo_LockAuxData(panel->m_window, windowCompoCtx);
		
		EBLUtil_FocusHandler_Initialize(auxdata->fDefaultFocusHandler, iself->browserLib->fBrowser,
										SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);

		TFocusHandler_SetAutoClear(auxdata->fDefaultFocusHandler, slim_true);
		TFocusHandler_SetNoHScroll(auxdata->fDefaultFocusHandler, slim_false);
		TFocusHandler_SetYBasicScrollAmount(auxdata->fDefaultFocusHandler,
											SLIM_CONFIG_WAVE_PWS_FONTDB_SIZE_NORMAL,
											SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);

		EBLUtil_FocusHandler_Initialize(&auxdata->fScrollHandler, iself->browserLib->fBrowser,
										SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);

		TFocusHandler_SetNoHScroll(&auxdata->fScrollHandler, slim_false);
		TFocusHandler_SetHandlerType(&auxdata->fScrollHandler, SLIM_NF_BRFOCUS_TYPE_SCROLL);
		TFocusHandler_SetAutoClear(&auxdata->fScrollHandler, slim_true);

		TWindowCompo_UnlockAuxData(panel->m_window, windowCompoCtx);
#endif

		/* Resize window with the default panel size */
		/*TWnd_Resize(panel->m_window, r.fWidth, r.fHeight);*/
		bw = TWindowCompo_BrowserWindow(panel->m_window);
/*
		if(SLIM_E_OK != TBrowserLib_SetBrowserWindow(iself->browserLib, bw))
		{
			slim_bool ret;
			ret = TBrowserCompo_WindowDelete(iself->browserFrame, panel->m_window);
			return slim_nil;
		}
*/		
		panel->bw = bw;
		panel->bw->fUserData = (slim_opaque)self;

#ifdef SLIM_CONFIG_USE_PLATE

		/* Customizing scrollbars */
		pwscontext = (TPL *)TBrowserWindow_GetPWSContext(panel->bw)->fImplementation;
		root_pane = TPL_GetRootPane(pwscontext);

		right_scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
		bottom_scrollbar = TPLPane_GetScrollBar(root_pane, slim_false);

#ifdef EBL_USE_SETTINGS_MANAGER
		TPLScrollBar_SetWidth(right_scrollbar, isettings->fEBLSettings.fScrollbarSize);
		TPLScrollBar_SetWidth(bottom_scrollbar, isettings->fEBLSettings.fScrollbarSize);
		{
			TPLGlobal *plglobal;
			plglobal = TPLPlate_GetGlobal(root_pane);
			if(isettings->fEBLSettings.fScrollbarSize >= 0)
			{
				plglobal->fPref.fPaneScrollBarWidth = isettings->fEBLSettings.fScrollbarSize;
			}else
			{
				plglobal->fPref.fPaneScrollBarWidth = 0;
			}

			if(isettings->fEBLSettings.fInsideScrolbarsize >= 0)
			{
				plglobal->fPref.fInsidePaneScrollBarWidth = isettings->fEBLSettings.fInsideScrolbarsize;
			}else
			{
				plglobal->fPref.fInsidePaneScrollBarWidth = 0;
			}
		}
#else
		TPLScrollBar_SetWidth(right_scrollbar, 10);
		TPLScrollBar_SetWidth(bottom_scrollbar, 10);
		{
			TPLGlobal *plglobal;
			plglobal = TPLPlate_GetGlobal(root_pane);
			plglobal->fPref.fInsidePaneScrollBarWidth = 15;
			plglobal->fPref.fPaneScrollBarWidth = 10;
		}
#endif

#ifdef EBL_USE_EVENTLISTENER

		TAWSWindowEventListener_Initialize(&panel->fAWSEventListenerKey, panel->bw);
		TAWSPaneEventListener_Initialize(&panel->fAWSEventListenerMouse,
										 TBrowserWindow_RootPane(panel->bw));
#endif

#endif

		if(TBrowserPane_OpenBlankPage(panel->bw->fRootPane, slim_nil,
									  SLIM_CONTENT_BY_SCRIPT |
									  SLIM_CONTENT_BY_DOCWRITE))
		{
			panel->bw->fRootPane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
		}
#ifdef SLIM_CONFIG_USE_HBBTV
		if  (iself->currentpanel == 0)
#endif
			iself->currentpanel = pnel;

		/* Use default setting for new tab */
		EBLPanel_setBrowsingMode(pnel, EBL_E_BROWSING_FULL);
		EBLPanel_setWrapMode(pnel, EBL_E_WRAP_AS_IS);
		EBLPanel_setFontSizeId(pnel, EBL_E_TEXTSIZE_MEDIUM);
		EBLPanel_setAutoDetectLangset(pnel, SLIM_I18N_LANGSET_JAPANESE);

		panel->pix = EBLList_append(&iself->fEBLPanelList,&pnel);
		slim_handle_unlock(pnel);
			
		uiproc = EBL_getUIControlProc(self);
		if (uiproc)
		{
			slim_memset(&uievent, 0, sizeof (sEBLUIEvent));
			uievent.fID = EBL_E_UI_PANEL_NEW;
			uievent.fPanel = pnel;
			uievent.fPanelIndex = EBLPanel_getPanelIndex(pnel);
			(*uiproc)(self, EBL_getUIControlProcArg(self), &uievent);
		}
		
		TWindowCompo_SetUserData(panel->m_window, (slim_opaque)pnel);

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		/* Default Virtual Pointer as default */
		EBLPanel_enableVirtualPointer(pnel, slim_false);
#endif
	
	    /* set focus handler */
#ifdef EBL_USE_CUSTOM_FOCUSHANDLER
		EBLPanel_setFocusHandlerType(pnel, SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);
#else
		EBLPanel_setFocusHandlerType(pnel, SLIM_NF_BRFOCUS_TYPE_SEARCH_4WAY);
#endif

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
		TBrowserWindow_SetDeleteImageContent(bw, slim_true);
#endif

#ifndef SLIM_CONFIG_USE_HBBTV		
		EBLPanel_activate(pnel);
#endif
	}

	slim_handle_unlock(self);
	return (hEBLPanel)pnel;
}



void EBL_getPanelOffset(hEBL self,slim_int* out_dx, slim_int* out_dy)
{
	sEBL	*iself = slim_handle_lock(self);
	iTWnd		*wnd = slim_nil;
	wnd = (iTWnd *)slim_handle_lock(iself->browserFrame);

	
	*out_dx = wnd->fContentRect.fX;
	*out_dy = wnd->fContentRect.fY;
	slim_handle_unlock(iself->browserFrame);
 	slim_handle_unlock(self);
}

void EBL_getPanelRect(hEBL self, TRect* out_r)
{
	sEBL	*iself = slim_handle_lock(self);
	iTWnd		*wnd = slim_nil;
	wnd = (iTWnd *)slim_handle_lock(iself->browserFrame);

	out_r->fX = wnd->fContentRect.fX;
	out_r->fY = wnd->fContentRect.fY;
	out_r->fWidth = wnd->fContentRect.fWidth;
	out_r->fHeight = wnd->fContentRect.fHeight;
	slim_handle_unlock(iself->browserFrame);
 	slim_handle_unlock(self);

}

hEBLPanel EBL_createCustomPanel(hEBL self, slim_int in_x, slim_int in_y,
									slim_int in_width, slim_int in_height)
{
	hEBLPanel	panel		= 0;
 	sEBL		*iself		= slim_handle_lock(self);
 	iTWnd		*wnd		= slim_nil;
	TRect       r;
/*	sEBLSettingsManager		*isettings;*/
 	wnd =(iTWnd *)slim_handle_lock(iself->browserFrame);
	
	r.fX = in_x;
	r.fY = in_y;
	r.fWidth = in_width;
	r.fHeight = in_height;
	wnd->fContentRect = r;

/*#ifdef EBL_USE_SETTINGS_MANAGER

		isettings = slim_handle_lock(iself->fSettingsManager);
		isettings->fEBLSettings.fDefaultPanelWidth = in_width;
		isettings->fEBLSettings.fDefaultPanelHeight = in_height;
		slim_handle_unlock(iself->fSettingsManager);

#endif*/
	
	panel = EBL_createPanel(self);
	
	wnd->fContentRect = r;
	
/*#ifdef EBL_USE_SETTINGS_MANAGER

		isettings = slim_handle_lock(iself->fSettingsManager);
		isettings->fEBLSettings.fDefaultPanelWidth = r.fWidth;
		isettings->fEBLSettings.fDefaultPanelHeight = r.fHeight;
		slim_handle_unlock(iself->fSettingsManager);

#endif*/
	
 	slim_handle_unlock(iself->browserFrame);
 	slim_handle_unlock(self);

#ifdef STB_PATCHES_187
 	if (panel)
#endif
		EBL_sendResizeEvent(self, in_width, in_height);
	
	return panel;
}

void EBL_deletePanelByIndex(hEBL self, slim_int in_index)
{
	hEBLPanel	panel;
	sEBL	*iself;
	slim_pix	pix;

	iself = (sEBL *)slim_handle_lock(self);

	pix = EBLList_nth(&iself->fEBLPanelList, in_index);
	if (pix)
	{
		EBLList_getItem(&iself->fEBLPanelList, pix, &panel);
		EBLPanel_delete(panel);
	}

	slim_handle_unlock(self);
}

void EBL_activateByIndex(hEBL self, slim_int in_index)
{
	hEBLPanel pnel = slim_nil;
	slim_pix pix;
	sEBL*  iEBL= (sEBL *)slim_handle_lock(self);

	pix = EBLList_nth(&iEBL->fEBLPanelList, in_index);
	if (pix)
	{
		EBLList_getItem(&iEBL->fEBLPanelList, pix, &pnel);
	}

	slim_handle_unlock(self);

	if (pnel)
	{
		EBLPanel_activate(pnel);
	}
}


slim_bool EBL_DeleteAllBlankPanel(hEBL self)
{
	hEBLPanel panel = slim_nil;
	slim_pix pix;
	sEBL *iself;
	TBrowserWindow *brw_window;
	TBrowserPane *pane;
	TURLString url_string;
	slim_char *url = slim_nil;

	slim_bool ret = slim_false;

	iself = (sEBL *)slim_handle_lock(self);

	pix = EBLList_first(&iself->fEBLPanelList);

	while (pix)
	{
		EBLList_getItem(&iself->fEBLPanelList, pix, &panel);
		pix = EBLList_next(&iself->fEBLPanelList, pix);

		if (panel)
		{
			brw_window = EBLPanel_getBrowserWindow(panel);
			pane = brw_window->fRootPane;

			if (slim_nil != pane->fContent)
			{
				url_string = TContent_URL(pane->fContent);
				
				if (slim_nil != url_string)
				{
					url = TURLString_Lock(url_string);

					if (0 == slim_strncmp(url, (slim_char *)"about:blank", 11))
					{
						EBLPanel_delete(panel);
						ret = slim_true;
					}
					TURLString_Unlock(url_string);
					url = slim_nil;
				}
				
			}
			else
			{
				EBLPanel_delete(panel);
				ret = slim_true;
			}
		}
	}

	slim_handle_unlock(self);
	return ret;
}

void EBL_setMouseMoveRate(hEBL self, slim_int in_rate)
{
	sEBL	*iself = slim_handle_lock(self);
	TWave_Event_SetMouseMoveRate(&iself->fWave, in_rate);
	slim_handle_unlock(self);
}

void EBL_setRecoverMemoryCB(hEBL self,
							EBL_onRecoverMemoryType in_proc, void* in_arg)
{
	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);
	iself->recoveryproc = in_proc;
	iself->recoveryproc_arg = in_arg;
	slim_handle_unlock(self);
}

slim_int EBL_setCachePath(hEBL self, slim_char* in_path)
{
	sEBL*			iself;
	slim_int			ret;

	iself = (sEBL *)slim_handle_lock(self);
	ret = TBrowser_ChangeL2CacheDir(iself->browserLib->fBrowser, in_path, slim_strlen(in_path));
	slim_handle_unlock(self);

	return ret;
}

void EBL_clearL1Cache(hEBL self)
{
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowser_ClearL1Cache(iself->browserLib->fBrowser);
	slim_handle_unlock(self);
}

void EBL_clearL2Cache(hEBL self)
{
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowser_ClearL2Cache(iself->browserLib->fBrowser);
	slim_handle_unlock(self);
}

#ifdef EBL_USE_COOKIE_MANAGER
void EBL_saveCookiesToBuffer(hEBL self, slim_char* out_buf, slim_int* inout_bufLen)
{
	EBLCookieManager_getCookieBuffer(self, out_buf, inout_bufLen);
}

slim_bool EBL_loadCookiesFromBuffer(hEBL self, slim_char* in_buf, slim_int in_bufLen)
{
	return EBLCookieManager_setCookieBuffer(self, in_buf, in_bufLen);
}

void EBL_enumAllCookies(hEBL self, void* in_arg, EBL_onEnumCookiesType in_proc)
{
	EBLCookieManager_getAllCookies(self, in_arg, in_proc);
}

void EBL_deleteAllCookies(hEBL self)
{
	EBLCookieManager_clearCookieBuffer(self);
}

slim_int EBL_deleteCookie(hEBL self, slim_char* in_name,
								 slim_char* in_value, slim_char* in_domain,
								 slim_char* in_path)
{
	return EBLCookieManager_deleteCookie(self, in_name, in_value, in_domain, in_path);
}

void EBL_clearCookiesAndDeleteFile(hEBL self,
										 slim_char* in_filename)
{
	EBLCookieManager_clearAndDeleteAllCookies(self, in_filename);
}

void EBL_loadCookiesFromFile(hEBL self, slim_char* in_filename)
{
	EBLCookieManager_loadCookiesFromFile(self, in_filename);
}

void EBL_saveCookiesToFile(hEBL self, slim_char* in_filename)
{
	EBLCookieManager_saveCookiesToFile(self, in_filename);
}
#endif /* COOKIE MANAGER */

#ifdef EBL_USE_CERTIFICATE_MANAGER
void EBL_enumAllCertificates(hEBL self, void* in_arg, slim_int in_certType,
								   EBL_onEnumCertificateType in_proc)
{
	EBLCertificateManager_GetAllCertificates(self, in_arg, in_certType, in_proc);
}
#endif

enum {
	PLUGIN_CLASS,
	PLUGIN_INSTANCE,
	PLUGIN_OBJECT,
	PLUGIN_MEMBER
};

void EBL_enumAllPlugins(hEBL self, void* in_arg, EBL_onEnumPluginType in_proc)
{
#ifdef SLIM_CONFIG_USE_NSPLUGIN
	sEBL			*iself = slim_nil;
	slim_pix			pix = 0;
	sEBLPlugin			pluginContent;
	TNSPlugin_Class		*plugin_class;
	TNSPlugin			plugin;

	iself = slim_handle_lock(self);

	if (iself)
	{
		if (iself->browserLib->fBrowser)
		{
			plugin = iself->browserLib->fBrowser->fNSPlugin;
			pix = TNSPlugin_FirstCertainClass(&plugin);

			while(pix)
			{
				slim_memset((void *)&pluginContent, 0, sizeof(sEBLPlugin));
				
				plugin_class = TNSPlugin_LockItem(&plugin, pix);

				if (in_proc)
				{
					pluginContent.fName = TString_Lock(plugin_class->fName);
					pluginContent.fNameLen = TString_Length(plugin_class->fName);

					pluginContent.fMimetype = TString_Lock(plugin_class->fMIMEType);
					pluginContent.fMimetypeLen = TString_Length(plugin_class->fMIMEType);
					
					pluginContent.fDescription = TString_Lock(plugin_class->fDescription);
					pluginContent.fDescriptionLen = TString_Length(plugin_class->fDescription);

					pluginContent.fActive = !(plugin_class->fFlag & SLIM_NSPLUGIN_CLASSID_DISABLED);

					(*in_proc)(self, in_arg, pluginContent);

					TString_Unlock(plugin_class->fName);
					TString_Unlock(plugin_class->fMIMEType);
					TString_Unlock(plugin_class->fDescription);
				}

				TNSPlugin_UnlockItem(&plugin, pix);
				pix = TNSPlugin_NextItem(&plugin, pix);
			}
		}
	}
	slim_handle_unlock(self);
#endif
}

void EBL_enablePlugin(hEBL self, slim_char *in_name, slim_bool in_enable)
{
	sEBL			*iself;
	slim_pix			pix = 0;
	TNSPlugin			plugin;
	TNSPlugin_Class		*plugin_class;
	slim_char			*mimetypeName = slim_nil;
	slim_int			mimetypeNameLen = 0;
	slim_int			mimetype_id = 0;
	
	iself = slim_handle_lock(self);

	if (in_name)
	{
		iself = slim_handle_lock(self);

		if (iself->browserLib->fBrowser)
		{
			plugin = iself->browserLib->fBrowser->fNSPlugin;
			pix = TNSPlugin_SearchPluginByName(&plugin, in_name, slim_strlen(in_name));
			if (pix)
			{
				plugin_class = TNSPlugin_LockItem(&plugin, pix);
				mimetypeName = TString_Lock(plugin_class->fMIMEType);

				mimetypeNameLen = TString_Length(plugin_class->fMIMEType);
				mimetype_id = MIMEInfo_IDFindSS(&iself->browserLib->fBrowser->fMIMEInfoClass,
												mimetypeName, mimetypeNameLen);

				TNSPlugin_EnableMIMEType(&plugin, mimetype_id, in_enable, slim_true);

				TString_Unlock(plugin_class->fMIMEType);
				TNSPlugin_UnlockItem(&plugin, pix);

				if (in_enable)
				{
					plugin_class->fFlag &= ~SLIM_NSPLUGIN_CLASSID_DISABLED;
				}
				else
				{
					plugin_class->fFlag |= SLIM_NSPLUGIN_CLASSID_DISABLED;
				}
			}
		}

		slim_handle_unlock(self);
	}
}

void EBL_initializeBrowserPrefSet(TBrowserPrefSet* in_set, slim_bool in_default)
{
	TBrowserPrefSet_Initialize(in_set, in_default);
}

void EBL_finalizeBrowserPrefSet(TBrowserPrefSet* set)
{
	TBrowserPrefSet_Finalize(set);
}

void EBL_initializeEBLPrefSet(sEBLPrefSet* in_set, slim_bool in_default)
{
	slim_memset(&in_set->fPref, 0, sizeof(sEBLPref));
	slim_memset(&in_set->fFlag, in_default, sizeof(sEBLPrefFlag));
}

void EBL_finalizeEBLPrefSet(sEBLPrefSet* in_set)
{
	if (in_set->fPref.fBookmarkPath)
	{
		TString_Delete(in_set->fPref.fBookmarkPath);
	}
	if (in_set->fPref.fCookiePath)
	{
		TString_Delete(in_set->fPref.fCookiePath);
	}
	if (in_set->fPref.fWebDataPath)
	{
		TString_Delete(in_set->fPref.fWebDataPath);
	}
	if (in_set->fPref.fAuthDataPath)
	{
		TString_Delete(in_set->fPref.fAuthDataPath);
	}
	if (in_set->fPref.fVisitDataPath)
	{
		TString_Delete(in_set->fPref.fVisitDataPath);
	}
	if (in_set->fPref.fSourceViewerCmdLine)
	{
		TString_Delete(in_set->fPref.fSourceViewerCmdLine);
	}
	if (in_set->fPref.fCustomValueChar0)
	{
		TString_Delete(in_set->fPref.fCustomValueChar0);
	}
	if (in_set->fPref.fCustomValueChar1)
	{
		TString_Delete(in_set->fPref.fCustomValueChar1);
	}
	if (in_set->fPref.fCustomValueChar2)
	{
		TString_Delete(in_set->fPref.fCustomValueChar2);
	}
	if (in_set->fPref.fCustomValueChar3)
	{
		TString_Delete(in_set->fPref.fCustomValueChar3);
	}
	if (in_set->fPref.fCustomValueChar4)
	{
		TString_Delete(in_set->fPref.fCustomValueChar4);
	}
}
#ifdef SLIM_CONFIG_USE_HBBTV
void EBL_activatePrefSets(hEBL self, TBrowserPrefSet* in_browserSet, sEBLPrefSet* in_EBLSet, hEBLPanel in_panel)
#else
void EBL_activatePrefSets(hEBL self, TBrowserPrefSet* in_browserSet, sEBLPrefSet* in_EBLSet)
#endif 
{
	sEBL		*iself;
	sEBLPanel		*ipanel;
	TBrowserWindow	*bw = slim_nil;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->currentpanel)
	{
		ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);
		bw = ipanel->bw;
		slim_handle_unlock(iself->currentpanel);
	}

	if (in_browserSet != slim_nil)
	{
		TBrowserLib_SetPref(iself->browserLib, bw, in_browserSet, slim_true);
	}

#ifdef EBL_USE_SETTINGS_MANAGER
	if (in_EBLSet != slim_nil)
	{
#ifdef SLIM_CONFIG_USE_HBBTV
                EBLSettingsManager_SetPref(iself->fSettingsManager, self, in_EBLSet, in_panel);
#else            
		EBLSettingsManager_SetPref(iself->fSettingsManager, self, in_EBLSet);
#endif		
	}
#endif

	slim_handle_unlock(self);
}

TBrowser* EBL_getBrowser(hEBL self)
{
	TBrowser* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = iself->browserLib->fBrowser;
	slim_handle_unlock(self);
	return ret;
}
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
TPluginManager * EBL_getPlugInMgr(hEBL self)
{
	TPluginManager * ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = (TPluginManager *)iself->fTpluginMgr;
	slim_handle_unlock(self);
	return (TPluginManager*)ret;
}

slim_bool
EBL_initPlugInMgr(hEBL self){
	sEBL* iself;
	TBrowser* br = EBL_getBrowser(self);
	if(!br)
		return slim_false;
	
	iself = (sEBL *)slim_handle_lock(self);
	if (TPluginManager_Initialize((TPluginManager **)(&iself->fTpluginMgr),br)) {				
		/*error */		
		 slim_handle_unlock(self);
		 return slim_false;
	}
	
	slim_handle_unlock(self);
	return slim_true;
}

#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/

#ifdef STB_PATCHES_102
#ifdef EZB_USE_SDK_COMMON
TBrowserCompo* EBL_getBrowserCompo(hEBL self)
{
	TBrowserCompo* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = iself->browserFrame;
	slim_handle_unlock(self);
	return ret;
}
#endif
#endif /* end of patch */


TWave* EBL_getWave(hEBL self)
{
	TWave* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = &iself->fWave;
	slim_handle_unlock(self);
	return ret;
}

#ifdef STB_PATCHES_102
#ifdef EZB_USE_SDK_POPUP
TDialogBoxPool* EBL_getDialogBoxList(hEBL self)
{
	TDialogBoxPool* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = &iself->fDialogBoxList;
	slim_handle_unlock(self);
	return ret;
}
#endif /*EZB_USE_SDK_POPUP*/
#endif /*end of patch */

TBrowserLib* EBL_getBrowserLib(hEBL self)
{
	TBrowserLib* ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	ret = iself->browserLib;
	slim_handle_unlock(self);
	return ret;
}

TPWSGlobalContext*	EBL_getGlobalPlateContext(hEBL self)
{
	sEBL			*iself;
	TPWSGlobalContext	*pws_gctx;

	iself = slim_handle_lock(self);
	pws_gctx = iself->browserLib->fBrowser->fPlateGlobalContext;
	slim_handle_unlock(self);

	return pws_gctx;
}

slim_bool EBL_registerPlugin(hEBL self, EBL_onRegisterPluginType registerproc)
{
	TBrowser* browser;
	slim_bool ret = slim_false;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	browser = iself->browserLib->fBrowser;
	if (registerproc)
	{
		ret = registerproc(&browser->fNSPlugin);
	}
	slim_handle_unlock(self);
	return ret;
}

void EBL_setProxy(hEBL self, slim_char* in_proxy_addr, slim_int in_proxy_port)
{
	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);

	if (in_proxy_addr)
	{
		TBrowserPrefSet_Set(&set, fUseProxy, slim_true);
		TBrowserPrefSet_Set(&set, fProxyHost, FixedString_NewCS(in_proxy_addr));
		TBrowserPrefSet_Set(&set, fProxyHTTPPort, in_proxy_port);
		TBrowserPrefSet_Set(&set, fProxyHTTPSPort, in_proxy_port);
	}
	else
	{
		TBrowserPrefSet_Set(&set, fUseProxy, slim_false);
	}
	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_setDNS(hEBL self, slim_char* in_primary, slim_char* in_secondary)
{
	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if (in_primary)
	{
		TBrowserPrefSet_Set(&set, fDNSPrimary, String_NewCS(in_primary));
	}
	else
	{
		TBrowserPrefSet_Set(&set, fDNSPrimary, String_NewCS(SLIM_T("")));
	}
	if (in_secondary)
	{
		TBrowserPrefSet_Set(&set, fDNSSecondary, String_NewCS(in_secondary));
	}
	else
	{
		TBrowserPrefSet_Set(&set, fDNSSecondary, String_NewCS(SLIM_T("")));
	}
	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_setAutoDetectLangset(hEBL self, slim_int in_langset)
{
	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	TBrowserPrefSet_Set(&set, fI18NAutoDetectLangSet, in_langset);
	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);

	slim_handle_unlock(self);
}

#ifdef STB_PATCHES_123
void EBL_setDefaultStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString			css;
	sEBL		*iself;
	
	iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fDefaultStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_setUserStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString css;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fUserStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

slim_int EBL_loadUserStyleSheet(hEBL self, slim_char* in_stylesheet)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_setUserStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}

slim_int EBL_loadDefaultStyleSheet(hEBL self, slim_char* in_stylesheet)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_setDefaultStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}
#else /* !STB_PATCHES_123 */
void EBL_setDefaultStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString			css;
	sEBL		*iself;
	
	iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fDefaultStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

void EBL_Settings_setUserStyleSheet(hEBL self, slim_char* in_s)
{
	TBrowserPrefSet set;
	TString css;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	if(in_s)
	{
		css = String_NewCS(in_s);
		if (css){
			TBrowserPrefSet_Set(&set, fUserStyleSheet, css);
			TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
		}
	}
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}

slim_int EBL_Settings_loadUserStyleSheet(hEBL self, slim_char* in_stylesheet)
{
	slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_Settings_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_Settings_setUserStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}

slim_int EBL_loadDefaultStyleSheet(hEBL self, slim_char* in_stylesheet)
{
slim_int		ret = SLIM_E_GENERIC;
	slim_char		*buffer = slim_nil;
	slim_int		buffer_len = 0;

	buffer_len = EBL_getFileLength(self, in_stylesheet);

	if (buffer_len > 0)
	{
		buffer = (slim_char *)slim_memory_alloc(buffer_len);

		if (buffer)
		{
			slim_memset(buffer, 0, buffer_len);
			ret = EBL_Settings_loadFileToBuffer(self, in_stylesheet, buffer, &buffer_len);

			if (ret == SLIM_E_OK)
			{
				EBL_setDefaultStyleSheet(self, buffer);
			}

			slim_memory_free(buffer);
		}
	}

	return ret;
}
#endif /* STB_PATCHES_123 */

void EBL_setAcceptCookies(hEBL self, slim_int in_mode)
{
	slim_int mode;

	TBrowserPrefSet set;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowserPrefSet_Initialize(&set, slim_false);
	switch(in_mode)
	{
		case EBL_E_ACCEPT_COOKIES_NEVER:
		{
			mode = SLIM_HTTP_COOKIE_NEVER_SET;
			break;
		}
		case EBL_E_ACCEPT_COOKIES_ALWAYS:
		{
			mode = SLIM_HTTP_COOKIE_ALWAYS_SET;
			break;
		}
		case EBL_E_ACCEPT_COOKIES_ASK:
		default:
		{
			mode = SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET;
		}
	}

	TBrowserPrefSet_Set(&set, fCookieMode, mode);

	TBrowser_SetPref(iself->browserLib->fBrowser, &set, slim_true);
	TBrowserPrefSet_Finalize(&set);
	slim_handle_unlock(self);
}


void EBL_sendPaintEvent(hEBL self)
{
	TWnd		desktop;
	TRect		r;
	sEBL	*iself;
	
	iself = (sEBL *)slim_handle_lock(self);
	desktop = TWave_ActiveDesktopWnd(&iself->fWave);
	TWnd_ContentRect(desktop, &r);

#ifdef EBL_USE_MULTIPLE_THREADS

	EBL_postEvent(self, SLIM_EVENT_PAINT,r.fX,r.fY,r.fWidth,r.fHeight,0,0);

#else

	EBL_sendEvent(self, SLIM_EVENT_PAINT,r.fX,r.fY,r.fWidth,r.fHeight,0,0);

#endif

	slim_handle_unlock(self);
}

void EBL_sendPaintRectEvent(hEBL self, TRect* in_rect)
{
#ifdef EBL_USE_MULTIPLE_THREADS
	EBL_postEvent(self, SLIM_EVENT_PAINT,in_rect->fX,in_rect->fY,
					   in_rect->fWidth,in_rect->fHeight,0,0);
#else
	EBL_sendEvent(self, SLIM_EVENT_PAINT,in_rect->fX,in_rect->fY,
					   in_rect->fWidth,in_rect->fHeight,0,0);
#endif
}

void EBL_setDefaultPanelSize(hEBL self, slim_int in_width, slim_int in_height)
{
	sEBL* iself;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBL *)slim_handle_lock(self);

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fDefaultPanelWidth, in_width);
	EBL_setEBLPrefSet(&set, fDefaultPanelHeight, in_height);
#ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif

	slim_handle_unlock(self);
}

void EBL_getDefaultPanelSize(hEBL self, slim_int *out_width, slim_int *out_height)
{
	sEBL* iself;
	TWnd					desktop;
	TRect		r;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager		*isettings;
#endif

	iself = (sEBL *)slim_handle_lock(self);

	desktop = TWave_ActiveDesktopWnd(&iself->fWave);
	TWnd_ContentRect(desktop, &r);
	*out_width = r.fWidth;
	*out_height = r.fHeight;
	
#ifdef EBL_USE_SETTINGS_MANAGER
	isettings = slim_handle_lock(iself->fSettingsManager);
	*out_width = isettings->fEBLSettings.fDefaultPanelWidth;
	*out_height = isettings->fEBLSettings.fDefaultPanelHeight;
	slim_handle_unlock(iself->fSettingsManager);
#endif

	slim_handle_unlock(self);
}

void EBL_enablePopupBlocker(hEBL self, slim_int in_block)
{
	sEBL* iself;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBL *)slim_handle_lock(self);
	
#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fBlockPopup, in_block);
#ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
#else
	EBL_activatePrefSets(self, slim_nil, &set);
#endif
	EBL_finalizeEBLPrefSet(&set);
#endif
	slim_handle_unlock(self);
}

slim_int EBL_getPopupBlockerStatus(hEBL self)
{
	slim_int		ret = 0;
	sEBLPref	prefs;

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_getSettingsSnapshot(self, slim_nil, &prefs);
	ret = (slim_int)prefs.fBlockPopup;
#endif

	return ret;
}
#ifdef SLIM_CONFIG_USE_HBBTV
slim_bool EBL_mayOpenWindow(hEBL self, TBrowserCommand *in_cmd)
{
	sEBL					*iself = slim_nil;
	sEBLSettingsManager			*isettings = slim_nil;
	slim_bool	ret = slim_false;
	iself = slim_handle_lock(self);
	isettings = slim_handle_lock(iself->fSettingsManager);
	
	if (isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_NO_POPUP ||
		(isettings->fEBLSettings.fBlockPopup == EBL_E_BLOCK_UNWANTED_POPUPS &&
		!TBrowser_DetermineUnwantedPopup(iself->browserLib->fBrowser, in_cmd)))
	{
		ret = slim_true;
	}
	
	slim_handle_unlock(iself->fSettingsManager);
	slim_handle_unlock(self);

	return ret;
}
#endif /*SLIM_CONFIG_USE_HBBTV*/

void EBL_setActiveMemoryHandler(hEBL self, slim_int in_mem)
{
	sEBL* iself;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBL *)slim_handle_lock(self);
	
#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fActiveMemoryHandler, in_mem);
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
    #else
	EBL_activatePrefSets(self, slim_nil, &set);
    #endif
	EBL_finalizeEBLPrefSet(&set);
#endif
	slim_handle_unlock(self);
}


slim_int EBL_getActiveMemoryHandler(hEBL self)
{
	slim_int		ret = 0;
	sEBLPref	prefs;

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_getSettingsSnapshot(self, slim_nil, &prefs);
	ret = (slim_int)prefs.fActiveMemoryHandler;
#endif

	return ret;
}

void EBL_setActiveMemoryHandlerInfo(hEBL self, slim_int in_info)
{
	sEBL* iself;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBL *)slim_handle_lock(self);
	
#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fMemoryHandlerInfo, in_info);
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
    #else
	EBL_activatePrefSets(self, slim_nil, &set);
    #endif
	EBL_finalizeEBLPrefSet(&set);
#endif
	slim_handle_unlock(self);

}

slim_int EBL_getActiveMemoryHandlerInfo(hEBL self)
{
	slim_int	ret = 0;
	sEBLPref	prefs;

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_getSettingsSnapshot(self, slim_nil, &prefs);
	ret = (slim_int)prefs.fMemoryHandlerInfo;
#endif

	return ret;
}


void EBL_setScrollBarSize(hEBL self, slim_int in_size)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBL*			iself;
	sEBLPrefSet	set;

	iself = (sEBL *)slim_handle_lock(self);

	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fScrollbarSize, in_size);
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
    #else
	EBL_activatePrefSets(self, slim_nil, &set);
    #endif
	EBL_finalizeEBLPrefSet(&set);

	slim_handle_unlock(self);
#endif
}

void EBL_sendResizeEvent(hEBL self, slim_int in_width, slim_int in_height)
{
	sEBL*	iself;
	sEBLPanel	*ipanel;
	
	slim_int	ret = 0;
	TRect		r;
	slim_int VirtualWidth;
	slim_int VirtualHeight;
	
	iself = (sEBL *)slim_handle_lock(self);	
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	ipanel = (sEBLPanel*)slim_handle_lock(iself->currentpanel);

	if(ipanel->fFixedWindowMode)
	{
		VirtualHeight = ipanel->fVirtualHeight;
		VirtualWidth = ipanel->fVirtualWidth;
		TRect_SetXYWH(&r,0, 0, VirtualWidth, VirtualHeight);
	}
	else 
	{
		slim_int dx = 0;
		slim_int dy = 0;
		EBL_getPanelOffset(self, &dx, &dy);
		/* EBL_setDefaultPanelSize(self,in_width,in_height); */

		TRect_SetXYWH(&r, 0+dx, 0+dy, in_width, in_height);
	}
	
	ret = TBrowserCompo_Reshape(iself->browserFrame, &r);
	
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_setRapidRendering(hEBL self, slim_bool in_rapid)
{
	sEBL*			iself;

#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif
	
	iself = (sEBL *)slim_handle_lock(self);
	
#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fRapidRendering, in_rapid);
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
    #else
	EBL_activatePrefSets(self, slim_nil, &set);
    #endif
	EBL_finalizeEBLPrefSet(&set);
#endif

	slim_handle_unlock(self);
}

void EBL_setUserAgent(hEBL self, slim_char* in_user_agent)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	TBrowserPrefSet		set;

	EBL_initializeBrowserPrefSet(&set, slim_false);
	EBL_setBrowserPrefSet(&set, fNavigatorUserAgent, String_NewCS(in_user_agent));
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, &set, slim_nil, slim_nil);
    #else
	EBL_activatePrefSets(self, &set, slim_nil);
    #endif
	EBL_finalizeBrowserPrefSet(&set);
#endif	
}

void EBL_sendMouseEvent(hEBL self, slim_int in_event_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_delta)
{
	sEBL		*iself;
	sEBLPanel	*ipanel;
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	TRect root_rect;
	TRect r;
	TRect frame_absolute_r;
	TPLPlate				right_scrollbar, bottom_scrollbar;
	TPLPlate				root_pane, focused_pane;
	TPL						*pwscontext;
	slim_int                right_scrollbar_width = 0;
	slim_int                bottom_scrollbar_width = 0;

#endif

	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	ipanel = slim_handle_lock(iself->currentpanel);

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	pwscontext = (TPL *)TBrowserWindow_GetPWSContext(ipanel->bw)->fImplementation;
	root_pane = TPL_GetRootPane(pwscontext);
	focused_pane = TPL_GetFocusedPane(pwscontext);
	right_scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
	bottom_scrollbar = TPLPane_GetScrollBar(root_pane, slim_false);
	right_scrollbar_width = TPLScrollBar_GetWidth(right_scrollbar);
	bottom_scrollbar_width = TPLScrollBar_GetWidth(bottom_scrollbar);
	
	EBL_getPanelRect(self,&root_rect);

	if (focused_pane && ipanel->bw->fFocusedPane)
	{
		r = ipanel->bw->fFocusedPane->fPageLayout.fDrawRect;
		TPLPane_ConvertRectToGlobal(focused_pane, &r, &frame_absolute_r);
	}
	else
	{
		frame_absolute_r.fX = root_rect.fX;
		frame_absolute_r.fY = root_rect.fY;
		frame_absolute_r.fWidth = root_rect.fWidth - right_scrollbar_width;
		frame_absolute_r.fHeight = root_rect.fHeight - bottom_scrollbar_width;
	}
	if (in_x >= frame_absolute_r.fX && in_y >= frame_absolute_r.fY 
				&& in_x <= frame_absolute_r.fWidth + frame_absolute_r.fX && in_y <= frame_absolute_r.fHeight + frame_absolute_r.fY )
	{
		switch (iself->fSwiftNaviType)
		{
		case EBL_E_SWIFTNAVI_TYPE_NORMAL:
			EBL_HandleSwiftNavi(self, in_event_type, in_x, in_y);
			break;
			
		case EBL_E_SWIFTNAVI_TYPE_SMOOTH_DRAG:
			EBL_HandleSmoothDrag(self, in_event_type, in_x, in_y);
			break;
			
		case EBL_E_SWIFTNAVI_TYPE_SMART_NAVI:
			EBL_HandleSmartNavi(self, in_event_type, in_x, in_y);
			break;
			
		default:
			break;
		}
	}

#endif

#ifdef EBL_USE_EVENTLISTENER

	switch (in_event_type)
	{
		case SLIM_EVENT_MOUSEMOVE:
		{
			TUIEventHandler_EmitMouseMoveEvent(iself->fUIEventHandler,
											   &ipanel->fAWSEventListenerMouse, in_x, in_y, 0);
			break;
		}
		case SLIM_EVENT_MOUSEDOWN:
		{
			TUIEventHandler_EmitMouseDownEvent(iself->fUIEventHandler,
											   &ipanel->fAWSEventListenerMouse,
											   in_x, in_y, SLIM_MOUSEBUTTON_LEFT, 0, 1);
			break;
		}
		case SLIM_EVENT_MOUSEUP:
		{
			TUIEventHandler_EmitMouseUpEvent(iself->fUIEventHandler,
											 &ipanel->fAWSEventListenerMouse,
											 in_x, in_y, SLIM_MOUSEBUTTON_LEFT, 0, 1);

			TUIEventHandler_EmitClickEvent(iself->fUIEventHandler,
										   &ipanel->fAWSEventListenerMouse, in_x, in_y,
										   SLIM_MOUSEBUTTON_LEFT, 0, 1);
			break;
		}
	}

#else
#ifdef EBL_USE_MULTIPLE_THREADS
	EBL_postEvent(self, in_event_type, in_x, in_y, in_delta, 0, in_modifiers, 0);
#else
	EBL_sendEvent(self, in_event_type, in_x, in_y, in_delta, 0, in_modifiers, 0);
#endif
#endif

	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_sendKeyPressEvent(hEBL self, slim_word keycode, slim_word keychar, slim_int in_modifiers)
{
	sEBL			*iself = slim_nil;

#ifdef EBL_USE_EVENTLISTENER
	TAWSEventListener	*evl;
	sEBLPanel			*ipanel;
#endif

	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	if (iself->browserLib->fBrowser->fBrowserWindowClass.fBrowserWindow->fFocusedPane)
	{

#ifdef EBL_USE_PAN_ZOOM
		if (EBL_onKeyPressPanZoom(self, keycode) == slim_true)
		{
			return;
		}
#endif
#ifdef EBL_USE_EVENTLISTENER

		ipanel = slim_handle_lock(iself->currentpanel);
		evl = &ipanel->fAWSEventListenerKey;

		if (evl)
		{
			TUIEventHandler_EmitKeyPressEvent(iself->fUIEventHandler, evl, keycode, keychar, 0);
		}

		slim_handle_unlock(iself->currentpanel);

#else
#ifdef EBL_USE_MULTIPLE_THREADS
		EBL_postEvent(self, SLIM_EVENT_KEYPRESS, 0, 0, keycode, keychar, in_modifiers, 0);
#else
		EBL_sendEvent(self, SLIM_EVENT_KEYPRESS, 0, 0, keycode, keychar, in_modifiers, 0);
#endif
#endif

	}

	slim_handle_unlock(self);
}

void EBL_sendKeyReleaseEvent(hEBL self, slim_word keycode, slim_word keychar)
{

	sEBL			*iself;

#ifdef EBL_USE_EVENTLISTENER
	TAWSEventListener	*evl;
	sEBLPanel			*ipanel;
#endif

	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}

	if (iself->browserLib->fBrowser->fBrowserWindowClass.fBrowserWindow->fFocusedPane)
	{

#ifdef EBL_USE_EVENTLISTENER

		ipanel = slim_handle_lock(iself->currentpanel);

		evl = &ipanel->fAWSEventListenerKey;

		if (evl)
		{
			TUIEventHandler_EmitKeyUpEvent(iself->fUIEventHandler, evl, keycode, 0);
		}

		slim_handle_unlock(iself->currentpanel);

#else
#ifdef EBL_USE_MULTIPLE_THREADS
		EBL_postEvent(self, SLIM_EVENT_KEYRELEASE, 0, 0, keycode, keychar, 0, 0);
#else
		EBL_sendEvent(self, SLIM_EVENT_KEYRELEASE, 0, 0, keycode, keychar, 0, 0);
#endif
#endif

	}

	slim_handle_unlock(self);
}

void EBL_setFocusInfoCB(hEBL self,
							EBL_onFocusInfoType in_proc, void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->focusinfoproc = in_proc;
	iself->focusinfoproc_arg = in_arg;

	slim_handle_unlock(self);
}

#ifdef STB_PATCHES_099
#ifdef EZB_USE_NUMPAD_ENTRY

EBL_CB_drawafterfocusoutline gDrawAfterFocusOutlineproc = slim_nil;

void EBL_RegisterCB_drawafterfocusoutline(hEBL self, EBL_CB_drawafterfocusoutline in_proc)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->fDrawAfterFocusOutlineproc = in_proc;
        gDrawAfterFocusOutlineproc = in_proc;
	
	slim_handle_unlock(self);
}
#endif
#endif

void EBL_setScrollInfoCB(hEBL self, EBL_onScrollInfoType in_proc,
									void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	iself->scrollinfoproc = in_proc;
	iself->scrollinfoproc_arg = in_arg;
	slim_handle_unlock(self);
}

void EBL_setVPStateInfoCB(hEBL self,
						  EBL_onVirtualPointerStateInfoType in_proc,
						  void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	iself->virtualpointerproc = in_proc;
	iself->virtualpointerproc_arg = in_arg;
	slim_handle_unlock(self);
}

void EBL_setMouseCursorCB(hEBL self, EBL_onSetMouseCursorType in_proc,
						  void *in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	iself->setmousecursorproc = in_proc;
	iself->setmousecursorproc_arg = in_arg;
	slim_handle_unlock(self);
}

TFocusHandler* EBL_setFocusHandler(hEBL self, TFocusHandler *in_handler)
{
	TFocusHandler *out_handler = slim_nil;

	sEBL	*iself = slim_handle_lock(self);

	out_handler = iself->browserLib->fFocusHandler[BROWSERLIB_RENDERINGMODE_DESKTOP];

	in_handler->fBrowser = iself->browserLib->fBrowser;
	in_handler->fType = SLIM_NF_BRFOCUS_TYPE_CUSTOM;
	iself->browserLib->fFocusHandler[BROWSERLIB_RENDERINGMODE_DESKTOP] = in_handler;
	slim_handle_unlock(self);

	return out_handler;
}

void EBL_completeTextInput(hEBL self)
{	
	EBL_resume(self);
}

void EBL_setSelectedUploadFile(hEBL self, void *in_control,
										 slim_char* in_buf)
{
#ifdef SLIM_CONFIG_USE_PLATE
	TString text = String_NewCS(in_buf);
	TPWSFileSelectControl_SetFullPath((TAWSControl) in_control, text);
	TPWSFileSelectControl_SetDisplayName((TAWSControl)in_control, text);
	TString_Delete(text);
#endif
}

void EBL_completeFileSelection(hEBL self)
{	
	EBL_resume(self);
}

void EBL_setTextInputCB(hEBL self, EBL_onTextInputType in_proc, void* in_arg)
{
	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);
	iself->texteditorproc = in_proc;
	iself->texteditorproc_arg = in_arg;
	slim_handle_unlock(self);
}

void EBL_setFileUploadCB(hEBL self,
						 EBL_onFileControlBrowseType in_filecontrolproc,
									void* in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->filecontrolbrowseproc = in_filecontrolproc;
	iself->filecontrolbrowseproc_arg = in_arg;

	iself->browserLib->fBrowser->fPageDepotClass.fPrepareSpecialFileQueryDataSetCallBack
									= EBL_FileUploadEncodeFileCallback;
	slim_handle_unlock(self);
}

void EBL_setUIUpdateCB(hEBL self, EBL_onUIUpdateType in_proc, void* in_arg)
{
	sEBL* iEBL;

	iEBL = slim_handle_lock(self);
	iEBL->uiproc = in_proc;
	iEBL->uiproc_arg = in_arg;
	slim_handle_unlock(self);
}

#ifdef EBL_USE_DOWNLOADER
void EBL_setDownloaderCB(hEBL self, EBL_onDownloadType in_proc, void* in_arg)
{
	sEBL* iEBL;
	sEBLDownloader* downloader;

	iEBL = slim_handle_lock(self);
	if (iEBL->fDownloader)
	{
		downloader = slim_handle_lock(iEBL->fDownloader);
		downloader->downloadproc = in_proc;
		downloader->downloadproc_arg = in_arg;
		slim_handle_unlock(iEBL->fDownloader);
	}
	slim_handle_unlock(self);
}
#endif

void EBL_completeFileBrowserControl(hEBL self)
{
	sEBL*	iself;

	iself = (sEBL *)slim_handle_lock(self);
	TBrowserLib_Resume(iself->browserLib);
	slim_handle_unlock(self);
}

void EBL_setWMLButtonsUpdateCB(hEBL self, EBL_onWMLButtonsType in_proc, void* in_arg)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	iself->wmlbuttonsproc = in_proc;
	iself->wmlbuttonsproc_arg = in_arg;

	slim_handle_unlock(self);
}

void EBL_getTextInput(hEBL self, void* in_arg, slim_char* inout_buf, slim_int* inout_buflen)
{
	TString		str = 0;
	slim_char	*c;
#ifdef STB_PATCHES_ONCHANGE
	sEBL *iself=slim_handle_lock(self);
	hEBLPanel panel =iself->currentpanel;
	sEBLPanel *ipanel=slim_handle_lock(panel);
	TPageDepot *page =TBrowserPane_PageDepot(ipanel->bw->fRootPane);
	
	if(!iself->fTempTarget){
		iself->fTempTarget=TPageDepot_LocateItem(page, page->fPane->fFocusedEventTarget);
		TPageDepot_UnlocateItem(page, page->fPane->fFocusedEventTarget);
	}

#endif // STB_PATCHES_ONCHANGE
	if (inout_buflen)
	{

#ifdef SLIM_CONFIG_USE_PLATE
		str = TPWSTextControl_GetText((TAWSControl)in_arg);
#else
		str = TTextBoxCompo_TString((TWnd)in_arg);
#endif

		if (str)
		{
			if (inout_buflen)
			{
				*inout_buflen = TString_Length(str);
			}
			
#ifdef STB_PATCHES_ONCHANGE
			c = TString_Lock(str);
			if(slim_strcmp(SLIM_T(""),c)!=0)
			{
				
				if(!iself->fTempInputString){
						iself->fTempInputString=slim_memory_alloc(sizeof(slim_char)*(slim_strlen(c)+1));
						slim_strcpy(iself->fTempInputString, c);
				}
			}
			TString_Unlock(str);
			
#endif  /*STB_PATCHES_ONCHANGE*/

			if (inout_buf)
			{
				c = TString_Lock(str);
				if (c)
				{
					slim_strcpy(inout_buf, c);
				}
				TString_Unlock(str);
			}
		}
#ifdef STB_PATCHES_ONCHANGE

		else
			iself->fTempInputString = slim_nil;
#endif // STB_PATCHES_ONCHANGE
	}
#ifdef  STB_PATCHES_ONCHANGE
	slim_handle_unlock(panel);
	slim_handle_unlock(self);
#endif //  STB_PATCHES_ONCHANGE
}

void EBL_setTextInput(hEBL self, void* in_arg, slim_char* in_buf, slim_int in_buflen)
{
    
#ifdef STB_PATCHES_ONCHANGE
    sEBL *iself=slim_handle_lock(self);
	hEBLPanel panel;
	sEBLPanel *ipanel;
	TPageDepot *page ;
	panel =iself->currentpanel;
	ipanel=slim_handle_lock(panel);
	page =TBrowserPane_PageDepot(ipanel->bw->fRootPane);
	
	
#endif /* STB_PATCHES_ONCHANGE*/
#ifdef SLIM_CONFIG_USE_PLATE
	EBL_PLTextResultProc(self, EBL_E_TEXTBOX_RESULT_OK, in_buf, in_buflen, in_arg);
#else
	TTextBoxCompo_SetSS((TWnd)in_arg, in_buf, in_buflen);
	TTextBoxCompo_SetSelectedRange((TWnd)in_arg, 0, 0, 0);
#endif
#ifdef STB_PATCHES_ONCHANGE
	if(iself->fTempInputString==slim_nil){
		if(in_buf!=slim_nil){
			TPageDepot_FireOnChange(page,iself->fTempTarget,slim_true);
		}
	}else{
		if(in_buf!=slim_nil){
			if(slim_strcmp(iself->fTempInputString,in_buf)!=0)
				TPageDepot_FireOnChange(page, iself->fTempTarget,slim_true);
		}else{
			TPageDepot_FireOnChange(page,  iself->fTempTarget,slim_true);
		}
		slim_memory_free(iself->fTempInputString);
		iself->fTempInputString=slim_nil;
	}
		

	iself->fTempTarget=slim_nil;
slim_handle_unlock(panel);
slim_handle_unlock(self);
#endif
}

void EBL_setBookmarkCategoryPath(hEBL self, slim_char* in_filename)
{
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
	
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fBookmarkPath, String_NewCS(in_filename));
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
    #else        
	EBL_activatePrefSets(self, slim_nil, &set);
    #endif
	EBL_finalizeEBLPrefSet(&set);
#endif
}

slim_bool EBL_loadSettingsFromFile(hEBL self, slim_char* in_filename,
									sEBLPrefSet* inout_EBLPref,
									TBrowserPrefSet* inout_browserPref)
{
	return EBLSettingsManager_loadFromFile(self, in_filename,
										   inout_EBLPref, inout_browserPref);
}

slim_bool EBL_saveSettingsToFile(hEBL self, slim_char* in_filename,
									   sEBLPref* in_EBLPref,
									   TBrowserPref* in_browserPref)
{
	return EBLSettingsManager_saveToFile(self, in_filename, in_EBLPref,
										 in_browserPref);
}

slim_bool EBL_loadSettingsFromBuffer(hEBL self, slim_byte* in_buffer,
									  slim_int in_bufferLen,
									  sEBLPrefSet* inout_EBLPref,
									  TBrowserPrefSet* inout_browserPref)
{
	return EBLSettingsManager_loadFromBuffer(self, in_buffer,
											 in_bufferLen, inout_EBLPref,
											 inout_browserPref);
}

slim_bool EBL_saveSettingsToBuffer(hEBL self, slim_byte* inout_buffer,
									slim_int* inout_bufferLen,
									sEBLPref* in_EBLPref,
									TBrowserPref* in_browserPref)
{
	return EBLSettingsManager_saveToBuffer(self, inout_buffer,
										inout_bufferLen, in_EBLPref,
										in_browserPref);
}

slim_bool EBL_loadEnvSettings(hEBL self, sEBLEnvironmentPrefs *in_envPrefs)
{
	slim_bool			ret = slim_false;
	slim_int			retIni = SLIM_E_GENERIC;

	retIni = EBL_readEnvFromIniFile(self, in_envPrefs);

	if (SLIM_E_OK == retIni)
	{
		ret = slim_true;
	}

	return ret;
}

slim_bool EBL_setMaxBookmarkCount(hEBL self, slim_int in_maxNumber)
{
	slim_bool			ret = slim_false;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL*			iself;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLPrefSet		set;
#endif

	iself = (sEBL *)slim_handle_lock(self);
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkManager_setMaxBookmarks(iself->fBookmarkManager, in_maxNumber);	
	}
	slim_handle_unlock(self);

#ifdef EBL_USE_SETTINGS_MANAGER
	EBL_initializeEBLPrefSet(&set, slim_false);
	EBL_setEBLPrefSet(&set, fMaxNumberBookmarks, in_maxNumber);
    #ifdef SLIM_CONFIG_USE_HBBTV
        EBL_activatePrefSets(self, slim_nil, &set, slim_nil);
    #else
	EBL_activatePrefSets(self, slim_nil, &set);
    #endif
	EBL_finalizeEBLPrefSet(&set);
#endif

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

#ifdef STB_PATCHES_138

/* Supporting functions for historymanager */
slim_bool EBL_editHistoryItem(hEBL self, slim_int in_id,
slim_char* in_customValue)
{
	slim_bool ret = slim_false;
#ifdef EZB_USE_HISTORY_MANAGER
	sEBL	*iself;
	
	iself = (sEBL *)slim_handle_lock(self);
	ret = EBLHistoryManager_updateHistoryItem(iself->fHistoryManager,
		  in_id, in_customValue);

	slim_handle_unlock(self);
#endif
	return ret;
}

#endif /*STB_PATCHES_138*/

slim_int EBL_addBookmark(hEBL self, slim_char* in_url,
								slim_char* in_title,
								slim_char* in_description,
								slim_int in_category,
								slim_char* in_customValueOne,
								slim_char* in_customValueTwo,
								slim_char* in_customValueThree)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBLPanel *ipanel;	
	sEBL *iself;
	TString tmpTitleT = 0;
	TString tmpURLT = 0;
	slim_int	urlLength = 0;
	TBrowser* iBrowser;
	slim_int err, mode;

	iself = (sEBL *)slim_handle_lock(self);	

	if (iself->currentpanel)
	{
		ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);

		/* Add current internet page as bookmark */
		if (in_url == slim_nil)
		{
			iBrowser = EBL_getBrowser(self);
			mode = iBrowser->fPref.fUseIDN ? SLIM_URL_READABLE_DEFAULT_IDN : SLIM_URL_READABLE_DEFAULT_NOIDN ;
			err = TBrowser_PaneMakeURLReadableString(iBrowser, TBrowserWindow_RootPane(ipanel->bw),
					LangSetInfo_GetArchCharSet(iBrowser->fPref.fI18NArchLangSet), mode, &tmpURLT);
			
			/*tmpURLT = TBrowser_WindowMakeRootPaneURL(iself->browserLib->fBrowser, ipanel->bw);*/
			if (tmpURLT)
			{
				urlLength = TString_Length(tmpURLT);
				in_url = TString_Lock(tmpURLT);
				TString_Unlock(tmpURLT);		

				if (in_url && in_title == slim_nil)
				{
					tmpTitleT = TBrowser_WindowMakeRootPaneTitle(iself->browserLib->fBrowser, ipanel->bw);
					if (tmpTitleT)
					{
						in_title = TString_Lock(tmpTitleT);
						TString_Unlock(tmpTitleT);
					}
				}
			}
		}
		else
		{
			urlLength = slim_strlen(in_url);
		}

		
		if ((urlLength > 0) && 
			/*bug fix for bug-503*/(0 != slim_strcmp(in_url, SLIM_T("about:blank"))))
		{
			/*bug fix for bug-499*/
			if(slim_nil == in_customValueThree || !slim_strlen(in_customValueThree))
			{
				in_customValueThree = in_url;
			}	
			ret = EBLBookmarkCategoryManager_addBookmark(iself->fBookmarkManager, in_url,
				  in_title, in_description, in_category, in_customValueOne,
				  in_customValueTwo, in_customValueThree, slim_true);

#ifdef EBL_USE_SECUREFILE_MANAGER
			if (ret > 0)
			{
				/* Save new bookmark list */
				if (EBLBookmarkCategoryManager_SaveFiles(iself->fBookmarkManager, in_category)
					!= EBL_BF_SECURE_FILE_OK)
				{
					ret = 0;
				}
			}
#endif
		}

		slim_handle_unlock(iself->currentpanel);

		if(tmpURLT)
			TString_Delete(tmpURLT);
		if(tmpTitleT)
			TString_Delete(tmpTitleT);
	}
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_bool EBL_deleteBookmark(hEBL self, slim_int in_id, slim_int in_category)
{
	slim_bool	retBool;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL*	iself;
	slim_int	retInt; 
	iself = (sEBL *)slim_handle_lock(self);	
	retBool = EBLBookmarkCategoryManager_deleteBookmark(iself->fBookmarkManager,
														in_id, in_category);
	retInt = EBLBookmarkCategoryManager_SaveFiles(iself->fBookmarkManager,
												  in_category);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retBool;
}

void EBL_deleteAllBookmarks(hEBL self)
{
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL*				iself;
	sEBLBookmarkManager*		ibookmarks;
	slim_int	i;

	iself = (sEBL *)slim_handle_lock(self);	
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);

	for (i = 0; i < ibookmarks->fCurrentNumberCategories; i++)
 	{
		EBLBookmarkCategoryManager_deleteAllBookmarksOfCategory
								   (iself->fBookmarkManager, i);
	}

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
}

slim_bool EBL_editBookmark(hEBL self, slim_int* in_out_id, slim_char* in_url,
		  slim_char* in_title, slim_char* in_description, slim_int in_category,
		  slim_int in_categoryOld, slim_char* in_customValueOne, slim_char* in_customValueTwo,
		  slim_char* in_customValueThree)
{
	slim_bool ret=slim_false;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);
	ret = EBLBookmarkCategoryManager_updateBookmark(iself->fBookmarkManager, in_out_id, in_url,
													in_title, in_description, in_category,
													in_categoryOld, in_customValueOne,
													in_customValueTwo, in_customValueThree);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getFirstBookmark(hEBL self, slim_char* out_url, slim_int* in_out_urlLen,
									slim_char* out_title, slim_int* in_out_titleLen,
									slim_char* out_description, slim_int* in_out_descriptionLen,
									slim_int in_category, slim_char* out_customValueOne,
									slim_int* in_out_customValueOneLen, slim_char* out_customValueTwo,
									slim_int* in_out_customValueTwoLen, slim_char* out_customValueThree,
									slim_int* in_out_customValueThreeLen)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	/* Check if bookmarkmanager is registered */
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getFirstBookmark(iself->fBookmarkManager,
			  out_url, in_out_urlLen, out_title, in_out_titleLen,
			  out_description, in_out_descriptionLen, in_category, out_customValueOne,
			  in_out_customValueOneLen, out_customValueTwo,
			  in_out_customValueTwoLen, out_customValueThree,
			  in_out_customValueThreeLen);
	}

	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getNextBookmark(hEBL self, slim_char* out_url,
								   slim_int* in_out_urlLen, slim_char* out_title,
								   slim_int* in_out_titleLen, slim_char* out_description,
								   slim_int* in_out_descriptionLen, slim_int in_category,
								   slim_char* out_customValueOne, slim_int* in_out_customValueOneLen,
								   slim_char* out_customValueTwo, slim_int* in_out_customValueTwoLen,
								   slim_char* out_customValueThree, slim_int* in_out_customValueThreeLen)
{
	slim_int ret=-1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	
	ret = EBLBookmarkCategoryManager_getNextBookmark(iself->fBookmarkManager, out_url,
		  in_out_urlLen, out_title, in_out_titleLen, out_description,
		  in_out_descriptionLen, in_category, out_customValueOne, in_out_customValueOneLen,
		  out_customValueTwo, in_out_customValueTwoLen, out_customValueThree, in_out_customValueThreeLen);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;

}

slim_int EBL_getNthBookmark(hEBL self, slim_int in_id, slim_char *out_url,
								  slim_int *inout_urlLen, slim_char *out_title,
								  slim_int* inout_titleLen, slim_char* out_description,
								  slim_int* inout_descriptionLen, slim_int in_category,
								  slim_char* out_customValueOne, slim_int* inout_customValueOneLen,
								  slim_char* out_customValueTwo, slim_int* inout_customValueTwoLen,
								  slim_char* out_customValueThree, slim_int* inout_customValueThreeLen)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getNthBookmark(iself->fBookmarkManager,
			  in_id, out_url, inout_urlLen, out_title, inout_titleLen,
			  out_description, inout_descriptionLen, in_category,
			  out_customValueOne, inout_customValueOneLen, out_customValueTwo,
			  inout_customValueTwoLen, out_customValueThree,
			  inout_customValueThreeLen);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getBookmarkIndex(hEBL self, slim_int in_pix, slim_int in_category)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getBookmarkIndex(iself->fBookmarkManager,
				in_pix, in_category);
	}
	
	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getBookmarkPixByIndex(hEBL self, slim_int in_index, slim_int in_category)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	
	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getBookmarkPixByIndex(iself->fBookmarkManager,
				in_index, in_category);
	}
	
	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getBookmarkByURL(hEBL self, slim_char* in_url, slim_int* out_category)
{
	slim_int	retval = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL*	iself;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		retval = EBLBookmarkCategoryManager_getBookmarkIfExists
		 		 (iself->fBookmarkManager, in_url, out_category);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retval;
}

slim_int EBL_getBookmarkCountInCategory(hEBL self, slim_int in_category)
{
	slim_int ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	ret = EBLBookmarkCategoryManager_getCountBookmarksInCategory(iself->fBookmarkManager, in_category);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret ;
}

slim_int EBL_getAllBookmarkCount(hEBL self)
{
	slim_int				ret = 0;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL*				iself;

	iself = (sEBL *)slim_handle_lock(self);
	ret = EBLBookmarkCategoryManager_countAllBookmarks(iself->fBookmarkManager);
	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getFirstBookmarkCategory(hEBL self, slim_char* in_out_categoryName,
 								    slim_int* in_out_categoryNameLength,
 								    slim_int* out_customValueOne, slim_int* out_customValueTwo)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager != 0)
	{
		ret = EBLBookmarkCategoryManager_getFirstCategory(iself->fBookmarkManager,
						in_out_categoryName, in_out_categoryNameLength,
						out_customValueOne,	out_customValueTwo);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_getNextBookmarkCategory(hEBL self, slim_char* in_out_categoryName,
								   slim_int* in_out_categoryNameLength,
								   slim_int* out_customValueOne,
								   slim_int* out_customValueTwo)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL* iself;
	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager != 0)
	{
		ret = EBLBookmarkCategoryManager_getNextCategory(iself->fBookmarkManager,
					self, in_out_categoryName, in_out_categoryNameLength,
					out_customValueOne,	out_customValueTwo);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBL_addBookmarkCategory(hEBL self, slim_char* in_categoryName,
		 slim_int in_customValueOne, slim_int customValueTwo)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;
	slim_int retval;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager != 0)
	{
		ret = EBLBookmarkCategoryManager_addCategory
			  (self, in_categoryName,
			   in_customValueOne, customValueTwo);
	}
	if (ret >= 0)
	{
		/* Save new category list */
		retval = EBLBookmarkCategoryManager_SaveCategories(iself->fBookmarkManager);
	}


	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_bool EBL_editBookmarkCategory(hEBL self, slim_int in_id,
								  slim_char* in_categoryName,
								  slim_int in_customValueOne,
								  slim_int in_customValueTwo)
{
	slim_bool retval = slim_false;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		retval = EBLBookmarkCategoryManager_updateCategory(iself->fBookmarkManager,
							  		 	in_id, in_categoryName, in_customValueOne,
										in_customValueTwo);
	}
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retval;
}

slim_bool EBL_deleteBookmarkCategory(hEBL self, slim_int in_categoryID, slim_int move)
{
	slim_bool	retval;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL	*iself;

	iself = (sEBL *)slim_handle_lock(self);
	retval = EBLBookmarkCategoryManager_deleteCategory(iself->fBookmarkManager,
									   				   in_categoryID, move);

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return retval;
}

slim_int EBL_getBookmarkCategoryCount(hEBL self)
{
	slim_int ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER
	
	sEBL* iself;

	iself = (sEBL *)slim_handle_lock(self);

	if (iself->fBookmarkManager)
	{
		ret = EBLBookmarkCategoryManager_getNumCategories(iself->fBookmarkManager);
	}

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

void EBL_setPanZoomInfo(hEBL self, slim_bool in_panzoom, TRect* in_rect)
{
	sEBL* iBrowser;

	iBrowser = (sEBL*)slim_handle_lock(self);
#ifdef EBL_USE_PAN_ZOOM
	iBrowser->fPanZoomMode = in_panzoom;
	iBrowser->fHollowRect = *in_rect;
#endif
	slim_handle_unlock(self);
}

slim_bool EBL_getPanZoomInfo(hEBL self, TRect* out_rect)
{
	sEBL* iBrowser;
	slim_bool ret = slim_false;

	iBrowser = (sEBL*)slim_handle_lock(self);
#ifdef EBL_USE_PAN_ZOOM
	ret = iBrowser->fPanZoomMode;
	*out_rect = iBrowser->fHollowRect; 
#endif
	slim_handle_unlock(self);
	return ret;
}



slim_bool EBL_onKeyPressPanZoom(hEBL self, slim_word keycode)
{
#ifdef EBL_USE_PAN_ZOOM
	sEBL* iself;
	TBrowserPane* pane;
	sEBLPanel* ipanel;
	slim_bool panzoom;
	slim_int dx,dy;
	slim_bool repaint = slim_false;
#endif
	slim_bool ret = slim_false;
#ifdef EBL_USE_PAN_ZOOM
	iself = (sEBL *)slim_handle_lock(self);
	panzoom = (iself->fPanZoomMode && iself->currentpanel);
	if (panzoom)
	{
		slim_int oldtop, oldleft;
		TRect contentrect;
		slim_bool upborder, downborder, leftborder, rightborder;
		slim_int cw,ch,dw,dh;
		ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);
		pane = TBrowserWindow_RootPane(ipanel->bw);
		oldtop = pane->fPageLayout.fDisplayTop;
		oldleft = pane->fPageLayout.fDisplayLeft;
		dw = pane->fPageLayout.fDocumentWidth;
		dh = pane->fPageLayout.fDocumentHeight;
		cw = TPageLayout_ContentWidth(&pane->fPageLayout);
		ch = TPageLayout_ContentHeight(&pane->fPageLayout);
		TRect_SetXYWH(&contentrect,0,0,cw,ch);
		
		switch(keycode)
		{
		case SLIM_VK_LEFT:
			dx = -ipanel->fPanZoomStepSize;
			dy = 0;
			break;
		case SLIM_VK_RIGHT:
			dx = ipanel->fPanZoomStepSize;
			dy = 0;
			break;
		case SLIM_VK_DOWN:
			dx = 0;
			dy = ipanel->fPanZoomStepSize;
			break;
		case SLIM_VK_UP:
			dx = 0;
			dy = -ipanel->fPanZoomStepSize;
			break;
		case SLIM_VK_ENTER:
			panzoom = slim_false;
			if (ipanel->fZoomed == slim_true)
			{
				EBLPanel_setMag(iself->currentpanel,1,1);
				ipanel->fZoomed = slim_false;
				ipanel->fScrollRequested = slim_true;
				ipanel->fScrollRequestedWithRect = slim_false;
				ipanel->fScrollX = (oldleft+ipanel->fPanZoomRect.fX)*ipanel->fDenominatorZoomed/ipanel->fNumeratorZoomed;
				ipanel->fScrollY = (oldtop+ipanel->fPanZoomRect.fY)*ipanel->fDenominatorZoomed/ipanel->fNumeratorZoomed;
				EBLPanel_setPanZoom(iself->currentpanel, slim_false, 30, 1);
			}
			else
			{
				ipanel->fZoomed = slim_true;
				EBLPanel_setMag(iself->currentpanel,
					ipanel->fNumeratorZoomed,ipanel->fDenominatorZoomed);
				ipanel->fScrollRequested = slim_true;
				ipanel->fScrollRequestedWithRect = slim_true;
				{
					slim_int x,y,w,h;
					w = (cw*ipanel->fNumeratorZoomed)/ipanel->fDenominatorZoomed;
					h = (ch*ipanel->fNumeratorZoomed)/ipanel->fDenominatorZoomed;
					x = oldleft*ipanel->fNumeratorZoomed/ipanel->fDenominatorZoomed;
					y = oldtop*ipanel->fNumeratorZoomed/ipanel->fDenominatorZoomed;

					/*fScroll will not be used!!*/
					ipanel->fScrollX = 0;
					ipanel->fScrollY = 0;
					TRect_SetXYWH(&ipanel->fRequestRect,x,y,w,h);
				}
				/*EBLPanel_setPanZoom(iself->currentpanel, slim_false, 30);*/
			}
			break;
		default:
			panzoom = slim_false;
			break;
		}
		if (panzoom)
		{

			upborder = downborder = leftborder = rightborder = slim_false;
			if (oldtop == 0)
			{
				upborder = slim_true;
			}
			if (oldtop >= dh-ch)
			{
				downborder = slim_true;
			}
			if (oldleft == 0)
			{
				leftborder = slim_true;
			}
			if (oldleft >= dw-cw)
			{
				rightborder = slim_true;
			}
/*			if (!(upborder || downborder || leftborder || rightborder))*/
			{
				TBrowserPane_ScrollBy(pane,dx,dy);
			}
			{
				TRect cont;
/*
				TPageLayout_CalcScrolledPosition(pane, dx, dy, &left, &top);
				new_dx = left - pane->fPageLayout.fDisplayLeft;
				new_dy = top - pane->fPageLayout.fDisplayTop;
*/
				cont = iself->fHollowRect;
/*
				cont.fY = (ch-cont.fHeight)/2;
				cont.fX = (cw-cont.fWidth)/2;
*/
				if ((pane->fPageLayout.fDisplayTop == 0) && (oldtop == pane->fPageLayout.fDisplayTop))
				{
/* we are on the top and no y-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_UP:
						cont.fY -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_DOWN:
						cont.fY += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition(&cont, &contentrect, ipanel->fPanZoomStepSize);
				}
				else if ((pane->fPageLayout.fDisplayTop == (dh-ch)) && (oldtop == pane->fPageLayout.fDisplayTop))
				{
/* we are on the bottom and no y-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_UP:
						cont.fY -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_DOWN:
						cont.fY += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition( &cont, &contentrect, ipanel->fPanZoomStepSize);
				}
				else
				{
					switch(keycode)
					{
						case SLIM_VK_DOWN:
						{
							cont.fY += ipanel->fPanZoomStepSize;
							break;
						}
					}
/*
					cont.fY = (ch-cont.fHeight)/2;
					cont.fY += ipanel->fPanZoomStepSize;
					cont.fY = (ch - ipanel->fPanZoomStepSize)/2;
*/
				}
				if ((pane->fPageLayout.fDisplayLeft == 0) && (oldleft == pane->fPageLayout.fDisplayLeft))
				{
/* we are on the left and no x-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_LEFT:
						cont.fX -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_RIGHT:
						cont.fX += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition( &cont, &contentrect, ipanel->fPanZoomStepSize );
				}
				else if ((pane->fPageLayout.fDisplayLeft == (dw-cw)) && (oldleft == pane->fPageLayout.fDisplayLeft))
				{
/* we are on the right and no x-axis scroll occured */
					switch(keycode)
					{
					case SLIM_VK_LEFT:
						cont.fX -= ipanel->fPanZoomStepSize;
						break;
					case SLIM_VK_RIGHT:
						cont.fX += ipanel->fPanZoomStepSize;
						break;
					}
					CheckRectRangeByPosition( &cont, &contentrect, ipanel->fPanZoomStepSize);
				}
				else
				{
					switch(keycode)
					{
						case SLIM_VK_RIGHT:
						{
							cont.fX += ipanel->fPanZoomStepSize;
							break;
						}
					}
/*
					cont.fX = (cw-cont.fWidth)/2;
					cont.fX += ipanel->fPanZoomStepSize;
					cont.fX = (cw-ipanel->fPanZoomStepSize)/2;
*/
				}
				ipanel->fPanZoomRect = cont;
				iself->fHollowRect = cont;
				repaint = slim_true;
			}
		}
		slim_handle_unlock(iself->currentpanel);
	}
	slim_handle_unlock(self);
	if (repaint)
	{
		EBL_sendPaintEvent(self);
	}
	if (panzoom)
	{
		ret = slim_true;
	}
#endif
	return ret;
}

void EBL_getSettingsSnapshot(hEBL self, TBrowserPref* out_browserPrefs,
								   sEBLPref* out_EBLPrefs)
{
	sEBL* iself;
	sEBLSettingsManager* iSettings;

	iself = (sEBL *)slim_handle_lock(self);

	if (out_browserPrefs)
	{
		*out_browserPrefs = iself->browserLib->fBrowser->fPref;
	}
	if (out_EBLPrefs)
	{
#ifdef EBL_USE_SETTINGS_MANAGER
		iSettings = slim_handle_lock(iself->fSettingsManager);
		*out_EBLPrefs = iSettings->fEBLSettings;
#endif
		slim_handle_unlock(iself->fSettingsManager);
	}

	slim_handle_unlock(self);
}

void EBL_sendWMLEnterButtonEvent(hEBL self, slim_int in_arg, slim_int in_index) 
{
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport support;
	TBrowserWindow *bw;
	TBrowser *browser;
	TAWSPane pane;
	slim_int type;
	slim_bool optional;
	slim_pix target, pix;
	TAWSEvent event;
	hEBLPanel panel;
	sEBL* iself;
	slim_int buttoncount;

	iself = (sEBL *)slim_handle_lock(self);
	panel = iself->currentpanel;
	browser = iself->browserLib->fBrowser;
	buttoncount = iself->fWMLButtonsCount;
	slim_handle_unlock(self);
	if ((!buttoncount) || (in_index < 0) || (in_index >= buttoncount))
	{
		return;
	}
	bw = EBLPanel_getBrowserWindow(panel);
	support = TPaneCompo_WMLSupport((TAWSPane)in_arg);
	pix = TWMLSupport_Nth( support, in_index );
	TWMLSupport_GetItem( support, pix, &pane, &type, &optional, &target );
	event.fType = SLIM_EVENT_WML_ACTION;
	event.fTargetPane = TBrowserWindow_FocusedPane( bw );
	event.fPageInputPix = target;
	TBrowserPane_NotifyUIEvent(TBrowserWindow_FocusedPane(bw), &event);
#endif
}

slim_int EBL_getFirstHistoryItem(hEBL self, slim_char* out_url,
								 slim_int* inout_urlLen,
								 slim_char* out_title,			
								 slim_int* inout_titleLen,
								 slim_char* out_customValue,
								 slim_int* inout_customValueLen)
{
	/*the following 2 param are not used in 3.5 */
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;	
	slim_pix			pix = 0;
	
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return 0;
	}

	pix = TSpecList_First(&visit->fList);
	
	out_customValue = slim_nil;
	inout_customValueLen = slim_nil;

	if (out_title)
	{
		*out_title = 0;
	}

	if (pix && (slim_int)pix != -1)
	{
		TSpecList_GetItem(&list, pix, &entry);
		if (entry.fTitle != 0 )
		{
			if (inout_titleLen )
			{
				
				*inout_titleLen = TString_Length(entry.fTitle);
			}
			if (out_title)
			{
				slim_strncpy(out_title, TString_Lock(entry.fTitle), *inout_titleLen);
				slim_memcpy(&out_title[*inout_titleLen], "\0", 1);
				TString_Unlock(entry.fTitle);
			}
		}
		EBL_getFirstVisitString(self,out_url, inout_urlLen);
	}
	slim_handle_unlock(self);

	return (int)pix;
}
slim_int EBL_getNextHistoryItem(hEBL self, slim_pix in_curpix,slim_char* out_url,
								 slim_int* inout_urlLen,
								 slim_char* out_title,			
								 slim_int* inout_titleLen,
								 slim_char* out_customValue,
								 slim_int* inout_customValueLen)
{
	/*the following 2 param are not used in 3.5 */
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;	
	slim_pix			pix = 0;
	
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return 0;
	}

	pix = TSpecList_Next(&visit->fList, in_curpix);
	
	out_customValue = slim_nil;
	inout_customValueLen = slim_nil;
	
	if (out_title)
	{
		*out_title = 0;
	}
	
	if (pix && (slim_int)pix != -1)
	{
		TSpecList_GetItem(&list, pix, &entry);
			
		if (entry.fTitle != 0 )
		{
			if (inout_titleLen )
			{
				
				*inout_titleLen = TString_Length(entry.fTitle);
			}
			if (out_title)
			{
				slim_strncpy(out_title, TString_Lock(entry.fTitle), *inout_titleLen);
				slim_memcpy(&out_title[*inout_titleLen], "\0", 1);
				TString_Unlock(entry.fTitle);
			}
		}
		
			EBL_getNextVisitString(self,pix, out_url, inout_urlLen);
	}
	slim_handle_unlock(self);
	
	return (int)pix;
}

slim_bool EBL_setMaxHistoryItems(hEBL self, slim_int in_maxNumber)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	if (visit)
	{
		visit->fClass->fMaxEntries = in_maxNumber;
		iebl->browserLib->fBrowser->fPref.fMaxVisits = in_maxNumber;
	}	
	slim_handle_unlock(self);

	return visit != slim_nil;
}

slim_int EBL_getHistoryItemsCount(hEBL self)
{
	slim_int count = 0;
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	if (visit)
		count = visit->fList.fBase.fLength;
	slim_handle_unlock(self);
	return count;
}

slim_bool EBL_deleteHistoryItem(hEBL self, slim_int in_id)
{
	/*in_id is actually slim_pix */
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	slim_pix             item = slim_nil;
	TBrowserVisitEntry	entry;
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return slim_false;
	}
	
	item = EBLList_findItem(&list, (slim_pix)in_id, &entry);
	slim_handle_unlock(self);
	if (item)
		EBLList_removeHistoryItem(visit, item);

	return item != slim_nil;
}

void EBL_deleteAllHistoryItems(hEBL self)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);

	EBLList_removeAll(visit);
	slim_handle_unlock(self);
}

slim_pix EBL_getFirstVisitString(hEBL self, slim_char *out_buf,
												  slim_int *out_buflen)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;	
	slim_pix			pix = 0;
	
	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return slim_nil;
	}

	pix = TSpecList_First(&visit->fList);

	if (out_buflen)
	{
		*out_buflen = 0;
	}

	if (pix && (slim_int)pix != -1)
	{
		TSpecList_GetItem(&list, pix, &entry);

		if (out_buflen)
		{
			*out_buflen = TURLString_Length(entry.fURL);
		}
		if (out_buf)
		{
			slim_strncpy(out_buf, TURLString_Lock(entry.fURL), *out_buflen);
			slim_memcpy(&out_buf[*out_buflen], "\0", 1);
			TURLString_Unlock(entry.fURL);
		}

		pix = TSpecList_Next(&list, pix);
	}	
	slim_handle_unlock(self);
	return pix;
}

slim_pix EBL_getNextVisitString(hEBL self, slim_pix in_pix, slim_char *out_buf,
												  slim_int *out_buflen)
{
	sEBL			*iebl = (sEBL *)slim_handle_lock(self);
	TBrowserVisit		*visit = TBrowser_VisitList(iebl->browserLib->fBrowser);
	TSpecList			list = visit->fList;
	TBrowserVisitEntry	entry;
	slim_pix			pix = 0;

	if (EBL_getHistoryItemsCount(self) == 0)
	{
		slim_handle_unlock(self);
		return slim_nil;
	}

	if (out_buflen)
	{
		*out_buflen = 0;
	}

	if (in_pix && (slim_int)in_pix != (slim_int)-1)
	{
		slim_memset(&entry, 0, sizeof(TBrowserVisitEntry));
		TSpecList_GetItem(&list, in_pix, &entry);
				
		if (out_buflen)
		{
			*out_buflen = TURLString_Length(entry.fURL);
		}
		if (out_buf)
		{
			slim_strncpy(out_buf, TURLString_Lock(entry.fURL), *out_buflen);
			slim_memcpy(&out_buf[*out_buflen], "\0", 1);
			TURLString_Unlock(entry.fURL);
		}
	
		pix = TSpecList_Next(&list, in_pix);
	}
	return pix;
}

slim_int calculateAlignedBufferLen(slim_int in_len)
{
	slim_int	len = 0;

	len = (in_len + 3) / 4;
	len *= 4;
	return len;
}

void EBL_setCurrentVitualCanvas(hEBL self, slim_bool in_fixedwindow, slim_int in_width, slim_int in_height)
{
	sEBL* iself;
	sEBLPanel *iPanel;
	
	if(self)
	{
		iself = (sEBL *)slim_handle_lock(self);
		iPanel = (sEBLPanel*)slim_handle_lock(iself->currentpanel);

		if(iPanel)
		{
			iPanel->fVirtualWidth = in_width;
			iPanel->fVirtualHeight = in_height;
			iPanel->fFixedWindowMode = in_fixedwindow;
		}
		
		slim_handle_unlock(iself->currentpanel);
		slim_handle_unlock(self);
	}
}


slim_bool	EBL_getCurrentVitualCanvas(hEBL self, slim_int *out_width, slim_int *out_height)
{
	slim_bool ret = slim_false;
	
	sEBL* iself;
	sEBLPanel *iPanel;
	
	*out_width = -1;
	*out_height = -1;
	
	if(self)
	{
		iself = (sEBL *)slim_handle_lock(self);
		iPanel = (sEBLPanel*)slim_handle_lock(iself->currentpanel);

		if(iPanel)
		{
			*out_width = iPanel->fVirtualWidth;
			*out_height = iPanel->fVirtualHeight;
			ret = iPanel->fFixedWindowMode;
		}
		
		slim_handle_unlock(iself->currentpanel);
		slim_handle_unlock(self);
	}
	return ret;
}

#ifdef EBL_USE_DRAWATONCE
void EBL_enableDrawAtOnce(hEBL self, slim_bool in_enable)
{
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	TBrowser* br = iself->browserLib->fBrowser;
	br->fEnableDrawAtOnce = in_enable;
	slim_handle_unlock(self);
}

void EBL_SyncCommand(TBrowser* self, TBrowserCommand* in_command)
{
	hEBL ebl;

	ebl = (hEBL)self->fApp;

	if (in_command->fCommandID == SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE)
	{
		if (in_command->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCDONE)
		{
			if (self->fEnableDrawAtOnce)
				ForceToReFlush(ebl);
		}
	}
}

#ifdef STB_PATCHES_CUSTOM_DAO_SYNC
void EBL_SetSyncCommandCB(hEBL self, SyncCommandHandler in_sync_CB)
{
	sEBL	*iself;
	if (slim_nil != self)
	{
		iself = (sEBL *)slim_handle_lock(self);
		iself->browserLib->fBrowser->fSyncCommandhandler = in_sync_CB;
		return;
	}
}
#endif /* STB_PATCHES_CUSTOM_DAO_SYNC */

#endif

#ifdef STB_PATCHES_101
#ifdef EZB_USE_SDK_END_SCRIPT_CB
void EBL_SetFinishEventHandlingCallback(hEBL self, void (*pFinishEventHandlingCallback)(slim_opaque in_opaque))
{
	sEBL* iself;
	iself = (sEBL*)slim_handle_lock(self);
	/* end of JS event listener script callback registration */
	iself->browserLib->fBrowser->fPageDepotClass.fFinishEventHandlingCallback = pFinishEventHandlingCallback;

	slim_handle_unlock(self);
}
#endif /*EZB_USE_SDK_END_SCRIPT_CB*/
#endif /* end of patch 101 */

/* Add function definitions */
#ifdef STB_PATCHES_103
#ifdef EZB_USE_HEAP_INFO
#ifdef SLIM_CONFIG_MOD_MEMORY
slim_int EBL_heap_used(void)
{
	TTank *main_tank = Tank_MainTank();
	TTank *tank;

	slim_int sum = EBL_heap_main();

	tank = main_tank->fNext;
	while(tank != main_tank)
	{
		sum += EBL_heap_detail((TAttachTank)tank);
		tank = tank->fNext;
	}

	return sum;
}

slim_int EBL_heap_main(void)
{
	TTank *main_tank = Tank_MainTank();

	return (main_tank->fHeapBreak - main_tank->fHeapBase - (main_tank->fRemainingBlocks << SLIM_MEMORY_BLOG)) / 1024;
}

slim_int EBL_heap_detail(TAttachTank in_tank)
{
	TTank *tank = (TTank *)in_tank;

	if(tank == slim_nil)
		return EBL_heap_main();

	return (tank->fHeapBreak - tank->fHeapBase - (tank->fRemainingBlocks << SLIM_MEMORY_BLOG)) / 1024;
}
#endif /* SLIM_CONFIG_MOD_MEMORY */
#endif /* EZB_USE_HEAP_INFO */
#endif /* end of patch 103*/

#ifdef EBL_USE_JAVASCRIPT_EXT
slim_int EBL_StartJSExt(TBrowserPane *self);
void EBL_StartJSExtCommand(TBrowserPane* self)
{
	EBL_StartJSExt(self);
}
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
TWebDataManager* EBL_getWebDataManager(hEBL self)
{
	TWebDataManager *ret;
	sEBL		*iself = slim_handle_lock(self);
	
	ret = &iself->fWebDataManager;
	slim_handle_unlock(self);
	
	return ret;
}

TWebDataIterator* EBL_getRelatedWebData(hEBL self, TAWSControl in_textbox)
{
/*
	slim_bool	ret = slim_false;
	hEBL	self = (hEBL)in_arg;
	TAWSControlInfo info;
	TString tmp;
	slim_char *str;
	CString cstr;
	TString tstr;
	slim_pix info_pix;

	slim_int len=0;
	TWebDataIterator *itr;
	TWebDataManager* webdata;
	char *name;
	sEBL*	iself;
	sEBLPanel*	ipanel;
	int urllen = 0;
	int titlelen = 0;
	unsigned char* url = 0;
	unsigned char* title = 0;
	slim_pix sp;
	iself = (sEBL *)slim_handle_lock(self);
	ipanel = (sEBLPanel *)slim_handle_lock(iself->currentpanel);
	webdata = (TWebDataManager *)slim_handle_lock(iself->fWebDataManager);
	if (EBLPanel_canBackForwWithStrings(iself->currentpanel,0,0,&urllen,0,&titlelen))
	{
		url = (unsigned char*)malloc(urllen);
	    title = (unsigned char*)malloc(titlelen);
		EBLPanel_canBackForwWithStrings(iself->currentpanel,0,url,&urllen,title,&titlelen);
	}
	
	
	sp = TPWSControl_GetPix(in_textbox);
	sp = webdata->fLRUFirstPix;
	itr = TWebDataManager_Iterator(&iself->fWebDataManager, sp , SLIM_WEBDATA_FLAG_LRU, slim_nil, 0);
	
	
	itr = TWebDataManager_IteratorFromInput(&iself->fWebDataManager, TPWSControl_GetPix(in_textbox),&ipanel->fAWSEventListener, (slim_char*)url, urllen);
	TString_Unlock(info.fName);

	TWebDataManager_IteratorFromPane(webdata, pEvl->uPageInput.fPane, info.fFormPix, info.fPageInputPix, str, len);
	tstr = TWebDataIterator_Name(itr);
	
	tstr = TWebDataManager_PasswordFromSelectedItem(&GetGlue()->fWebDataManager, pEvl->uPageInput.fPane,
		wnd->fFormPix, wnd->fInputPix, str, len, &info_pix);
	if(tstr){
		if(!TWebDataManager_SetPasswordToSelectedForm(&GetGlue()->fWebDataManager, pEvl->uPageInput.fPane, wnd->fFormPix, info_pix)){
			SLIM_DP(("SetError"));
		}
	}
	do {
		tstr = TWebDataIterator_Value(itr);
		if (tstr) {
			tmp = TString_Lock(ts);
			AddString((LPCTSTR)tmp_str);
			TString_Unlock(ts);
			i++;
		}
	}while(TWebDataIterator_Next(itr));
	TWebDataIterator_Finalize(itr);
	
	tmp = TPWSTextControl_GetText(in_textbox);
	if (tmp)
	{
		tmp2 = EBL_ConvertCRLF(TString_Lock(tmp), TString_Length(tmp), SLIM_T("\x0d\x0a"), 2);
		TString_Unlock(tmp);
		if (tmp2)
		{
			ret = EBL_PLTextIMEStart(self, in_textbox, TString_Lock(tmp2), TString_Length(tmp2));
			TString_Unlock(tmp2);
			TString_Delete(tmp2);
		}
	}
	

	if (url)
	{
		free(url);
	}
	slim_handle_unlock(self);
	slim_handle_unlock(iself->currentpanel);
	return itr;
*/

	return 0;
}

/*#endif*/
#endif

#ifdef EBL_USE_WEBDATA_MANAGER
void EBL_webdataRemoveMasterKey(hEBL self)
{
	EBL_RemoveMasterKey(self);
}
#endif

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
void EBL_SetSwiftNaviType(hEBL self, EBLSwiftNaviType in_type)
{
	sEBL		*iself;
	
	iself = slim_handle_lock(self);
	iself->fSwiftNaviType = in_type;	
	slim_handle_unlock(self);
}
#endif

slim_int EBL_getScrollbarSize(hEBL self)
{
	sEBL		*iself;
	sEBLPanel	*ipanel;
	TPLPlate	scrollbar, root_pane;
	TPL			*pwscontext;
	slim_int	scrollbarsize = 0;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	pwscontext = (TPL *)TBrowserWindow_GetPWSContext(ipanel->bw)->fImplementation;
	root_pane = TPL_GetRootPane(pwscontext);
	scrollbar = TPLPane_GetScrollBar(root_pane, slim_true);
	scrollbarsize = TPLScrollBar_GetWidth(scrollbar);

	return scrollbarsize;
}

#ifdef STB_PATCHES_113
/*!
 *	\brief <h2>Returns the version number of the current Netfront release.</h2>
 *	\return a constant string containing the Netfront version release number and its type (debug/release)
 */
slim_char* EBL_Netfront_Ver() 
{
	static slim_bool initialized = slim_false;										 /*RELEASE*/
	static slim_char version_str[] = "Access Netfront EBL STB Release Version xx.xx.xx DEBUG   compile xx.xx.xxxx";

	if (slim_false == initialized)
	{
		slim_strncpy(version_str+40, NETFRONT_EBL_RELEASE_VERSION, 8);
		slim_strncpy(version_str+65, NETFRONT_EBL_RELEASE_DATE, 10);
		
#ifdef SLIM_CONFIG_DEBUG
		slim_strncpy(version_str+49, SLIM_T("DEBUG  "), 7);
#else /* release version */
		slim_strncpy(version_str+49, SLIM_T("RELEASE"), 7);
#endif
		initialized = slim_true;		
	}

	return version_str;
}
#endif /* STB_PATCHES_113 */


#ifdef STB_PATCHES_127
void EBL_SetDrawFocusOutlineColor(hEBL self, TColor in_color)
{
	sEBL   *iself = slim_handle_lock(self);
	TWavePWSContext_SetDrawFocusOutlineColor(iself->fWavePWSContext, in_color);
	slim_handle_unlock(self);
}
#endif /* STB_PATCHES_127 */

#ifdef STB_PATCHES_152
slim_int EBL_registerPluginMIMEInfo(hEBL self, slim_char *in_mimetype, slim_char *in_suffixes,
				slim_int in_id)
{
	TBrowser* browser;
	slim_int ret;
	sEBL* iself = (sEBL *)slim_handle_lock(self);
	browser = iself->browserLib->fBrowser;

	ret = MIMEInfo_Register(&browser->fMIMEInfoClass, in_mimetype, in_suffixes, in_id);

	slim_handle_unlock(self);
	return ret;
}
#endif /*STB_PATCHES_152*/


#ifdef SLIM_CONFIG_USE_HBBTV
extern void Hbbtv_onLowMemoryCB(TBrowserPane* in_pane);
extern void Hbbtv_onApplicationLoadedCB(TBrowserPane* in_pane);
extern void Hbbtv_onApplicationUnloadedCB(TBrowserPane* in_pane);
void EBL_OnLowMemoryCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onLowMemoryCB(ipanel->bw->fRootPane);
	/*BeirongMarcinHackingExperience(ipanel->bw->fRootPane);*/
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnApplicationLoadedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onApplicationLoadedCB(ipanel->bw->fRootPane);
	/*BeirongMarcinHackingExperience(ipanel->bw->fRootPane);*/
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnApplicationUnloadedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onApplicationUnloadedCB(ipanel->bw->fRootPane);
	/*BeirongMarcinHackingExperience(ipanel->bw->fRootPane);*/
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

extern void Hbbtv_onfocusCB(TBrowserPane* in_pane);
extern void Hbbtv_onblurCB(TBrowserPane* in_pane);
extern void Hbbtv_onFullScreenChangeCB(TBrowserPane* in_pane);
extern void Hbbtv_onChannelChangeErrorCB(TBrowserPane* in_pane);
extern void Hbbtv_onChannelChangeSucceededCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlayStateChangeCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlayStateChangeErrorCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlaySpeedChangedCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlayPositionChangedCB(TBrowserPane* in_pane);
extern void Hbbtv_onRecordingEventCB(TBrowserPane* in_pane);
extern void Hbbtv_onStreamEventCB(TBrowserPane* in_pane);
extern void Hbbtv_onProgrammesChangedCB(TBrowserPane* in_pane);
extern void Hbbtv_onDRMMessageResultCB(TBrowserPane* in_pane);
extern void Hbbtv_onDRMRightsErrorCB(TBrowserPane* in_pane);
extern void Hbbtv_onContentPurchaseCB(TBrowserPane* in_pane);
extern void Hbbtv_onContentPurchaseMessageReceivedCB(TBrowserPane* in_pane);

void EBL_OnDRMMessageResultCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onDRMMessageResultCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnDRMRightsErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onDRMRightsErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnContentPurchaseCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onContentPurchaseCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnContentPurchaseMessageReceivedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onContentPurchaseMessageReceivedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnFullScreenChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onFullScreenChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnChannelChangeErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onChannelChangeErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
void EBL_OnChannelChangeSucceededCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onChannelChangeSucceededCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
void EBL_OnPlayStateChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlayStateChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnPlayStateChangeErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlayStateChangeErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnPlaySpeedChangedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlaySpeedChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnPlayPositionChangedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlayPositionChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnRecordingEventCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onRecordingEventCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnStreamEventCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onStreamEventCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}


void EBL_OnProgrammesChangedCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onProgrammesChangedCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
extern void Hbbtv_onDownloadStateChangeCB(TBrowserPane* in_pane);

void EBL_OnDownloadStateChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onDownloadStateChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

extern void Hbbtv_onParentalRatingChangeCB(TBrowserPane* in_pane);
extern void Hbbtv_onParentalRatingErrorCB(TBrowserPane* in_pane);
extern void Hbbtv_onParentalRatingError2CB(TBrowserPane* in_pane);
extern void Hbbtv_onParentalRatingError3CB(TBrowserPane* in_pane);

void EBL_OnParentalRatingChangeCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onParentalRatingChangeCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnParentalRatingErrorCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;

	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	
	Hbbtv_onParentalRatingErrorCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */

/*APP_EVENT_EXT_OPENURI */
void EBL_OnEvent_OpenURI(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;
#if 0	
	if (app_browser == slim_nil) { /* If the browser is not available */
		/* start the browser (UserAgent is changed while starting) */
		StandardBrowser_CEAChangeURI(iself->browserLib,ipanel->bw); /* Change URI */
	}
	else
#endif		
	{
		StandardBrowser_CEAHandleOpenURI(iself->browserLib,ipanel->bw); /* Change User-Agent and Open URI */
	}

exit_r:	
	slim_handle_unlock(iself->currentpanel);	
	slim_handle_unlock(self);
	return;
}

void EBL_OnEvent_3PN_MultiCast(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;
	
	StandardBrowser_3PN_Multi_Process((slim_opaque)self);
	
exit_r:	
	slim_handle_unlock(iself->currentpanel);	
	slim_handle_unlock(self);

	return;
}
#endif /*SLIM_CONFIG_CEA_2014_A_EXTENSION*/

#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
/*APP_EVENT_EXT_TPM_TCPWRAPPER*/
void EBL_OnEvent_TPM_TcpWrapper(hEBL self, TEvent* e)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	/*TPluginManager *pluginmgr = slim_nil;*/
	if(!e)
		return;
	
	iself = slim_handle_lock(self);
	if (!iself->currentpanel)
	{
		slim_handle_unlock(self);
		
		return;
	}
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;
	
	if (iself->fTpluginMgr) {
		/*pluginmgr = slim_handle_lock(iself->fTpluginMgr);*/
		
		TPluginManager_HandleEvent((TPluginManager *)iself->fTpluginMgr, e);

		/*slim_handle_unlock(iself->fTpluginMgr);*/
	}
	
exit_r:	
	slim_handle_unlock(iself->currentpanel);	
	slim_handle_unlock(self);

	return;
}

/*APP_EVENT_EXT_TPM_AVCONTROL*/
void EBL_OnEvent_TPM_AVControl(hEBL self,TEvent* e)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
/*	TPluginManager *pluginmgr = slim_nil;*/
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);

	if(!ipanel->bw)
		goto exit_r;
	
	if (iself->fTpluginMgr) {
		/*pluginmgr = slim_handle_lock(iself->fTpluginMgr);*/
		
		TPluginManager_HandleEvent((TPluginManager *)iself->fTpluginMgr, e);

		/*slim_handle_unlock(iself->fTpluginMgr);*/
	}
	
exit_r:	
	slim_handle_unlock(iself->currentpanel);	
	slim_handle_unlock(self);

	return;
}

#endif /*SLIM_CONFIG_USE_TPLUGINMANAGER*/

#ifdef SLIM_CONFIG_USE_HBBTV

slim_handle EBL_getUserData(hEBL self)
{
	sEBL		*iself;
	slim_handle ret;
	
	iself = slim_handle_lock(self);
	ret = iself->fUserData;
	slim_handle_unlock(self);

	return ret;
}

void EBL_setUserData(hEBL self, slim_handle in_userdata)
{
	sEBL		*iself;
	
	iself = slim_handle_lock(self);
	iself->fUserData = in_userdata;
	slim_handle_unlock(self);
}

slim_handle TDOMObj_getApplicationManagerAndBrowserPane(TDOMObj in_obj, TScriptEngine in_engine, 
														TScriptEngineClass *in_engine_class,
														TBrowserPane** out_bp)
{
	sEBL		*iself;
	slim_opaque ret;
	TBrowserPane *doc_pane;
	iTDOMObj *iobj;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBind* bind;
	
	iobj = TDOMObj_Locate(in_engine_class, in_obj);
	window_pix = iobj->hbbtvwindowpix;
	TDOMObj_Unlocate(in_engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(in_engine_class);
	bind = TScriptEngine_GetBind(in_engine);
	doc_pane = bind->fSelfPane;
	
	iself = slim_handle_lock(doc_pane->fBrowserWindow->fUserData);
	ret = (slim_opaque)iself->fUserData;
	slim_handle_unlock(doc_pane->fBrowserWindow->fUserData);
	/*	SLIM_DP(("TDOMObj_getApplicationManagerAndBrowserPane: %x, BP: %x, BW: %x\n", ret, doc_pane, doc_pane->fBrowserWindow));*/
	
	if (out_bp)
		*out_bp = doc_pane;
	return (slim_handle)ret;
}

void EBL_CallAppHandlers(slim_opaque hEBL, slim_pix in_apppix, slim_char* in_handlerName)
{
	sEBL		*iself;
	hEBLPanel			*panel = 0;
	TListVisit visit;
	TSpecList *panels;

	iself = slim_handle_lock(hEBL);
	panels = &iself->fEBLPanelList;
	if (!TSpecList_BeginVisit(panels, slim_pix_nil, &visit))
		goto failure;
	
	panel = TSpecList_VisitFirst(panels, &visit);
	while (panel != slim_nil) {
		TBrowserWindow_CallAppHandlers(EBLPanel_getBrowserWindow(*panel),in_apppix, in_handlerName);
		panel = TSpecList_VisitNext(panels, &visit);
	}
	
	TSpecList_EndVisit(panels, &visit);
failure:
	slim_handle_unlock(hEBL);

}

extern void Hbbtv_onFullScreenChangeAvcCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlayStateChangeAvcCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlaySpeedChangedAvcCB(TBrowserPane* in_pane);
extern void Hbbtv_onPlayPositionChangedAvcCB(TBrowserPane* in_pane);

void EBL_OnFullScreenChangeAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onFullScreenChangeAvcCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnPlayStateChangeAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlayStateChangeAvcCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnPlaySpeedChangedAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlaySpeedChangedAvcCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

void EBL_OnPlayPositionChangedAvcCB(hEBL self)
{
	sEBL		*iself;
	sEBLPanel   *ipanel;
	
	iself = slim_handle_lock(self);
	ipanel = slim_handle_lock(iself->currentpanel);
	Hbbtv_onPlayPositionChangedAvcCB(ipanel->bw->fRootPane);
	slim_handle_unlock(iself->currentpanel);
	slim_handle_unlock(self);
}

#endif/*SLIM_CONFIG_USE_HBBTV*/

