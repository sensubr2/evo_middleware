// test.cpp : sample application for SLIM ssl library
//

#include "stdafx.h"
#include <stdio.h>
#include <conio.h>
#include <winsock2.h>

#include <slim/ssl/ssl.h>

// data types
typedef struct {
	TSSL fSSL;
	slim_int fResults;
	TCert *fCert;
	slim_byte *fDERCert;
} TestServerCertConfirmDialog;

typedef struct {
	TSSL fSSL;
	TClientCertList fList;
} TestClientCertSelectDialog;

typedef struct {
	slim_int fType;
	union {
		TestServerCertConfirmDialog ServerCertConfirm;
		TestClientCertSelectDialog ClientCertSelect;
	} u;
} TestDialog;

enum {
	TEST_DIALOG_NONE = 0,
	TEST_DIALOG_SERVER_CERT_CONFIRM,
	TEST_DIALOG_CLIENT_CERT_SELECT
};

// Heap (ex 128KB)
static void *gHeap = slim_nil;
#define SLIM_TEST_CONSHEAP_LEN	(128 * 1024)

// SSL Class
TSSLClass cSlim_SSLClass;

// Test Certificates
extern SLIM_ROM TCertListImportInfo cSlim_SSLRomCertImportInfos[];
extern SLIM_ROM slim_int cSlim_SSLRomCertNumOfImportInfos;

// Test CRL and Root Cert
extern SLIM_ROM TCertListImportInfo cSlim_RomCRLImportInfos[];
extern SLIM_ROM slim_int cSlim_RomCRLNumOfImportInfos;

// Default SSL Connection Mode Flag@V2 and V3 and TLS
#define TEST_SSL_DEFAULT_CONN_FLAG	SLIM_SSL_FLAG_CONN_V2V3TLS

// test dialog
TestDialog cSlim_Dialog;

// Debug info
slim_char gPrompt[] = "SSL Test> ";
#define TEST_ASSERT(test, msg)	((test)? 0: cprintf("%s\n", (char*)(msg)))

// prototypes
void Test_Initialize(void);
void Test_Finalize(void);

void Test_EnableServerCertConfirmDialog(void);
slim_bool Test_ShowServerCertConfirmDialog(void);
void Test_ReturnServerCertConfirmDialog(slim_bool in_yes);
void Test_TidyServerCertConfirmDialog(void);

void Test_EnableClientCertSelectDialog(void);
slim_int Test_ShowClientCertSelectDialog(void);
void Test_ReturnClientCertSelectDialog(slim_int in_index);
void Test_TidyClientCertSelectDialog(void);

slim_bool Test_GetHttpsHostName(slim_char *in_url, slim_char *out_host);
slim_bool Test_GetAddr(slim_char *in_host, slim_ip_addr *out_addr);
void Test_MakeGetReq(slim_char *in_url, slim_char *out_req);
void Test_GetContent(slim_ip_addr *in_addr, slim_char *in_host, slim_char *in_req);

/* main() */
int main(int argc, char* argv[])
{
	slim_char url[1024];
	slim_char host_name[512];
	slim_char get_req[2048];
	slim_ip_addr addr;
	slim_int i;
	TCertList list;

	Test_Initialize();

	// clear dialog
	slim_memset(&cSlim_Dialog, 0, sizeof(cSlim_Dialog));

	Test_EnableServerCertConfirmDialog();
	Test_EnableClientCertSelectDialog();

	// import test certificates
	if (SSL_OpenCertDB(&cSlim_SSLClass, &list) == SLIM_E_OK) {
		// root
		for (i = 0; i < cSlim_SSLRomCertNumOfImportInfos; ++i)
			TCertList_ImportCert(list, (TCertListImportInfo *)(&cSlim_SSLRomCertImportInfos[i]), slim_true);
		// CRL
		for (i = 0; i < cSlim_RomCRLNumOfImportInfos; ++i)
			TCertList_ImportCert(list, (TCertListImportInfo *)(&cSlim_RomCRLImportInfos[i]), slim_true);
		SSL_CloseCertDB(&cSlim_SSLClass);
	}

	for (;;) {
		cprintf("%s", gPrompt);
		if (!*(gets((char *)url)))
			break;

		if (Test_GetHttpsHostName(url, host_name) == slim_false)
			continue;

		if (Test_GetAddr(host_name, &addr) == slim_false)
			continue;

		Test_MakeGetReq(url, get_req);
		Test_GetContent(&addr, host_name, get_req);
	}
	Test_Finalize();

	cprintf("Hit any key to quit");
	_getch();
	return 0;
}

