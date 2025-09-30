/**************************************************************************
 *
 * Copyright (c) 2000-2003 Intel Corporation 
 * All rights reserved. 
 *
 * Redistribution and use in source and binary forms, with or without 
 * modification, are permitted provided that the following conditions are met: 
 *
 * - Redistributions of source code must retain the above copyright notice, 
 * this list of conditions and the following disclaimer. 
 * - Redistributions in binary form must reproduce the above copyright notice, 
 * this list of conditions and the following disclaimer in the documentation 
 * and/or other materials provided with the distribution. 
 * - Neither name of Intel Corporation nor the names of its contributors 
 * may be used to endorse or promote products derived from this software 
 * without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR 
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR 
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR 
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY 
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS 
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 **************************************************************************/
 
/*!
 * \addtogroup Sock
 * 
 * @{
 * 
 * \file
 *
 * \brief Implements the sockets functionality.
 */

#include "config.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>	/* for F_GETFL, F_SETFL, O_NONBLOCK */
#include <time.h>
#include <string.h>

#include "sock.h"
#include "upnp.h"
#ifndef WIN32_OLD
 #include <arpa/inet.h>
 #include <netinet/in.h>
 #include <sys/types.h>
 #include <sys/socket.h>
 #include <sys/time.h>
 #include <unistd.h>
#else
 #include <winsock2.h>
#endif
#include "unixutil.h"

/* NDS: WP2470-2 start */
#include "miniserver.h"
#include "upnp_logs.h"
/* NDS: WP2470-2 end */

#ifndef MSG_NOSIGNAL
 #define MSG_NOSIGNAL 0
#endif

#ifdef STBS
#define MSG_DONTWAIT 0x40
#endif

#define BLOCKING_TIMOUT 999999

/************************************************************************
*	Function :	sock_init
*
*	Parameters :
*		OUT SOCKINFO* info ;	Socket Information Object
*		IN int sockfd ;			Socket Descriptor
*
*	Description :	Assign the passed in socket descriptor to socket 
*		descriptor in the SOCKINFO structure.
*
*	Return : int;
*		UPNP_E_SUCCESS	
*		UPNP_E_OUTOF_MEMORY
*		UPNP_E_SOCKET_ERROR
*
*	Note :
************************************************************************/
int sock_init( OUT SOCKINFO * info,
           IN SOCKET sockfd )
{
    assert( info );

    memset( info, 0, sizeof( SOCKINFO ) );
    info->socket = sockfd;

    return UPNP_E_SUCCESS;
}

/************************************************************************
*	Function :	sock_init_with_ip
*
*	Parameters :
*		OUT SOCKINFO* info ;				Socket Information Object
*		IN int sockfd ;						Socket Descriptor
*		IN struct in_addr foreign_ip_addr ;	Remote IP Address
*		IN unsigned short foreign_ip_port ;	Remote Port number
*
*	Description :	Calls the sock_init function and assigns the passed in
*		IP address and port to the IP address and port in the SOCKINFO
*		structure.
*
*	Return : int;
*		UPNP_E_SUCCESS	
*		UPNP_E_OUTOF_MEMORY
*		UPNP_E_SOCKET_ERROR
*
*	Note :
************************************************************************/
int
sock_init_with_ip( OUT SOCKINFO * info,
                   IN SOCKET sockfd,
	           IN struct sockaddr *foreign_sockaddr)
{
    int ret;

    ret = sock_init( info, sockfd );
    if( ret != UPNP_E_SUCCESS ) {
        return ret;
    }

    memcpy(&info->foreign_sockaddr, foreign_sockaddr,
	       sizeof(info->foreign_sockaddr));

    return UPNP_E_SUCCESS;
}

