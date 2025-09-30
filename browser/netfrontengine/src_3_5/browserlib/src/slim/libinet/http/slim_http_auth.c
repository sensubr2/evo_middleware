/*
	slim_http_auth.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hpstr.h>

#ifdef SLIM_CONFIG_USE_HTTP

#ifndef STB_PATCHES_USE_EXT_DIGEST_PROC
/* definitions */
#define	SLIM_HTTP_AUTH_CNONCE_KEY_SS	SLIM_SS("ACCESS.CO.LTD")
#define SLIM_HTTP_AUTH_DIGEST_HASHLEN		SLIM_CRYPT_MD5_DIGESTSIZE
#define	SLIM_HTTP_AUTH_DIGEST_HASHHEXLEN	SLIM_CRYPT_MD5_DIGESTSIZE*2
typedef	slim_byte HASH[SLIM_HTTP_AUTH_DIGEST_HASHLEN];
typedef slim_char HASHHEX[SLIM_HTTP_AUTH_DIGEST_HASHHEXLEN];
#define SLIM_HTTP_AUTH_SIGNATURE_STR		SLIM_T("NF30PWDB")
#define SLIM_HTTP_AUTH_SIGNATURE_LEN		8
#endif /* STB_PATCHES_USE_EXT_DIGEST_PROC */

/* util */
static slim_int
slim_http_auth_cmp_path(TString in_path1, TString in_path2)
{
	slim_char *path1, *path2;
	slim_int len1, len2, result;

	if (in_path1) {
		path1 = TString_Locate(in_path1);
		len1 = TString_Length(in_path1);
	} else {
		path1 = slim_nil;
		len1 = 0;
	}
	if (in_path2) {
		path2 = TString_Locate(in_path2);
		len2 = TString_Length(in_path2);
	} else {
		path2 = slim_nil;
		len2 = 0;
	}

	result = slim_inet_cmp_path(path1, len1, path2, len2);

	if (in_path1)
		TString_Unlocate(in_path1);
	if (in_path2)
		TString_Unlocate(in_path2);

	return result;
}

/* basic auth */
/*
	Make basic credential string "Basic base64(user ":" pass)"
*/
static TString
slim_http_auth_make_basic_cred(slim_int in_target, THTTPAuthInfo *in_info, slim_char *in_method, 
							   TURLString in_url, slim_byte *in_entity_hash)
{
	TString cred;
	TString user_pass;
	TStringFormatCookie cookie;

	SLIM_ENTER(slim_http_auth_make_basic_cred);

	SLIM_ASSERT(in_info != slim_nil);
	SLIM_ASSERT(THTTPAuthInfo_User(in_info) != slim_nil);
	SLIM_ASSERT(THTTPAuthInfo_Pass(in_info) != slim_nil);

	cred = slim_nil;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	user_pass = String_NewTS(THTTPAuthInfo_User(in_info));
	SLIM_FROM_POP();
	if (!user_pass)
		return slim_nil;

	TString_StartFormat(user_pass, &cookie);
	if (!TString_FormatSS(user_pass, &cookie, SLIM_T(":"), 1))
		goto err;
	if (!TString_FormatTS(user_pass, &cookie, THTTPAuthInfo_Pass(in_info)))
		goto err;
	TString_EndFormat(user_pass, &cookie);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	cred = String_NewSS(SLIM_T("Basic "), 6);
	SLIM_FROM_POP();
	if (cred == slim_nil)
		goto end;

	TString_ContinueFormat(cred, &cookie, 6);
	if (!TString_FormatBase64TS(cred, &cookie, user_pass)) {
		TString_EndFormat(cred, &cookie);
		TString_Delete(cred);
		cred = slim_nil;
		goto end;
	}
	TString_EndFormat(cred, &cookie);
	goto end;
	
err:
	TString_EndFormat(user_pass, &cookie);

end:
	TString_Delete(user_pass);

	return cred;
}

/* digest auth */
/*
	utility function
	convert binary hex to string hex
	RFC2617
*/
#define slim_http_auth_to_hex(b,ob,l) slim_format_binary_lower((ob),(b),(l))

/*
	Create Client Nonce String Value
*/
static void
slim_http_auth_create_cnonce(HASHHEX out_hashhex)
{
	TMD5 md5;
	HASH hash;
	slim_time time;

	SLIM_ENTER(slim_http_auth_create_cnonce);

	slim_time_currenttime( &time );

	TMD5_Initialize(&md5);
	TMD5_Update(&md5, (slim_byte*)&time, sizeof(slim_time));
	TMD5_Update(&md5, SLIM_T(":"), 1);
	TMD5_Update(&md5, SLIM_HTTP_AUTH_CNONCE_KEY_SS);	/* private key */
	TMD5_Finalize(&md5, hash);
	slim_http_auth_to_hex(hash, out_hashhex, sizeof(HASH));
}

/*
	calculate H(A1) as per spec 
	RFC2617
*/
static void
slim_http_auth_calc_ha1(slim_split_ss *in_alg, slim_split_ss *in_user_name,	slim_split_ss *in_realm,
						slim_split_ss *in_passwd, slim_split_ss *in_nonce, HASHHEX in_cnonce, HASHHEX out_session_key)
{
	TMD5 md5;
	HASH HA1;

	SLIM_ENTER(slim_http_auth_calc_ha1);

	TMD5_Initialize(&md5);
	TMD5_Update(&md5, in_user_name->s, in_user_name->len);
	TMD5_Update(&md5, SLIM_T(":"), 1);
	TMD5_Update(&md5, in_realm->s, in_realm->len);
	TMD5_Update(&md5, SLIM_T(":"), 1);
	TMD5_Update(&md5, in_passwd->s, in_passwd->len);
	TMD5_Finalize(&md5, HA1);
	slim_http_auth_to_hex(HA1, out_session_key, sizeof(HASH));
	if (slim_ss_istreq_ss(in_alg->s, in_alg->len, SLIM_T("md5-sess"), 8)) {
		TMD5_Initialize(&md5);
		TMD5_Update(&md5, out_session_key, sizeof(HASHHEX));
		TMD5_Update(&md5, SLIM_T(":"), 1);
		TMD5_Update(&md5, in_nonce->s, in_nonce->len);
		TMD5_Update(&md5, SLIM_T(":"), 1);
		TMD5_Update(&md5, in_cnonce, sizeof(HASHHEX));
		TMD5_Finalize(&md5, HA1);
		slim_http_auth_to_hex(HA1, out_session_key, sizeof(HASH));
	}
}

/*
	calculate request-digest/response-digest as per HTTP Digest spec 
	RFC2617
*/
static void
slim_http_auth_calc_rsp(
						HASHHEX in_HA1,					/* H(A1) */
						slim_split_ss *in_nonce,		/* nonce from server */
						slim_split_ss *in_nonce_count,	/* 8 hex digits */
						HASHHEX in_cnonce,				/* client nonce */
						slim_split_ss *in_qop,			/* qop-value: "","auth","auth-int" */
						slim_split_ss *in_method,		/* method from the request */
						slim_split_ss *in_digest_uri,	/* requested URL */
						HASH in_hash_entity,			/* H(entity body) if qop="auth-int" */
						HASHHEX out_response			/* request-digest or response-digest */
						)
{
	TMD5 md5;
	HASH HA2;
	HASH RespHash;
	HASHHEX	HA2Hex;

	SLIM_ENTER(slim_http_auth_calc_rsp);

	/* calculate H(A2) */
	TMD5_Initialize(&md5);
	TMD5_Update(&md5, in_method->s, in_method->len);
	TMD5_Update(&md5, SLIM_T(":"), 1 );
	TMD5_Update(&md5, in_digest_uri->s, in_digest_uri->len);
	if( slim_ss_istreq_ss(in_qop->s, in_qop->len, SLIM_T("auth-int"), 8) ){
		TMD5_Update(&md5, SLIM_T(":"), 1 );
		SLIM_ASSERT(in_hash_entity);
		slim_http_auth_to_hex(in_hash_entity, HA2Hex, sizeof(HASH));
		TMD5_Update(&md5, HA2Hex, sizeof(HASHHEX));
	}
	TMD5_Finalize(&md5, HA2);
	slim_http_auth_to_hex(HA2, HA2Hex, sizeof(HASH));

	/* calculate response */
	TMD5_Initialize(&md5);
	TMD5_Update(&md5, in_HA1, sizeof(HASHHEX));
	TMD5_Update(&md5, SLIM_T(":"), 1 );
	TMD5_Update(&md5, in_nonce->s, in_nonce->len);
	TMD5_Update(&md5, SLIM_T(":"), 1 );
	if(in_qop->len) {
		TMD5_Update(&md5, in_nonce_count->s, in_nonce_count->len);
		TMD5_Update(&md5, SLIM_T(":"), 1 );
		TMD5_Update(&md5, in_cnonce, sizeof(HASHHEX));
		TMD5_Update(&md5, SLIM_T(":"), 1 );
		TMD5_Update(&md5, in_qop->s, in_qop->len);
		TMD5_Update(&md5, SLIM_T(":"), 1 );
	}
	TMD5_Update(&md5, HA2Hex, sizeof(HASHHEX));
	TMD5_Finalize(&md5, RespHash);
	slim_http_auth_to_hex(RespHash, out_response, sizeof(HASH));
}

/*
	SkipNextItem

	utility function:
		skip until it finds the next ",".

	return value:
		if found "," return slim_true
		else slim_false

	comment:
		skip <,> in <" "> .

	example:
		'realm="nonce=sss,qop=aaa", nonce="sss", qop="zzz"'
		return = 'nonce="sss", qop="zzz"'
*/
static slim_bool
slim_http_auth_skip_next_item(slim_char** inout_s, slim_int* inout_len)
{
	slim_byte c;
	slim_bool in_quote;

	SLIM_ENTER(slim_http_auth_skip_next_item);

	in_quote = slim_false; /* outside */
	while (*inout_len > 0) {
		c = **inout_s;
		SLIM_SS_INC(*inout_s, *inout_len);
		if (c == SLIM_C(',')) {
			/* if outside quote, return true */
			if (!in_quote)
				return slim_true;
		} else if (c == SLIM_C('"')) {
			/* flip inside <-> outside */
			in_quote = !in_quote;
		} else if (c == SLIM_C('\\')) {
			/* skip escaped char */
			if (*inout_len > 0)
				SLIM_SS_INC(*inout_s, *inout_len);
		}
		/* go on next char */
	}
	return slim_false;
}