void Test_Initialize(void)
{
	slim_time time;

	slimSystemInitializePeer();
	slimNetInitializePeer();

	gHeap = malloc(SLIM_TEST_CONSHEAP_LEN);
	slim_memory_initialize(gHeap, SLIM_TEST_CONSHEAP_LEN);
	TEST_ASSERT(gHeap != slim_nil, "fail to initialize heap");

	slim_clib_initialize();
	FixedString_Initialize();

	slim_time_currenttime(&time);
	SSL_Initialize(&cSlim_SSLClass, time.msec);
}

void Test_Finalize(void)
{
	SSL_Finalize(&cSlim_SSLClass);

	FixedString_Finalize();
	slim_clib_finalize();

	slim_memory_finalize();
	free(gHeap); gHeap = slim_nil;

	slimNetFinalizePeer();
	slimSystemFinalizePeer();
}

static slim_bool
Test_ServerCertConfirmCallback(TSSL in_ssl, slim_int in_results, TCert *in_cert, slim_opaque in_aux)
{
	TestServerCertConfirmDialog *dialog;

	dialog = &cSlim_Dialog.u.ServerCertConfirm;

	dialog->fSSL = in_ssl;
	dialog->fResults = in_results;
	dialog->fDERCert = (slim_byte *)slim_memory_alloc(TCert_Len(in_cert));
	if (dialog->fDERCert == slim_nil)
		return slim_false;
	dialog->fCert = Cert_New();
	if (dialog->fCert == slim_nil) {
		slim_memory_free(dialog->fDERCert);
		dialog->fDERCert = slim_nil;
		return slim_false;
	}

	slim_memcpy(dialog->fDERCert, TCert_Ptr(in_cert), TCert_Len(in_cert));
	TCert_Decode(dialog->fCert, dialog->fDERCert);
	cSlim_Dialog.fType = TEST_DIALOG_SERVER_CERT_CONFIRM;

	return slim_true;
}

void
Test_EnableServerCertConfirmDialog(void)
{
	SSL_SetServerCertConfirmProc(&cSlim_SSLClass, Test_ServerCertConfirmCallback, (slim_opaque)0);
}

