/*
 * Copyright (c) NDS Limited 2005
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/*
** Component	   : HTTP
** Interface	   : http_sysinit.c
** Creation		   : April 2006
** Author  		   : Jerome DUBOST
** Description  : Conversion management
*/

#include <stdint.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/select.h>
#include <unistd.h>

#include <http_api_int.h>

#include <http_api.h>

static SYSTEM_STATUS arrayErrorCodeLibToHTTP[CURL_LAST];
static uint8_t arrayErrorCodeHTTPToLib[HTTP_API_E_LastValue & (unsigned char)0xFFF];
static uint16_t arrayOptionIdHTTPToLib[HTTP_API_OPT_LASTVALUE];
static uint32_t arrayInfoIdHTTPToLib[HTTP_API_INFO_LASTVALUE];


/* Translate the cUrl error code to HTTP component error code */
SYSTEM_STATUS ConvErrorCodeLib2HTTP(uint8_t curlcode)
{
    /* There is no need to compare the unsigned variable curlcode with the constant CURLE_OK whose value is 0 */
    if (/*(curlcode >= (uint8_t)CURLE_OK) &&*/ (curlcode < (uint8_t)CURL_LAST))
    {
        return (arrayErrorCodeLibToHTTP[curlcode]);
    }
    else
    {
        return (HTTP_API_E_INTERNAL_ERROR);
    }
}

uint8_t ConvErrorCodeHTTP2Lib(uint32_t httpcode)
{
    if ( (httpcode >= HTTP_API_E_OK) && (httpcode < HTTP_API_E_LastValue) &&
         ((httpcode & (unsigned char)0xFFF) < (HTTP_API_E_LastValue & (unsigned char)0xFFF)))
    {
        return (arrayErrorCodeHTTPToLib[httpcode & (unsigned char)0xFFF]);
    }
    else
    {
        return ((uint8_t)CURL_LAST);
    }
}

/* Translate the HTTP component option id to cUrl option id */
uint16_t ConvOptionId(uint8_t http_option_id)
{
    if ((http_option_id > (uint8_t)HTTP_API_OPT_NONE) && (http_option_id < (uint8_t)HTTP_API_OPT_LASTVALUE))
    {
        return (arrayOptionIdHTTPToLib[http_option_id]);
    }
    else
    {
        return ((uint16_t)0);
    }
}

/* Translate the HTTP component info id to cUrl info id */
uint32_t ConvInfoId(uint8_t http_info_id)
{
    if ((http_info_id > (uint8_t)HTTP_API_INFO_NONE) && (http_info_id < (uint8_t)HTTP_API_INFO_LASTVALUE))
    {
        return (arrayInfoIdHTTPToLib[http_info_id]);
    }
    else
    {
        return ((uint32_t)CURLINFO_NONE);
    }
}