/*
	function: GetQOP
		find in_token

	for exapmle:
		server sent message. (test data)
		in_ss_qop =" auth  , token,  auth-int  ,"; in_len=28;
*/
static slim_bool 
slim_http_auth_get_qop(slim_split_ss* inout_qop, slim_char* in_token)
{
	slim_char *s, *ts;
	slim_int len, tlen;

	SLIM_ENTER(slim_http_auth_get_qop);

	SLIM_ASSERT(inout_qop);
	SLIM_ASSERT(inout_qop->len>0);
	SLIM_ASSERT(in_token);

	slim_ss_zapwhite(&inout_qop->s, &inout_qop->len);
	s = inout_qop->s;
	len = inout_qop->len;
	while (len > 0) {
		ts = s;
		tlen=len;
		if(slim_http_auth_skip_next_item(&s, &len))
			tlen = s - ts - 1;	/*before ,*/
		slim_ss_zapwhite(&ts, &tlen);
		if(slim_ss_istreq_cs(ts, tlen, in_token)){
			inout_qop->s = in_token;
			inout_qop->len = slim_strlen(in_token);
			return slim_true;
		}
	}
	return slim_false;
}

/*
	Digest authentication wrappers on Customer demand
*/
#ifdef STB_PATCHES_USE_EXT_DIGEST_PROC
/*
	Create Client Nonce String Value

	Wrapper of slim_http_auth_create_cnonce()
*/
void
slim_http_auth_external_create_cnonce(HASHHEX out_hashhex)
{
  slim_http_auth_create_cnonce(out_hashhex);
}

/*
	calculate H(A1) as per spec 
	RFC2617

	Wrapper of slim_http_auth_calc_ha1()
*/
void
slim_http_auth_external_calc_ha1(slim_split_ss *in_alg, slim_split_ss *in_user_name,	slim_split_ss *in_realm,
						slim_split_ss *in_passwd, slim_split_ss *in_nonce, HASHHEX in_cnonce, HASHHEX out_session_key)
{
   slim_http_auth_calc_ha1(in_alg, in_user_name, in_realm,
						in_passwd, in_nonce, in_cnonce, out_session_key);
}


/*
	calculate request-digest/response-digest as per HTTP Digest spec 
	RFC2617

	Wrapper of slim_http_auth_calc_rsp()
*/
void
slim_http_auth_external_calc_rsp(
						HASHHEX in_HA1,					/* H(A1) */
						slim_split_ss *in_nonce,		/* nonce from server */
						slim_split_ss *in_nonce_count,	/* 8 hex digits */
						HASHHEX in_cnonce,				/* client nonce */
						slim_split_ss *in_qop,			/* qop-value: "","auth","auth-int" */
						slim_split_ss *in_method,		/* method from the request */
						slim_split_ss *in_digest_uri,	/* requested URL */
						HASH in_hash_entity,			/* H(entity body) if qop="auth-int" */
						HASHHEX out_response			/* request-digest or response-digest */
						)
{
  slim_http_auth_calc_rsp( in_HA1, in_nonce, in_nonce_count, in_cnonce, in_qop, in_method, in_digest_uri, in_hash_entity, out_response);
}

/*
	SkipNextItem

	utility function:
		skip until it finds the next ",".

	return value:
		if found "," return slim_true
		else slim_false

	comment:
		skip <,> in <" "> .

	example:
		'realm="nonce=sss,qop=aaa", nonce="sss", qop="zzz"'
		return = 'nonce="sss", qop="zzz"'

	Wrapper of slim_http_auth_skip_next_item()
*/
slim_bool
slim_http_auth_external_skip_next_item(slim_char** inout_s, slim_int* inout_len)
{
  return slim_http_auth_skip_next_item(inout_s, inout_len);
}

/*
	function: GetQOP
		find in_token

	for exapmle:
		server sent message. (test data)
		in_ss_qop =" auth  , token,  auth-int  ,"; in_len=28;

	Wrapper of slim_http_auth_get_qop()
*/
slim_bool 
slim_http_auth_external_get_qop(slim_split_ss* inout_qop, slim_char* in_token)
{
 return slim_http_auth_get_qop(inout_qop, in_token);
}
#endif /* STB_PATCHES_USE_EXT_DIGEST_PROC */

/*
	Make Digest Credential String


		in_entity_hash	: hash value, number of SLIM_CRYPT_MD5_DIGESTSIZE.
		fNextNonce		: slim_nil or TString handle
				

	comments:
		1.fNC > 0 . first fNC=1 ,next fNC=2. 
		  nonce-count must count up in a higher rank layer(function).
 
	for example:
	"Digest username=user, realm=realm, none=nonce, response=response, ......, qop=qop CRLF"
*/
static TString
slim_http_auth_make_digest_cred(slim_int in_target, THTTPAuthInfo *in_info, slim_char *in_method, 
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

	SLIM_ENTER(slim_http_auth_make_digest_cred);

	SLIM_ASSERT(in_info);
	SLIM_ASSERT(in_method);
	SLIM_ASSERT(in_url);
	SLIM_ASSERT(THTTPAuthInfo_User(in_info));
	SLIM_ASSERT(THTTPAuthInfo_Pass(in_info));
	SLIM_ASSERT(THTTPAuthInfo_Realm(in_info));
	SLIM_ASSERT(THTTPAuthInfo_Challenge(in_info));
	SLIM_ASSERT(in_info->fNC > 0);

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
#ifdef STB_PATCHES_PATCHES_205
		nonce.s = slim_nil;
		nonce.len = 0;
#endif
		slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_nonce_, &nonce);
	}

	/* algorithm */
	if(slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_algorithm_, &alg) && slim_ss_istreq_ss(alg.s, alg.len, SLIM_T("md5-sess"), 8)) {
		SLIM_SPLIT_SS_SET(alg, SLIM_T("MD5-sess"), 8);
	} else {
		SLIM_SPLIT_SS_SET(alg, SLIM_T("MD5"), 3);
	}

	/* opaque */
	slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_opaque_, &opaque);

	/* qop */
	if(slim_http_auth_read_challenge(&challenge, SLIM_TKNAM_HPSTR_qop_, &qop)) {
		/* choose qop value */
		if (in_entity_hash && slim_http_auth_get_qop(&qop, SLIM_T("auth-int"))) {
			SLIM_SPLIT_SS_SET(qop, SLIM_T("auth-int"), 8);
		} else if (slim_http_auth_get_qop(&qop, SLIM_T("auth"))) {
			SLIM_SPLIT_SS_SET(qop, SLIM_T("auth"), 4);
		} else {
			SLIM_SPLIT_SS_SET(qop, slim_nil, 0);
		}
	}

	/* create client nonce */
	slim_http_auth_create_cnonce(cnonce);

	/* create nonce-count string */
	for(i = 0; i < sizeof(slim_word); i++)
		nc_hex[i] = (slim_byte)(in_info->fNC >> (8 * (sizeof(slim_word) - i - 1)));
	slim_http_auth_to_hex(nc_hex, nc_str, sizeof(slim_word));
	SLIM_SPLIT_SS_SET(nc, nc_str, sizeof(nc_str));

	/* calculate A1 */
	SLIM_SPLIT_SS_SET(user, TString_Lock(THTTPAuthInfo_User(in_info)), TString_Length(THTTPAuthInfo_User(in_info)));
	SLIM_SPLIT_SS_SET(pass, TString_Lock(THTTPAuthInfo_Pass(in_info)), TString_Length(THTTPAuthInfo_Pass(in_info)));
	SLIM_SPLIT_SS_SET(method, in_method, slim_strlen(in_method));
	slim_http_auth_calc_ha1(&alg, &user, &realm, &pass, &nonce, cnonce, A1);
	
	/* calculate A2 and Response */
	slim_split_url_ss(TURLString_Lock(in_url), TURLString_Length(in_url), url);
	slim_http_auth_calc_rsp(A1, &nonce, &nc, cnonce, &qop, &method, &url[SLIM_SPLITURL_FILE], in_entity_hash, response);

	/* Create Credential String */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	cred = String_NewSS(SLIM_T("Digest "), 7);
	SLIM_FROM_POP();
	if (!cred)
		goto escape;
	TString_ContinueFormat(cred, &cookie, 7);

	/* username */
	if (!TString_FormatSS(cred, &cookie, SLIM_T("username=\""), 10))
		goto escape;
	if (!TString_FormatSS(cred, &cookie, user.s, user.len))				/* "quoted" */
		goto escape;
	
	/* realm */
	if (!TString_FormatSS(cred, &cookie, SLIM_T("\", realm=\""), 10))
		goto escape;
	if (!TString_FormatSS(cred, &cookie, realm.s, realm.len))			/* "quoted" */
		goto escape;
	
	/* nonce */
	if (!TString_FormatSS(cred, &cookie, SLIM_T("\", nonce=\""), 10))	
		goto escape;
	if (!TString_FormatSS(cred, &cookie, nonce.s, nonce.len))			/* "quoted" */
		goto escape;
	
	/* uri */
	if (!TString_FormatSS(cred, &cookie, SLIM_T("\", uri=\""), 8))	
		goto escape;
	if (!TString_FormatSS(cred, &cookie, url[SLIM_SPLITURL_FILE].s, url[SLIM_SPLITURL_FILE].len))	/* "quoted" */
		goto escape;
	
	/* response */
	if (!TString_FormatSS(cred, &cookie, SLIM_T("\", response=\""), 13))
		goto escape;
	if (!TString_FormatSS(cred, &cookie, response, sizeof(HASHHEX)))	/* "quoted" */
		goto escape;
	if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
		goto escape;
	
	/* algorithm */
	if (alg.len) {
		if (!TString_FormatSS(cred, &cookie, SLIM_T(", algorithm="), 12))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, alg.s, alg.len))			/* normal */
			goto escape;
	}

	/* opaque */
	if (opaque.len) {
		if (!TString_FormatSS(cred, &cookie, SLIM_T(", opaque=\""), 10))	/* "quoted" */
			goto escape;
		if (!TString_FormatSS(cred, &cookie, opaque.s, opaque.len))
			goto escape;
		if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
			goto escape;
	}
	
	/* qop */
	if (qop.len) {
		if (!TString_FormatSS(cred, &cookie, SLIM_T(", qop="), 6))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, qop.s, qop.len))			/* normal */
			goto escape;

		/* "cnonce" and "nc" MUST be specified, if qop directive is sent. RFC2617 */
		SLIM_ASSERT(nc.len);

		/* cnonce */
		if (!TString_FormatSS(cred, &cookie, SLIM_T(", cnonce=\""), 10))
			goto escape;
		if (!TString_FormatSS(cred, &cookie, cnonce, sizeof(HASHHEX)))	/* "quoted" */
			goto escape;
		if (!TString_FormatChar(cred, &cookie, SLIM_C('"')))
			goto escape;

		/* nc */
		if (!TString_FormatSS(cred, &cookie, SLIM_T(", nc="), 5))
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