slim_bool
Test_ShowServerCertConfirmDialog(void)
{
#define TEST_STRBUFLEN	1024

	TestServerCertConfirmDialog *dialog;
	slim_int results;
	slim_int len;
	slim_char *str;
	slim_char buf[TEST_STRBUFLEN];

	dialog = &cSlim_Dialog.u.ServerCertConfirm;
	results = dialog->fResults;

	/* show results */
	cprintf("---------- Server Certificate ----------\n");
	if (results & SLIM_CERT_E_NOISSUER)
		cprintf("Results        : no issuer\n");
	if (results & SLIM_CERT_E_VERIFY)
		cprintf("Results        : fail to verify\n");
	if (results & SLIM_CERT_E_INVALID_CN)
		cprintf("Results        : invalid CN\n");
	if (results & SLIM_CERT_E_EXPIRED)
		cprintf("Results        : expire\n");
	if (results & SLIM_CERT_E_ROOT_EXPIRED)
		cprintf("Results        : root expire\n");
	if (results & SLIM_CERT_E_REVOKED)
		cprintf("Results        : revoked\n");
	if (results & SLIM_CERT_E_NOCRL)
		cprintf("Results        : no CRL\n");
	if (results & SLIM_CERT_E_BASIC_CONSTRAINTS)
		cprintf("Results        : basic constraints error\n");
	if (results & SLIM_CERT_E_KEY_USAGE)
		cprintf("Results        : key usage\n");
	if (results & SLIM_CERT_E_INVALID)
		cprintf("Results        : invalid certificate\n");

	/* show server's certificate */
	cprintf("Version        : %d\n", TCert_PeekVersion(dialog->fCert));
	len = TCert_PeekSerialNumber(dialog->fCert, &str);
	{
		slim_char hex_char_tbl[] = "0123456789ABCDEF";
		slim_int  i, j;

		for (i = 0, j = 0; i < len; ++i) {
			buf[j++] = hex_char_tbl[(str[i] >> 4) & 0x0f];
			buf[j++] = hex_char_tbl[str[i] & 0x0f];
			buf[j++] = ':';
		}
		if (j != 0) {
			buf[j-1] = '\0';
		} else {
			buf[0] = '\0';
		}

		cprintf("Serial No      : %s\n", buf);
	}
	switch (TCert_PeekSignAlgo(dialog->fCert)) {
	case SLIM_CERT_SIGN_ALGO_RSA:
		cprintf("Sign Algo      : RSA Encryption\n");
		break;
	case SLIM_CERT_SIGN_ALGO_MD2_WITH_RSA:
		cprintf("Sign Algo      : MD2 with RSA Encryption\n");
		break;
	case SLIM_CERT_SIGN_ALGO_MD5_WITH_RSA:
		cprintf("Sign Algo      : MD5 with RSA Encryption\n");
		break;
	case SLIM_CERT_SIGN_ALGO_SHA1_WITH_RSA:
		cprintf("Sign Algo      : SHA-1 with RSA Encryption\n");
		break;
	case SLIM_CERT_SIGN_ALGO_SHA1_WITH_RSA_SIGN:
		cprintf("Sign Algo      : SHA-1 with RSA Signature\n");
		break;
	default:
		cprintf("Sign Algo      : Unknown\n");
	}
	cprintf("Issuer         : ");
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_C)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("C=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_S)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("S=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_L)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("L=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_ST)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("ST=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_O)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("O=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_OU)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("OU=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_CN)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("CN=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	if (TCert_BeginPeekIssuerRDN(dialog->fCert, SLIM_CERT_NAME_EMAIL)) {
		while ((len = TCert_PeekIssuerRDN(dialog->fCert, &str)) > 0)
			cprintf("e-mail=%.*s ", len, str);
		TCert_EndPeekIssuerRDN(dialog->fCert);
	}
	cprintf("\n");
	{
		slim_time time;
		slim_date date;

		TCert_PeekValidityStart(dialog->fCert, &time);
		slim_time_regiondate(&time, &date);
		slim_time_format(buf, TEST_STRBUFLEN, (slim_char *)"%a %b %d %H:%M:%S GMT%Z %Y", &date);
		cprintf("Validity Start : %s\n", buf);
	}
	{
		slim_time time;
		slim_date date;

		TCert_PeekValidityEnd(dialog->fCert, &time);
		slim_time_regiondate(&time, &date);
		slim_time_format(buf, TEST_STRBUFLEN, (slim_char *)"%a %b %d %H:%M:%S GMT%Z %Y", &date);
		cprintf("Validity End   : %s\n", buf);
	}
	cprintf("Subject        : ");
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_C)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("C=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_S)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("S=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_L)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("L=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_ST)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("ST=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_O)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("O=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_OU)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("OU=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_CN)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("CN=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	if (TCert_BeginPeekSubjectRDN(dialog->fCert, SLIM_CERT_NAME_EMAIL)) {
		while ((len = TCert_PeekSubjectRDN(dialog->fCert, &str)) > 0)
			cprintf("e-mail=%.*s ", len, str);
		TCert_EndPeekSubjectRDN(dialog->fCert);
	}
	cprintf("\n");
	cprintf("RSA Bits       : %d bits\n", TCert_PeekRSAPublicKeyBits(dialog->fCert));
	cprintf("----------------------------------------\n");

	return slim_true;	/* accept */
}

void
Test_ReturnServerCertConfirmDialog(slim_bool in_yes)
{
	TestServerCertConfirmDialog *dialog;

	dialog = &cSlim_Dialog.u.ServerCertConfirm;
	TSSL_ServerCertConfirm(dialog->fSSL, in_yes, dialog->fResults);
}

void
Test_TidyServerCertConfirmDialog(void)
{
	TestServerCertConfirmDialog *dialog;

	dialog = &cSlim_Dialog.u.ServerCertConfirm;
	slim_memory_free(dialog->fDERCert);
	dialog->fDERCert = slim_nil;
	TCert_Delete(dialog->fCert);
	dialog->fCert = slim_nil;
	dialog->fSSL = slim_nil;
	dialog->fResults = 0;
	cSlim_Dialog.fType = TEST_DIALOG_NONE;
}

static slim_bool
Test_ClientCertSelectCallback(TSSL in_ssl, slim_opaque in_aux)
{
	TestClientCertSelectDialog *dialog;

	dialog = &cSlim_Dialog.u.ClientCertSelect;
	dialog->fSSL = in_ssl;
	dialog->fList = TSSL_MakeClientCertList(in_ssl);

	if (dialog->fList) {
		cSlim_Dialog.fType = TEST_DIALOG_CLIENT_CERT_SELECT;
		return slim_true;
	}
	else
		return slim_false;
}

void
Test_EnableClientCertSelectDialog(void)
{
	SSL_SetClientCertSelectProc(&cSlim_SSLClass, Test_ClientCertSelectCallback, (slim_opaque)0);
}

slim_int
Test_ShowClientCertSelectDialog(void)
{
	TestClientCertSelectDialog *dialog;
	slim_int i, length;
				
	dialog = &cSlim_Dialog.u.ClientCertSelect;
	length = TClientCertList_Length(dialog->fList);

	for (i = 0; i < length; ++i) {
		if (TClientCertList_IsValid(dialog->fList, i))
			break;
	}

	if (i == length)
		i = -1;

	return i;
}

