/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  NetFront Adaptation Layer                           *
*  Task/Module Name    :  Other Network Service Module                        *
*  File Name           :  sgw.c                                               *
*  Author              :  Saravanan KR                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "nfcfg.h"

/* TODO: While taking version 5_1_20 of netfront lib, enable
   STB_PATCHES_USE_EXT_DIGEST_PROC macro and remove the static function */

#ifdef ENABLE_NDS_SGW

#if API >= 40
#include "xtvtypes.h"
#endif

#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apiscrmn.h"
#include "apicagen.h"

#include "api_dvci.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "netfrontpanel.h"
#include "netfrontui.h"

#include "netfrontdebug.h"

#include <slim/libinet.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/token/hpstr.h>

#ifdef NF_DEBUG
    #define NF_DBG(params) NF_INIT_DBG(params)
#else
    #define NF_DBG(params)
#endif


#define	SLIM_HTTP_AUTH_CNONCE_KEY_SS	SLIM_SS("ACCESS.CO.LTD")
#define SLIM_HTTP_AUTH_DIGEST_HASHLEN		SLIM_CRYPT_MD5_DIGESTSIZE
#define	SLIM_HTTP_AUTH_DIGEST_HASHHEXLEN	SLIM_CRYPT_MD5_DIGESTSIZE*2

#define slim_http_auth_to_hex(b,ob,l) slim_format_binary_lower((ob),(b),(l))

static TString slim_http_auth_make_digest_cred_external(slim_int in_target,
    THTTPAuthInfo *in_info, slim_char *in_method, TURLString in_url,
    slim_byte *in_entity_hash);


void SGW_RegisterNDSDigestAuthCreate(void)
{
#ifdef SLIM_CONFIG_USE_HTTP
    TBrowser* browser = EBL_getBrowser(NetfrontEng_getEZFront());
    THTTPStreamClass* in_class = slim_nil;

    in_class = TBrowser_HTTPStreamClass(browser);
    THTTPAuthCache_SetMakeCredProc(
        &in_class->fAuthCache,
        SLIM_HTTP_AUTH_TYPE_DIGEST,
        slim_http_auth_make_digest_cred_external
        );

    NF_DBG(("SGW_RegisterNDSDigestAuthCreate: Registered External Authentication"));
#endif
}