/* entry */
void
THTTPAuthEntry_Tidy(THTTPAuthEntry *iself, slim_bool in_new)
{
	SLIM_ENTER(THTTPAuthEntry_Tidy);

	if (!in_new) {
		if (iself->fHost)
			TFixedString_Delete(iself->fHost);
	}

	iself->fHost = slim_nil;
	iself->fPort = -1;
	iself->fTarget = -1;
}

#define THTTPAuthEntry_EqualHost(entry, host)		(TFixedString_EqualFS((entry)->fHost, host))
#define THTTPAuthEntry_EqualPort(entry, port)		((entry)->fPort == (port))
#define THTTPAuthEntry_EqualTarget(entry, target)	((entry)->fTarget) == (target))

/* info */
SLIM_API void
THTTPAuthInfo_Tidy(THTTPAuthInfo *iself, slim_bool in_new)
{
	SLIM_ENTER(THTTPAuthInfo_Tidy);

	if (!in_new) {
		if (iself->fUser)
			TString_Delete(iself->fUser);
		if (iself->fPass)
			TString_Delete(iself->fPass);
		if (iself->fRealm)
			TString_Delete(iself->fRealm);
		if (iself->fChallenge)
			TString_Delete(iself->fChallenge);
		if (iself->fNextNonce)
			TString_Delete(iself->fNextNonce);
	}

	iself->fFlag = SLIM_FLAG_NONE;
	iself->fUser = slim_nil;
	iself->fPass = slim_nil;
	iself->fRealm = slim_nil;
	iself->fChallenge = slim_nil;
	iself->fNextNonce = slim_nil;
	iself->fNC = 1;
}

slim_bool
THTTPAuthInfo_SetUser(THTTPAuthInfo *iself, TString in_user)
{
	SLIM_ENTER(THTTPAuthInfo_SetUser);

	if (in_user == slim_nil)
		return slim_true;

	if (iself->fUser)
		TString_Delete(iself->fUser);

	/* duplicate */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	iself->fUser = String_NewTS(in_user);
	SLIM_FROM_POP();

	return (iself->fUser != slim_nil ? slim_true : slim_false);
}

slim_bool
THTTPAuthInfo_SetPass(THTTPAuthInfo *iself, TString in_pass)
{
	SLIM_ENTER(THTTPAuthInfo_SetPass);

	if (in_pass == slim_nil)
		return slim_true;

	if (iself->fPass)
		TString_Delete(iself->fPass);

	/* duplicate */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	iself->fPass = String_NewTS(in_pass);
	SLIM_FROM_POP();

	return (iself->fPass != slim_nil ? slim_true : slim_false);
}

slim_bool
THTTPAuthInfo_SetRealm(THTTPAuthInfo *iself, TString in_realm)
{
	SLIM_ENTER(THTTPAuthInfo_SetRealm);

	if (in_realm == slim_nil)
		return slim_true;

	if (iself->fRealm)
		TString_Delete(iself->fRealm);

	/* duplicate */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	iself->fRealm = String_NewTS(in_realm);
	SLIM_FROM_POP();

	return (iself->fRealm != slim_nil ? slim_true : slim_false);
}

slim_bool
THTTPAuthInfo_SetChallenge(THTTPAuthInfo *iself, TString in_challenge)
{
	SLIM_ENTER(THTTPAuthInfo_SetChallenge);

	if (in_challenge == slim_nil)
		return slim_true;

	if (iself->fChallenge)
		TString_Delete(iself->fChallenge);

	/* duplicate */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	iself->fChallenge = String_NewTS(in_challenge);
	SLIM_FROM_POP();

	return (iself->fChallenge != slim_nil ? slim_true : slim_false);
}

slim_bool
THTTPAuthInfo_Set(THTTPAuthInfo *iself, TString in_user, TString in_pass, TString in_realm, TString in_challenge)
{
	SLIM_ENTER(THTTPAuthInfo_Set);

	return (THTTPAuthInfo_SetUser(iself, in_user)   && 
			THTTPAuthInfo_SetPass(iself, in_pass)   &&
			THTTPAuthInfo_SetRealm(iself, in_realm) &&
			THTTPAuthInfo_SetChallenge(iself, in_challenge));
}

slim_bool
THTTPAuthInfo_Duplicate(THTTPAuthInfo *iself, THTTPAuthInfo *in_src)
{
	SLIM_ENTER(THTTPAuthInfo_Duplicate);

	SLIM_ASSERT(in_src != slim_nil);

	if (THTTPAuthInfo_SetUser(iself, THTTPAuthInfo_User(in_src))   &&
		THTTPAuthInfo_SetPass(iself, THTTPAuthInfo_Pass(in_src))   &&
		THTTPAuthInfo_SetRealm(iself, THTTPAuthInfo_Realm(in_src)) &&
		THTTPAuthInfo_SetChallenge(iself, THTTPAuthInfo_Challenge(in_src))) {
		return slim_true;
	} else {
		THTTPAuthInfo_Tidy(iself, slim_false);
		return slim_false;
	}
}

/* node */
void
THTTPAuthNode_Tidy(THTTPAuthNode *iself, slim_bool in_new)
{
	SLIM_ENTER(THTTPAuthNode_Tidy);

	if (!in_new) {
		if (iself->fPath)
			TString_Delete(iself->fPath);
	}

	iself->fType = SLIM_HTTP_AUTH_TYPE_NONE;
	iself->fPath = slim_nil;
}

slim_bool
THTTPAuthNode_SetType(THTTPAuthNode *iself, slim_int in_type)
{
	SLIM_ENTER(THTTPAuthNode_SetType);

	if (in_type < SLIM_HTTP_AUTH_TYPE_NONE || in_type >= SLIM_HTTP_AUTH_TYPES)
		return slim_false;

	iself->fType = in_type;
	return slim_true;
}

slim_bool
THTTPAuthNode_SetPath(THTTPAuthNode *iself, TString in_path)
{
	SLIM_ENTER(THTTPAuthNode_SetPath);

	if (in_path == slim_nil)
		return slim_true;

	if (iself->fPath)
		TString_Delete(iself->fPath);

	/* duplicate */
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	iself->fPath = String_NewTS(in_path);
	SLIM_FROM_POP();

	return (iself->fPath != slim_nil ? slim_true : slim_false);
}

slim_bool
THTTPAuthNode_Set(THTTPAuthNode *iself, slim_int in_type, TString in_path)
{
	return (THTTPAuthNode_SetType(iself, in_type) &&
			THTTPAuthNode_SetPath(iself, in_path)   );
}

/* cache */
/* private */
#define THTTPAuthCache_BaseInitialize(iself)				(TTree_Initialize(&(iself)->fBase))
#define THTTPAuthCache_BaseFinalize(iself)					(TTree_Finalize(&(iself)->fBase))
#define THTTPAuthCache_Parent(iself, pix)					(TTree_Parent(&(iself)->fBase, pix))
#define THTTPAuthCache_FirstChild(iself, pix)				(TTree_FirstChild(&(iself)->fBase, pix))
#define THTTPAuthCache_LastChild(iself, pix)				(TTree_LastChild(&(iself)->fBase, pix))
#define THTTPAuthCache_Prev(iself, pix)						(TTree_Prev(&(iself)->fBase, pix))
#define THTTPAuthCache_Next(iself, pix)						(TTree_Next(&(iself)->fBase, pix))
#define THTTPAuthCache_LockEntry(iself, pix)				((THTTPAuthEntry *)TTree_LockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_LockInfo(iself, pix)					((THTTPAuthInfo *)TTree_LockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_LockNode(iself, pix)					((THTTPAuthNode *)TTree_LockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_UnlockEntry(iself, pix)				(TTree_UnlockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_UnlockInfo(iself, pix)				(TTree_UnlockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_UnlockNode(iself, pix)				(TTree_UnlockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_LocateEntry(iself, pix)				((THTTPAuthEntry *)TTree_LockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_LocateInfo(iself, pix)				((THTTPAuthInfo *)TTree_LockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_LocateNode(iself, pix)				((THTTPAuthNode *)TTree_LockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_UnlocateEntry(iself, pix)			(TTree_UnlockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_UnlocateInfo(iself, pix)				(TTree_UnlockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_UnlocateNode(iself, pix)				(TTree_UnlockItem(&(iself)->fBase, pix))
#define THTTPAuthCache_NewItem(iself, size)					(TTree_NewItem(&(iself)->fBase, size))
#define THTTPAuthCache_Remove(iself, pix)					(TTree_Remove(&(iself)->fBase, pix))
#define THTTPAuthCache_ChainChildAfter(iself, p, a, pix)	(TTree_ChainChildAfter(&(iself)->fBase, p, a, pix))
#define THTTPAuthCache_ChainChildBefoer(iself, p, b, pix)	(TTree_ChainChildBefore(&(iself)->fBase, p, b, pix))
#define THTTPAuthCache_ChainChildFirst(iself, parent, pix)	(TTree_ChainChildFirst(&(iself)->fBase, parent, pix))
#define THTTPAuthCache_NewEntry(iself)						(TTree_NewItem(&(iself)->fBase, sizeof(THTTPAuthEntry)))
#define THTTPAuthCache_NewInfo(iself)						(TTree_NewItem(&(iself)->fBase, sizeof(THTTPAuthInfo)))
#define THTTPAuthCache_NewNode(iself)						(TTree_NewItem(&(iself)->fBase, sizeof(THTTPAuthNode)))
#define THTTPAuthCache_SetEntry(iself, pix, entry)			(TTree_SetItem(&(iself)->fBase, pix, entry, sizeof(THTTPAuthEntry)))
#define THTTPAuthCache_SetInfo(iself, pix, info)			(TTree_SetItem(&(iself)->fBase, pix, info, sizeof(THTTPAuthInfo)))
#define THTTPAuthCache_SetNode(iself, pix, node)			(TTree_SetItem(&(iself)->fBase, pix, node, sizeof(THTTPAuthNode)))

