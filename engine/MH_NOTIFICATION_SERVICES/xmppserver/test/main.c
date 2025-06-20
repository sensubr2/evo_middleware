/* Copyright (C) 2001 by First Peer, Inc. All rights reserved.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions
** are met:
** 1. Redistributions of source code must retain the above copyright
**    notice, this list of conditions and the following disclaimer.
** 2. Redistributions in binary form must reproduce the above copyright
**    notice, this list of conditions and the following disclaimer in the
**    documentation and/or other materials provided with the distribution.
** 3. The name of the author may not be used to endorse or promote products
**    derived from this software without specific prior written permission. 
**  
** THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
** ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
** FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
** OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
** HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
** OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
** SUCH DAMAGE. */


/*============================================================================
                              xmlrpc_server_validatee
==============================================================================

  This program runs an XMLRPC server, using the Xmlrpc-c libraries.

  The server implements the methods that the Userland Validator1 test suite
  invokes, which are supposed to exercise a broad range of XMLRPC server
  function.

  Coments here used to say you could get information about Validator1
  from <http://validator.xmlrpc.com/>, but as of 2004.09.25, there's nothing
  there (there's a web server, but it is not configured to serve that
  particular URL).

============================================================================*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
 
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <pthread.h> 



#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"
#include "systemtime.h"
#include "systemconfig.h"

#include <diag_log.h>

#include <strophe.h>





/*******************************
 * Global variable
 *
 * */

static sem_t g_runlevel_request_sem;
static sem_t g_connected_sem;
static sem_t g_message_sem;




/*=========================================================================
**  main
**=========================================================================
*/


#define IS_OK(stat) SYSTEM_STATUS_IS_OK(stat)



static volatile SYSINIT_RunLevelRequest g_last_runlevel_request = SYSINIT_RunLevelRequestUndef;
SYSTEM_STATUS XMPPSERVER_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);

SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel)
{
	g_last_runlevel_request = newRunLevel;
	if ( SYSINIT_RunLevelRequestActive == newRunLevel ||
		 SYSINIT_RunLevelRequestShutdown == newRunLevel )
	{
		sem_post( &g_runlevel_request_sem );
	}
    return SYSINIT_STATUS_OK;
}

static int g_gateway = 0;
static int g_ipcg = 0;

volatile static bool g_connected_gateway = false;
volatile static bool g_connected_ipcg    = false;

static void g_xmpp_conn_handler(xmpp_conn_t * const conn, 
				  const xmpp_conn_event_t event,
				  const int error,
				  xmpp_stream_error_t * const stream_error,
				  void * const userdata)
{
	printf("event\n" );
	switch ( event )
	{
		case XMPP_CONN_CONNECT:
			printf("connected\n" );
			if ( &g_gateway == userdata )
			{
			printf("connected gateway\n" );
				g_connected_gateway = true;
				sem_post( &g_connected_sem );
			}
			else
			{
			printf("connected  ipcg \n" );
				g_connected_ipcg = true;
				sem_post( &g_connected_sem );
			}
			break;
		case XMPP_CONN_DISCONNECT:
			printf("disconnected\n" );
			if ( &g_gateway == userdata )
			{
			printf("disconnected gateway\n" );
				g_connected_gateway = false;
				sem_post( &g_connected_sem );
			}
			else
			{
			printf("disconnected ipcg\n" );
				g_connected_ipcg = false;
				sem_post( &g_connected_sem );
			}
			break;
		case XMPP_CONN_FAIL:
			break;

	}
}
static void rnc_xmpp_log_handler(void * const userdata, const xmpp_log_level_t level, const char * const area,	const char * const msg)
{

	switch ( level )
	{
		case XMPP_LEVEL_WARN:
		case XMPP_LEVEL_ERROR:
		case XMPP_LEVEL_INFO:
		case XMPP_LEVEL_DEBUG:
		default:
			printf("%s: %s\n",area,msg );
			break;
	}
}


static xmpp_log_t rnc_xmpp_log =
{
	rnc_xmpp_log_handler,
	NULL
};

static void *internal_MessageLoopThread( void *data )
{
	printf( "thread start!!!\n");
	xmpp_ctx_t* ctx = (xmpp_ctx_t*) data;
	xmpp_run( ctx );
	printf( "thread stop!!!\n");
}


static int XCL_Internal_MessageHandler(xmpp_conn_t * const conn, xmpp_stanza_t * const stanza, void * const userdata)
{
	sem_post( &g_message_sem );
	/* NOTE: Must return 1 to verify that the handle will be call again. */
	return 1;
}