void
Test_ReturnClientCertSelectDialog(slim_int in_index)
{
	TestClientCertSelectDialog *dialog;

	dialog = &cSlim_Dialog.u.ClientCertSelect;
	TSSL_ClientCertSelect(dialog->fSSL, in_index, dialog->fList);
}

void
Test_TidyClientCertSelectDialog(void)
{
	TestClientCertSelectDialog *dialog;

	dialog = &cSlim_Dialog.u.ClientCertSelect;
	TClientCertList_Delete(dialog->fList);
	dialog->fList = slim_nil;
	dialog->fSSL = slim_nil;
	cSlim_Dialog.fType = TEST_DIALOG_NONE;

}

slim_bool
Test_GetHttpsHostName(slim_char *in_url, slim_char *out_host)
{
	slim_int len;
	slim_char *ptr = in_url;

	if (slim_memcmp(ptr, "https://", 8)) {
		cprintf("Please input \"https://xxx/\"\n");
		return slim_false;
	}

	ptr += 8;

	for (len = 0; *(ptr+len) != '/' && *(ptr+len) != '\0'; ++len);

	slim_memcpy(out_host, ptr, len);
	*(out_host+len) = '\0';
	return slim_true;
}

slim_bool
Test_GetAddr(slim_char *in_host, slim_ip_addr *out_addr)
{
	hostent *ent;

	if ((ent = gethostbyname((const char *)in_host)) == NULL) {
		if ((ent = gethostbyaddr((const char *)in_host, slim_strlen(in_host), 0)) == NULL) {
			cprintf("host name '%s' cannot be resolved\n", in_host);
			return slim_false;
		}
	}
	out_addr->fType = SLIM_IP_ADDR_TYPE_V4;
	slim_memcpy(out_addr->fAddr, ent->h_addr_list[0], 4);
	return slim_true;
}

void
Test_MakeGetReq(slim_char *in_url, slim_char *out_req)
{
	/* "GET url HTTP/1.0" + CRLF + CRLF */
	slim_memcpy(out_req, "GET ", 4);						out_req += 4;
	slim_memcpy(out_req, in_url, slim_strlen(in_url));		out_req += slim_strlen(in_url);
	slim_memcpy(out_req, " HTTP/1.0\015\012\015\012", 13);	out_req += 13;
	*out_req = '\0';
}

void
Test_GetContent(slim_ip_addr *in_addr, slim_char *in_host, slim_char *in_req)
{
	TSSL h;
	slim_int fd, req_len;
	
	h = SSL_New(&cSlim_SSLClass, TEST_SSL_DEFAULT_CONN_FLAG, in_host, 443);
	fd = slimTCPOpenPeer(0);
	TSSL_SetFd(h, fd);

	if (slimTCPConnectPeer(fd, in_addr, 443)) {
		slim_int result;
		slim_byte *req = (slim_byte *)in_req;
		slim_byte buf[128];

		while (!slimTCPIsConnectedPeer(fd));
		cprintf("Test SSL socket Connect success\n");

		while ((result = TSSL_ConnectProgress(h)) == SLIM_E_WOULDBLOCK) {
			switch (cSlim_Dialog.fType) {
			case TEST_DIALOG_NONE:
				break;
			case TEST_DIALOG_SERVER_CERT_CONFIRM:
				Test_ReturnServerCertConfirmDialog(Test_ShowServerCertConfirmDialog());
				Test_TidyServerCertConfirmDialog();
				break;
			case TEST_DIALOG_CLIENT_CERT_SELECT:
				cprintf("select\n");
				Test_ReturnClientCertSelectDialog(Test_ShowClientCertSelectDialog());
				Test_TidyClientCertSelectDialog();
				break;
			}
		}
		cprintf("Test SSL ConnectProgress result = %d\n", result);

		if (result == SLIM_E_OK) {
			cprintf("Test SSL SendRequest\n");
			req_len = slim_strlen(req);
			while (req_len > 0) {
				/* request can be split */
				result = TSSL_Write(h, req, req_len);
				cprintf("Sent %d\n", result);
				if (result > 0) {
					req += result;
					req_len -= result;
				}
			}
	
			cprintf("Test SSL ReceiveResponse\n");
			while ((result = TSSL_Read(h, buf, sizeof(buf))) != SLIM_SSL_E_EOF) {
				slim_int i;
				if (result == SLIM_E_WOULDBLOCK)
					continue;
				if (result > 0) {
					for (i = 0; i < result; i++)
						cprintf("%c", buf[i]);
					cprintf("\n");
				}
			}
		}
	}
	else cprintf("Test SSL Connect failed\n");

	slimTCPClosePeer(fd);
	TSSL_Delete(h);
}