/************************************************************************
*	Function :	sock_destroy
*
*	Parameters :
*		INOUT SOCKINFO* info ;	Socket Information Object
*		int ShutdownMethod ;	How to shutdown the socket. Used by  
*								sockets's shutdown() 
*
*	Description :	Shutsdown the socket using the ShutdownMethod to 
*		indicate whether sends and receives on the socket will be 
*		dis-allowed. After shutting down the socket, closesocket is called
*		to release system resources used by the socket calls.
*
*	Return : int;
*		UPNP_E_SOCKET_ERROR on failure
*		UPNP_E_SUCCESS on success
*
*	Note :
************************************************************************/
int sock_destroy( INOUT SOCKINFO * info, int ShutdownMethod )
{
    int ret = UPNP_E_SUCCESS;

    if (info->socket != -1) {
    shutdown( info->socket, ShutdownMethod );
         if( sock_close( info->socket ) == -1 ) {
               ret = UPNP_E_SOCKET_ERROR;
         }
		info->socket = -1;
    }

    return ret;
}

/* NDS: WP 2470-2 Begin */
/************************************************************************
*	Function :	sock_read
*
*	Parameters :
*		IN SOCKINFO *info ;	      Socket Information Object
*		OUT char*    buffer ;	      Buffer to get data to  
*		IN size_t    bufsize ;	      Size of the buffer
*               INOUT int    *timeoutSecs ;   timeout value
*
*	Description :  Receive data. Also returns the time taken
*		      to receive data.    
*		
*
*	Return : int n Success, no of bytes received
*                 UPNP_E_CANCELED
*                 UPNP_E_TIMEDOUT
*                 UPNP_E_SOCKET_ERROR
*		
*	Note :
************************************************************************/
int
sock_read( IN SOCKINFO * info,
           OUT    char * buffer,
           IN     int    bufsize,
           INOUT  int  * timeoutSecs )
{
    int retCode;
    fd_set readSet;
    struct timeval timeout;
    long numBytes;

#ifdef STBS
    struct timeval timeOfDay;
#endif
    time_t start_time;

    SOCKET sockfd = info->socket;
    long bytes_sent = 0, byte_left = 0, num_written;
    int i = 0;

    DIAG_DECLARE_FUNCTION("sock_read");
    
// used time initialization 
#ifdef STBS
    (void)gettimeofday(&timeOfDay, NULL);
    start_time = timeOfDay.tv_sec;
#else
    start_time = time(NULL);
#endif

    sockfd = info->socket;

    if( *timeoutSecs < 0 ) 
    {
        UPNP_LOG_ERROR(("sock %d, timeoutSecs %d is less than  zero\n", info->socket, *timeoutSecs));
        return UPNP_E_TIMEDOUT;
    }
    
    if ( *timeoutSecs == 0 ) 
    {
        UPNP_LOG_INFO(("sock %d, timeoutSecs set to 99999s \n", info->socket));
       *timeoutSecs=BLOCKING_TIMOUT;
    }

    UPNP_LOG_INFO((" sock %d, timeoutSecs %d\n", info->socket, *timeoutSecs));

    i = 0;

    while(i < *timeoutSecs)
    {
    	// requested timout is divided in 1 second timouts
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        FD_ZERO( &readSet );
        FD_SET(sockfd, &readSet);
       
        retCode = select(sockfd+1, &readSet, NULL, NULL, &timeout);

        if( get_gMServState() == FALSE )
        {
        	// UPNP is stopping
            return UPNP_E_CANCELED;
        }            
        
        if(retCode == 0)
        {
            UPNP_LOG_INFO(("sock %d, intermediate timeout \n", info->socket));
        }

        if( retCode == -1 ) 
        {
            if( errno == EINTR )
            {
                UPNP_LOG_INFO(("sock %d, EINTR\n", info->socket));
                continue;
            }

            UPNP_LOG_WARN(("sock %d, errno %d\n", info->socket, errno));
            return UPNP_E_SOCKET_ERROR; // error
        }
         
        if( retCode > 0 )
        {
            break;              // read or write
        }
    
        i++;        
    
    } /* loop while */

    if( i >= *timeoutSecs) 
    {
        UPNP_LOG_WARN(("sock %d, timeout %d reached\n", info->socket, *timeoutSecs));
        return UPNP_E_TIMEDOUT;
    }        

    // read data
    numBytes = (long)recv( sockfd, buffer, (size_t)bufsize, MSG_NOSIGNAL);
    if( numBytes < 0 ) 
    {
        UPNP_LOG_WARN(("sock %d, errno %d\n", info->socket, errno));
        return UPNP_E_SOCKET_ERROR;
    }
  
    if( *timeoutSecs == BLOCKING_TIMOUT )
     {
    	*timeoutSecs = 0;
     }

    // subtract time used for reading/writing
    if( *timeoutSecs != 0 )
    {
#ifdef STBS
        time_t actual_time;
        (void)gettimeofday(&timeOfDay, NULL);
        actual_time = timeOfDay.tv_sec;

        *timeoutSecs -= actual_time - start_time;
#else
        *timeoutSecs -= (int)(time( NULL ) - start_time);
#endif
    }

    return (int)numBytes;
}

