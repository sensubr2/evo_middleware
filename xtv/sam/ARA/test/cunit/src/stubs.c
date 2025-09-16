/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
/* project include files */
#include "n3t008.h" 
#include "Xdebug_ng.h"
#include "xtvser_common.h"
#include "xtvfs_2_ara_api.h"

#include "stubs.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PDM_VERSION "1.0.1.5"
#define PDM_DISABLE_VERSION "1.0.0.1"

#ifdef XTVSER_VERSION_STRING
#undef XTVSER_VERSION_STRING
#define XTVSER_VERSION_STRING(component_str, version_str) ""
#endif

#ifdef XTVSER_CONFIG_PDM_ON
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_VERSION);
#else
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_DISABLE_VERSION);
#endif /* XTVSER_CONFIG_PDM_ON */

#define BUFFER_ALIGNMENT	 			512
#define CLIENT_REQ 512 

/*****************************************************************************\
  \Constants
\*****************************************************************************/
XLONG ErrArray[100] = { 0 };

char Buffer[1024 + CLIENT_REQ + BUFFER_ALIGNMENT];

/*****************************************************************************\
  \Variables
\*****************************************************************************/
#if 0
typedef XULONG		XCLIENT_ID;
#endif /* 0 */

XCLIENT_ID rcm_xclient_id;

XDEBUG_DEFINE_VAR(XUTL)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
/*===========================================================================*/
char *XTV_VER_VersionName(void)
{
	char *Kaeshu = "XTV_VER_001";
	return Kaeshu;
}

PUBFUNC void XQUOTA_ReceiveMessage(XMSG* msg)
{

}
                                                          
/*===========================================================================*/
NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number)
{
	*ird_serial_number = 1010101;
	return (0);
}

#if 0
int socket_stubs	(int socket_family, int socket_type, int protocol);
int send_stubs(int sockfd, const void *buf, int len, int flags);
int recv_stubs(int sockfd, void *buf, int len, int flags);
unsigned short htons_stubs ( unsigned short hostshort);
int inet_pton_stubs(int af, const char *src, void *dst);
int connect_stubs(int sockfd, const struct sockaddr *addr, int addrlen);
int close_stubs(int fd);
int listen_stubs(int sockfd, int backlog);
#endif /* 0 */


