/*
	slim_npp_cert.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: /SpinningWheel/package/slim/package/slim_npp_cert.c 9     05/12/28 12:03 Someya $ */

#include <slim/crypt/crypt.h>
#include <slim/ssl/cert.h>
#include <slim/package/certcnct.h>

#ifdef SLIM_CONFIG_USE_CERTCNCT

/* for debug */
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_CERTCNCT_DEBUG
#define SLIM_CONFIG_CERTCNCT_SAVE_LOCAL
/* #define SLIM_CERTCNCT_OUTPUT */
#endif /* SLIM_CONFIG_DEBUG */

#ifdef SLIM_CERTCNCT_OUTPUT
#include <stdio.h>
#endif

#ifdef SLIM_CONFIG_CERTCNCT_SAVE_LOCAL
/* test only -- begin */
static slim_byte gPrivateKey[4096];
static slim_int gPrivateKeyLen = 0;
static slim_bool gPrivateKeySaved = slim_false;

slim_bool
slimCertCnctLoadPrKeyPeer(
	slim_byte* out_buf,
	slim_int* out_len
)
{
	if (gPrivateKeySaved) {
		if (out_buf != slim_nil) {
			slim_memcpy(out_buf, gPrivateKey, gPrivateKeyLen);
			gPrivateKeySaved = slim_false;
		}
		if (out_len != slim_nil) {
			*out_len = gPrivateKeyLen;
		}
		return slim_true;
	}

	return slim_false;
}

slim_bool
slimCertCnctSavePrKeyPeer(
	slim_byte* in_buf,
	slim_int in_len
)
{
	slim_memcpy(gPrivateKey, in_buf, in_len);
	gPrivateKeyLen = in_len;
	gPrivateKeySaved = slim_true;
	return slim_true;
}
/* test only -- end */
#endif /* SLIM_CONFIG_CERTCNCT_SAVE_LOCAL */


static NPError
certNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
certNPP_Shutdown(void)
{
}

static NPError
certNPP_New(
	NPMIMEType pluginType,
	NPP instance,
	uint16 mode,
	int16 argc,
	char* argn[],
	char* argv[],
	NPSavedData* saved
)
{
	TCertConnect *obj;

	obj = NPN_MemAlloc(sizeof(TCertConnect));
	if (obj == slim_nil)
	    return NPERR_OUT_OF_MEMORY_ERROR;

	if (!TCertConnect_Initialize(obj)) {
		NPN_MemFree(obj);
	    return NPERR_OUT_OF_MEMORY_ERROR;
	}

	NPP_SetCertConnect(instance, obj);

#ifdef SLIM_CONFIG_CERTCNCT_DEBUG
	for (; argc > 0; argc--, argn++, argv++) {
		SLIM_NSP_DP(("[%s,%s]", *argn, *argv));
	}
#endif /* SLIM_CONFIG_CERTCNCT_DEBUG */

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPNVNF3WindowBool, (void*)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
certNPP_Destroy(
	NPP instance,
	NPSavedData** save
)
{
	TCertConnect *obj;

	SLIM_ENTER(certNPP_Destroy);

	obj = NPP2CertConnect(instance);
	TCertConnect_Finalize(obj);
	NPN_MemFree(obj);

	return NPERR_NO_ERROR;
}

static NPError
certNPP_SetWindow(
	NPP instance,
	NPWindow* window
)
{
	SLIM_ENTER(certNPP_SetWindow);

	return NPERR_NO_ERROR;
}

static NPError
certNPP_NewStream(
	NPP instance,
	NPMIMEType type,
	NPStream* stream,
	NPBool seekable,
	uint16* stype
)
{
	SLIM_ENTER(certNPP_NewStream);

	*stype = NP_ASFILE;

	return NPERR_NO_ERROR;
}

static NPError
certNPP_DestroyStream(
	NPP instance,
	NPStream* stream,
	NPReason reason)
{
	SLIM_ENTER(certNPP_DestroyStream);

	return NPERR_NO_ERROR;
}

static int32
certNPP_WriteReady(
	NPP instance, 
	NPStream* stream
)
{
	SLIM_ENTER(certNPP_WriteReady);

	return 65536;
}

static int32
certNPP_Write(
	NPP instance,
	NPStream* stream,
	int32 offset,
	int32 len,
	void* buffer
)
{
	SLIM_ENTER(certNPP_Write);

	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}

	return len;
}