/************************************************************************
*	Function :	sock_write
*
*	Parameters :
*		IN SOCKINFO *info ;	Socket Information Object
*		IN char* buffer ;	Buffer to send data from 
*		IN size_t bufsize ;	Size of the buffer
*	        INoUT int *timeoutSecs ;	timeout value
*
*	Description : Sends data. Also returns the time taken
*		      to send data.    
*
*	Return : int; On Success, no of bytes sent	
*                 UPNP_E_CANCELED
*                 UPNP_E_TIMEDOUT
*                 UPNP_E_SOCKET_ERROR
*	       
*	Note :
************************************************************************/
int sock_write( IN SOCKINFO * info,
            IN const char *buffer,
            IN int bufsize,
            INOUT int *timeoutSecs,
            bool is_request)
{
	int retCode;
    fd_set writeSet;
    struct timeval timeout;
#ifdef STBS
    struct timeval timeOfDay;
#endif
	time_t start_time;

    SOCKET sockfd       = info->socket;
    long bytes_sent = 0, byte_left = 0, num_written = 0;
    int i = 0;
    char aux_test_alive_buf[4];

    DIAG_DECLARE_FUNCTION("sock_write");

// used time initialization
#ifdef STBS
    (void)gettimeofday(&timeOfDay, NULL);
    start_time = timeOfDay.tv_sec;
#else
    start_time = time(NULL);
#endif

    // parameter test
    sockfd = info->socket;

    if( *timeoutSecs < 0 ) 
    {
        UPNP_LOG_ERROR(("sock %d, timeoutSecs %d is less than  zero\n", info->socket, *timeoutSecs));
        return UPNP_E_TIMEDOUT;
    }
    
    if( *timeoutSecs == 0 )
    {
         UPNP_LOG_INFO(("sock %d, timeoutSecs set to 99999s \n", info->socket));
         *timeoutSecs=BLOCKING_TIMOUT;
    }

    UPNP_LOG_INFO((" sock %d, timeoutSecs %d\n", info->socket, *timeoutSecs));

    byte_left  = bufsize;
    bytes_sent = 0;
    
    while(( byte_left > 0 ) && (i < *timeoutSecs))
    {
        // WP2470 if there is always something to write 
        // test and wait when it is possible
    	timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        FD_ZERO( &writeSet );
        FD_SET(sockfd, &writeSet );

        retCode = select( sockfd+1, NULL, &writeSet, NULL, &timeout ); 

        if( get_gMServState()== FALSE )
        {
        	// UPNP is stopping
            return UPNP_E_CANCELED;
        }            
	   
        if( retCode == -1 )
        {                
            if( errno == EINTR )
            {
                UPNP_LOG_INFO(("sock %d, EINTR\n", info->socket));
                continue;
            }

            UPNP_LOG_WARN(("sock %d, errno %d\n", info->socket, errno));
            return UPNP_E_SOCKET_ERROR; // error
        }
       
        if( retCode == 0 )
        {
            UPNP_LOG_INFO(("sock %d, write check timeout \n", info->socket));
            i++;
            continue;
        }

        if (is_request == true)
        {
			// WP2470 verify that the socket is always running
			retCode = recv(sockfd, aux_test_alive_buf, 1, MSG_DONTWAIT|MSG_PEEK);
			if( retCode == 0 )
			{
				 UPNP_LOG_WARN(("sock %d, not running for write\n", info->socket));
				 return UPNP_E_CANCELED;
			}
        }
       
#ifdef SO_NOSIGPIPE
    {
	int old;
	int set = 1;
	socklen_t olen = sizeof(old);
	getsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, &olen);
	setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &set, sizeof(set));
#endif

        // write data
        num_written = send( sockfd, 
                            buffer + bytes_sent, 
                            byte_left,
                            MSG_DONTROUTE|MSG_NOSIGNAL|MSG_DONTWAIT);

#ifdef SO_NOSIGPIPE
	setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, olen);
    }