int socket_stubs	(int socket_family, int socket_type, int protocol)
{

	if( ErrArray[SOCKET_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[SOCKET_INDEX];
		return -1;
	}


}


int send_stubs(int sockfd, const void *buf, int len, int flags)
{

	if( ErrArray[SEND_INDEX] == 0 )
	{
		if(len == 608  )
		{
			memcpy(Buffer,buf,len);
		}
		errno = 0;
	
		return len;
	}
	else
	{
		errno = ErrArray[SEND_INDEX];
		return -1;
	}


}

int reset_stubsBuffer()
{
	memset(Buffer,0,(1024 + CLIENT_REQ + BUFFER_ALIGNMENT));

}


int recv_stubs(int sockfd, void *buf, int len, int flags)
{

	if( ErrArray[RECV_INDEX] == 0 )
	{
		client_request *tmpBuf;
		
		memcpy(buf,Buffer,len);

		
		memset(Buffer,0,(1024 + CLIENT_REQ + BUFFER_ALIGNMENT));
		errno = 0;

		return len;
	}
	else
	{
		if ( ErrArray[RECV_INDEX] == 2 )/*Receive data only err*/
		{
			if ( len != 608 )
			{	
				errno = ErrArray[RECV_INDEX];
				return -1;
			}
			else
			{
				memcpy(buf,Buffer,len);
				memset(Buffer,0,(1024 + CLIENT_REQ + BUFFER_ALIGNMENT));

				errno = 0;
				return len;
			}
		}
		else if( ErrArray[RECV_INDEX] == XTVFS_E_EOF )
		{
			if ( len == 608 )
			{	
				client_request *tmpBuf;
				
				memcpy(buf,Buffer,len);

				tmpBuf = buf;

				tmpBuf->creq.fdata.retval = XTVFS_E_EOF;
					
				memset(Buffer,0,(1024 + CLIENT_REQ + BUFFER_ALIGNMENT));
			}
			else
			{
				memcpy(buf,Buffer,len);
				memset(Buffer,0,(1024 + CLIENT_REQ + BUFFER_ALIGNMENT));
			}
	
			errno = 0;
			return len;
		}
		else
		{
			errno = ErrArray[RECV_INDEX];
			return -1;
		}
	}
}


unsigned short htons_stubs ( unsigned short hostshort)
{

	if( ErrArray[HTONS_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[HTONS_INDEX];
		return -1;
	}


}

int inet_pton_stubs(int af, const char *src, void *dst)
{

	if( ErrArray[INET_PTONS_INDEX] == 0 )
	{
		return 1;
	}
	else if( ErrArray[INET_PTONS_INDEX] == 1 )
	{
		errno = ErrArray[INET_PTONS_INDEX];
		return 0;
	}
	else
	{
		errno = ErrArray[INET_PTONS_INDEX];
		return -1;
	}


}

int connect_stubs(int sockfd, const struct sockaddr *addr, int addrlen)
{

	if( ErrArray[CONNECT_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[CONNECT_INDEX];
		return -1;
	}


}

int close_stubs(int fd)
{

	if( ErrArray[CLOSE_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[CLOSE_INDEX];
		return -1;
	}


}	

int setsockopt_stubs(int socket, int level, int option_name,
					const void *option_value, socklen_t option_len)
{

	if( ErrArray[SETSOCKOPT_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[SETSOCKOPT_INDEX];
		return -1;
	}


}


int accept_stubs(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{

	if( ErrArray[ACCEPT_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[ACCEPT_INDEX];
		return -1;
	}


}


int bind_stubs(int sockfd, const struct sockaddr *addr,
         socklen_t addrlen)
{

	if( ErrArray[BIND_INDEX] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[BIND_INDEX];
		return -1;
	}

}

int listen_stubs(int sockfd, int backlog)
{

	if( ErrArray[LISTEN_INDEX ] == 0 )
	{
		return 0;
	}
	else
	{
		errno = ErrArray[LISTEN_INDEX ];
		return -1;
	}

}

int Select_stubs(int nfds, void *readfds, void *writefds,
           void *exceptfds, struct timeval *timeout)
{

	if( ErrArray[SELECT_INDEX ] == 0 )
	{
		return 0;
	}
	else if ( ErrArray[SELECT_INDEX ] == 1 )
	{
		errno = ErrArray[SELECT_INDEX ];
		return -1;
	}
	else if ( ErrArray[SELECT_INDEX ] == 2 )
	{
		errno = ErrArray[SELECT_INDEX ];
		return 1;
	}

}

void Set_Stubs_error(int Index,int errNo )
{
	ErrArray[Index] = errNo;
}


/*SYSTEM_STATUS  APIRegisterCompXDebug ( char *pSegmentName, UBYTE *SegmentId, bool xcoreDBG,
                           uint32_t dummytag,void *dummyptr1,void *dummyptr2)	
{
	return OK;
}

int GetUserContext(void)
{
	unsigned long t;

	t = X_NDS_OS_Get_Task_Handle();
 	return t;
}int sendretval = 0;


void setsendparams( int retval, int errnumber)
{
	sendretval = retval;
	errno = errnumber;
	return 0;
}

void setrecvparams( int retval, int errnumber)
{
	recvretval = retval;
	errno = errnumber;
	return 0;
}

	int recvretval = 0;

int recv(int sockfd, void *buf, int len, int flags)
{
	if(recvretval == 0)
	{
		errno = 0;
		return len;
	}
	return recvretval;
}

int send(int sockfd, const void *buf, int len, int flags)
{
	if(sendretval == 0)
	{
		errno = 0;
		return len;
	}
	return sendretval;
	
}
int socket	(int socket_family, int socket_type, int protocol)
{
	return 0;
}

*/