static void
THTTPAuthCache_RemoveNode(THTTPAuthCache *iself, slim_pix in_pix)
{
	THTTPAuthNode *node;

	SLIM_ENTER(THTTPAuthCache_RemoveNode);

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(THTTPAuthCache_FirstChild(iself, in_pix) == slim_pix_nil);

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	node = THTTPAuthCache_LocateNode(iself, in_pix);
	if (THTTPAuthNode_Path(node)) {
		slim_char *path_str;
		path_str = TString_Locate(THTTPAuthNode_Path(node));
		SLIM_HTTP_AUTH_DP(iself, ("RemoveNode"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Path = %s", in_pix, path_str));
		TString_Unlocate(THTTPAuthNode_Path(node));
	} else {
		SLIM_HTTP_AUTH_DP(iself, ("RemoveNode"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Path = slim_nil", in_pix));
	}
	THTTPAuthCache_UnlocateNode(iself, in_pix);
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	node = THTTPAuthCache_LocateNode(iself, in_pix);
	THTTPAuthNode_Tidy(node, slim_false);
	THTTPAuthCache_UnlocateNode(iself, in_pix);

	THTTPAuthCache_Remove(iself, in_pix);

	SLIM_HTTP_AUTH_NTFY(iself);
}

void
THTTPAuthCache_RemoveInfo(THTTPAuthCache *iself, slim_pix in_pix)
{
	slim_pix pix;
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_RemoveInfo);

	SLIM_ASSERT(in_pix != slim_pix_nil);

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	{
		slim_char *realm_str;
		info = THTTPAuthCache_LocateInfo(iself, in_pix);
		realm_str = TString_Locate(THTTPAuthInfo_Realm(info));
		SLIM_HTTP_AUTH_DP(iself, ("RemoveInfo"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Realm = %s", in_pix, realm_str));
		TString_Unlocate(THTTPAuthInfo_Realm(info));
		THTTPAuthCache_UnlocateInfo(iself, in_pix);
	}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	/* remove node */
	pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (pix != slim_pix_nil) {
		THTTPAuthCache_RemoveNode(iself, pix);
		pix = THTTPAuthCache_FirstChild(iself, in_pix);
	}

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	THTTPAuthInfo_Tidy(info, slim_false);
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	THTTPAuthCache_Remove(iself, in_pix);

	SLIM_HTTP_AUTH_NTFY(iself);
}

void
THTTPAuthCache_RemoveEntry(THTTPAuthCache *iself, slim_pix in_pix)
{
	slim_pix pix;
	THTTPAuthEntry *entry;

	SLIM_ENTER(THTTPAuthCache_RemoveEntry);

	SLIM_ASSERT(in_pix != slim_pix_nil);

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	{
		slim_char *host_str;
		entry = THTTPAuthCache_LocateEntry(iself, in_pix);
		host_str = TFixedString_Locate(THTTPAuthEntry_Host(entry));
		SLIM_HTTP_AUTH_DP(iself, ("RemoveEntry"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Host = %s, CurEntries = %d -> %d", 
			in_pix, host_str, iself->fCurEntries, iself->fCurEntries - 1));
		TFixedString_Unlocate(THTTPAuthEntry_Host(entry));
		THTTPAuthCache_UnlocateEntry(iself, in_pix);
	}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	/* remove info */
	pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (pix != slim_pix_nil) {
		THTTPAuthCache_RemoveInfo(iself, pix);
		pix = THTTPAuthCache_FirstChild(iself, in_pix);
	}

	entry = THTTPAuthCache_LocateEntry(iself, in_pix);
	THTTPAuthEntry_Tidy(entry, slim_false);
	THTTPAuthCache_UnlocateEntry(iself, in_pix);

	THTTPAuthCache_Remove(iself, in_pix);

	iself->fCurEntries--;

	SLIM_HTTP_AUTH_NTFY(iself);
}

static slim_pix
THTTPAuthCache_AppendEntry(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, slim_int in_target)
{
	slim_pix pix;
	THTTPAuthEntry *entry;

	TFixedString host = slim_nil;

	SLIM_ENTER(THTTPAuthCache_NewEntry);

	if (in_host == slim_nil || in_port < 0 || in_port > 0x0000ffff)
		return slim_pix_nil;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	host = FixedString_NewFS(in_host);
	SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (host == slim_nil)
		return slim_pix_nil;
#endif

	pix = THTTPAuthCache_NewEntry(iself);
	if (pix == slim_pix_nil) {
		TFixedString_Delete(host);
		return slim_pix_nil;
	}

	if (iself->fMaxEntries > 0 && iself->fCurEntries >= iself->fMaxEntries) {
		/* remove last entry */
		THTTPAuthCache_RemoveEntry(iself, THTTPAuthCache_LastChild(iself, iself->fEntryHead));
	}

	entry = THTTPAuthCache_LocateEntry(iself, pix);
	entry->fHost = host;
	entry->fPort = in_port;
	entry->fTarget = in_target;
	THTTPAuthCache_UnlocateEntry(iself, pix);

	THTTPAuthCache_ChainChildFirst(iself, iself->fEntryHead, pix);
	iself->fCurEntries++;

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	{
		slim_char *host_str;
		host_str = TFixedString_Locate(in_host);
		SLIM_HTTP_AUTH_DP(iself, ("AppendEntry"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Host = %s, CurEntries = %d -> %d", 
			pix, host_str, iself->fCurEntries -1, iself->fCurEntries));
		TFixedString_Unlocate(in_host);
		SLIM_HTTP_AUTH_NTFY(iself);
	}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	return pix;
}

static slim_pix
THTTPAuthCache_AppendInfo(THTTPAuthCache *iself, slim_pix in_pix, 
						  TString in_user, TString in_pass, TString in_realm, TString in_challenge)
{
	slim_pix pix;
	THTTPAuthInfo info;

	SLIM_ENTER(THTTPAuthCache_AppendInfo);

	SLIM_ASSERT(in_pix);
	SLIM_ASSERT(in_user);
	SLIM_ASSERT(in_pass);
	SLIM_ASSERT(in_realm);

	if (!in_user || !in_pass || !in_realm)
		return slim_pix_nil;

	THTTPAuthInfo_Tidy(&info, slim_true);
	if (!THTTPAuthInfo_Set(&info, in_user, in_pass, in_realm, in_challenge))
		goto fail;

	pix = THTTPAuthCache_NewInfo(iself);
	if (!pix)
		goto fail;

	THTTPAuthCache_SetInfo(iself, pix, &info);
	THTTPAuthCache_ChainChildFirst(iself, in_pix, pix);

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	{
		slim_char *realm_str;
		realm_str = TString_Locate(in_realm);
		SLIM_HTTP_AUTH_DP(iself, ("AppendInfo"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Realm = %s", pix, realm_str));
		TString_Unlocate(in_realm);
		SLIM_HTTP_AUTH_NTFY(iself);
	}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	return pix;

fail:
	THTTPAuthInfo_Tidy(&info, slim_false);
	return slim_pix_nil;
}

static slim_pix
THTTPAuthCache_AppendNode(THTTPAuthCache *iself, slim_pix in_pix, slim_int in_type, TString in_path)
{
	slim_pix pix;
	slim_pix cur_pix;
	slim_pix prev_pix;
	slim_pix next_pix;
	slim_pix chain_pix;
	slim_int cmp_result;
	slim_int type;
	TString path;
	THTTPAuthNode *node;

	SLIM_ENTER(THTTPAuthCache_AppendNode);

	SLIM_ASSERT(in_pix != slim_pix_nil);

	if (in_path) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
		path = String_NewTS(in_path);
		SLIM_FROM_POP();
		if (!path)
			return slim_pix_nil;
	} else {
		path = slim_nil;
	}

	pix = THTTPAuthCache_NewNode(iself);
	if (pix == slim_pix_nil) {
		if (path)
			TString_Delete(path);
		return slim_pix_nil;
	}

	node = THTTPAuthCache_LocateNode(iself, pix);
	node->fType = in_type;
	node->fPath = path;
	THTTPAuthCache_UnlocateNode(iself, pix);

	chain_pix = slim_pix_nil;

	cur_pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (cur_pix) {
		node = THTTPAuthCache_LocateNode(iself, cur_pix);
		type = THTTPAuthNode_Type(node);
		cmp_result = slim_http_auth_cmp_path(path, THTTPAuthNode_Path(node));
		THTTPAuthCache_UnlocateNode(iself, cur_pix);

		SLIM_ASSERT(cmp_result != SLIM_HTTP_AUTH_PATH_SAME);
		SLIM_ASSERT(cmp_result != SLIM_HTTP_AUTH_PATH_DESCENDANT);

		prev_pix = THTTPAuthCache_Prev(iself, cur_pix);
		next_pix = THTTPAuthCache_Next(iself, cur_pix);

		if (cmp_result == SLIM_HTTP_AUTH_PATH_ANCESTOR) {
			if (type == in_type) {
				THTTPAuthCache_RemoveNode(iself, cur_pix);
				chain_pix = prev_pix;
			} else {
				chain_pix = cur_pix;
			}
		}

		cur_pix = next_pix;
	}

	THTTPAuthCache_ChainChildAfter(iself, in_pix, chain_pix, pix);

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	if (in_path) {
		slim_char *path_str;
		path_str = TString_Locate(in_path);
		SLIM_HTTP_AUTH_DP(iself, ("AppendNode"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Path = %s", pix, path_str));
		TString_Unlocate(in_path);
	} else {
		SLIM_HTTP_AUTH_DP(iself, ("AppendNode"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Path = slim_nil", pix));
	}
	SLIM_HTTP_AUTH_NTFY(iself);
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	return pix;
}

static slim_pix
THTTPAuthCache_FindEntry(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, slim_pix *inout_pix)
{
	slim_pix pix;
	slim_pix first_pix;
	slim_bool found;
	THTTPAuthEntry *entry;

	SLIM_ENTER(THTTPAuthCache_FindEntry);

	first_pix = THTTPAuthCache_FirstChild(iself, iself->fEntryHead);

	if (inout_pix != slim_nil && *inout_pix != slim_pix_nil)
		pix = *inout_pix;
	else
		pix = first_pix;

	while (pix != slim_pix_nil) {
		found = slim_true;

		entry = THTTPAuthCache_LocateEntry(iself, pix);
		SLIM_ASSERT(THTTPAuthEntry_Host(entry) != slim_nil);
		if (in_host)
			found = (found && THTTPAuthEntry_EqualHost(entry, in_host));
		if (0 <= in_port && in_port < 0x0000ffff)
			found = (found && THTTPAuthEntry_EqualPort(entry, in_port));
		THTTPAuthCache_UnlocateEntry(iself, pix);

		if (found) {
			if (inout_pix)
				*inout_pix = THTTPAuthCache_Next(iself, pix);

			if (pix != first_pix) {
				/* move to first */
				THTTPAuthCache_ChainChildFirst(iself, iself->fEntryHead, pix);
				SLIM_HTTP_AUTH_NTFY(iself);
			}
			break;
		}

		pix = THTTPAuthCache_Next(iself, pix);
	}

	return pix;
}

static slim_pix
THTTPAuthCache_FindNode(THTTPAuthCache *iself, slim_pix in_pix, TString in_path)
{
	slim_pix pix;
	slim_int result;
	THTTPAuthNode *node;

	SLIM_ENTER(THTTPAuthCache_FindNode);

	SLIM_ASSERT(in_pix != slim_pix_nil);

	pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (pix != slim_pix_nil) {
		node = THTTPAuthCache_LocateNode(iself, pix);
		result = slim_http_auth_cmp_path(in_path, node->fPath);
		THTTPAuthCache_UnlocateNode(iself, pix);

		if (result == SLIM_HTTP_AUTH_PATH_SAME || result == SLIM_HTTP_AUTH_PATH_DESCENDANT)
			break;

		pix = THTTPAuthCache_Next(iself, pix);
	}

	return pix;
}

static slim_pix
THTTPAuthCache_FindInfoByPath(THTTPAuthCache *iself, slim_pix in_pix, TString in_path, slim_pix *out_pix)
{
	THTTPAuthInfo *info;
	slim_pix pix, node_pix;

	SLIM_ENTER(THTTPAuthCache_FindInfoByPath);

	if (out_pix)
		*out_pix = slim_pix_nil;

	if (in_pix == slim_pix_nil)
		return slim_pix_nil;

	pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (pix != slim_pix_nil) {
		node_pix = THTTPAuthCache_FindNode(iself, pix, in_path);
		if (node_pix != slim_pix_nil) {
			info = THTTPAuthCache_LocateInfo(iself, pix);
			SLIM_ASSERT(THTTPAuthInfo_Realm(info) != slim_nil);
			if (!THTTPAuthInfo_Valid(info))
				node_pix = slim_pix_nil;
			THTTPAuthCache_UnlocateInfo(iself, pix);
		}
		if (node_pix != slim_pix_nil) {
			if (out_pix)
				*out_pix = node_pix;
			break;
		}

		pix = THTTPAuthCache_Next(iself, pix);
	}

	return pix;
}

static slim_pix
THTTPAuthCache_FindInfoByRealm(THTTPAuthCache *iself, slim_pix in_pix, TString in_realm,
							   slim_bool in_only_valid)
{
	THTTPAuthInfo *info;
	slim_pix pix;
	slim_bool found;

	SLIM_ENTER(THTTPAuthCache_FindInfoByRealm);

	if (in_pix == slim_pix_nil || in_realm == slim_nil)
		return slim_pix_nil;

	pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (pix != slim_pix_nil) {
		info = THTTPAuthCache_LocateInfo(iself, pix);
		SLIM_ASSERT(THTTPAuthInfo_Realm(info) != slim_nil);
		found = (!in_only_valid || THTTPAuthInfo_Valid(info)) &&
			TString_EqualTS(in_realm, THTTPAuthInfo_Realm(info));
		THTTPAuthCache_UnlocateInfo(iself, pix);

		if (found)
			break;

		pix = THTTPAuthCache_Next(iself, pix);
	}

	return pix;
}

slim_bool
THTTPAuthCache_FindCandidate(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, TString in_path,
							 TString *inout_realm, TString *out_user, TString *out_pass,
							 slim_bool *out_keep_user, slim_bool *out_keep_pass)
{
	THTTPAuthInfo *info;
	slim_pix entry_pix, info_pix;
	slim_bool found;

	SLIM_ENTER(THTTPAuthCache_FindCandidate);

	found = slim_false;
	if (!inout_realm || !(*inout_realm))
		return slim_false;
	entry_pix = THTTPAuthCache_FindEntry(iself, in_host, in_port, slim_nil);
	if (entry_pix != slim_pix_nil) {
		info_pix = THTTPAuthCache_FirstChild(iself, entry_pix);
		while (info_pix != slim_pix_nil) {
			info = THTTPAuthCache_LocateInfo(iself, info_pix);
			SLIM_ASSERT(THTTPAuthInfo_Realm(info) != slim_nil);
			if (TString_EqualTS(*inout_realm, THTTPAuthInfo_Realm(info))) {
				*out_user = String_NewTS(THTTPAuthInfo_User(info));
				*out_pass = String_NewTS(THTTPAuthInfo_Pass(info));
				*out_keep_user = THTTPAuthInfo_KeepUser(info);
				*out_keep_pass = THTTPAuthInfo_KeepPass(info);
				if (*out_user && *out_pass) {
					found = slim_true;
				} else {
					if (*out_user)
						TString_Delete(*out_user);
					if (*out_pass)
						TString_Delete(*out_pass);
				}
			}
			THTTPAuthCache_UnlocateInfo(iself, info_pix);
			if (found)
				return slim_true;
			info_pix = THTTPAuthCache_Next(iself, info_pix);
		}
	}
	return slim_false;
}

slim_bool
THTTPAuthCache_IsAuthorized(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, TString in_path,
							TString *inout_realm)
{
	THTTPAuthInfo *info;
	slim_pix entry_pix, info_pix;
	slim_bool found;
	slim_bool authorized;

	SLIM_ENTER(THTTPAuthCache_IsAuthorized);

	found = authorized = slim_false;
	if (!inout_realm || !(*inout_realm))
		return slim_false;
	entry_pix = THTTPAuthCache_FindEntry(iself, in_host, in_port, slim_nil);
	if (entry_pix != slim_pix_nil) {
		info_pix = THTTPAuthCache_FirstChild(iself, entry_pix);
		while (info_pix != slim_pix_nil) {
			info = THTTPAuthCache_LocateInfo(iself, info_pix);
			SLIM_ASSERT(THTTPAuthInfo_Realm(info) != slim_nil);
			if (TString_EqualTS(*inout_realm, THTTPAuthInfo_Realm(info))) {
				found = slim_true;
				authorized = THTTPAuthInfo_Authorized(info);
			}
			THTTPAuthCache_UnlocateInfo(iself, info_pix);
			if (found)
				return authorized;
			info_pix = THTTPAuthCache_Next(iself, info_pix);
		}
	}
	return slim_false;
}

static void
THTTPAuthCache_ValidateInfo(THTTPAuthCache *iself, slim_pix in_pix)
{
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_ValidateInfo);

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	info->fFlag |= (SLIM_HTTP_AUTH_INFO_VALID | SLIM_HTTP_AUTH_INFO_AUTHORIZED);
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	SLIM_HTTP_AUTH_NTFY(iself);
}

void
THTTPAuthCache_InvalidateInfo(THTTPAuthCache *iself, slim_pix in_pix)
{
	slim_pix pix;
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_InvalidateInfo);

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	info->fFlag &= ~(SLIM_HTTP_AUTH_INFO_VALID | SLIM_HTTP_AUTH_INFO_AUTHORIZED);
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	/* remove nodes */
	pix = THTTPAuthCache_FirstChild(iself, in_pix);
	while (pix != slim_pix_nil) {
		THTTPAuthCache_RemoveNode(iself, pix);
		pix = THTTPAuthCache_FirstChild(iself, in_pix);
	}

	SLIM_HTTP_AUTH_NTFY(iself);
}

static void
THTTPAuthCache_SetKeepUserPass(THTTPAuthCache *iself, slim_pix in_pix,
							   slim_bool in_keep_user, slim_bool in_keep_pass)
{
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_SetKeepUserPass);

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	if (in_keep_user)
		info->fFlag |= SLIM_HTTP_AUTH_INFO_KEEP_USER;
	else
		info->fFlag &= ~SLIM_HTTP_AUTH_INFO_KEEP_USER;
	if (in_keep_pass)
		info->fFlag |= SLIM_HTTP_AUTH_INFO_KEEP_PASS;
	else
		info->fFlag &= ~SLIM_HTTP_AUTH_INFO_KEEP_PASS;
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	SLIM_HTTP_AUTH_NTFY(iself);
}

static void
THTTPAuthCache_SetAuthorized(THTTPAuthCache *iself, slim_pix in_pix, slim_bool in_authorized)
{
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_SetAuthorized);

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	if (in_authorized)
		info->fFlag |= SLIM_HTTP_AUTH_INFO_AUTHORIZED;
	else
		info->fFlag &= ~SLIM_HTTP_AUTH_INFO_AUTHORIZED;
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	SLIM_HTTP_AUTH_NTFY(iself);
}

static slim_bool
THTTPAuthCache_UpdateChallenge(THTTPAuthCache *iself, slim_pix in_pix, TString in_challenge)
{
	TString challenge;
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_UpdateChallenge);

	if (in_challenge == slim_nil)
		return slim_true;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	challenge = String_NewTS(in_challenge);
	SLIM_FROM_POP();
	if (challenge == slim_nil)
		return slim_false;

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	{
		slim_char *realm_str;
		info = THTTPAuthCache_LocateInfo(iself, in_pix);
		realm_str = TString_Locate(THTTPAuthInfo_Realm(info));
		SLIM_HTTP_AUTH_DP(iself, ("UpdateChallenge"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Realm = %s", in_pix, realm_str));
		TString_Unlocate(THTTPAuthInfo_Realm(info));
		THTTPAuthCache_UnlocateInfo(iself, in_pix);
		SLIM_HTTP_AUTH_NTFY(iself);
	}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	if (info->fChallenge)
		TString_Delete(info->fChallenge);
	info->fChallenge = challenge;
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	return slim_true;
}

static slim_bool
THTTPAuthCache_UpdateUserPass(THTTPAuthCache *iself, slim_pix in_pix,
							  TString in_user, TString in_pass)
{
	TString user, pass;
	THTTPAuthInfo *info;

	SLIM_ENTER(THTTPAuthCache_UpdateUserPass);

	SLIM_ASSERT(in_user && in_pass);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	user = String_NewTS(in_user);
	SLIM_FROM_POP();
	if (user == slim_nil)
		return slim_false;
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	pass = String_NewTS(in_pass);
	SLIM_FROM_POP();
	if (pass == slim_nil) {
		TString_Delete(user);
		return slim_false;
	}

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	if (info->fUser)
		TString_Delete(info->fUser);
	if (info->fPass)
		TString_Delete(info->fPass);
	info->fUser = user;
	info->fPass = pass;

	THTTPAuthCache_UnlocateInfo(iself, in_pix);

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	{
		slim_char *realm_str;
		info = THTTPAuthCache_LocateInfo(iself, in_pix);
		realm_str = TString_Locate(THTTPAuthInfo_Realm(info));
		SLIM_HTTP_AUTH_DP(iself, ("UpdateUserPass"));
		SLIM_HTTP_AUTH_DP(iself, ("	Pix = 0x%.8x, Realm = %s", in_pix, realm_str));
		TString_Unlocate(THTTPAuthInfo_Realm(info));
		THTTPAuthCache_UnlocateInfo(iself, in_pix);
		SLIM_HTTP_AUTH_NTFY(iself);
	}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	return slim_true;
}

/* public */
slim_bool
THTTPAuthCache_Initialize(THTTPAuthCache *iself, slim_int in_max_entries)
{
	SLIM_ENTER(THTTPAuthCache_Initialize);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	if (!THTTPAuthCache_BaseInitialize(iself)) {
		SLIM_FROM_POP();
		return slim_false;
	}
	SLIM_FROM_POP();

	iself->fMaxEntries = in_max_entries;
	iself->fCurEntries = 0;

	iself->fEntryHead = THTTPAuthCache_NewItem(iself, 1);
	if (iself->fEntryHead == slim_pix_nil) {
		THTTPAuthCache_BaseFinalize(iself);
		return slim_false;
	}

	iself->fMakeCredProc[SLIM_HTTP_AUTH_TYPE_BASIC] = slim_http_auth_make_basic_cred;
	iself->fMakeCredProc[SLIM_HTTP_AUTH_TYPE_DIGEST] = slim_http_auth_make_digest_cred;
	iself->fHashKeyProc = slim_nil;
	iself->fEncodeStringProc = slim_nil;
	iself->fDecodeStringProc = slim_nil;

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
	iself->fDebugPrintfProc = slim_nil;
	iself->fDebugNotifyProc = slim_nil;
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

	return slim_true;
}

void
THTTPAuthCache_Finalize(THTTPAuthCache *iself)
{
	SLIM_ENTER(THTTPAuthCache_Finalize);

	THTTPAuthCache_MakeEmpty(iself);
	THTTPAuthCache_BaseFinalize(iself);
}

void
THTTPAuthCache_RemoveEntries(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, slim_int in_target_bit)
{
	slim_pix pix;
	THTTPAuthEntry *entry;
	slim_bool do_remove;

	slim_pix next_pix = slim_pix_nil;

	SLIM_ENTER(THTTPAuthCache_RemoveEntries);

	for (;;) {
		pix = THTTPAuthCache_FindEntry(iself, in_host, in_port, &next_pix);
		if (pix) {
			entry = THTTPAuthCache_LocateEntry(iself, pix);
			do_remove = ((in_target_bit & SLIM_HTTP_AUTH_TARGET_TO_BIT(THTTPAuthEntry_Target(entry))) != 0);
			THTTPAuthCache_UnlocateEntry(iself, pix);

			if (do_remove)
				THTTPAuthCache_RemoveEntry(iself, pix);

			if (next_pix == slim_pix_nil)
				break;
		} else {
			break;
		}
	}
}

void
THTTPAuthCache_SetMakeCredProc(THTTPAuthCache *iself, slim_int in_type, THTTPAuthMakeCredProc in_proc)
{
	SLIM_ENTER(THTTPAuthCache_SetMakeCredProc);

	SLIM_ASSERT(in_type == SLIM_HTTP_AUTH_TYPE_BASIC || in_type == SLIM_HTTP_AUTH_TYPE_DIGEST);
	SLIM_ASSERT(in_proc != slim_nil);

	iself->fMakeCredProc[in_type] = in_proc;
}

slim_pix
THTTPAuthCache_SetUserPassX(THTTPAuthCache *iself, slim_int in_target, slim_int in_type, 
						   TFixedString in_host, slim_int in_port, 
						   TString in_user, TString in_pass, TString in_path, TString in_realm, TString in_challenge,
						   slim_bool in_keep_user, slim_bool in_keep_pass)
{
	slim_pix entry_pix;
	slim_pix info_pix;
	slim_pix node_pix;
	slim_bool entry_created = slim_false;
	slim_bool info_created = slim_false;

	SLIM_ENTER(THTTPAuthCache_SetUserPass);

	/* entry */
	entry_pix = THTTPAuthCache_FindEntry(iself, in_host, in_port, slim_nil);
	if (entry_pix == slim_pix_nil) {
		/* create new entry */
		entry_pix = THTTPAuthCache_AppendEntry(iself, in_host, in_port, in_target);
		if (entry_pix == slim_pix_nil)
			return slim_pix_nil;

		entry_created = slim_true;
	}

	/* info */
	info_pix = THTTPAuthCache_FindInfoByRealm(iself, entry_pix, in_realm, slim_false);
	if (!info_pix) {
		if (in_user && in_pass && in_realm) {
			/* create new info */
			info_pix = THTTPAuthCache_AppendInfo(iself, entry_pix, in_user, in_pass, in_realm, in_challenge);
			if (!info_pix) {
				if (entry_created)
					THTTPAuthCache_RemoveEntry(iself, entry_pix);
				return slim_pix_nil;
			}
			THTTPAuthCache_ValidateInfo(iself, info_pix);
			THTTPAuthCache_SetKeepUserPass(iself, info_pix, in_keep_user, in_keep_pass);
			info_created = slim_true;
		} else {
			/* invalid info */
			return slim_pix_nil;
		}
	} else {
		SLIM_ASSERT(!entry_created);

		if (in_user && in_pass) {
			/* update user, pass */
			if (!THTTPAuthCache_UpdateUserPass(iself, info_pix, in_user, in_pass))
				return slim_pix_nil;
			THTTPAuthCache_SetKeepUserPass(iself, info_pix, in_keep_user, in_keep_pass);
		}
		/* update challenge */
		if (!THTTPAuthCache_UpdateChallenge(iself, info_pix, in_challenge))
			return slim_pix_nil;
		THTTPAuthCache_ValidateInfo(iself, info_pix);
	}

	/* node */
	node_pix = THTTPAuthCache_FindNode(iself, info_pix, in_path);
	if (node_pix == slim_pix_nil) {
		/* create new node */
		node_pix = THTTPAuthCache_AppendNode(iself, info_pix, in_type, in_path);
		if (!node_pix) {
			if (entry_created)
				THTTPAuthCache_RemoveEntry(iself, entry_pix);
			else if (info_created)
				THTTPAuthCache_RemoveInfo(iself, info_pix);
			return slim_pix_nil;
		}
	}

	return info_pix;
}

slim_pix
THTTPAuthCache_FindByPath(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, TString in_path, 
						  slim_pix *out_pix)
{
	slim_pix pix;

	SLIM_ENTER(THTTPAuthCache_FindByPath);

	if (out_pix)
		*out_pix = slim_pix_nil;

	pix = THTTPAuthCache_FindEntry(iself, in_host, in_port, slim_nil);
	if (pix != slim_pix_nil)
		pix = THTTPAuthCache_FindInfoByPath(iself, pix, in_path, out_pix);

	return pix;
}

slim_pix
THTTPAuthCache_FindByRealm(THTTPAuthCache *iself, TFixedString in_host, slim_int in_port, TString in_realm)
{
	slim_pix pix;

	SLIM_ENTER(THTTPAuthCache_FindByRealm);

	pix = THTTPAuthCache_FindEntry(iself, in_host, in_port, slim_nil);
	if (pix != slim_pix_nil)
		pix = THTTPAuthCache_FindInfoByRealm(iself, pix, in_realm, slim_true);

	return pix;
}

slim_bool
THTTPAuthCache_MakeInfo(THTTPAuthCache *iself, slim_pix in_pix, THTTPAuthInfo *out_info)
{
	THTTPAuthInfo *info;
	slim_bool result;

	SLIM_ENTER(THTTPAuthCache_MakeInfo);

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_info != slim_nil);

	info = THTTPAuthCache_LockInfo(iself, in_pix);
	result = THTTPAuthInfo_Duplicate(out_info, info);
	THTTPAuthCache_UnlockInfo(iself, in_pix);

	return result;
}

TString
THTTPAuthCache_MakeCred(THTTPAuthCache *iself, slim_pix in_info_pix, slim_pix in_node_pix, 
						slim_char *in_method, TURLString in_url, slim_byte *in_entity_hash)
{
	slim_int type;
	slim_int target;
	slim_pix entry_pix;
	THTTPAuthEntry *entry;
	THTTPAuthInfo *info;

	TString cred = slim_nil;

	SLIM_ENTER(THTTPAuthCache_MakeCred);

	SLIM_ASSERT(in_info_pix);
	SLIM_ASSERT(in_node_pix);
	SLIM_ASSERT(THTTPAuthCache_Parent(iself, in_node_pix) == in_info_pix);

	type = THTTPAuthCache_AuthType(iself, in_node_pix);

	entry_pix = THTTPAuthCache_Parent(iself, in_info_pix);
	entry = THTTPAuthCache_LocateEntry(iself, entry_pix);
	target = THTTPAuthEntry_Target(entry);
	THTTPAuthCache_UnlocateEntry(iself, entry_pix);

	info = THTTPAuthCache_LockInfo(iself, in_info_pix);
	if (type == SLIM_HTTP_AUTH_TYPE_BASIC || type == SLIM_HTTP_AUTH_TYPE_DIGEST) {
		if (iself->fMakeCredProc[type] != slim_nil)
			cred = (*iself->fMakeCredProc[type])(target, info, in_method, in_url, in_entity_hash);
	}
	THTTPAuthCache_UnlockInfo(iself, in_info_pix);

	return cred;
}

slim_int
THTTPAuthCache_AuthType(THTTPAuthCache *iself, slim_pix in_pix)
{
	slim_int type;
	THTTPAuthNode *node;

	SLIM_ENTER(THTTPAuthCache_AuthType);

	node = THTTPAuthCache_LocateNode(iself, in_pix);
	type = THTTPAuthNode_Type(node);
	THTTPAuthCache_UnlocateNode(iself, in_pix);

	return type;
}

slim_bool
THTTPAuthCache_UpdateNextNonce(THTTPAuthCache *iself, slim_pix in_pix, slim_split_ss *in_challenge_ss)
{
	THTTPAuthInfo *info;
	slim_split_ss next_nonce;
	TString string;

	SLIM_ENTER(THTTPAuthCache_UpdateNextNonce);

	SLIM_ASSERT(in_pix);

	if(!slim_http_auth_read_challenge(in_challenge_ss, SLIM_TKNAM_HPSTR_nextnonce_, &next_nonce))
		return slim_true;	/* NextNonce not found. not found is success! */

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
	string = String_NewSS(next_nonce.s, next_nonce.len);
	SLIM_FROM_POP();
	if (!string)
		return slim_false;

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	if(info->fNextNonce)
		TString_Delete(info->fNextNonce);
	info->fNextNonce = string;
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	info->fNC = 1;

	SLIM_HTTP_AUTH_NTFY(iself);

	return slim_true;
}

slim_int
THTTPAuthCache_SetNextNonce(THTTPAuthCache *iself, slim_pix in_pix, TString in_next_nonce, slim_word in_nc)
{
	THTTPAuthInfo *info;
	TString next_nonce;

	next_nonce = String_NewTS(in_next_nonce);
	if (next_nonce == slim_nil)
		return SLIM_E_NOMEM;

	info = THTTPAuthCache_LocateInfo(iself, in_pix);
	if (info->fNextNonce != slim_nil)
		TString_Delete(info->fNextNonce);
	info->fNextNonce = next_nonce;
	info->fNC = in_nc;
	THTTPAuthCache_UnlocateInfo(iself, in_pix);

	return SLIM_E_OK;
}

slim_int
THTTPAuthCache_Serialize(THTTPAuthCache *iself, slim_byte *out_buf, slim_int in_len, slim_byte *in_key)
{
	slim_int total_len, hash_len, host_len, realm_len, user_len, pass_len, old_len;
	slim_char *rp, *wp;
	slim_pix entry_pix, info_pix;
	THTTPAuthEntry *entry;
	THTTPAuthInfo *info;
	TString str;
	slim_bool use_crypt;

	SLIM_ENTER(THTTPAuthCache_Serialize);

	use_crypt = (in_key && iself->fHashKeyProc && iself->fEncodeStringProc && iself->fDecodeStringProc);
	wp = out_buf;
	total_len = SLIM_HTTP_AUTH_SIGNATURE_LEN + 4;
	if (use_crypt)
		hash_len = (*iself->fHashKeyProc)(in_key, slim_nil);
	else
		hash_len = 0;
	total_len += hash_len;
	if (out_buf) {
		if (total_len > in_len)
			return 0;
		slim_memcpy(wp, SLIM_HTTP_AUTH_SIGNATURE_STR, SLIM_HTTP_AUTH_SIGNATURE_LEN);
		wp += SLIM_HTTP_AUTH_SIGNATURE_LEN;
		SLIM_POKE_32_LE_UA(wp, hash_len);
		wp += 4;
		if (hash_len > 0) {
			(*iself->fHashKeyProc)(in_key, wp);
			wp += hash_len;
		}
	}

	if (iself->fEntryHead == slim_pix_nil || iself->fCurEntries <= 0)
		entry_pix = slim_pix_nil;
	else
		entry_pix = THTTPAuthCache_LastChild(iself, iself->fEntryHead);
	while (entry_pix != slim_pix_nil) {
		entry = THTTPAuthCache_LockEntry(iself, entry_pix);
		host_len = TFixedString_Length(entry->fHost);
		old_len = total_len;
		total_len += host_len + 12;
		if (out_buf) {
			if (total_len > in_len) {
				total_len = old_len;
				THTTPAuthCache_UnlockEntry(iself, entry_pix);
				break;
			}
			SLIM_POKE_32_LE_UA(wp, host_len);
			wp += 4;
			rp = TFixedString_Locate(entry->fHost);
			slim_memcpy(wp, rp, host_len);
			TFixedString_Unlocate(entry->fHost);
			wp += host_len;
			SLIM_POKE_32_LE_UA(wp, entry->fPort);
			wp += 4;
			SLIM_POKE_32_LE_UA(wp, entry->fTarget);
			wp += 4;
		}

		info_pix = THTTPAuthCache_LastChild(iself, entry_pix);
		while (info_pix != slim_pix_nil) {
			info = THTTPAuthCache_LockInfo(iself, info_pix);

			realm_len = TString_Length(THTTPAuthInfo_Realm(info));
			str = THTTPAuthInfo_User(info);
			rp = TString_Lock(str);
			if (!THTTPAuthInfo_KeepUser(info)) {
				user_len = 0;
			} else if (use_crypt) {
				user_len = (*iself->fEncodeStringProc)(rp, in_key, slim_nil);
			} else {
				user_len = slim_format_base64(slim_nil, rp, slim_strlen(rp), slim_nil, 0, slim_nil);
			}
			TString_Unlock(str);
			str = THTTPAuthInfo_Pass(info);
			rp = TString_Lock(str);
			if (!THTTPAuthInfo_KeepPass(info)) {
				pass_len = 0;
			} else if (use_crypt) {
				pass_len = (*iself->fEncodeStringProc)(rp, in_key, slim_nil);
			} else {
				pass_len = slim_format_base64(slim_nil, rp, slim_strlen(rp), slim_nil, 0, slim_nil);
			}
			TString_Unlock(str);
			
			if (user_len == 0 && pass_len == 0)
				goto next_info;
			old_len = total_len;
			total_len += realm_len + 8;
			if (THTTPAuthInfo_KeepUser(info))
				total_len += user_len + 4;
			if (THTTPAuthInfo_KeepPass(info))
				total_len += pass_len + 4;
			if (out_buf) {
				if (total_len > in_len) {
					total_len = old_len;
					THTTPAuthCache_UnlockInfo(iself, info_pix);
					break;
				}
				SLIM_POKE_32_LE_UA(wp, (THTTPAuthInfo_Flag(info) | SLIM_HTTP_AUTH_INFO_VALID));
				wp += 4;
				SLIM_POKE_32_LE_UA(wp, realm_len);
				wp += 4;
				if (THTTPAuthInfo_KeepUser(info)) {
					SLIM_POKE_32_LE_UA(wp, user_len);
					wp += 4;
				}
				if (THTTPAuthInfo_KeepPass(info)) {
					SLIM_POKE_32_LE_UA(wp, pass_len);
					wp += 4;
				}
				rp = TString_Locate(info->fRealm);
				slim_memcpy(wp, rp, realm_len);
				TString_Unlocate(info->fRealm);
				wp += realm_len;
				if (user_len > 0) {
					rp = TString_Lock(info->fUser);
					if (use_crypt)
						(*iself->fEncodeStringProc)(rp, in_key, wp);
					else
						slim_format_base64(wp, rp, slim_strlen(rp), slim_nil, 0, SLIM_T(""));
					TString_Unlock(info->fUser);
					wp += user_len;
				}
				if (pass_len > 0) {
					rp = TString_Lock(info->fPass);
					if (use_crypt)
						(*iself->fEncodeStringProc)(rp, in_key, wp);
					else
						slim_format_base64(wp, rp, slim_strlen(rp), slim_nil, 0, SLIM_T(""));
					TString_Unlock(info->fPass);
					wp += pass_len;
				}
			}

			/* node : reserved for future extension */
			total_len += 4;
			if (out_buf) {
				if (total_len > in_len) {
					total_len -= 4;
					THTTPAuthCache_UnlockInfo(iself, info_pix);
					break;
				}
				SLIM_POKE_32_LE_UA(wp, 0);
				wp += 4;
			}
next_info:
			THTTPAuthCache_UnlockInfo(iself, info_pix);
			info_pix = THTTPAuthCache_Prev(iself, info_pix);
		}

		total_len += 4;
		if (out_buf) {
			if (total_len > in_len) {
				total_len -= 4;
				THTTPAuthCache_UnlockEntry(iself, entry_pix);
				break;
			}
			SLIM_POKE_32_LE_UA(wp, SLIM_FLAG_NONE);
			wp += 4;
		}

		THTTPAuthCache_UnlockEntry(iself, entry_pix);
		entry_pix = THTTPAuthCache_Prev(iself, entry_pix);
	}
	total_len += 4;
	if (out_buf) {
		if (total_len > in_len) {
			total_len -= 4;
		} else {
			SLIM_POKE_32_LE_UA(wp, 0);
			wp += 4;
		}
	}
	return total_len;
}

slim_int
THTTPAuthCache_Deserialize(THTTPAuthCache *iself, slim_byte *in_buf, slim_int in_len, slim_byte *in_key)
{
	TFixedString host;
	TString realm, user, pass;
	slim_pix entry_pix, info_pix;
	slim_int hash_len, host_len, port, target, flag, realm_len, user_len, pass_len, len;
	slim_char *p, *buf;
	slim_bool use_crypt;

	SLIM_ENTER(THTTPAuthCache_Deserialize);

	use_crypt = (in_key && iself->fHashKeyProc && iself->fEncodeStringProc && iself->fDecodeStringProc);
	p = in_buf;
	in_len -= SLIM_HTTP_AUTH_SIGNATURE_LEN + 4;
	if (!in_buf || iself->fEntryHead == slim_pix_nil || in_len < 0)
		return SLIM_E_GENERIC;
	if (slim_memcmp(p, SLIM_HTTP_AUTH_SIGNATURE_STR, SLIM_HTTP_AUTH_SIGNATURE_LEN) != 0)
		return SLIM_E_GENERIC;
	p += SLIM_HTTP_AUTH_SIGNATURE_LEN;

	THTTPAuthCache_MakeEmpty(iself);
	
	hash_len = SLIM_PEEK_32_LE_UA(p);
	p += 4;
	in_len -= hash_len;
	if (hash_len < 0 || in_len < 0)
		return SLIM_E_GENERIC;
	if (hash_len == 0) {
		use_crypt = slim_false;
	} else if (use_crypt) {
		return SLIM_E_INVAL;
	} else {
		if ((*iself->fHashKeyProc)(in_key, slim_nil) != hash_len)
			return SLIM_E_INVAL;
		p += hash_len;
		buf = slim_memory_alloc(hash_len);
		if (!buf)
			return SLIM_E_NOMEM;
		(*iself->fHashKeyProc)(in_key, buf);
		if (slim_memcmp(p, buf, hash_len) != 0) {
			slim_memory_free(buf);
			return SLIM_E_INVAL;
		}
		slim_memory_free(buf);
	}

	while (in_len >= 4) {
		in_len -= 4;
		host_len = SLIM_PEEK_32_LE_UA(p);
		p += 4;
		if (host_len == 0) {
			SLIM_HTTP_AUTH_NTFY(iself);
			return SLIM_E_OK;
		}
		in_len -= host_len + 8;
		if (host_len < 0 || in_len < 0)
			return SLIM_E_GENERIC;
		host = FixedString_NewSS(p, host_len);
		if (!host)
			return SLIM_E_NOMEM;
		p += host_len;
		port = SLIM_PEEK_32_LE_UA(p);
		p += 4;
		target = SLIM_PEEK_32_LE_UA(p);
		p += 4;
		if (port < 0 || port > 0x0000ffff) {
			TFixedString_Delete(host);
			return SLIM_E_GENERIC;
		}
		entry_pix = THTTPAuthCache_AppendEntry(iself, host, port, target);
		TFixedString_Delete(host);
		if (entry_pix == slim_pix_nil)
			return SLIM_E_NOMEM;

		while (in_len >= 4) {
			in_len -= 4;
			flag = SLIM_PEEK_32_LE_UA(p);
			p += 4;
			if (!(flag & SLIM_HTTP_AUTH_INFO_VALID))
				break;
			in_len -= 4;
			if (in_len < 0)
				return SLIM_E_GENERIC;
			realm_len = SLIM_PEEK_32_LE_UA(p);
			p += 4;
			if (flag & SLIM_HTTP_AUTH_INFO_KEEP_USER) {
				in_len -= 4;
				if (in_len < 0)
					return SLIM_E_GENERIC;
				user_len = SLIM_PEEK_32_LE_UA(p);
				p += 4;
			} else {
				user_len = 0;
			}
			if (flag & SLIM_HTTP_AUTH_INFO_KEEP_PASS) {
				in_len -= 4;
				if (in_len < 0)
					return SLIM_E_GENERIC;
				pass_len = SLIM_PEEK_32_LE_UA(p);
				p += 4;
			} else {
				pass_len = 0;
			}
			in_len -= realm_len + user_len + pass_len;
			if (in_len < 0 || realm_len < 0 || user_len < 0 || pass_len < 0)
				return SLIM_E_GENERIC;

			realm = String_NewSS(p, realm_len);
			if (!realm)
				return SLIM_E_NOMEM;
			p += realm_len;

			if (user_len == 0) {
				user = String_NewCS(SLIM_T(""));
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
			} else if (use_crypt) {
				user = (*iself->fDecodeStringProc)(p, user_len, in_key);
			} else {
#else
			} else if (!use_crypt) {
#endif
				len = slim_base64_decode(p, user_len, slim_nil, 0, SLIM_T(""), slim_nil); 
				buf = slim_memory_alloc(len);
				if (buf) {
					slim_base64_decode(p, user_len, buf, 0, SLIM_T(""), slim_nil); 
					user = String_NewSS(buf, len);
					slim_memory_free(buf);
				} else {
					user = slim_nil;
				}
			}
			if (!user) {
				TString_Delete(realm);
				return SLIM_E_NOMEM;
			}
			p += user_len;

			if (pass_len == 0) {
				pass = String_NewCS(SLIM_T(""));
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
			} else if (use_crypt) {
				pass = (*iself->fDecodeStringProc)(p, pass_len, in_key);
			} else {
#else
			} else if (!use_crypt) {
#endif
				len = slim_base64_decode(p, pass_len, slim_nil, 0, SLIM_T(""), slim_nil); 
				buf = slim_memory_alloc(len);
				if (buf) {
					slim_base64_decode(p, pass_len, buf, 0, SLIM_T(""), slim_nil); 
					pass = String_NewSS(buf, len);
					slim_memory_free(buf);
				} else {
					pass = slim_nil;
				}
			}
			if (!pass) {
				TString_Delete(realm);
				TString_Delete(user);
				return SLIM_E_NOMEM;
			}
			p += pass_len;

			info_pix = THTTPAuthCache_AppendInfo(iself, entry_pix, user, pass, realm, slim_nil);
			TString_Delete(realm);
			TString_Delete(user);
			TString_Delete(pass);
			if (info_pix == slim_pix_nil)
				return SLIM_E_NOMEM;
			THTTPAuthCache_SetKeepUserPass(iself, info_pix,
				flag & SLIM_HTTP_AUTH_INFO_KEEP_USER,
				flag & SLIM_HTTP_AUTH_INFO_KEEP_PASS);
			THTTPAuthCache_SetAuthorized(iself, info_pix, flag & SLIM_HTTP_AUTH_INFO_AUTHORIZED);

			if (in_len >= 4) {
				in_len -= 4;
				if (SLIM_PEEK_32_LE_UA(p) != 0)
					return SLIM_E_GENERIC;
				p += 4;
			}
		}
	}
	SLIM_HTTP_AUTH_NTFY(iself);
	return SLIM_E_OK;
}

/* API */

SLIM_API slim_int
slim_http_auth_read_header(slim_split_ss *in_header, slim_split_ss *out_challenge)
{
	slim_int type;
	slim_split_ss ss[2];

	if (in_header->s == slim_nil || in_header->len <= 0)
		return SLIM_HTTP_AUTH_TYPE_NONE;

	ss[0] = *in_header;
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);

	if (slim_splboth_istr(ss, SLIM_TKNAM_HPSTR_Basic) && (ss[1].len == 0)) {
		type = SLIM_HTTP_AUTH_TYPE_BASIC;
	} else {
		ss[0] = ss[1];
		if (slim_splboth_istr(ss, SLIM_TKNAM_HPSTR_Digest) && (ss[1].len == 0)) {
			type = SLIM_HTTP_AUTH_TYPE_DIGEST;
		} else {
			type = SLIM_HTTP_AUTH_TYPE_NONE;
		}
	}

	if (type == SLIM_HTTP_AUTH_TYPE_NONE)
		return SLIM_HTTP_AUTH_TYPE_NONE;

	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	*out_challenge = ss[0];

	return type;
}

/*
	get token sub string out of the challenge string
  
		in_challenge : challenge string except for "basic" or "digest" (in the WWW-Authenticate headaer field)
		in_token	: number of token_table ID
		out_ofs		: offset of sub string.
		out_len		: length of sub string.

	return value: slim_bool
		slim_true:	found sub string
		slim_false:	not found sub string

	comment:
	 	1.quoted or normal string is identified automatically.

	example:
		'realm=   "Test realm"  ,qop="auth,auth-int", stale=true'
		GetChallengeTokenSS( "realm=" ); -> out_offset=17, out_len=10
*/
SLIM_API slim_bool
slim_http_auth_read_challenge(slim_split_ss *in_challenge_ss, slim_char *in_token, slim_split_ss *out_ss)
{
	slim_int  len;
	slim_split_ss ss[2];
	slim_char c;

	SLIM_ENTER(slim_http_auth_read_challenge);
	SLIM_ASSERT(out_ss);

	SLIM_SPLIT_SS_SET(*out_ss, slim_nil, 0);
	len = slim_strlen(in_token);

	/* auth type not found */
	ss[0] = *in_challenge_ss;
	for (;;) {
		/* skip space DIGEST 1*SP Challenges */
		slim_ss_skipwhite(&ss[0].s, &ss[0].len);
		/* check token */
		if(slim_ss_iprefix_ss(ss[0].s, ss[0].len, in_token, len))
			break;
		slim_http_auth_skip_next_item(&ss[0].s, &ss[0].len);
		if (ss[0].len == 0)
			return slim_false;
	}
	ss[0].s+=len; ss[0].len-=len;
	/* skip space */
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	/* Check starting quoted-string */
	if(*ss[0].s == SLIM_C('"')){
		/* quoted-string */
		SLIM_SS_INC(ss[0].s, ss[0].len);
		ss[1] = ss[0];
		while (ss[1].len > 0) {
			c = *ss[1].s;
			if (c == SLIM_C('"'))
				break;
			SLIM_SS_INC(ss[1].s, ss[1].len);
			if (c == SLIM_C('\\')) {
				/* skip escaped char */
				if (ss[1].len > 0)
					SLIM_SS_INC(ss[1].s, ss[1].len);
			}
		}
		ss[0].len -= ss[1].len;
		*out_ss = ss[0];
	}else{
		/* normal-string(text) , separated */
		slim_splbefore_char(ss, SLIM_C(','));	/* , */
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		*out_ss = ss[1];
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_HTTP_AUTH_DEBUG
void
THTTPAuthCache_SetDebugProc(THTTPAuthCache *iself,
							void (*in_printf_proc)(char *in_format, ...), void (*in_notify_proc)(THTTPAuthCache *in_auth))
{
	SLIM_ENTER(THTTPAuthCache_SetDebugProc);

	iself->fDebugPrintfProc = in_printf_proc;
	iself->fDebugNotifyProc = in_notify_proc;
}
#endif /* SLIM_CONFIG_HTTP_AUTH_DEBUG */

#endif /* SLIM_CONFIG_USE_HTTP */