#endif

        UPNP_LOG_INFO(("sock %d, send returned %d\n", num_written));

        if( num_written == -1 )
        {
#ifdef SO_NOSIGPIPE
            setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, olen);
#endif
            UPNP_LOG_WARN(("sock %d, send returned -1\n", info->socket));
            return (int) num_written;
        }

        byte_left -= num_written;
        bytes_sent += num_written;
        if ( num_written >= 0 )
        {
            UPNP_LOG_INFO(("sock %d, buffer 0x%X, byte_left %d\n", info->socket, buffer, byte_left));
        }

    } // end while loop

     if( *timeoutSecs == BLOCKING_TIMOUT )
     {
    	 *timeoutSecs = 0;
     }

    // subtract time used for reading/writing
    if( *timeoutSecs != 0 )
    {
#ifdef STBS
        time_t actual_time;
        (void) gettimeofday( &timeOfDay, NULL );
        actual_time = timeOfDay.tv_sec;

        *timeoutSecs -= actual_time - start_time;
#else
        *timeoutSecs -= (int)(time( NULL ) - start_time);
#endif
    }

    return (int) bytes_sent;
}
/* NDS: WP 2470-2 End */

#if 0 /* WP 2470-2*/
/************************************************************************
*	Function :	sock_read_write
*
*	Parameters :
*		IN SOCKINFO *info ;	Socket Information Object
*		OUT char* buffer ;	Buffer to get data to or send data from 
*		IN size_t bufsize ;	Size of the buffer
*	    IN int *timeoutSecs ;	timeout value
*		INOUT xboolean bRead ;	Boolean value specifying read or write option
*
*	Description :	Receives or sends data. Also returns the time taken
*		to receive or send data.
*
*	Return :int ;
*		numBytes - On Success, no of bytes received or sent		
*		UPNP_E_TIMEDOUT - Timeout
*		UPNP_E_SOCKET_ERROR - Error on socket calls
*
*	Note :
************************************************************************/
static int
sock_read_write( IN SOCKINFO * info,
                 OUT char *buffer,
                 IN int bufsize,
                 IN int *timeoutSecs,
                 IN int bRead )
{
    int retCode;
    fd_set readSet;
    fd_set writeSet;
    struct timeval timeout;
    long numBytes;
#ifndef STBS
    time_t start_time = time( NULL );
#else
	time_t start_time;
#endif
    SOCKET sockfd = info->socket;
    long bytes_sent = 0,
         byte_left  = 0,
         num_written;
     int i=0;

    /* RMAC [WP2470-2] */
    DIAG_DECLARE_FUNCTION("sock_read_write");
    /* RMAC [WP2470-2] */

#ifdef STBS
    struct timeval timeOfDay;
    (void)gettimeofday(&timeOfDay, NULL);
    start_time = timeOfDay.tv_sec;
#else
    start_time = time(NULL);
#endif

    sockfd = info->socket;

    if( *timeoutSecs < 0 ) {
        UPNP_LOG_ERROR(("sock %d, timeoutSecs %d is less than  zero\n", info->socket, *timeoutSecs));
        return UPNP_E_TIMEDOUT;
    }
    
   if ( *timeoutSecs == 0 ) 
   {
        UPNP_LOG_WARN(("sock %d, timeoutSecs set to 99999s \n", info->socket));
       *timeoutSecs=99999;
    }

    UPNP_LOG_INFO((" sock %d, timeoutSecs %d\n", info->socket, *timeoutSecs));

    i=0;
    while(i < *timeoutSecs)
    {
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        FD_ZERO( &readSet );
        FD_ZERO( &writeSet );

        if( bRead ) 
        {
            FD_SET(sockfd, &readSet );
        } 
        else 
        {
            FD_SET(sockfd, &writeSet );
        }


        retCode = select( sockfd+1, 
                          &readSet, 
                          &writeSet, 
                          NULL, 
                          &timeout ); /* RMAC [WP2470-2] */

        if( get_gMServState()== FALSE )
        {
            return UPNP_E_CANCELED;
        }            
        

        if (retCode == 0)
        {
            UPNP_LOG_INFO(("sock %d, intermediate timeout \n", info->socket));
        }

        if( retCode == -1 ) 
        {
            if( errno == EINTR )
            {
                UPNP_LOG_INFO(("sock %d, EINTR\n", info->socket));
                continue;
            }
            UPNP_LOG_WARN(("sock %d, errno %d\n", info->socket, errno));
            return UPNP_E_SOCKET_ERROR; // error
        }
         
        if( retCode > 0 )
        {
            break;              // read or write
        }
    

        i++;        
    } /* loop for */
    
#ifdef SO_NOSIGPIPE
    {
	int old;
	int set = 1;
	socklen_t olen = sizeof(old);
	getsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, &olen);
	setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &set, sizeof(set));