static void
certNPP_StreamAsFile(
	NPP instance, 
	NPStream* stream,
	const char* fname
)
{
	void *buffer;
	int32 len;

	SLIM_ENTER(certNPP_StreamAsFile);

	buffer = NPN_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	NPN_UnlockStream(instance, stream);
}

static int16
certNPP_HandleEvent(
	NPP instance,
	void* event
)
{
	SLIM_ENTER(certNPP_HandleEvent);

    return slim_true; /* do nothing */
}


/* Direct Connect */
static slim_int certNDCMethod_createPKCS10(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int certNDCMethod_acceptPKCS7(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int certNPP_SetAValue(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value);
static slim_int certNPP_GetAValue(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

/* accessor */
static void
TCertConnect_SetStr(TString *dst, TString in_str)
{
    SLIM_ASSERT(dst);
    if (*dst) TString_Delete(*dst);
    *dst = in_str;
}

static void TCertConnect_SetHashAlgorithm(TCertConnect *self, void *in_str) { TCertConnect_SetStr(&self->fHashAlgorithm,(TString)in_str); }
static void TCertConnect_SetProviderName(TCertConnect *self, void *in_str) { TCertConnect_SetStr(&self->fProviderName,(TString)in_str); }
static void TCertConnect_SetKeySpec(TCertConnect *self, void *in_int) { self->fKeySpec = *((slim_int*)in_int); }
static void TCertConnect_SetLimitExchangeKeyToEncipherment(TCertConnect *self, void *in_bool) { self->fLimitExchangeKeyToEncipherment = *((slim_bool*)in_bool); }
static void TCertConnect_SetGenKeyFlags(TCertConnect *self, void *in_int) { self->fGenKeyFlags = *((slim_int*)in_int); }

static void TCertConnect_GetHashAlgorithm(TCertConnect *self, void **out_str) { *out_str = self->fHashAlgorithm; }
static void TCertConnect_GetProviderName(TCertConnect *self, void **out_str) { *out_str = self->fProviderName; }
static void TCertConnect_GetKeySpec(TCertConnect *self, void **out_int) { *out_int = &self->fKeySpec; }
static void TCertConnect_GetLimitExchangeKeyToEncipherment(TCertConnect *self, void **out_bool) { *out_bool = &self->fLimitExchangeKeyToEncipherment; }
static void TCertConnect_GetGenKeyFlags(TCertConnect *self, void **out_int) { *out_int = &self->fGenKeyFlags; }

SLIM_PRIVATE SLIM_ROM TNDCMethodInfo cSlim_CertMethods[] = {
    /* { name, func, UserData } in presence(2003.03.15) */
    { SLIM_T("createPKCS10"), certNDCMethod_createPKCS10, slim_nil },
    { SLIM_T("acceptPKCS7"), certNDCMethod_acceptPKCS7, slim_nil }
};
#define CERTCONNECT_METHODS SLIM_ARRAYSIZE(cSlim_CertMethods)

enum {
    CERT_PROP_NAME_start = 0,
    CERT_PROP_NAME_HashAlgorithm,
    CERT_PROP_NAME_ProviderName,
    CERT_PROP_NAME_KeySpec,
    CERT_PROP_NAME_LimitExchangeKeyToEncipherment,
    CERT_PROP_NAME_GenKeyFlags,

    CERT_PROP_NAMES /* as sentinel */
};

SLIM_PRIVATE SLIM_ROM slim_char* cSlim_CertPropName[] = {
    slim_nil,
    SLIM_T("HashAlgorithm"), SLIM_T("ProviderName"), SLIM_T("KeySpec"),
    SLIM_T("LimitExchangeKeyToEncipherment"), SLIM_T("GenKeyFlags"),
    slim_nil
};

enum {
    CERT_PROP_TYPE_UNDEFINED = 0,
    CERT_PROP_TYPE_BOOLEAN,
    CERT_PROP_TYPE_INT,
    CERT_PROP_TYPE_STRING,

    CERT_PROP_TYPES /* as sentinel */
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_CertPropType[] = {
    CERT_PROP_TYPE_UNDEFINED,
    CERT_PROP_TYPE_STRING, CERT_PROP_TYPE_STRING, CERT_PROP_TYPE_INT, CERT_PROP_TYPE_BOOLEAN, CERT_PROP_TYPE_INT,
    CERT_PROP_TYPE_UNDEFINED
};

typedef void (*GetFunc)(TCertConnect *self, void **out_str);
SLIM_PRIVATE SLIM_ROM GetFunc cSlim_CertPropGet[] = {
    slim_nil,
    TCertConnect_GetHashAlgorithm,
    TCertConnect_GetProviderName,
    TCertConnect_GetKeySpec,
    TCertConnect_GetLimitExchangeKeyToEncipherment,
    TCertConnect_GetGenKeyFlags,
    slim_nil
};

typedef void (*SetFunc)(TCertConnect *self, void *in_val);
SLIM_PRIVATE SLIM_ROM SetFunc cSlim_CertPropSet[] = {
    slim_nil,
    TCertConnect_SetHashAlgorithm,
    TCertConnect_SetProviderName,
    TCertConnect_SetKeySpec,
    TCertConnect_SetLimitExchangeKeyToEncipherment,
    TCertConnect_SetGenKeyFlags,
    slim_nil
};

SLIM_PRIVATE SLIM_ROM TNDCPropInfo cSlim_CertProps[] = {
    /* { name, getter, setter, UserData } in presence(2003.03.15) */
    { SLIM_T("HashAlgorithm"), certNPP_GetAValue, certNPP_SetAValue, slim_nil },
    { SLIM_T("ProviderName"),  certNPP_GetAValue, certNPP_SetAValue, slim_nil },
    { SLIM_T("KeySpec"), certNPP_GetAValue, certNPP_SetAValue, slim_nil },
    { SLIM_T("LimitExchangeKeyToEncipherment"), certNPP_GetAValue, certNPP_SetAValue, slim_nil },
    { SLIM_T("GenKeyFlags"), certNPP_GetAValue, certNPP_SetAValue, slim_nil }
};

static NPError
certNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
	TNDCObjectInfo object;

    err = NPERR_GENERIC_ERROR;
#ifdef SLIM_CONFIG_DOM
    if (variable == NPPVpluginNF3DirectConnect) {

		slim_memset(&object, 0, sizeof(object));
		object.fMethods = CERTCONNECT_METHODS;
		object.fMethodList = (TNDCMethodInfo*)&cSlim_CertMethods;
        object.fProps = SLIM_ARRAYSIZE(cSlim_CertProps);
        object.fPropList = (TNDCPropInfo*)cSlim_CertProps;
		err = NPN_RegisterNDCObject(instance, &object);
    }
#endif

    return err;
}

/* helper for createPKCS10 */
static slim_int
get_AlgorithmID(TString in_str)
{
    slim_char *ptr;
    slim_int res;

    if (!in_str)
		return SLIM_CRYPT_MD_ALGO_NULL;
    res = SLIM_CRYPT_MD_ALGOS;
    ptr = TString_Locate(in_str);
    if (!slim_strcmp(ptr, SLIM_T("SHA1"))) {
		res = SLIM_CRYPT_MD_ALGO_SHA1;
    }
    TString_Unlocate(in_str);
    return res;
}

SLIM_PRIVATE SLIM_ROM slim_char* cSlim_CertNameLabels[] =
{
    SLIM_T("C"), SLIM_T("S"), SLIM_T("L"), SLIM_T("ST"), SLIM_T("O"), SLIM_T("OU"),
    SLIM_T("CN"), SLIM_T("Email"), slim_nil
};
static slim_int
get_NameID(slim_char *in_s, slim_int in_len)
{
    slim_int i;
    SLIM_ASSERT(in_s);

    for (i = 0; i < SLIM_BER_OID_DNS; ++i) {
        if (!slim_strncmp(in_s, (slim_char*)cSlim_CertNameLabels[i], in_len))
            return i;
    }
    return SLIM_BER_OID_DN_UNKNOWN;
}

/* returns the numbers of the name in given string */
static slim_int
return_CertNames(TCertName *out_array, slim_int in_array_size, slim_char *in_str, slim_int in_strlen)
{
    slim_int dst, idx, name_id;
    slim_split_ss ss[3];
    slim_bool last;

    SLIM_ASSERT(in_str);
    SLIM_SPLIT_SS_SET(ss[0], in_str, in_strlen);


    for (idx = 0, last = slim_false; idx < in_array_size && !last; ) {
        if (!slim_splboth_char(&ss[0], SLIM_C(','))) {
            /* no more separated parameters */
            last = slim_true;
        }
        if (!slim_splboth_char(&ss[1], SLIM_C('=')))
            continue;

        /* this part is formated as : '<name>=<value>' */
        /* check name */
        name_id = get_NameID(ss[2].s, ss[2].len);
        if (name_id == SLIM_BER_OID_DN_UNKNOWN)
            continue;

        /* proper name.  else, ignore this section. */
        dst = idx++;
        if (out_array) {
            out_array[dst].fAttr = name_id;
            out_array[dst].fStrType = (name_id == SLIM_CERT_NAME_EMAIL ? SLIM_BER_TAG_TYPE_IA5STR : SLIM_BER_TAG_TYPE_PRNTSTR);
            out_array[dst].fStr = (slim_byte*)ss[1].s;
            out_array[dst].fStrLen = ss[1].len;
        }
    }
    return idx;
}

static slim_int
create_CertNames(TCertName **out_array, slim_int in_array_size, slim_char *in_str, slim_int in_strlen)
{
    TCertName *name;
    slim_int size;

    size = return_CertNames(slim_nil, in_array_size/* as limit*/, in_str, in_strlen);
    name = slim_memory_alloc(sizeof(TCertName)*size);
    if (!name) {
        SLIM_DP(("create_CertNames : NoMemory"));
        return SLIM_E_NOMEM;
    }
    *out_array = name;
    return return_CertNames(name, size, in_str, in_strlen);
}

static slim_int
request_makePKCS10(TCertName *in_names, slim_int in_name_num, slim_int in_algo, TRSAPrivateKey *in_key, slim_byte **out_dst)
{
    return slim_p10_make_cert_req(in_names, in_name_num, in_algo/* algorithm in int */, in_key/* TRSAPrivateKey */,
        slim_nil /* TP10EncodeAttributesProc */, slim_nil /* arg for proc */, out_dst);
}

/* it accept 2 arguments, returns string */
static slim_int
certNDCMethod_createPKCS10(
	NPP instance,
	TNDCObjectInfo *in_obj,
	TNDCMethodInfo *in_info,
	slim_int in_argc,
	slim_char **in_argv,
	TNDCValue *out_result
)
{
    TCertConnectClass *classe;
    TCertConnect *cert;
    TCertName *names = slim_nil;
    TRSAPrivateKey private_key;
    slim_byte *binary= slim_nil;
    TString res = slim_nil;
    TStringFormatCookie cookie;
    slim_int name_num, algo_id, cert_len;
    slim_int err = SLIM_E_GENERIC;
    slim_bool ans;
	slim_int i;

	SLIM_ENTER(certNDCMethod_createPKCS10);

    if (in_argc != 2 || !out_result)
        return SLIM_E_INVAL;

    cert = NPP2CertConnect(instance);
    /* get algorithm id */
    algo_id = get_AlgorithmID(cert->fHashAlgorithm); 
    if (algo_id == SLIM_CRYPT_MD_ALGOS) {
        SLIM_DP(("certNDCMethod_createPKCS10 :not proper algorithm specified"));
        return SLIM_E_GENERIC;
    }
    algo_id |= SLIM_CRYPT_SIGN_ALGO_BASE_RSA;

    /* create TCertName by first argument */
    name_num = create_CertNames(&names, SLIM_BER_OID_DNS, in_argv[0], slim_strlen(in_argv[0]));
    if (name_num < 1) {
        err = SLIM_E_INVAL;
		goto final;
    }

    classe = (TCertConnectClass*)NPN_LockClass(instance);

	if (classe->fPrivateKey != slim_nil) {
		slim_handle_free(classe->fPrivateKey);
		classe->fPrivateKey = slim_nil;
	}

    TRSAPrivateKey_Initialize(&private_key);

	/* create rsa private key and encode it */
    if (!TRSAPrivateKey_Generate(
			&private_key, 3 /* any prime number */,
			cert->fGenKeyFlags >> 16 /* given [[bits_len]<<16 | flag] */)) {
        err = SLIM_E_GENERIC;
		goto final;
    }
	classe->fPrivateKeyLen = TDER_EncodeRSAPrivateKey(&private_key, slim_nil);
	if (classe->fPrivateKeyLen <= 0) {
		err = SLIM_E_GENERIC; TRSAPrivateKey_Finalize(&private_key);
		goto final;
	}
	classe->fPrivateKey = slim_handle_alloc(classe->fPrivateKeyLen);
	if (classe->fPrivateKey == slim_nil) {
		err = SLIM_E_NOMEM; TRSAPrivateKey_Finalize(&private_key);
		goto final;
	}
	TDER_EncodeRSAPrivateKey(&private_key, (slim_byte*)slim_handle_locate(classe->fPrivateKey));
	slim_handle_unlocate(classe->fPrivateKey);

    /* create PKCS10 */
    cert_len = request_makePKCS10(
					names, name_num, algo_id/* algorithm in int */,
					&private_key/* TRSAPrivateKey */, &binary);
	
    if (cert_len < 1 || !binary) { /* any erro */
        err = SLIM_E_INVAL; TRSAPrivateKey_Finalize(&private_key);
		goto final;
    }

	TRSAPrivateKey_Finalize(&private_key);

    /* format in base64 */
    res = String_NewSS(slim_nil, 0);
    if (!res) {
        err = SLIM_E_NOMEM;
		goto final;
    }
   	TString_StartFormat(res, &cookie);
	for (i = 0; i + 48 < cert_len; i += 48) {
	    ans = TString_FormatBase64SS(res, &cookie, &binary[i], 48);
	    if (!ans) {
			TString_EndFormat(res, &cookie);
	        SLIM_DP(("certNDCMethod_createPKCS10 : failed encoding in Base64")); 
	        err = SLIM_E_GENERIC;
			goto final;
	    }
		ans = TString_FormatSS(res, &cookie, SLIM_SS("\015\012\015\012"));	/* CRLFCRLF */
	    if (!ans) {
			TString_EndFormat(res, &cookie);
	        SLIM_DP(("certNDCMethod_createPKCS10 : failed encoding in Base64")); 
	        err = SLIM_E_GENERIC;
			goto final;
	    }
	}
	if (i < cert_len) {
	    ans = TString_FormatBase64SS(res, &cookie, &binary[i], cert_len - i);
	    if (!ans) {
			TString_EndFormat(res, &cookie);
	        SLIM_DP(("certNDCMethod_createPKCS10 : failed encoding in Base64")); 
	        err = SLIM_E_GENERIC;
			goto final;
	    }
	}
	TString_EndFormat(res, &cookie);

#ifdef SLIM_CERTCNCT_OUTPUT
	{
		FILE* f;
		f = fopen("p10.b64", "wb");
		fwrite(TString_Lock(res), 1, TString_Length(res), f);
		TString_Unlock(res);
		fclose(f);
	}
#endif

    /* store retult */
    out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
    out_result->uString.fString = res;

    err = SLIM_E_OK;

final:
    if (names)
		slim_memory_free(names);
    if (binary)
		slim_memory_free(binary);
    if (err != SLIM_E_OK && res)
		TString_Delete(res);
    NPN_UnlockClass(instance);
    return err;
}

static slim_int
certNDCMethod_acceptPKCS7(
	NPP instance,
	TNDCObjectInfo *in_obj,
	TNDCMethodInfo *in_info,
	slim_int in_argc,
	slim_char **in_argv,
	TNDCValue *out_result
)
{
	slim_int err;
	slim_int result;
	slim_byte *b64_buf;
	slim_int b64_len;
	slim_int len;
	TCertConnect *cert;

	TCertConnectClass *classe = slim_nil;
	slim_byte *buf = slim_nil;
	TCertList cert_list = slim_nil;
	TPxImportMgr *mgr = slim_nil;

	SLIM_ENTER(certNDCMethod_acceptPKCS7);

	if (in_argc != 1 || !out_result) { /* invalid arguments */
		err = SLIM_E_INVAL;
		goto final;
	}

	cert = NPP2CertConnect(instance);
	SLIM_ASSERT(cert);

	classe = (TCertConnectClass *)NPN_LockClass(instance);

	b64_buf = in_argv[0];
	b64_len = slim_strlen(b64_buf);

	/* decode Base64 encoded in_argv[0] to data */
	len = slim_base64_decode(b64_buf, b64_len, slim_nil, 0, SLIM_T("\n"), slim_nil);
	buf = slim_memory_alloc(len);
	if (buf == slim_nil) {
		err = SLIM_E_NOMEM;
		goto final;
	}
	slim_base64_decode(b64_buf, b64_len, buf, len, SLIM_T("\n"), slim_nil);

#ifdef SLIM_CERTCNCT_OUTPUT
	{
		FILE* f;
		f = fopen("p7.der", "wb");
		fwrite(buf, 1, len, f);
		fclose(f);
	}
#endif

	/* import certificates from PKCS#7 degenerated signed-data */
	if (TBrowser_OpenCertDB(NPN_Browser(instance), &cert_list) != SLIM_E_OK) {
		/* ERROR : can't open certDB. reason is revealed in res. */
		err = SLIM_E_GENERIC;
		goto final;
	}

	SLIM_ASSERT(cert_list != slim_nil);

	mgr = PxImportMgr_New(SLIM_PX_IMPORTMGR_TYPE_P7);
	if (mgr == slim_nil) {
		err = SLIM_E_NOMEM;
		goto final;
	}

	if (!TPxImportMgr_Start(mgr, buf,len)) {
		err = SLIM_E_NOMEM;
		goto final;
	}

	TPxImportMgr_SetCertList(mgr, cert_list);
	TPxImportMgr_SetPrivateKey(mgr, classe->fPrivateKey, classe->fPrivateKeyLen);

	do {
		err = TPxImportMgr_Progress(mgr);
		if (err == SLIM_PX_E_NEED_CONFIRM) {
			/* reject if bad cert is included in the chain */
			if (TPxImportMgr_VerificationResults(mgr) == SLIM_E_OK) {
				TPxImportMgr_Confirm(mgr, slim_true);
				err = SLIM_E_WOULDBLOCK;
			} else {
				TPxImportMgr_Confirm(mgr, slim_false);
			}
		}
	} while (err == SLIM_E_WOULDBLOCK);

	TPxImportMgr_End(mgr);

final:
	if (cert_list != slim_nil)
		TBrowser_CloseCertDB(NPN_Browser(instance));
	if (buf != slim_nil)
		slim_memory_free(buf);
	if (mgr != slim_nil)
		TPxImportMgr_Delete(mgr);
	if (classe != slim_nil)
		NPN_UnlockClass(instance);

	out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_result->uInt.fInt = err;

	return err;
}

/* assumes in_name is nil-terminated */
static slim_int
GetPropIdx(
	slim_char *in_name
)
{
	slim_int i, len, max;
	slim_char **ptr;

	SLIM_ENTER(GetPropIdx);

	SLIM_ASSERT(in_name);

	max = SLIM_ARRAYSIZE(cSlim_CertPropName);
	len = slim_strlen(in_name);
	for (i = 0, ptr = (slim_char**)cSlim_CertPropName; i < max; ++i, ++ptr) {
		if (!*ptr)
			continue;
		if (!slim_memcmp(in_name, *ptr, len) && slim_strlen((*ptr)+len) == 0)
			return i;
	}
	return CERT_PROP_NAMES;
}

static slim_int
certNPP_GetAValue(
	NPP instance,
	TNDCObjectInfo *in_obj,
	TNDCPropInfo *in_info,
	TNDCValue *out_value
)
{
	TCertConnect *cert;
	slim_int idx;
	void *value;

	SLIM_ENTER(certNPP_GetAValue);

	SLIM_ASSERT(in_info);

	cert = NPP2CertConnect(instance);

	idx = GetPropIdx(in_info->fPropName);
	if (!cSlim_CertPropGet[idx])
		return SLIM_E_GENERIC;

	(*cSlim_CertPropGet[idx])(NPP2CertConnect(instance), &value);

	switch(cSlim_CertPropType[idx]) {
	case CERT_PROP_TYPE_BOOLEAN:
	case CERT_PROP_TYPE_INT:
		out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
		out_value->uInt.fInt = *((slim_int*)value);
		break;
	case CERT_PROP_TYPE_STRING:
		out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_value->uString.fString = *((TString*)value);
		break;
	default:
		return SLIM_E_INVAL;
	}
	return SLIM_E_OK;
}

static slim_int
certNPP_SetAValue(
	NPP instance,
	TNDCObjectInfo *in_obj,
	TNDCPropInfo *in_info,
	slim_char *in_value
)
{
	slim_int idx, tmp, len;
	slim_bool res, ans;
	TString str;
	void *value; /* for any use */

	SLIM_ENTER(certNPP_SetAValue);

	idx = GetPropIdx(in_info->fPropName);
	if (!cSlim_CertPropSet[idx])
		return SLIM_E_GENERIC;

	switch(cSlim_CertPropType[idx]) {
	case CERT_PROP_TYPE_BOOLEAN:
		res = slim_strcmp_nocase(in_value, SLIM_T("false"));
		value = (void*)&res;
		ans = slim_true;
		break;
	case CERT_PROP_TYPE_INT:
		tmp = slim_ss_strtoi(in_value, slim_strlen(in_value), slim_nil, &len, 10);
		value = (void*)&tmp;
		ans = (len == 0);
		break;
	case CERT_PROP_TYPE_STRING:
		str = String_NewCS(in_value);
		if (!str)
			return SLIM_E_NOMEM;
		value = str; ans = slim_true;
		break;
	default:
		return SLIM_E_INVAL;
	}

	if (!ans)
		return SLIM_E_INVAL; /* invalid type */

	(*cSlim_CertPropSet[idx])(NPP2CertConnect(instance), value);

	return SLIM_E_OK;
}

/*
 * set value :
 * it provides accessing the field of the plugin-instance
 */
#if 0
static NPError
certNPP_SetValue(NPP instance)
#endif

/* class API */

static slim_bool
CertConnect_LoadPrivateKey(
	TCertConnectClass *in_class
)
{
	slim_bool succeed;
	slim_int len;
	slim_handle h;

	SLIM_ENTER(CertConnect_LoadPrivateKey);

	succeed = slimCertCnctLoadPrKeyPeer(slim_nil, &len);
	if (!succeed || len <= 0)
		return slim_false;

	h = slim_handle_alloc(len);
	if (h == slim_nil)
		return slim_false;

	succeed = slimCertCnctLoadPrKeyPeer((slim_byte *)slim_handle_lock(h), slim_nil);
	slim_handle_unlock(h);

	if (!succeed) {
		slim_handle_free(h);
		return slim_false;
	}

	in_class->fPrivateKey = h;
	in_class->fPrivateKeyLen = len;

	return slim_true;
}

static slim_bool
CertConnect_SavePrivateKey(
	TCertConnectClass* in_class
)
{
	slim_bool succeed = slim_true;

	SLIM_ENTER(CertConnect_SavePrivateKey);

	if (in_class->fPrivateKey) {
		succeed = slimCertCnctSavePrKeyPeer(
					(slim_byte*)slim_handle_lock(in_class->fPrivateKey), in_class->fPrivateKeyLen);
		slim_handle_unlock(in_class->fPrivateKey);
	}

	if (in_class->fPrivateKey)
		slim_handle_free(in_class->fPrivateKey);

	return succeed;
}

/* register class */

static slim_bool
TNSPlugin_InitializeCertConnectClass(
	TNSPlugin *self,
	slim_pix in_class_pix,
	TNSPlugin_Class *in_class
)
{
	NPError err;

	SLIM_ENTER(TNSPlugin_InitializeCertConnectClass);
	
	err = certNPP_Initialize();

	CertConnect_LoadPrivateKey((TCertConnectClass*)in_class);

	return (err == NPERR_NO_ERROR ? slim_true : slim_false);
}

static void
TNSPlugin_FinalizeCertConnectClass(
	TNSPlugin *self,
	slim_pix in_class_pix,
	TNSPlugin_Class *in_class
)
{
	SLIM_ENTER(TNSPlugin_FinalizeCertConnectClass);
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_class);

	CertConnect_SavePrivateKey((TCertConnectClass*)in_class);

	certNPP_Shutdown();
}


/* public API */

slim_bool
TNSPlugin_RegisterCertConnectClass(
	TNSPlugin *self
)
{
	TCertConnectClass cert_class;
	TNSPlugin_Class *plugin_class;

	SLIM_ENTER(TNSPlugin_RegisterCertConnectClass);

	slim_memset(&cert_class, 0, sizeof(TCertConnectClass));

	/* set base field */
	plugin_class = &cert_class.fBase;
	plugin_class->fSize = sizeof(TCertConnectClass);
	plugin_class->fClassInitProc = TNSPlugin_InitializeCertConnectClass;
	plugin_class->fClassFinProc = TNSPlugin_FinalizeCertConnectClass;
	plugin_class->fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class->fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class->fNPPFuncs.newp = certNPP_New;
	plugin_class->fNPPFuncs.destroy = certNPP_Destroy;
	plugin_class->fNPPFuncs.setwindow = certNPP_SetWindow;
	plugin_class->fNPPFuncs.newstream = certNPP_NewStream;
	plugin_class->fNPPFuncs.destroystream = certNPP_DestroyStream;
	plugin_class->fNPPFuncs.asfile = certNPP_StreamAsFile;
	plugin_class->fNPPFuncs.writeready = certNPP_WriteReady;
	plugin_class->fNPPFuncs.write = certNPP_Write;
	plugin_class->fNPPFuncs.event = certNPP_HandleEvent;
	plugin_class->fNPPFuncs.getvalue = certNPP_GetValue;
#if 0 /* it will be implemented soon. */
	plugin_class->fNPPFuncs.setvalue = certNPP_SetValue; 
#endif
	plugin_class->fName = String_NewCS(SLIM_T("certHelper")); /* Ugh!: */
	plugin_class->fDescription = String_NewCS(SLIM_T("Access Certification PlugIn"));
	plugin_class->fMIMEType = String_NewCS(SLIM_T("application/x-cert-plugin"));
	plugin_class->fSuffixes = String_NewCS(SLIM_T("")); /* Ugh!: */
	plugin_class->fFileOpenName = String_NewCS(SLIM_T("")); /* Ugh!: */

	if (plugin_class->fName && plugin_class->fDescription &&
		plugin_class->fMIMEType && plugin_class->fSuffixes && plugin_class->fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, plugin_class))
			return slim_true;
	}

	if (plugin_class->fName)
		TString_Delete(plugin_class->fName);
	if (plugin_class->fDescription)
		TString_Delete(plugin_class->fDescription);
	if (plugin_class->fMIMEType)
		TString_Delete(plugin_class->fMIMEType);
	if (plugin_class->fSuffixes)
		TString_Delete(plugin_class->fSuffixes);
	if (plugin_class->fFileOpenName)
		TString_Delete(plugin_class->fFileOpenName);

	return slim_false;
}

slim_bool
TCertConnect_Initialize(TCertConnect *self)
{
	SLIM_ENTER(TCertConnect_Initialize);

	SLIM_ASSERT(self);

	slim_memset(self, 0, sizeof(TCertConnect));

	return slim_true;
}

void
TCertConnect_Finalize(TCertConnect *self)
{
	SLIM_ENTER(TCertConnect_Finalize);

	SLIM_ASSERT(self);

	if (self->fHashAlgorithm)
		TString_Delete(self->fHashAlgorithm);
	if (self->fProviderName)
		TString_Delete(self->fProviderName);

	/* Ugh!: is it necessary? */
	slim_memset(self, 0, sizeof(TCertConnect));
}

#else
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_CertCnct = 0;	/* Ugh!: in order to avoid compile error */

#endif /* SLIM_CONFIG_USE_CERTCNCT */