int main( int           const argc,
		  const char**	const argv )
{
	SYSINIT_ComponentHandle init_handle = 1;

	struct timespec twait;
	int ret = 0;
	
	xmpp_ctx_t *xmpp_ctx = NULL; 
	xmpp_conn_t *conn_g = NULL, *conn_i = NULL;
    pthread_t 	messagePollThread;
    SYSTEMTIME_CLOCK_CALENDAR cc;
	SYSTEM_STATUS status;	
	
	SYSTEMCONFIG_Init();
	status = SYSTEMTIME_Init();
    if( !IS_OK(status) )
    {
        printf( "ERROR: SYSTEMTIME_Init()!!!\n");
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
        exit(1);
    }
    cc.year = 2011;
    cc.month = 12;
    cc.day = 12;
    cc.hour = 0;
    cc.minute = 0;
    cc.second = 0;
    SYSTEMTIME_SetTime(&cc, timezone);
	
	printf( "executable start!!!\n");
	if (sem_init(&g_runlevel_request_sem, 0, 0) == -1)
	{
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}
	if (sem_init(&g_connected_sem, 0, 0) == -1)
	{
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}
	if (sem_init(&g_message_sem, 0, 0) == -1)
	{
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}
	XMPPSERVER_RunLevelRequest( SYSINIT_RunLevelRequestInitialise, init_handle );
	XMPPSERVER_RunLevelRequest( SYSINIT_RunLevelRequestActive, init_handle );


	xmpp_initialize();

	xmpp_ctx = xmpp_ctx_new(NULL,&rnc_xmpp_log );
	pthread_create( &messagePollThread, NULL, internal_MessageLoopThread, xmpp_ctx );

	sleep( 5 );
	clock_gettime( CLOCK_MONOTONIC, &twait );
	twait.tv_sec += 10;
	ret = sem_timedwait( &g_runlevel_request_sem, &twait );
	if ( 0 != ret || SYSINIT_RunLevelRequestActive != g_last_runlevel_request )
	{
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}


	/* Create 2 connections to the xmpp server */
	conn_g = xmpp_conn_new( xmpp_ctx );
	conn_i = xmpp_conn_new( xmpp_ctx );
	xmpp_conn_set_jid(conn_g, "gateway@localhost/gateway");
	xmpp_conn_set_pass( conn_g, "gateway" );
	xmpp_conn_set_jid(conn_i, "ipcg@localhost/ipcg");
	xmpp_conn_set_pass( conn_i, "ipcg" );

	xmpp_handler_add( conn_i, XCL_Internal_MessageHandler, NULL, "message", NULL, NULL );
	xmpp_connect_client(conn_g, "127.0.0.1", 5222, g_xmpp_conn_handler, &g_gateway );
	xmpp_connect_client(conn_i, "127.0.0.1", 5222, g_xmpp_conn_handler, &g_ipcg );


	clock_gettime( CLOCK_MONOTONIC, &twait );
	twait.tv_sec += 100;
	ret = sem_wait( &g_connected_sem );
	ret = sem_wait( &g_connected_sem );
	if ( 0 != ret ||  !g_connected_gateway || ! g_connected_ipcg )
	{
		printf( "Error on wait for connected sem\n");
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}



	xmpp_send_raw_string( conn_g, "<message to=\"ipcg@localhost/ipcg\">Hello world!</message>" );
	xmpp_send_raw_string( conn_g, "<message to=\"ipcg@localhost/ipcg\">Hello world!</message>" );
	xmpp_send_raw_string( conn_g, "<message to=\"ipcg@localhost/ipcg\">Hello world!</message>" );

	
	ret = sem_wait( &g_message_sem );
	ret = sem_wait( &g_message_sem );
	ret = sem_wait( &g_message_sem );
	if ( 0 != ret )
	{
		printf( "Error occur while waiting to message\n");
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}
		




	
	xmpp_disconnect( conn_g );
	xmpp_disconnect( conn_i );
	
	clock_gettime( CLOCK_MONOTONIC, &twait );
	twait.tv_sec += 100;
	ret = sem_wait( &g_connected_sem );
	ret = sem_wait( &g_connected_sem );

	if ( 0 != ret ||  g_connected_gateway || g_connected_ipcg )
	{
		printf( "Error on wait for connected sem\n");
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}
	
	xmpp_conn_release( conn_i );
	xmpp_conn_release( conn_g );
	
	
	XMPPSERVER_RunLevelRequest( SYSINIT_RunLevelRequestShutdown, init_handle );
	while (SYSINIT_RunLevelRequestShutdown != g_last_runlevel_request ) {}
	clock_gettime( CLOCK_MONOTONIC, &twait );
	twait.tv_sec += 10;
	ret = sem_timedwait( &g_runlevel_request_sem, &twait );
	if ( 0 != ret || SYSINIT_RunLevelRequestShutdown != g_last_runlevel_request )
	{
		printf( "FAILED (failures=1)\nRun Summary: (Total: 1, Run: 1, Passed: 0, Failed: 1, Skipped: 0)\nFAILED (failures: 1, errors: 0)\n");
		return -1;
	}

	sleep( 5 );

	xmpp_stop( xmpp_ctx );
	pthread_join( messagePollThread, NULL ); 
	xmpp_ctx_free( xmpp_ctx );
	xmpp_shutdown();

	SYSTEMTIME_Term();
	SYSTEMCONFIG_Term();
	printf("=== Terminate. ===\n");
    printf("OK\nRun Summary: (Total: 1, Run: 1, Passed: 1, Failed: 0, Skipped: 0)\nFULL SUCCESS\n");
    return 0;
}