#endif

    if( i >= *timeoutSecs) 
    {
        UPNP_LOG_WARN(("sock %d, timeout %d reached\n", info->socket, *timeoutSecs));
        return UPNP_E_TIMEDOUT;
    }        


    if( bRead ) 
    {
        FD_SET(sockfd, &readSet );
    } else {
        FD_SET(sockfd, &writeSet );
    }

    timeout.tv_sec = *timeoutSecs;
    timeout.tv_usec = 0;

    while( TRUE ) {
        if( *timeoutSecs == 0 ) {
            retCode = select( sockfd + 1, &readSet, &writeSet, 
                      NULL, NULL );
        } else {
            retCode = select( sockfd + 1, &readSet, &writeSet, 
                      NULL, &timeout );
        }

        if( retCode == 0 ) {
            return UPNP_E_TIMEDOUT;
        }
        if( retCode == -1 ) {
            if( errno == EINTR )
                continue;
            return UPNP_E_SOCKET_ERROR; // error
        } else {
            break;              // read or write
        }
    }

#ifdef SO_NOSIGPIPE
    {
	int old;
	int set = 1;
	socklen_t olen = sizeof(old);
	getsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, &olen);
	setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &set, sizeof(set));
#endif

    if( bRead ) {
        // read data
        numBytes = (long)recv( sockfd, buffer, (size_t)bufsize,MSG_NOSIGNAL);
    } else {
        byte_left = bufsize;
        bytes_sent = 0;
        while( byte_left > 0 ) {
            // write data
            num_written =
                send( sockfd, buffer + bytes_sent, byte_left,
                      MSG_DONTROUTE|MSG_NOSIGNAL);
            if( num_written == -1 ) {
#ifdef SO_NOSIGPIPE
	        setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, olen);
#endif
                return (int)num_written;
            }

            byte_left = byte_left - num_written;
            bytes_sent += num_written;
        }

        numBytes = bytes_sent;
    }

