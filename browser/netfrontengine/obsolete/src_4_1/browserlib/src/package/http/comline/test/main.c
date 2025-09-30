#include <stdlib.h>
#include <stdio.h>
#include <conio.h>
#include <windows.h>
#include "Main.h" 


/* constants */
#define SAMPLE_PROXY_HOST	"157.78.65.41"
#define	SAMPLE_PROXY_PORT	8080
#define	SAMPLE_PROXY_USE	slim_true	/*use Proxy*/
#define	SAMPLE_PROXY_HTTP11	slim_true	/*use HTTP1.1 over Proxy*/
#define	SAMPLE_ADD_HEADERS	SLIM_T("")	/*example: SLIM_T("Accept-Encoding: gzip, deflate\n")*/
#define SAMPLE_BUFF_SIZE	1024
#define	SMAPLE_MEMORY_SIZE	256*1024	/*256KB*/

#define SAMPLE_HTTP_VERSION	SLIM_HTTP_VERSION_1_0
#define SAMPLE_HTTP_NOCACHE		slim_true		/*use No Cache*/
#define SAMPLE_HTTP_PIPELINE	slim_false		/*use Pipelining*/
#define	SAMPLE_HTTP_SSL			slim_false		/*use SSL*/

/* MACRO */
#define SLIM_SET_IP(addr,a0,a1,a2,a3) \
	{(addr).fType = SLIM_IP_ADDR_TYPE_V4; \
	 (addr).fAddr[0]=(a0);(addr).fAddr[1]=(a1);(addr).fAddr[2]=(a2);(addr).fAddr[3]=(a3);}

/* global variables in test_cert */
extern SLIM_ROM slim_byte certDB_ROM[];
extern SLIM_ROM slim_int certDB_ROM_length;

/* global variables */
static void *g_memory;
static TDBSClass *gSlim_ServerDBStore;
static TDBSClass *gSlim_ClientDBStore;
static slim_char gSlim_CertBuf[SLIM_MEMDBS_BUFFER_LEN];
static TSSLClass gSlim_SSLClass;
static slim_ip_addr g_prim_dns, g_sec_dns;

/* data print local function */
static void
PrintDump( slim_byte *pbuff, slim_int len )
{
	int i;
	for( i=0; i<len; i++ )
	{
		printf( "%c", pbuff[i] );
	}
}



/* initialization of SLIM library */
void Sample_Initialize()
{
	/* Memory allocation, clib initialize */
	WSADATA wsa;
	WSAStartup(MAKEWORD(1, 1), &wsa);
	g_memory = malloc( SMAPLE_MEMORY_SIZE );
	slim_memory_initialize( g_memory, SMAPLE_MEMORY_SIZE );
	FixedString_Initialize();
	slim_clib_initialize();

	/* DNS initialize */
	SLIM_SET_IP(g_prim_dns, 157,78,65,21);
	SLIM_SET_IP(g_sec_dns, 157,78,65,20);
	slimDNSInitialize();
	slimDNSSetServer(&g_prim_dns, &g_sec_dns);

	/* SSL initialize */
	/* SSLCallback is not specified in this demo */
	SSL_Initialize(&gSlim_SSLClass, (slim_byte*)certDB_ROM, certDB_ROM_length);

	/* Cookie initialize */
	HTTPCookie_Initialize(300, 20, 4096);
}

/* finalization of SLIM library */
void Sample_Finalize()
{
	/* Cookie finalize */
	HTTPCookie_Finalize();

	/* SSL finalize */
	SSL_Finalize(&gSlim_SSLClass);

	/* DNS finalize */
	slimDNSFinalize();
	
	/* clib finalize */
	FixedString_Finalize();
	slim_clib_finalize();
	slim_memory_finalize();

	/* memory free */
	free(g_memory);
	WSACleanup();
}
	
/* MAIN */
int main()
{
	THTTPStreamClass fClass;
	THTTPStream	fStream;
	TFixedString proxy_host;
	TURLString	url,referer;
	TString		headers;
	slim_int	len,result;
	slim_byte	urlbuf[SAMPLE_BUFF_SIZE];
	slim_byte	buf[SAMPLE_BUFF_SIZE];

	/* Initialize */
	Sample_Initialize();
	headers	= String_NewCS(SAMPLE_ADD_HEADERS);
	referer = URLString_NewCS(SLIM_T(""));
	proxy_host = FixedString_NewCS(SAMPLE_PROXY_HOST);

	/* HTTP initialize, proxy setting */
	HTTPStream_Initialize( &fClass, (slim_byte*)certDB_ROM, certDB_ROM_length );
	HTTPStream_SetUseProxy( &fClass, SAMPLE_PROXY_USE );
	HTTPStream_SetProxy( &fClass, proxy_host, SAMPLE_PROXY_PORT, slim_nil );
	HTTPStream_SetHTTP11OverProxy( &fClass, SAMPLE_PROXY_HTTP11 );

	/* DEMO */
	printf("Copyright(c) 1996-2006 ACCESS CO., LTD.\n");
	printf("All rights reserved.\n");
	printf("Start HTTPStream Sample\n\n" );

	while (slim_true) {
		printf("input url > ");
		if (!*(gets(urlbuf)))
			break;

		/* create HTTPStream and request */
		url	= URLString_NewCS(urlbuf);
		fStream = HTTPStream_New( &fClass );
		THTTPStream_CreateRequest(fStream, SLIM_HTTP_METHOD_GET, url, headers,
			referer, SAMPLE_HTTP_VERSION, SAMPLE_HTTP_NOCACHE, SAMPLE_HTTP_PIPELINE, SAMPLE_HTTP_SSL);  

		/* send request progressively */
		while((result = THTTPStream_SendRequest(fStream)) == SLIM_E_WOULDBLOCK);

		if( result == SLIM_E_OK ){
			printf( "\n***************************** Response ***********************\n\n" );
			/* receive response progressively */
			while (((result = THTTPStream_ReceiveResponse(fStream, buf, SAMPLE_BUFF_SIZE, &len)) == SLIM_E_WOULDBLOCK) ||
				   (result == SLIM_E_OK)) {
				/* display received data */
				PrintDump( buf, len );
			}
		}

		/* close ande delete HTTP */
		THTTPStream_Close( fStream );
		THTTPStream_Delete( fStream );
		TURLString_Delete(url);
	}

	/* HTTP finalize */
	HTTPStream_Finalize( &fClass );

	/* Finalize */
	TFixedString_Delete(proxy_host);
	TString_Delete(headers);
	TURLString_Delete(referer);
	Sample_Finalize();

	printf("\nQuit demo [Hit Any Key]\n");
	_getch();
}