/*
	Make Digest Credential String specific to NDS

		in_entity_hash	: hash value
		fNextNonce		: slim_nil or TString handle


	comments:
		1.fNC > 0 . first fNC=1 ,next fNC=2.
		  nonce-count must count up in a higher rank layer(function).

	for example:
	"Digest username=user, realm=realm, none=nonce, response=response, ......, qop=qop CRLF"
*/
static TString
slim_http_auth_make_digest_cred_external(slim_int in_target, THTTPAuthInfo *in_info, slim_char *in_method,
								TURLString in_url, slim_byte *in_entity_hash)
{
	slim_bool result = slim_false;
	TString cred = slim_nil;
	TStringFormatCookie cookie;
	slim_int i;
	HASHHEX cnonce, A1, response;
	slim_split_ss challenge;
	slim_split_ss url[SLIM_SPLITURL_SPLITS];
	slim_split_ss realm, nonce, alg, opaque, qop, nc, user, pass, method;
	slim_byte nc_hex[sizeof(slim_word)], nc_str[sizeof(slim_word)*2];

    UBYTE nds_username[36] = {0};
    UBYTE nds_response[36] = {0};
    slim_bool is_nds_algo = slim_false;

	SLIM_ENTER(slim_http_auth_make_digest_cred);

	SLIM_ASSERT(in_info);
	SLIM_ASSERT(in_method);
	SLIM_ASSERT(in_url);
	SLIM_ASSERT(THTTPAuthInfo_User(in_info));
	SLIM_ASSERT(THTTPAuthInfo_Pass(in_info));
	SLIM_ASSERT(THTTPAuthInfo_Realm(in_info));
	SLIM_ASSERT(THTTPAuthInfo_Challenge(in_info));
	SLIM_ASSERT(in_info->fNC > 0);

    NF_DBG(("slim_http_auth_make_digest_cred_external: Authentication Requested"));
	/* challenge */
	SLIM_SPLIT_SS_SET(
		challenge, TString_Lock(THTTPAuthInfo_Challenge(in_info)), TString_Length(THTTPAuthInfo_Challenge(in_info)));

	/* realm */
	SLIM_SPLIT_SS_SET(realm, TString_Lock(THTTPAuthInfo_Realm(in_info)), TString_Length(THTTPAuthInfo_Realm(in_info)));

	/* nonce */
	if (in_info->fNextNonce) {
		nonce.s = TString_Lock(in_info->fNextNonce);
		nonce.len = TString_Length(in_info->fNextNonce);
	} else {
		slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_nonce_, &nonce);
	}

	/* algorithm */
	if(slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_algorithm_, &alg) && slim_ss_istreq_ss(alg.s, alg.len, SLIM_SS("md5-sess"))) {
        NF_DBG(("slim_http_auth_make_digest_cred_external: Algorithm - MD5 Sess "));
		SLIM_SPLIT_SS_SET(alg, SLIM_T("MD5-sess"), 8);
    } else if(slim_ss_istreq_ss(alg.s, alg.len, SLIM_T("nds"), 3)) {
        NF_DBG(("slim_http_auth_make_digest_cred_external: Algorithm - NDS "));
        SLIM_SPLIT_SS_SET(alg, SLIM_T("NDS "), 3);
        is_nds_algo = slim_true;
    } else {
        NF_DBG(("slim_http_auth_make_digest_cred_external: Algorithm - MD5 (Default) "));
		SLIM_SPLIT_SS_SET(alg, SLIM_T("MD5"), 3);
	}

	/* opaque */
	slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_opaque_, &opaque);

	/* qop */
	if(slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_qop_, &qop)) {
		/* choose qop value */
		if (in_entity_hash && slim_http_auth_external_get_qop(&qop, SLIM_T("auth-int"))) {
			SLIM_SPLIT_SS_SET(qop, SLIM_T("auth-int"), 8);
		} else if (slim_http_auth_external_get_qop(&qop, SLIM_T("auth"))) {
			SLIM_SPLIT_SS_SET(qop, SLIM_T("auth"), 4);
		} else {
			SLIM_SPLIT_SS_SET(qop, slim_nil, 0);
		}
	}

	/* create client nonce */
	slim_http_auth_external_create_cnonce(cnonce);

	/* create nonce-count string */
	for(i = 0; i < sizeof(slim_word); i++)
		nc_hex[i] = (slim_byte)(in_info->fNC >> (8 * (sizeof(slim_word) - i - 1)));
	slim_http_auth_to_hex(nc_hex, nc_str, sizeof(slim_word));
	SLIM_SPLIT_SS_SET(nc, nc_str, sizeof(nc_str));

    if (is_nds_algo != slim_true)           /* usual MD5 use case */
    {
        /* calculate A1 */
        SLIM_SPLIT_SS_SET(user, TString_Lock(THTTPAuthInfo_User(in_info)), TString_Length(THTTPAuthInfo_User(in_info)));
        SLIM_SPLIT_SS_SET(pass, TString_Lock(THTTPAuthInfo_Pass(in_info)), TString_Length(THTTPAuthInfo_Pass(in_info)));
        SLIM_SPLIT_SS_SET(method, in_method, slim_strlen(in_method));
        slim_http_auth_external_calc_ha1(&alg, &user, &realm, &pass, &nonce, cnonce, A1);

        /* calculate A2 and Response */
        slim_split_url_ss(TURLString_Lock(in_url), TURLString_Length(in_url), url);
        slim_http_auth_external_calc_rsp(A1, &nonce, &nc, cnonce, &qop, &method, &url[SLIM_SPLITURL_FILE], in_entity_hash, response);
    }
    else
    {
        /* nds proprietorship algorithm */
        UBYTE nds_nounse[36] = {0};
        GCA_STATUS status = GCA_OK;

        memcpy(nds_nounse, nonce.s, nonce.len);
        slim_split_url_ss(TURLString_Lock(in_url), TURLString_Length(in_url), url);

        status = APICaAuthenticate((UBYTE*)nds_nounse, (UBYTE*)nds_username, (UBYTE*)nds_response);
        NF_DBG(("slim_http_auth_make_digest_cred_external: APICaAuthenticate: "
            "status[%d] nds_username[%s] nds_response[%s] \n", status, nds_username, nds_response));
    }

	/* Create Credential String */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	cred = String_NewSS(SLIM_T("Digest "), 7);
	SLIM_FROM_POP();
	if (!cred)
		goto escape;
	TString_StartFormat(cred, &cookie);

	/* username */
	if (!TString_FormatSS(cred, &cookie, SLIM_SS("username=\"")))
		goto escape;

    /* Copying User name */
    if (is_nds_algo == slim_true)
    {
        if (!TString_FormatSS(cred, &cookie, nds_username, slim_strlen((slim_char *)nds_username)))
            goto escape;
    }
    else
    {
    	if (!TString_FormatSS(cred, &cookie, user.s, user.len))				/* "quoted" */
    		goto escape;
    }

	/* realm */
	if (!TString_FormatSS(cred, &cookie, SLIM_SS("\", realm=\"")))
		goto escape;
	if (!TString_FormatSS(cred, &cookie, realm.s, realm.len))			/* "quoted" */
		goto escape;

	/* nonce */
	if (!TString_FormatSS(cred, &cookie, SLIM_SS("\", nonce=\"")))
		goto escape;
	if (!TString_FormatSS(cred, &cookie, nonce.s, nonce.len))			/* "quoted" */
		goto escape;

	/* uri */
	if (!TString_FormatSS(cred, &cookie, SLIM_SS("\", uri=\"")))
		goto escape;
	if (!TString_FormatSS(cred, &cookie, url[SLIM_SPLITURL_FILE].s, url[SLIM_SPLITURL_FILE].len))	/* "quoted" */
		goto escape;

	/* response */
	if (!TString_FormatSS(cred, &cookie, SLIM_SS("\", response=\"")))
		goto escape;

    if (is_nds_algo == slim_true)
    {
        if (!TString_FormatSS(cred, &cookie, nds_response, slim_strlen((slim_char*)nds_response)))	/* "quoted" */
            goto escape;
    }
    else
    {
        if (!TString_FormatSS(cred, &cookie, response, sizeof(HASHHEX))) /* "quoted" */
            goto escape;
    }

	if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
		goto escape;

	/* algorithm */
	if (alg.len) {
		if (!TString_FormatSS(cred, &cookie, SLIM_SS(", algorithm=\"")))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, alg.s, alg.len))			/* normal */
			goto escape;
    	if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
    		goto escape;
	}

	/* opaque */
	if (opaque.len) {
		if (!TString_FormatSS(cred, &cookie, SLIM_SS(", opaque=\"")))	/* "quoted" */
			goto escape;
		if (!TString_FormatSS(cred, &cookie, opaque.s, opaque.len))
			goto escape;
		if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
			goto escape;
	}

	/* qop */
	if (qop.len) {
		if (!TString_FormatSS(cred, &cookie, SLIM_SS(", qop=")))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, qop.s, qop.len))			/* normal */
			goto escape;

		/* "cnonce" and "nc" MUST be specified, if qop directive is sent. RFC2617 */
		SLIM_ASSERT(nc.len);

		/* cnonce */
		if (!TString_FormatSS(cred, &cookie, SLIM_SS(", cnonce=\"")))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, cnonce, sizeof(HASHHEX)))	/* "quoted" */
			goto escape;
		if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
			goto escape;

		/* nc */
		if (!TString_FormatSS(cred, &cookie, SLIM_SS(", nc=")))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, nc.s, nc.len))				/* normal */
			goto escape;
	}

	result = slim_true;

escape:
	if (cred)
		TString_EndFormat(cred, &cookie);

	TString_Unlock(THTTPAuthInfo_Realm(in_info));
	TString_Unlock(THTTPAuthInfo_Challenge(in_info));
	if (in_info->fNextNonce)
		TString_Unlock(in_info->fNextNonce);
	TString_Unlock(THTTPAuthInfo_User(in_info));
	TString_Unlock(THTTPAuthInfo_Pass(in_info));
	TURLString_Unlock(in_url);

	if (result) {
		in_info->fNC++;
		return cred;
	}

	if (cred)
		TString_Delete(cred);
	return slim_nil;
}

#endif /* ENABLE_NDS_SGW */