#ifdef SO_NOSIGPIPE
	setsockopt(sockfd, SOL_SOCKET, SO_NOSIGPIPE, &old, olen);
    }
#endif

    if( numBytes < 0 ) {
        return UPNP_E_SOCKET_ERROR;
    }
    // subtract time used for reading/writing
    if( *timeoutSecs != 0 )
    {
#ifdef STBS
        time_t actual_time;
        (void)gettimeofday(&timeOfDay, NULL);
        actual_time = timeOfDay.tv_sec;

        *timeoutSecs -= actual_time - start_time;
#else
        *timeoutSecs -= (int)(time( NULL ) - start_time);
#endif
    }

    return (int)numBytes;
}

/************************************************************************
*	Function :	sock_read
*
*	Parameters :
*		IN SOCKINFO *info ;	Socket Information Object
*		OUT char* buffer ;	Buffer to get data to  
*		IN size_t bufsize ;	Size of the buffer
*	    IN int *timeoutSecs ;	timeout value
*
*	Description :	Calls sock_read_write() for reading data on the 
*		socket
*
*	Return : int;
*		Values returned by sock_read_write() 
*
*	Note :
************************************************************************/
int
sock_read( IN SOCKINFO * info,
           OUT char *buffer,
           IN int bufsize,
           INOUT int *timeoutSecs )
{
    return sock_read_write( info, buffer, bufsize, timeoutSecs, TRUE );
}

/************************************************************************
*	Function :	sock_write
*
*	Parameters :
*		IN SOCKINFO *info ;	Socket Information Object
*		IN char* buffer ;	Buffer to send data from 
*		IN size_t bufsize ;	Size of the buffer
*	    IN int *timeoutSecs ;	timeout value
*
*	Description :	Calls sock_read_write() for writing data on the 
*		socket
*
*	Return : int;
*		sock_read_write()
*
*	Note :
************************************************************************/
int sock_write( IN SOCKINFO * info,
            IN const char *buffer,
            IN int bufsize,
            INOUT int *timeoutSecs )
{
    return sock_read_write( info, buffer, bufsize, timeoutSecs, FALSE );
}
#endif /* 0 WP2470-2 */ 


int sock_make_blocking(SOCKET sock)
{
#ifdef WIN32_OLD
	u_long val = 0;
	return ioctlsocket(sock, FIONBIO, &val);
#else
	int val;

	val = fcntl(sock, F_GETFL, 0);
	if (fcntl(sock, F_SETFL, val & ~O_NONBLOCK) == -1) {
		return -1;
	}
#endif
	return 0;
}


int sock_make_no_blocking(SOCKET sock)
{
#ifdef WIN32_OLD
	u_long val = 1;
	return ioctlsocket(sock, FIONBIO, &val);
#else /* WIN32_OLD */
	int val;

	val = fcntl(sock, F_GETFL, 0);
	if (fcntl(sock, F_SETFL, val | O_NONBLOCK) == -1) {
		return -1;
	}
#endif /* WIN32_OLD */
	return 0;
}

/* NDS CQ1182993 START */
int sock_await_close(SOCKINFO *info, int timeout_secs, int timeout_us)
{
	struct timeval tv;
	int retval;
	char dummy;

	tv.tv_sec = timeout_secs;
	tv.tv_usec = timeout_us;

	(void)sock_make_blocking(info->socket);

	/* shut down transmission path. */
	(void)shutdown(info->socket, SHUT_WR);

	setsockopt(info->socket, SOL_SOCKET, SO_RCVTIMEO, (char *)&tv,sizeof(struct timeval));

	retval = recv(info->socket, &dummy, sizeof(dummy), MSG_PEEK);

	return (retval);
}
/* NDS CQ1182993 END */


/* @} Sock */