void InitConversionArrays()
{
    uint16_t error_code_index = CURLE_OK;

    /* Initialize arrayErrorCodeLibToHTTP to default value */
    for (; error_code_index < CURL_LAST; error_code_index ++)
    {
        arrayErrorCodeLibToHTTP[error_code_index] = HTTP_API_E_INTERNAL_ERROR;
    }

    /* Error Codes (from CURL lib to HTTP component) */
    arrayErrorCodeLibToHTTP[CURLE_OK] = HTTP_API_E_OK;
    arrayErrorCodeLibToHTTP[CURLE_UNSUPPORTED_PROTOCOL] = HTTP_API_E_UNSUPPORTED_PROTOCOL;
    arrayErrorCodeLibToHTTP[CURLE_FAILED_INIT] = HTTP_API_E_FAILED_INIT;
    arrayErrorCodeLibToHTTP[CURLE_URL_MALFORMAT] = HTTP_API_E_URL_MALFORMAT;
    arrayErrorCodeLibToHTTP[CURLE_URL_MALFORMAT_USER] = HTTP_API_E_INTERNAL_ERROR;      /* NOT USED */
    arrayErrorCodeLibToHTTP[CURLE_COULDNT_RESOLVE_PROXY] = HTTP_API_E_COULDNT_RESOLVE_PROXY;
    arrayErrorCodeLibToHTTP[CURLE_COULDNT_RESOLVE_HOST] = HTTP_API_E_COULDNT_RESOLVE_HOST;
    arrayErrorCodeLibToHTTP[CURLE_COULDNT_CONNECT] = HTTP_API_E_COULDNT_CONNECT;
    arrayErrorCodeLibToHTTP[CURLE_FTP_WEIRD_SERVER_REPLY] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_ACCESS_DENIED] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_USER_PASSWORD_INCORRECT] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_WEIRD_PASS_REPLY] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_WEIRD_USER_REPLY] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_WEIRD_PASV_REPLY] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_WEIRD_227_FORMAT] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_CANT_GET_HOST] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_CANT_RECONNECT] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_COULDNT_SET_BINARY] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_PARTIAL_FILE] = HTTP_API_E_PARTIAL_FILE;
    arrayErrorCodeLibToHTTP[CURLE_FTP_COULDNT_RETR_FILE] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_WRITE_ERROR] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_QUOTE_ERROR] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_HTTP_RETURNED_ERROR] = HTTP_API_E_HTTP_RETURNED_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_WRITE_ERROR] = HTTP_API_E_WRITE_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_MALFORMAT_USER] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_COULDNT_STOR_FILE] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_READ_ERROR] = HTTP_API_E_READ_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_OUT_OF_MEMORY] = HTTP_API_E_OUT_OF_MEMORY;
    arrayErrorCodeLibToHTTP[CURLE_OPERATION_TIMEOUTED] = HTTP_API_E_OPERATION_TIMEOUTED;
    arrayErrorCodeLibToHTTP[CURLE_FTP_COULDNT_SET_ASCII] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_PORT_FAILED] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_COULDNT_USE_REST] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FTP_COULDNT_GET_SIZE] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_HTTP_RANGE_ERROR] = HTTP_API_E_HTTP_RANGE_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_HTTP_POST_ERROR] = HTTP_API_E_HTTP_POST_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_SSL_CONNECT_ERROR] = HTTP_API_E_SSL_CONNECT_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_BAD_DOWNLOAD_RESUME] = HTTP_API_E_BAD_DOWNLOAD_RESUME;
    arrayErrorCodeLibToHTTP[CURLE_FILE_COULDNT_READ_FILE] = HTTP_API_E_FILE_COULDNT_READ_FILE;
    arrayErrorCodeLibToHTTP[CURLE_LDAP_CANNOT_BIND] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_LDAP_SEARCH_FAILED] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_LIBRARY_NOT_FOUND] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FUNCTION_NOT_FOUND] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_ABORTED_BY_CALLBACK] = HTTP_API_E_ABORTED_BY_CALLBACK;
    arrayErrorCodeLibToHTTP[CURLE_BAD_FUNCTION_ARGUMENT] = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    arrayErrorCodeLibToHTTP[CURLE_BAD_CALLING_ORDER] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_INTERFACE_FAILED] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_BAD_PASSWORD_ENTERED] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TOO_MANY_REDIRECTS] = HTTP_API_E_TOO_MANY_REDIRECTS;
    arrayErrorCodeLibToHTTP[CURLE_UNKNOWN_TELNET_OPTION] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TELNET_OPTION_SYNTAX] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_OBSOLETE] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_SSL_PEER_CERTIFICATE] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_GOT_NOTHING] = HTTP_API_E_GOT_NOTHING;
    arrayErrorCodeLibToHTTP[CURLE_SSL_ENGINE_NOTFOUND] = HTTP_API_E_SSL_ENGINE_NOTFOUND;
    arrayErrorCodeLibToHTTP[CURLE_SSL_ENGINE_SETFAILED] = HTTP_API_E_SSL_ENGINE_SETFAILED;
    arrayErrorCodeLibToHTTP[CURLE_SEND_ERROR] = HTTP_API_E_SEND_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_RECV_ERROR] = HTTP_API_E_RECV_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_SHARE_IN_USE] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_SSL_CERTPROBLEM] = HTTP_API_E_SSL_CERTPROBLEM;
    arrayErrorCodeLibToHTTP[CURLE_SSL_CIPHER] = HTTP_API_E_SSL_CIPHER;
    arrayErrorCodeLibToHTTP[CURLE_SSL_CACERT] = HTTP_API_E_SSL_CACERT;
    arrayErrorCodeLibToHTTP[CURLE_BAD_CONTENT_ENCODING] = HTTP_API_E_BAD_CONTENT_ENCODING;
    arrayErrorCodeLibToHTTP[CURLE_LDAP_INVALID_URL] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_FILESIZE_EXCEEDED] = HTTP_API_E_FILESIZE_EXCEEDED;
    arrayErrorCodeLibToHTTP[CURLE_FTP_SSL_FAILED] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_SEND_FAIL_REWIND] = HTTP_API_E_SEND_FAIL_REWIND;
    arrayErrorCodeLibToHTTP[CURLE_SSL_ENGINE_INITFAILED] = HTTP_API_E_SSL_ENGINE_INITFAILED;
    arrayErrorCodeLibToHTTP[CURLE_LOGIN_DENIED] = HTTP_API_E_LOGIN_DENIED;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_NOTFOUND] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_PERM] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_DISKFULL] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_ILLEGAL] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_UNKNOWNID] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_EXISTS] = HTTP_API_E_INTERNAL_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_TFTP_NOSUCHUSER] = HTTP_API_E_INTERNAL_ERROR;

    arrayErrorCodeLibToHTTP[CURLE_USE_SSL_FAILED] = HTTP_API_E_USE_SSL_FAILED;
    arrayErrorCodeLibToHTTP[CURLE_SSL_ISSUER_ERROR] = HTTP_API_E_SSL_ISSUER_ERROR;
    arrayErrorCodeLibToHTTP[CURLE_SSL_CRL_BADFILE] = HTTP_API_E_SSL_CRL_BADFILE;
    arrayErrorCodeLibToHTTP[CURLE_SSL_CACERT_BADFILE] = HTTP_API_E_SSL_CACERT_BADFILE;
    arrayErrorCodeLibToHTTP[CURLE_SSL_SHUTDOWN_FAILED] = HTTP_API_E_SSL_SHUTDOWN_FAILED;

    /* Error Codes - HTTP to Lib */
    arrayErrorCodeHTTPToLib[HTTP_API_E_OK & (unsigned char)0xFFF] = (uint8_t)CURLE_OK;
    arrayErrorCodeHTTPToLib[HTTP_API_E_INTERNAL_ERROR & (unsigned char)0xFFF] = (uint8_t)CURL_LAST;
    arrayErrorCodeHTTPToLib[HTTP_API_E_UNSUPPORTED_PROTOCOL & (unsigned char)0xFFF] = (uint8_t)CURLE_UNSUPPORTED_PROTOCOL;
    arrayErrorCodeHTTPToLib[HTTP_API_E_FAILED_INIT & (unsigned char)0xFFF] = (uint8_t)CURLE_FAILED_INIT;
    arrayErrorCodeHTTPToLib[HTTP_API_E_URL_MALFORMAT & (unsigned char)0xFFF] = (uint8_t)CURLE_URL_MALFORMAT;
    arrayErrorCodeHTTPToLib[HTTP_API_E_COULDNT_RESOLVE_PROXY & (unsigned char)0xFFF] = (uint8_t)CURLE_COULDNT_RESOLVE_PROXY;
    arrayErrorCodeHTTPToLib[HTTP_API_E_COULDNT_RESOLVE_HOST & (unsigned char)0xFFF] = (uint8_t)CURLE_COULDNT_RESOLVE_HOST;
    arrayErrorCodeHTTPToLib[HTTP_API_E_COULDNT_CONNECT & (unsigned char)0xFFF] = (uint8_t)CURLE_COULDNT_CONNECT;
    arrayErrorCodeHTTPToLib[HTTP_API_E_PARTIAL_FILE & (unsigned char)0xFFF] = (uint8_t)CURLE_PARTIAL_FILE;
    arrayErrorCodeHTTPToLib[HTTP_API_E_HTTP_RETURNED_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_HTTP_RETURNED_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_WRITE_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_WRITE_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_READ_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_READ_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_OUT_OF_MEMORY & (unsigned char)0xFFF] = (uint8_t)CURLE_OUT_OF_MEMORY;
    arrayErrorCodeHTTPToLib[HTTP_API_E_OPERATION_TIMEOUTED & (unsigned char)0xFFF] = (uint8_t)CURLE_OPERATION_TIMEOUTED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_HTTP_RANGE_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_HTTP_RANGE_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_HTTP_POST_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_HTTP_POST_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_BAD_DOWNLOAD_RESUME & (unsigned char)0xFFF] = (uint8_t)CURLE_BAD_DOWNLOAD_RESUME;
    arrayErrorCodeHTTPToLib[HTTP_API_E_FILE_COULDNT_READ_FILE & (unsigned char)0xFFF] = (uint8_t)CURLE_FILE_COULDNT_READ_FILE;
    arrayErrorCodeHTTPToLib[HTTP_API_E_ABORTED_BY_CALLBACK & (unsigned char)0xFFF] = (uint8_t)CURLE_ABORTED_BY_CALLBACK;
    arrayErrorCodeHTTPToLib[HTTP_API_E_BAD_FUNCTION_ARGUMENT & (unsigned char)0xFFF] = (uint8_t)CURLE_BAD_FUNCTION_ARGUMENT;
    arrayErrorCodeHTTPToLib[HTTP_API_E_TOO_MANY_REDIRECTS & (unsigned char)0xFFF] = (uint8_t)CURLE_TOO_MANY_REDIRECTS;
    arrayErrorCodeHTTPToLib[HTTP_API_E_GOT_NOTHING & (unsigned char)0xFFF] = (uint8_t)CURLE_GOT_NOTHING;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SEND_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_SEND_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_RECV_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_RECV_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_BAD_CONTENT_ENCODING & (unsigned char)0xFFF] = (uint8_t)CURLE_BAD_CONTENT_ENCODING;
    arrayErrorCodeHTTPToLib[HTTP_API_E_FILESIZE_EXCEEDED & (unsigned char)0xFFF] = (uint8_t)CURLE_FILESIZE_EXCEEDED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SEND_FAIL_REWIND & (unsigned char)0xFFF] = (uint8_t)CURLE_SEND_FAIL_REWIND;
    arrayErrorCodeHTTPToLib[HTTP_API_E_LOGIN_DENIED & (unsigned char)0xFFF] = (uint8_t)CURLE_LOGIN_DENIED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_CONNECT_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_CONNECT_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_ENGINE_NOTFOUND & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_ENGINE_NOTFOUND;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_ENGINE_SETFAILED & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_ENGINE_SETFAILED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_ENGINE_INITFAILED & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_ENGINE_INITFAILED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_SHUTDOWN_FAILED & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_SHUTDOWN_FAILED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_USE_SSL_FAILED & (unsigned char)0xFFF] = (uint8_t)CURLE_USE_SSL_FAILED;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_CIPHER & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_CIPHER;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_CACERT & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_CACERT;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_CERTPROBLEM & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_CERTPROBLEM;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_CACERT_BADFILE & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_CACERT_BADFILE;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_ISSUER_ERROR & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_ISSUER_ERROR;
    arrayErrorCodeHTTPToLib[HTTP_API_E_SSL_CRL_BADFILE & (unsigned char)0xFFF] = (uint8_t)CURLE_SSL_CRL_BADFILE;

    /* Option Id */
    arrayOptionIdHTTPToLib[HTTP_API_OPT_NONE] = (uint16_t)0;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_AUTOREFERER] = (uint16_t)CURLOPT_AUTOREFERER;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_BUFFERSIZE] = (uint16_t)CURLOPT_BUFFERSIZE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_CONNECTTIMEOUT] = (uint16_t)CURLOPT_CONNECTTIMEOUT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_CONNECTTIMEOUT_MS] = (uint16_t)CURLOPT_CONNECTTIMEOUT_MS;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_COOKIE] = (uint16_t)CURLOPT_COOKIE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_COOKIEFILE] = (uint16_t)CURLOPT_COOKIEFILE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_COOKIEJAR] = (uint16_t)CURLOPT_COOKIEJAR;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_COOKIESESSION] = (uint16_t)CURLOPT_COOKIESESSION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_COOKIELIST] = (uint16_t)CURLOPT_COOKIELIST;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_ENCODING] = (uint16_t)CURLOPT_ENCODING;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_ERRORBUFFER] = (uint16_t)CURLOPT_ERRORBUFFER;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_FAILONERROR] = (uint16_t)CURLOPT_FAILONERROR;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_FILETIME] = (uint16_t)CURLOPT_FILETIME;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_FOLLOWLOCATION] = (uint16_t)CURLOPT_FOLLOWLOCATION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_HEADERFUNCTION] = (uint16_t)CURLOPT_HEADERFUNCTION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_HTTPAUTH] = (uint16_t)CURLOPT_HTTPAUTH;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_HTTPGET] = (uint16_t)CURLOPT_HTTPGET;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_HTTPHEADER] = (uint16_t)CURLOPT_HTTPHEADER;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_HTTP_VERSION] = (uint16_t)CURLOPT_HTTP_VERSION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_IGNORE_CONTENT_LENGTH] = (uint16_t)CURLOPT_IGNORE_CONTENT_LENGTH;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_INFILESIZE] = (uint16_t)CURLOPT_INFILESIZE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_INFILESIZE_LARGE] = (uint16_t)CURLOPT_INFILESIZE_LARGE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_INTERFACE] = (uint16_t)CURLOPT_INTERFACE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_IOCTLDATA] = (uint16_t)CURLOPT_IOCTLDATA;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_IOCTLFUNCTION] = (uint16_t)CURLOPT_IOCTLFUNCTION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_LOW_SPEED_LIMIT] = (uint16_t)CURLOPT_LOW_SPEED_LIMIT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_LOW_SPEED_TIME] = (uint16_t)CURLOPT_LOW_SPEED_TIME;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_MAXFILESIZE] = (uint16_t)CURLOPT_MAXFILESIZE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_MAXFILESIZE_LARGE] = (uint16_t)CURLOPT_MAXFILESIZE_LARGE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_MAXREDIRS] = (uint16_t)CURLOPT_MAXREDIRS;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_NOBODY] = (uint16_t)CURLOPT_NOBODY;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PORT] = (uint16_t)CURLOPT_PORT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_POST] = (uint16_t)CURLOPT_POST;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_POSTFIELDS] = (uint16_t)CURLOPT_POSTFIELDS;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_POSTFIELDSIZE] = (uint16_t)CURLOPT_POSTFIELDSIZE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_POSTFIELDSIZE_LARGE] = (uint16_t)CURLOPT_POSTFIELDSIZE_LARGE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PRIVATE] = (uint16_t)CURLOPT_PRIVATE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROGRESSDATA] = (uint16_t)CURLOPT_PROGRESSDATA;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROGRESSFUNCTION] = (uint16_t)CURLOPT_PROGRESSFUNCTION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROXY] = (uint16_t)CURLOPT_PROXY;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROXYAUTH] = (uint16_t)CURLOPT_PROXYAUTH;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROXYPORT] = (uint16_t)CURLOPT_PROXYPORT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROXYTYPE] = (uint16_t)CURLOPT_PROXYTYPE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_PROXYUSERPWD] = (uint16_t)CURLOPT_PROXYUSERPWD;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_RANGE] = (uint16_t)CURLOPT_RANGE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_READDATA] = (uint16_t)CURLOPT_READDATA;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_READFUNCTION] = (uint16_t)CURLOPT_READFUNCTION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_REFERER] = (uint16_t)CURLOPT_REFERER;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_RESUME_FROM] = (uint16_t)CURLOPT_RESUME_FROM;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_RESUME_FROM_LARGE] = (uint16_t)CURLOPT_RESUME_FROM_LARGE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_TIMECONDITION] = (uint16_t)CURLOPT_TIMECONDITION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_TIMEOUT] = (uint16_t)CURLOPT_TIMEOUT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_TIMEOUT_MS] = (uint16_t)CURLOPT_TIMEOUT_MS;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_TIMEVALUE] = (uint16_t)CURLOPT_TIMEVALUE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_UNRESTRICTED_AUTH] = (uint16_t)CURLOPT_UNRESTRICTED_AUTH;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_UPLOAD] = (uint16_t)CURLOPT_UPLOAD;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_URL] = (uint16_t)CURLOPT_URL;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_USERAGENT] = (uint16_t)CURLOPT_USERAGENT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_USERPWD] = (uint16_t)CURLOPT_USERPWD;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_WRITEDATA] = (uint16_t)CURLOPT_WRITEDATA;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_WRITEFUNCTION] = (uint16_t)CURLOPT_WRITEFUNCTION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_WRITEHEADER] = (uint16_t)CURLOPT_WRITEHEADER;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_CAINFO] = (uint16_t)CURLOPT_CAINFO;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_CAPATH] = (uint16_t)CURLOPT_CAPATH;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_SSLVERSION] = (uint16_t)CURLOPT_SSLVERSION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_SSL_VERIFYHOST] = (uint16_t)CURLOPT_SSL_VERIFYHOST;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_SSL_CIPHER_LIST] = (uint16_t)CURLOPT_SSL_CIPHER_LIST;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_SSL_VERIFYPEER] = (uint16_t)CURLOPT_SSL_VERIFYPEER;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_DEBUGFUNCTION] = (uint16_t)CURLOPT_DEBUGFUNCTION;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_VERBOSE] = (uint16_t)CURLOPT_VERBOSE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_NOPROGRESS] = (uint16_t)CURLOPT_NOPROGRESS;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_FRESH_CONNECT] = (uint16_t)CURLOPT_FRESH_CONNECT;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_FORBID_REUSE] = (uint16_t)CURLOPT_FORBID_REUSE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_IPRESOLVE] = (uint16_t)CURLOPT_IPRESOLVE;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_DELETE] = (uint16_t)CURLOPT_CUSTOMREQUEST;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_HTTPPOST] = (uint16_t)CURLOPT_HTTPPOST;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_CONNECTONLY] = (uint16_t)CURLOPT_CONNECT_ONLY;
    arrayOptionIdHTTPToLib[HTTP_API_OPT_MAX_RECV_SPEED_LARGE] = (uint16_t)CURLOPT_MAX_RECV_SPEED_LARGE;

    /* Info Id (from HTTP component to CURL lib) */
    arrayInfoIdHTTPToLib[HTTP_API_INFO_NONE] = (uint32_t)CURLINFO_NONE;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_EFFECTIVE_URL] = (uint32_t)CURLINFO_EFFECTIVE_URL;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_HEADER_SIZE] = (uint32_t)CURLINFO_HEADER_SIZE;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_FILETIME] = (uint32_t)CURLINFO_FILETIME;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD] = (uint32_t)CURLINFO_CONTENT_LENGTH_DOWNLOAD;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_CONTENT_LENGTH_UPLOAD] = (uint32_t)CURLINFO_CONTENT_LENGTH_UPLOAD;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_CONTENT_TYPE] = (uint32_t)CURLINFO_CONTENT_TYPE;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_REDIRECT_COUNT] = (uint32_t)CURLINFO_REDIRECT_COUNT;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_PRIVATE] = (uint32_t)CURLINFO_PRIVATE;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_HTTPAUTH_AVAIL] = (uint32_t)CURLINFO_HTTPAUTH_AVAIL;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_PROXYAUTH_AVAIL] = (uint32_t)CURLINFO_PROXYAUTH_AVAIL;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_OS_ERRNO] = (uint32_t)CURLINFO_OS_ERRNO;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_COOKIELIST] = (uint32_t)CURLINFO_COOKIELIST;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_RESPONSE_CODE] = (uint32_t)CURLINFO_RESPONSE_CODE;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_AUTHENTICATION_RESPONSE] = (uint32_t)CURLINFO_AUTHENTICATION_RESPONSE;
    arrayInfoIdHTTPToLib[HTTP_API_INFO_CURLINFO_REDIRECT_URL] = (uint32_t)CURLINFO_REDIRECT_URL;
}
