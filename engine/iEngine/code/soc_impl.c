/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTv Engine
*  Task/Module Name    :  iEngine Socket implementation.
*  File Name           :  soc_impl.c
*  Author              :  Amit Sharma
*  Originated          :  3rd Oct 2006
*  Description         :  This file contains common Socket implementation
*                         referenced in HTML and VM Engines.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   sujayb  $$Date:   Jun 08 2007 15:00:00  $
*
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#include "type.h"
#include "iengine.h"
#include "hditype.h"
#include "apitype.h"
#include "api_ieng.h"
#include "api_cmm.h"
#include "api_util.h"

#if API>=40
#include "xtvtypes.h"
#endif


/*extern void CoreDebug(const char *msg_str, ...);*/
#include "api_soc.h"

#ifdef FEATURE_IP_SUPPORT

/* Header files exclusive for sockets*/
#include "socket.h"
#include "apiofs.h"
#include "ucos.h"

#include "applog.h"

#ifdef FEATURE_SERVERSOCKET_SUPPORT
#include "apiinit.h"
#include "socket_async_interface.h"
#include "apievent.h"
#endif

extern OS_EVENT *APP_EV_QUEUE;
extern int SocketRegisterEvent(const int s,
                        const int event_flags,
                        const OS_EVENT *queue);

#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params) IENG_SOCKET_DBG(params)
#else
    #define IENG_DBG(params)
#endif

/************************************************************************/
/*             LOCAL CONSTANTS                                            */
/************************************************************************/
/*
    This is to make sure that the socket buffer size is well beyond
    what is reported to the application.
    (Ex: If defined as 4, then the reported buffer size = AvailableBufferSize/4 )
*/
#define WRITEBUFFER_RESERVE_RATIO (4)

/************************************************************************/
/*             LOCAL FUNCTIONS                                            */
/************************************************************************/


static STATUS ConnectNBSocket(SOCKET_SESSION_INFO *p_session, PSOCKADDR_IN addr, int interestedFlags);

#ifdef WIN32
extern void MakeBlocking(int socket);
#endif



/* These local functions maintains SocketID Linklist */
static SOCKET_ID_INFO *f_socketID_list = NULL;

static STATUS addSocket(TAG socketTAG );
static void removeSocket(TAG socketTAG );
static BOOLEAN isSocketIDExist(TAG socketTAG);

/*****************************************************************************

  Non API Prototypes.

**************************************************************************** */
/* Socket related datastructure */

static STATUS ConnectSocket(SOCKET_SESSION_INFO *p_session, PSOCKADDR_IN addr);
STATUS APISocket_ConvertStatusToSocketErrorCode(STATUS status);


/******************************************************************************
*Function    :   convertStatusToErrorCode
*
*Description :   Converts status returned by various APIs to Error code for
*                Sockets.
*
*Parameters  :
*    STATUS  :   IN :   native Socket reference
*
*Returns :
*    STATUS  :   OUT:   mapped Error code
*
*Note        :   Any Modification requires update in
*                the java.net.SocketException class Error code as well as
*                in jsSocImp.c file for Html/javaScript Socket implementation.
*
*IMPORTANT   :  This function must only be used for API calls not for local
*               procedures.
*               The Error and OK codes must be the same.
*
******************************************************************************/
STATUS APISocket_ConvertStatusToSocketErrorCode(STATUS status)
{
    STATUS retval;

    IENG_ENTRY_DBG(("APISocket_ConvertStatusToSocketErrorCode "));

    switch(status)
    {
        case E_NOERROR:  /* OK */
            retval = OK;
            break;

        case ILLEGAL_PARAMETER:
        case E_NOTSOCK:   /* invalid socket descriptor */
        case E_BADBAUD:   /* invalid baud rate */
        case E_BADDEVICE: /* invalid device type */
        case E_FAULT:     /* invalid parameter (pointer is 0) */
            retval = SOCKET_ERROR_INVALID_PARAM;
            break;

        case FEATURE_NOT_SUPPORTED:
        case E_AFNOSUPPORT: /* family not supported */
        case E_TNOSUPPORT:  /* type not supported (only SOCK_STREAM and SOCK_DGRAM are supported)   */
            retval = SOCKET_ERROR_FEATURE_NOT_SUPPORTED;
            break;

        case E_NETUNREACH: /* network unreachable (keep alive failed) */
        case E_NETDOWN:    /* network is down (send failed) */
            retval = SOCKET_ERROR_NO_NETWORK_CONN;
            break;

        case E_TIMEDOUT:  /* timeout */
            retval = SOCKET_ERROR_OPERATION_TIMEOUT;
            break;

        case E_BADCOMMNUM: /* invalid comm port number */
            retval = SOCKET_ERROR_PORT_NOT_AVALABLE;
            break;

        case E_ADDRNOTAVAIL: /* endpoint address not available */
        case E_DESTADDREQ:   /* destination address is required */
            retval = SOCKET_ERROR_UNKNOWN_HOST_ADDR;
            break;

        case E_NOTCONN:     /* socket is not connected */
        case E_ISCONN:      /* socket is already connected */
            retval = SOCKET_ERROR_CONNECT;
            break;

        case E_CONNREFUSED: /* endpoint refused connection */
            retval = SOCKET_ERROR_CONN_REFUSED;
            break;

        case E_NOPKTS:      /* out of memory (packets) */
        case SOCKET_NO_MEMORY:
            retval = SOCKET_NO_MEMORY;
            break;

        case SOCKET_ERROR_INVALID_OPERATION:
            retval = SOCKET_ERROR_INVALID_OPERATION;
            break;

        case SOCKET_ERROR_OPERATION_FAILED:
            retval = SOCKET_ERROR_OPERATION_FAILED;
            break;
        case E_INPROGRESS:
            retval = SOCKET_OPERATION_INPROGRESS;
            break;

        case ERROR:
        default:
            retval = SOCKET_ERROR_UNKNOWN; /* Error code must remain as ERROR */
            break;
    }

     IENG_DBG(("APISocket_ConvertStatusToSocketErrorCode -> status = %d, retval = 0x%x ", status, retval));


    IENG_EXIT_DBG(("APISocket_ConvertStatusToSocketErrorCode "));

    return retval;
}

/******************************************************************************
 * Function    : APISocket_Connect
 *
 * Description : This function creates socket and connect it to server.
 *
 * Parameters  :
 *             :   IN :   Socket reference
 *             :   IN :   host name
 *             :   IN :   port number
 *             :   IN :   connTimeOut (value in milliseconds)
 *
 *
 * Returns     : STATUS   :   OK or ERROR
 *
 * Note        : Unique SocketID is retrieved as p_session ptr and
 *               further referenced in subsequent operations.
 ******************************************************************************/
STATUS APISocket_Connect(TAG *socketID, UBYTE *hostname,
                         USHORT port, LONG connTimeOut)
{
    STATUS status  = SOCKET_NO_MEMORY;

    /* Internal data structure to keep Socket states */
    SOCKET_SESSION_INFO *p_session = NULL;
    NET_INFO dest_host_info        = {{0}, 0, NULL};

    /*Treck data structure exposed */
    struct sockaddr_in addr        = {0};
    PFHOSTENT host_entry           = NULL;

    IENG_ENTRY_DBG(("APISocket_Connect "));

    /* Assumed that host name is absolute form */
    memcpy(dest_host_info.host_id, hostname, MAX_DOMAIN_NAME_LEN);
    dest_host_info.port = port;

    /*
     * Relative hostname can contain port no etc
     * need to convert in absolute host name
     */
    dest_host_info.p_relativeUli =NULL;

    p_session = (SOCKET_SESSION_INFO*)IENG_MALLOC(sizeof(SOCKET_SESSION_INFO));

    if(p_session == NULL)
    {
        IENG_ERROR_DBG(("APISocket_Connect -> IENG_MALLOC failed ! "));
        return APISocket_ConvertStatusToSocketErrorCode(status);
    }

    memset((void*)p_session, 0, (size_t)sizeof(SOCKET_SESSION_INFO));

    /*
     * if timeOut value is 0 then it is a blocking
     * Socket for this timeOut operation.
     * i/p value in milliseconds, p_session->connect_time_out is
     * in microsecond.
     */
    p_session->connect_time_out = (connTimeOut*1000);
    p_session->read_time_out    = 0L;

    IENG_DBG(("APISocket_Connect -> p_session->sock_num = %d, p_session->connect_time_out = %ld",
              p_session->sock_num, p_session->connect_time_out ));

    /* Whether the Host name is resolved */
    host_entry = gethostbyname((PFCHAR)dest_host_info.host_id);

    /* host entry table available */
    if (host_entry != NULL )
    {
        addr.sin_family = AF_INET;
        addr.sin_port   = htons(dest_host_info.port);
        /* address already in network order */
        addr.sin_addr   = host_entry->ip_addr.s_un.s_addr;

        IENG_DBG(("APISocket_Connect ->  called gethostbyname host_id = %s, port = %d, h_name = %s ",
                dest_host_info.host_id, dest_host_info.port, host_entry->h_name));

        /* Get the Unique SocketID and connect to the host */
        status = ConnectSocket(p_session, &addr);

        IENG_DBG(("APISocket_Connect ->  called ConnectSocket, status = %d ", status));

    }
    else
    {
        IENG_DBG(("APISocket_Connect ->  status = E_DESTADDREQ, since host_entry == NULL" ));

        /* UnKnown Host Error : Host name is not resolved */
        status = E_DESTADDREQ;
    }

    if (status == OK)
    {
        /* Store the Session as a SocketID */
        *socketID = (TAG)p_session;

        /* Add SocketID to the List */
        status = addSocket(*socketID);
        if(status != OK)
        {
            IENG_ERROR_DBG(("APISocket_Connect -> addSocket failed ! "));

            /* Free the Socket related Info */
            IENG_FREE(p_session);
        }
    }
    else
    {
        IENG_ERROR_DBG(("APISocket_Connect -> ConnectSocket failed ! "));

        /* Free the Socket related Info */
        IENG_FREE(p_session);
    }

    IENG_EXIT_DBG(("APISocket_Connect "));

    return APISocket_ConvertStatusToSocketErrorCode(status);
}



/******************************************************************************
 * Function    : APINBSocket_Connect
 *
 * Description : This function creates Non Blocking socket and &
 *               registers for interested Event notifications.
 *
 * Parameters  :
 *             :   IN :   Socket reference
 *             :   IN :   host name
 *             :   IN :   port number
 *             :   IN :   Socket Object
 *             :   IN :   Interested flags
 *
 *
 * Returns     : STATUS   :   OK or ERROR
 *
 * Note        : Unique SocketID is retrieved as p_session ptr and
 *               further referenced in subsequent operations.
 ******************************************************************************/

STATUS APINBSocket_Connect(TAG *socketID, UBYTE *hostname,
                         USHORT port, ULONG sockObj, int interestedFlags )
{

   STATUS status  = SOCKET_NO_MEMORY;

    /* Internal data structure to keep Socket states */
    SOCKET_SESSION_INFO *p_session = NULL;
    NET_INFO dest_host_info        = {{0}, 0, NULL};

    /*Treck data structure exposed */
    struct sockaddr_in addr        = {0};
    PFHOSTENT host_entry           = NULL;

    IENG_ENTRY_DBG(("APINBSocket_Connect "));

    /* Assumed that host name is absolute form */
    memcpy(dest_host_info.host_id, hostname, MAX_DOMAIN_NAME_LEN);
    dest_host_info.port = port;

    /*
     * Relative hostname can contain port no etc
     * need to convert in absolute host name
     */
    dest_host_info.p_relativeUli = NULL;

    p_session = (SOCKET_SESSION_INFO*)IENG_MALLOC(sizeof(SOCKET_SESSION_INFO));
    if(p_session == NULL)
    {
        IENG_ERROR_DBG(("APINBSocket_Connect -> IENG_MALLOC failed ! "));

        /* SOCKET_NO_MEMORY: Free the Socket related Info */
        IENG_FREE(p_session);
        return APISocket_ConvertStatusToSocketErrorCode(status);
    }

    memset((void*)p_session, 0, (size_t)sizeof(SOCKET_SESSION_INFO));

    /* These are irrelevant for NBSocks.*/
    p_session->connect_time_out = 0;
    p_session->read_time_out    = 0L;

    IENG_DBG(("APISocket_Connect -> p_session->sock_num = %d, sockObj = %ld",
              p_session->sock_num, sockObj ));

    /* Store the socket object/instance for future refs & callbacks */
    p_session->sockObj = sockObj ;

    /* Whether the Host name is resolved */
    host_entry = gethostbyname((PFCHAR)dest_host_info.host_id);

    /* host entry table available */
    if (host_entry != NULL )
    {
        addr.sin_family = AF_INET;
        addr.sin_port   = htons(dest_host_info.port);
        /* address already in network order */
        addr.sin_addr   = host_entry->ip_addr.s_un.s_addr;

        IENG_DBG(("APINBSocket_Connect ->  called gethostbyname, host_id = %s, port = %d, h_name = %s ",
                dest_host_info.host_id, dest_host_info.port, host_entry->h_name));

        /* Get the Unique SocketID and connect to the host */
        status = ConnectNBSocket(p_session, &addr, interestedFlags);

        IENG_DBG(("APINBSocket_Connect ->  called ConnectSocket, status = %d ", status));
    }
    else
    {

        IENG_DBG(("APINBSocket_Connect ->  returning E_DESTADDREQ, since host_entry == NULL" ));

        /* UnKnown Host Error : Host name is not resolved */
        status = E_DESTADDREQ;
    }

    if (status == OK)
    {
        /* Store the Session as a SocketID */
        *socketID = (TAG)p_session;

        /* Add SocketID to the List */
        status = addSocket(*socketID);
        if(status != OK)
        {
            IENG_ERROR_DBG(("APINBSocket_Connect -> addSocket failed ! "));

            /* Free the Socket related Info */
            IENG_FREE(p_session);
        }
    }
    else
    {
        IENG_ERROR_DBG(("APISocket_Connect -> ConnectNBSocket failed ! "));

         /*Free the Socket related Info */
        IENG_FREE(p_session);
    }

    IENG_EXIT_DBG(("APINBSocket_Connect "));

    return APISocket_ConvertStatusToSocketErrorCode(status);

}


/******************************************************************************
 *
 * Function    : APISocket_Close
 *
 * Description : Release all related data structure to this socketID.
 *
 * Parameters  :
 *             : IN : Native Socket reference
                      boolean closeState
                      Integer socketID
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        :
 *
 ******************************************************************************/
STATUS APISocket_Close(TAG socketID, BOOLEAN closeState)
{
    /*
     * The boolean variable closeState is true if the close is called by malfunctioning.
     */
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;

    IENG_ENTRY_DBG(("APISocket_Close "));

    if (isSocketIDExist(socketID))
    {
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO *)socketID;

        IENG_DBG(("APISocket_Close -> calling closesocket, p_session->sock_num = %d ", p_session->sock_num));

        /* close normal socket  */
        (void)closesocket(p_session->sock_num);

        /* Remove from the List */
        removeSocket((TAG)socketID);

        status = OK;

        /*Free the SOCKET_SESSION_INFO p_session related data*/
        IENG_FREE((TAG)socketID);
    }
    else
    {
        IENG_ERROR_DBG(("APISocket_Close -> Socket does not exist ! "));
    }

    IENG_EXIT_DBG(("APISocket_Close "));

    return APISocket_ConvertStatusToSocketErrorCode(status);
}




/******************************************************************************
 *
 * Function    : APINBSocket_Close
 *
 * Description : Close the socket
 *
 * Parameters  :
 *             : IN : Native Socket reference
                      boolean closeState
                      Integer socketID
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        :
 *
 ******************************************************************************/
STATUS APINBSocket_Close(TAG socketID, BOOLEAN closeState)
{

    /*
     * The boolean variable closeState is true if the close is called by malfunctioning.
     */
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;

    IENG_ENTRY_DBG(("APINBSocket_Close "));

    if (isSocketIDExist(socketID))
    {
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO *)socketID;

        IENG_DBG(("APINBSocket_Close -> calling closesocket, p_session->sock_num = %d ", p_session->sock_num));

        /* close normal socket  */
        (void)closesocket(p_session->sock_num);

        /* Removing the socket from the list has to be done
            only after the callback is received Else the CLOSE_COMPLETE callback
            wont be passed to the application.
        */

        status = OK;
    }
    else
    {
        IENG_ERROR_DBG(("APINBSocket_Close -> Socket does not exist ! "));
    }


    IENG_EXIT_DBG(("APINBSocket_Close "));

    return APISocket_ConvertStatusToSocketErrorCode(status);

}

/******************************************************************************
 *
 * Function    : APINBSocket_Release
 *
 * Description : Release the socket related resources
 *
 * Parameters  :
 *             : IN : Native Socket reference
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        :
 *
 ******************************************************************************/
STATUS APINBSocket_Release(TAG socketID)
{

    /*
     * The boolean variable closeState is true if the close is called by malfunctioning.
     */
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;

    IENG_ENTRY_DBG(("APINBSocket_Release "));

    if (isSocketIDExist(socketID))
    {
         /* Remove from the List */
        removeSocket((TAG)socketID);

        status = OK;
        /*Free the SOCKET_SESSION_INFO p_session related data*/
        IENG_FREE((TAG)socketID);
    }
    else
    {
        IENG_ERROR_DBG(("APINBSocket_Release -> Socket does not exist ! "));
    }

    IENG_EXIT_DBG(("APINBSocket_Release "));

    return APISocket_ConvertStatusToSocketErrorCode(status);

}

/******************************************************************************
 *
 * Function    : APISocket_ReadBuff
 *
 * Description : Read the data from the network buffer.
 *
 * Parameters  : (String hostname,Integer address)
 *             : IN :   native Socket reference
 *                      readBuffLen  length of byte array to fill
 *                      socketID     Descriptor for this instance.
 *                      readBuff     array of bytes to fill
 *               OUT:   bytesRead    pointer to the value of read bytes.
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        :
 *
 ******************************************************************************/

STATUS APISocket_ReadBuff(TAG socketID, UBYTE *readBuff, USHORT readBuffLen, LONG *bytesRead)
{
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;
    SHORT  socket_api_status = 0;

    /* Variables used for time Out operation  */
    struct timeval timeout;
    fd_set fd_read, fd_write;

    /* Get the Socket Session data related to this SocketID */
    SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO*)socketID;

    IENG_ENTRY_DBG(("APISocket_ReadBuff "));

    p_session->buffer_ptr = readBuff;
    p_session->length     = readBuffLen;

    IENG_DBG(("APISocket_ReadBuff -> p_session->sock_num = %d, p_session->buffer_ptr = 0x%x,  p_session->length = %ld ",
            p_session->sock_num, p_session->buffer_ptr, p_session->length));


    if (isSocketIDExist(socketID) == FALSE)
    {
        IENG_ERROR_DBG(("APISocket_ReadBuff -> Socket does not exist ! "));

        /* SOCKET_ERROR_INVALID_OPERATION : Socket does not exists */
        return APISocket_ConvertStatusToSocketErrorCode(status);
    }

    /* Clearing any errors recorded before */
    IpClearLastError();



    /*
     * If timeout for read operation is specified (> 0) then use the Select() API
     * to check that data is available with in the timeout o.w. set Timeout error
     */
    if (p_session->read_time_out > 0)
    {

        /* Initialize the variables for Select operation */
        FD_ZERO(&fd_read);
        FD_ZERO(&fd_write);

        /*
         * Set the read flag to test whether the
         * Socket is ready for reading.
         */
        FD_SET(p_session->sock_num, &fd_read);

        /* Get the time out value in milliseconds */
        timeout.tv_sec  = 0L;
        timeout.tv_usec = p_session->read_time_out;

        IENG_DBG(("APISocket_ReadBuff -> calling select, p_session->sock_num = %d, p_session->read_time_out = %ld ",
                p_session->sock_num, p_session->read_time_out));


        /* Is Socket ready for reading with in time out value */
        socket_api_status = select (p_session->sock_num + 1, (fd_set *) &fd_read, (fd_set *) &fd_write, (fd_set *) 0, &timeout);

        /*
         * returns -ve value for error and 0 for time out.
         * +ve value if socket is ready for reading.
         */
        if (socket_api_status <= 0)
        {

            IENG_DBG(("APISocket_ReadBuff -> setting status = E_TIMEDOUT, select returned socket_api_status = %d  ", socket_api_status));

            /* Time out error */
            status = E_TIMEDOUT;

            return APISocket_ConvertStatusToSocketErrorCode(status);
        }

    }

    /*
     * Read the available data from network buffer
     * Last parameter is zero as no flag is set.
     */
    *bytesRead = recv(p_session->sock_num,
                     (PFCHAR)p_session->buffer_ptr,
                      (int)p_session->length,
                      0);


    IENG_DBG(("APISocket_ReadBuff -> called recv, p_session->sock_num = %d, Bytes read = %ld  ",
            p_session->sock_num, *bytesRead));

    /*
     *  The above call returns the number of bytes read by the
     *  socket layer (Connection based - TCP) and -1 for error.
     */

    if(*bytesRead == -1)
    {
        /* Get the last error code */
        status = IpGetLastError();

        IENG_DBG(("APISocket_ReadBuff -> called IpGetLastError, Bytes read == -1, status = %d  ", status ));


        /* If bytes read is -1 & error is IN_PROGRESS, its normal behaviour
            & hence this error shouldnt be thrown as an exception
        */
        if(status  == E_INPROGRESS)
        {
            status = E_NOERROR;
            *bytesRead = 0;
        }

    }
    else
    {
        status = OK;

    }

    IENG_EXIT_DBG(("APISocket_ReadBuff "));

    return APISocket_ConvertStatusToSocketErrorCode(status);
}


/******************************************************************************
*Function    :    APISocket_ReadAvailable
*
*Description :    To get the total available bytes to read.
*
*Parameters  :
*            :   IN :   socketID
*                OUT:   rdAvail    returns number of data available to read.
*Returns :
*               Zero means NO data is available for reading.
*               -1 as ERROR
*
*Note        :  The result of this call is not trusted one, as it depends
*               upon the availability of data at the time of call.
******************************************************************************/
STATUS APISocket_ReadAvailable(TAG socketID, ULONG *rdAvail)
 {
      STATUS status = SOCKET_ERROR_INVALID_OPERATION;
    SHORT  socket_api_status = 0;

    IENG_ENTRY_DBG(("APISocket_ReadAvailable "));

      if (isSocketIDExist(socketID))
      {
          /* Get the Socket Session data related to this SocketID */
          SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO*)socketID;

        socket_api_status = ioctlsocket(p_session->sock_num,
                               FIONREAD,
                               rdAvail);

        if(socket_api_status == 0)
          {
              status = OK;
        }
        else
        {
            status = ERROR;
          }

        IENG_DBG(("APISocket_ReadAvailable -> called ioctlsocket, p_session->sock_num = %d, socket_api_status = %d, status = %d  ",
                p_session->sock_num, socket_api_status, status ));

       }


    IENG_EXIT_DBG(("APISocket_ReadAvailable "));

       return status;
 }

/******************************************************************************
*Function    :    APISocket_GetWriteBufferLength
*
*Description :    To get the Socket buffer size for write operation
*
*Parameters  :
*            :   IN :   socketID
*                OUT:   writebuflen    returns number of Socket buffer size.
*Returns :
*               OK for successs, -1 as ERROR
*
******************************************************************************/
STATUS APISocket_GetWriteBufferLength(TAG socketID, unsigned char *sndbufval, int *sndbufvallen)
 {
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;
    SHORT  socket_api_status = 0;

    IENG_ENTRY_DBG(("APISocket_GetWriteBufferLength "));

      if (isSocketIDExist(socketID))
      {       
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO*)socketID;

        socket_api_status = getsockopt( p_session->sock_num, 
                                        SOL_SOCKET, 
                                        SO_SNDBUF,
                                        (PFCHAR)sndbufval,
                                        (PFINT)sndbufvallen );
        
        
        /* 
            This is to make sure that the socket buffer size is well beyond 
            what is reported to the application. 
        */
        *(int *)sndbufval = (*(int *)sndbufval) / WRITEBUFFER_RESERVE_RATIO;

        if(socket_api_status == 0)
        {
          status = OK;
        }
        else
        {
            status = ERROR;
        }

        IENG_DBG(("APISocket_GetWriteBufferLength -> called getsockopt, p_session->sock_num = %d, sndbufval = %d, status = %d  ",
                p_session->sock_num, *sndbufval, status ));
       }

    IENG_EXIT_DBG(("APISocket_GetWriteBufferLength "));

       return status;
 }

/******************************************************************************
*Function    :    APISocket_ReadSetSoTimeout
*
*Description :    To Set the time out for the read operation.
*
*Parameters  :
*            :   IN :   socketID
*                   :   rdTimeOutVal (value in milliseconds)
*Returns :
*               Zero means NO data is available for reading.
*               -1 as ERROR
*Note        :
*
******************************************************************************/
STATUS APISocket_ReadSetSoTimeout(TAG socketID, LONG rdTimeOutVal)
{
      STATUS status = SOCKET_ERROR_INVALID_OPERATION;

      IENG_ENTRY_DBG(("APISocket_ReadSetSoTimeout "));

      if (isSocketIDExist(socketID))
      {
          /* Get the Socket Session data related to this SocketID */
          SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO*)socketID;

          /*
           * Set the time out value for read operation.
           * i/p value in milliseconds, p_session->read_time_out is
           * in microsecond.
           */
          p_session->read_time_out = (rdTimeOutVal*1000);

          status = OK;

          IENG_DBG(("APISocket_ReadSetSoTimeout -> p_session->sock_num = %d, p_session->read_time_out = %ld, status = %d  ",
                    p_session->sock_num, p_session->read_time_out, status ));
      }

    IENG_EXIT_DBG(("APISocket_ReadSetSoTimeout "));

      return status;
}

/******************************************************************************
 * Function    :  APISocket_flush
 *
 * Description :  flush the buffer to network buffer.
 *
 * Parameters  :
 *             : IN :   native Socket reference
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        :
 *
 ******************************************************************************/
STATUS APISocket_flush(TAG socketID)
{
    STATUS status  = OK;

    IENG_ENTRY_DBG(("APISocket_flush "));

    status   = APISocket_ConvertStatusToSocketErrorCode(status);

    IENG_EXIT_DBG(("APISocket_flush "));

    /*  Auto flush */
     return  status;
}

/******************************************************************************
*Function    :   APISocket_WriteBuff
*
*Description :   Write data to the Socket.
*                Writes writeBuff[offSet] as the first byte and
*                writeBuff[offSet+writeBuffLen-1] as the last byte.
*
*Parameters  :
*            :   IN :   native Socket reference
*                       writeBuff  array of data to write.
*                       offSet     offset for first byte.
*                       writeLen   length up to which write.
*                       SocketID    Descriptor for Socket
*Returns :
*    STATUS  :   OK or ERROR
*
*Note        :
*
******************************************************************************/

STATUS APISocket_WriteBuff(TAG socketID, UBYTE *writeBuff, USHORT writeLen, LONG *bytesWritten)
{
    STATUS status       = SOCKET_ERROR_INVALID_OPERATION;

    /* Get the Socket Session data related to this SocketID */
    SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO*)socketID;

    IENG_ENTRY_DBG(("APISocket_WriteBuff "));

    p_session->buffer_ptr = (writeBuff);
    p_session->length     = writeLen ;

    if (isSocketIDExist(socketID) == FALSE)
    {
        IENG_ERROR_DBG(("APISocket_WriteBuff -> Socket does not exist ! "));

        /* SOCKET_ERROR_INVALID_OPERATION : Socket does not exists */
        return APISocket_ConvertStatusToSocketErrorCode(status);
    }

    /* Clearing any errors recorded before */
    IpClearLastError();

    IENG_DBG(("APISocket_WriteBuff -> p_session->sock_num = %d, p_session->buffer_ptr = 0x%x, p_session->length = %ld  ",
            p_session->sock_num, p_session->buffer_ptr, p_session->length ));

    /*
     * Send data via non-sec socket, internally this call takes
     * care of the internal buffer length and length of data to write.
     */
    *bytesWritten = send(p_session->sock_num, (PFCCHAR)p_session->buffer_ptr, (int)p_session->length, 0);

    IENG_DBG(("APISocket_WriteBuff -> called send, p_session->sock_num = %d, bytesWritten = %ld  ",
            p_session->sock_num, *bytesWritten ));

    /*CoreDebug(" IENG: Bytes written %d \n", *bytesWritten );*/

    /* send() API returns the number of bytes sent or -1 if any error */
    if (*bytesWritten == -1)
    {
         /* Get the last error code */
        status = IpGetLastError();

        IENG_DBG(("APISocket_WriteBuff -> called IpGetLastError, Bytes written == -1, status = %d  ", status ));

        /* If bytes read is -1 & error is IN_PROGRESS, its normal behaviour
            & hence this error shouldnt be thrown as an exception
        */
        if(status == E_INPROGRESS)
        {
            status = E_NOERROR;
            *bytesWritten = 0;
        }
    }
    else /* >= 0 is success */
    {
        status  = OK;
    }

    IENG_EXIT_DBG(("APISocket_WriteBuff "));

    return APISocket_ConvertStatusToSocketErrorCode(status);
}

/******************************************************************************
 *
 * Function    : APISocket_GetPeerPort
 *
 * Description : Gets the port number of the peer to which the socket is connected
 *
 * Parameters  : (Integer socketID, Integer buffer)
 *             : IN : Native Socket reference
 *             : OUT: Port number
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        : Port number in host byte order (Remote port)
 *
 *
 ******************************************************************************/
STATUS APISocket_GetPeerPort(TAG socketID, USHORT *remotePortNum)
{

    STATUS status = SOCKET_ERROR_INVALID_OPERATION;

    IENG_ENTRY_DBG(("APISocket_GetPeerPort "));

    if (isSocketIDExist(socketID))
    {
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO *)socketID;

        struct sockaddr_in addr        = {0};

        if(0 == IpGetPeerName(p_session->sock_num, (PSOCKADDR)&addr))
        {
            *remotePortNum = ntohs(addr.sin_port);
            status = OK;
        }
        else
        {
             /* invalid communication port number */
            status = E_BADCOMMNUM;
        }

    IENG_DBG(("APISocket_GetPeerPort -> called IpGetPeerName, p_session->sock_num = %d, remotePortNum = %ld, status = %d  ",
            p_session->sock_num, *remotePortNum, status ));

    }

    IENG_EXIT_DBG(("APISocket_GetPeerPort "));

    return APISocket_ConvertStatusToSocketErrorCode(status);
}

/******************************************************************************
 *
 * Function    : APISocket_GetLastError
 *
 * Description : Gets the last error that has occurred on a particular socket
 *
 * Parameters  :
 *             : IN : Native Socket reference
 *                    socketID
 *             : OUT: Error code
 *
 * Returns     : STATUS  :   OK
 *                           ERROR
 *
 ******************************************************************************/
STATUS APISocket_GetLastError(TAG socketID, USHORT *errorCode)
{
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;

    IENG_ENTRY_DBG(("APISocket_GetLastError "));

    if (isSocketIDExist(socketID))
    {
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO *)socketID;

        *errorCode = GetSocketError(p_session->sock_num);

        status = OK;

        IENG_DBG(("APISocket_GetLastError -> called GetSocketError, p_session->sock_num = %d, errorCode = %d, status = %d  ",
                p_session->sock_num, *errorCode, status ));
    }

    IENG_EXIT_DBG(("APISocket_GetLastError "));

     return APISocket_ConvertStatusToSocketErrorCode(status);
}

/******************************************************************************
 *
 * Function    : APISocket_GetLocalPort
 *
 * Description : Gets the local port number to which the socket is bound
 *
 * Parameters  :
 *             : IN : SocketID
 *             : OUT: Port number
 *
 * Returns     : STATUS  :   OK or ERROR
 *
 * Note        : Port number in host byte order
 *
 *
 ******************************************************************************/
STATUS APISocket_GetLocalPort(TAG socketID, USHORT *localPortNum)
{
    STATUS status = SOCKET_ERROR_INVALID_OPERATION;

    IENG_ENTRY_DBG(("APISocket_GetLocalPort "));

    if (isSocketIDExist(socketID))
    {
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO *)socketID;
        struct sockaddr_in addr        = {0};
        int  addrLen           = sizeof(struct sockaddr_in);

        if(0 == getsockname(p_session->sock_num, (PSOCKADDR)&addr, &addrLen))
        {
            *localPortNum = ntohs(addr.sin_port);
            status        = OK;
        }
        else
        {
            /* invalid communication port number */
            status = E_BADCOMMNUM;
        }

        IENG_DBG(("APISocket_GetLocalPort -> called getsockname, p_session->sock_num = %d, localPortNum = %d, status = %d  ",
                p_session->sock_num, *localPortNum, status ));
    }

    IENG_EXIT_DBG(("APISocket_GetLocalPort "));

    return APISocket_ConvertStatusToSocketErrorCode(status);
}
 /******************************************************************************
 *
 *  Function Name : ConnectSocket
 *  Description   : Create and connect a socket
 *  Context       :
 *  Input Params  : p_session    SOCKET_SESSION_INFO pointer
 *                  addr         pointer to socket address info
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/ERROR
 *
 ******************************************************************************/

static STATUS ConnectSocket(SOCKET_SESSION_INFO *p_session, PSOCKADDR_IN addr)
{
    /* type not supported (only SOCK_STREAM and SOCK_DGRAM are supported) */
    STATUS status = SOCKET_ERROR_OPERATION_FAILED;

    LINGER lingerParams = {0};
    const int option  = 1;
    int retSockOpt = 0;

    /*  To get the connect status */
    int getOption = 0;
    int getOption_ptr_size = sizeof(int);

    /* Set this value to 0 for blocking the socket */
    ULONG nonBlocking = 1;

    IENG_ENTRY_DBG(("ConnectSocket "));

    /* last param as IPPROTO_TCP to indicate TCP */
    p_session->sock_num = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (p_session->sock_num == INVALID_SOCKET)
    {
        IENG_ERROR_DBG(("ConnectSocket -> Socket creation Failed ! "));

        /* Socket is not available */
        return (status);
    }

    IENG_DBG(("ConnectSocket -> socket created = %d ",  p_session->sock_num));

#ifdef WIN32
    MakeBlocking(p_session->sock_num);
#endif


    /* default in case of error */
    p_session->close_sock_pending = TRUE;

    IENG_DBG(("ConnectSocket -> calling setsockopt for SO_LINGER "));

    /* enable reuse socket option - ignore any error returned */
        lingerParams.l_onoff = 1;
        lingerParams.l_linger = 0;
    retSockOpt = setsockopt(p_session->sock_num,
                 SOL_SOCKET,
                 SO_LINGER,
                 (PFCCHAR)&lingerParams, sizeof(lingerParams));

    if(retSockOpt != 0)
    {
        /* This is not an Error condition, So just warn & proceed */
        IENG_DBG(("ConnectSocket -> setsockopt for SO_LINGER Failed "));
    }

    IENG_DBG(("ConnectSocket -> calling setsockopt for SO_REUSESOCK "));

    retSockOpt = setsockopt(p_session->sock_num,
                    SOL_SOCKET,
                    SO_REUSESOCK,
                    (PFCCHAR)&option, sizeof(int));

    if(retSockOpt != 0)
    {
       /* This is not an Error condition, So just warn & proceed */
       IENG_DBG(("ConnectSocket -> setsockopt for SO_REUSESOCK Failed "));
    }

    /* If socket send buffer defined, use it, else defaulted to 8kb */
    #ifdef SOCKET_WRITE_BUFFER_LEN
    {
        int writebuffersize = SOCKET_WRITE_BUFFER_LEN;

        IENG_DBG(("ConnectSocket -> calling setsockopt for SO_SNDBUF, SOCKET_WRITE_BUFFER_LEN = %ld ", SOCKET_WRITE_BUFFER_LEN));

        /*Set write buffer size*/
        retSockOpt = setsockopt(p_session->sock_num,
                        SOL_SOCKET,
                        SO_SNDBUF,
                        (PFCCHAR)&writebuffersize, sizeof(int));
        if(retSockOpt != 0)
        {
           /* This is not an Error condition, So just warn & proceed */
           IENG_DBG(("ConnectSocket -> setsockopt for SO_SNDBUF Failed "));
        }
    }
    #endif /*SOCKET_WRITE_BUFFER_LEN*/
	#ifdef SOCKET_READ_BUFFER_SIZE 

		if( SOCKET_READ_BUFFER_SIZE != 0)
		{
			int readbuffersize = SOCKET_READ_BUFFER_SIZE;
			IENG_DBG(("ConnectSocket -> calling setsockopt for SO_RCVBUF, SOCKET_READ_BUFFER_SIZE = %ld ", SOCKET_READ_BUFFER_SIZE));

			retSockOpt = setsockopt(p_session->sock_num,
	                        SOL_SOCKET,
	                        SO_RCVBUF,
	                        (PFCCHAR)&readbuffersize, sizeof(int));
			if(retSockOpt != 0)
	        {
	           /* This is not an Error condition, So just warn & proceed */
	           IENG_DBG(("ConnectSocket -> setsockopt for SO_RCVBUF Failed "));
	        }


		}
		
	#endif


	#if defined(_DEBUG)
		{
		int readbufval = 0;
		int readbufvallen = sizeof(int);
		SHORT  socket_api_status = 0;
	
		socket_api_status = getsockopt( p_session->sock_num,
											 SOL_SOCKET,
											 SO_RCVBUF,
											(PFCHAR)&readbufval,
											(PFINT)&readbufvallen );
		IENG_DBG(("ConnectSocket -> getsockopt with SO_RCVBUF.socket_api_status = %d  readbufval = %d readbufvallen = %d\n", socket_api_status, readbufval, readbufvallen));

		}
	#endif
    
    /* Clearing any errors recorded before */
    IpClearLastError();

    /*
     * If Timeout value(value in milliseconds) for connect is > 0 then make
     * Socket nonblocking so that connect will return immediately and
     * use select() call to check whether the Socket is ready for writing.
     * getsockopt() call to check whether Connect operation is successful.
     * If Timeout value is zero then connect in Blocking mode.
     */
    if (p_session->connect_time_out > 0)
    {

        IENG_DBG(("ConnectSocket -> calling ioctlsocket for setting the socket in non-blocking mode "));

        /* Set socket to Non blocking mode */
        if (ioctlsocket(p_session->sock_num,
                        FIONBIO,
                        (unsigned long *)&nonBlocking) == 0)
        {
            int ret_conn = 0;

            IENG_DBG(("ConnectSocket -> calling connect, p_session->sock_num = %d ", p_session->sock_num));

            /*
             * As the Socket is set for non blocking it will
             * return immediately from connect call. further
             * the connection status is retrieved by IpGetLastError().
             */
            ret_conn = connect(p_session->sock_num,
                          (PCSOCKADDR)addr,
                          sizeof(struct sockaddr_in));

            if(ret_conn != 0)
            {
                status = IpGetLastError();

                IENG_DBG(("ConnectSocket -> called IpGetLastError, status = %d ", status));


                if ((status == E_INPROGRESS) || (status == E_NOERROR) || (status == E_INTR))
                {
                    status = OK;
                }
                else
                {
                    IENG_ERROR_DBG(("ConnectSocket -> Connect failed for p_session->sock_num = %d, status = %d ", p_session->sock_num, status));
                    closesocket(p_session->sock_num);
                    return (status);
                }
            }
            else
            {
                status = OK;
            }


            IENG_DBG(("ConnectSocket -> setting the socket in blocking mode "));

            /* Set socket to blocking mode */
            nonBlocking = 0;

            /* Proceed with blocking socket */
            if (ioctlsocket(p_session->sock_num,
                            FIONBIO,
                            (unsigned long *)&nonBlocking) != 0)
            {
                /* Operation failed */
                status =  SOCKET_ERROR_OPERATION_FAILED;

                IENG_ERROR_DBG(("ConnectSocket -> setting the socket in blocking mode, ioctlsocket failed  "));
            }

            if (status == OK)
            {
                int  socket_api_status = 0;

                /* Variables used for time Out operation  */
                struct timeval timeout;
                fd_set fd_read, fd_write, fd_exception;

                /* default to persistent socket for normal socket type */
                p_session->close_sock_pending = FALSE;

                /* initialize the variables for Select operation */
                FD_ZERO(&fd_read);
                FD_ZERO(&fd_write);
                FD_ZERO(&fd_exception);

                /*
                 * Set the write flag to test whether the
                 * Socket is ready for writing.
                 */
                FD_SET(p_session->sock_num, &fd_write);

                /* Get the time out value in milliseconds */
                timeout.tv_sec = 0L;
                timeout.tv_usec = p_session->connect_time_out;

                IENG_DBG(("ConnectSocket -> calling select, p_session->sock_num = %d, p_session->connect_time_out = %ld ",
                        p_session->sock_num , p_session->connect_time_out));

                /* Is Socket ready for writing with in time out value */
                socket_api_status = select (p_session->sock_num + 1, (fd_set *) &fd_read, (fd_set *) &fd_write, (fd_set *) &fd_exception, &timeout);

                /*
                 * returns -ve value for error and 0 for time out.
                 * +ve value if socket is ready for writing.
                 */
                if (socket_api_status <= 0)
                {

                   IENG_DBG(("ConnectSocket -> for p_session->sock_num = %d, select returned socket_api_status= %ld ",
                            p_session->sock_num , socket_api_status));

                    /* Time out error */
                    status = E_TIMEDOUT;
                }
                else
                {
                    /* socket option to get the connect status */
                    (void)getsockopt(p_session->sock_num,
                                     SOL_SOCKET,
                                     SO_ERROR,
                                     (PFCHAR)&getOption, (PFINT)&getOption_ptr_size);

                        IENG_DBG(("ConnectSocket -> called getsockopt, p_session->sock_num = %d, sgetOption= %ld ",
                                p_session->sock_num , getOption));

                    if ( getOption == E_NOERROR)
                    {
                       status = OK;
                    }
                    else
                    {
                       /* Get the last error code */
                       status = IpGetLastError();

                       IENG_DBG(("ConnectSocket ->getOption != E_NOERROR, called IpGetLastError, p_session->sock_num = %d, status= %ld ",
                                p_session->sock_num , status));


                    }
                }
            }
        }
        else
        {
             status = SOCKET_ERROR_OPERATION_FAILED;
             IENG_ERROR_DBG(("ConnectSocket -> p_session->sock_num = %d, ioctlsocket to set the socket in non-blocking mode failed ", p_session->sock_num));
        }
    }
    else
    {

        /* Set socket to blocking mode */
        nonBlocking = 0;

        IENG_DBG(("ConnectSocket -> p_session->sock_num = %d, called ioctlsocket to set the socket in blocking mode", p_session->sock_num));

        /* Set socket to blocking mode */
        if (ioctlsocket(p_session->sock_num,
                        FIONBIO,
                        (unsigned long *)&nonBlocking) == 0)
        {
            int ret_conn = 0;

            IENG_DBG(("ConnectSocket -> calling connect for  p_session->sock_num = %d ", p_session->sock_num));

            /* Call to Treak */
            ret_conn = connect(p_session->sock_num,
                          (PCSOCKADDR)addr,
                          sizeof(struct sockaddr_in));

            if(ret_conn != 0)
            {
                status = IpGetLastError();

                IENG_DBG(("ConnectSocket -> connect returned = %d, called IpGetLastError, p_session->sock_num = %d, status= %ld ",
                        ret_conn, p_session->sock_num , status));

                if ((status == E_INPROGRESS) || (status == E_NOERROR) || (status == E_INTR))
                {
                    status = OK;
                }
            }
            else
            {
                status = OK;

                IENG_DBG(("ConnectSocket -> connect succeeded "));
            }
        }
        else
        {
            status = SOCKET_ERROR_OPERATION_FAILED;
            IENG_ERROR_DBG(("ConnectSocket -> p_session->sock_num = %d, ioctlsocket to set the socket in blocking mode failed ",
                                p_session->sock_num));
        }
    }

    if (status != OK)
    {
        IENG_DBG(("ConnectSocket -> calling close for p_session->sock_num = %d, status = %d", p_session->sock_num, status));

       /*
        * If any error occurs close the open Socket.
        */
        closesocket(p_session->sock_num);
    }

    IENG_EXIT_DBG(("ConnectSocket "));

    return (status);
}


 /******************************************************************************
 *
 *  Function Name : ConnectNBSocket
 *  Description   : Create and initiate a Non blocking socket connect
 *  Context       :
 *  Input Params  : p_session    SOCKET_SESSION_INFO pointer
 *                  addr         pointer to socket address info
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK/ERROR
 *
 ******************************************************************************/
static STATUS ConnectNBSocket(SOCKET_SESSION_INFO *p_session, PSOCKADDR_IN addr, int interestedFlags)
{
    /* type not supported (only SOCK_STREAM and SOCK_DGRAM are supported) */
    STATUS status = SOCKET_ERROR_OPERATION_FAILED;

    LINGER lingerParams = {0};
    /* Reuse socket option */
    const int option  = 1;
    int retSockOpt = 0;

    /* Set this value to 0 for blocking the socket */
    ULONG nonBlocking = 1;

    IENG_ENTRY_DBG(("ConnectNBSocket "));

    /* last param as IPPROTO_TCP to indicate TCP */
    p_session->sock_num = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (p_session->sock_num == INVALID_SOCKET)
    {
        IENG_ERROR_DBG(("ConnectNBSocket -> Socket creation Failed ! "));
        /* Socket is not available */
        return (status);
    }

    IENG_DBG(("ConnectNBSocket -> socket created = %d ",  p_session->sock_num));

    /* default in case of error */
    p_session->close_sock_pending = TRUE;

    IENG_DBG(("ConnectNBSocket -> calling setsockopt for SO_REUSESOCK "));


    /* let socket be reused if in TWAIT state and run out of sockets   */
    retSockOpt = setsockopt(p_session->sock_num,
                    SOL_SOCKET,
                    SO_REUSESOCK,
                    (PFCCHAR)&option, sizeof(int));

    if(retSockOpt != 0)
    {
       /* This is not an Error condition, So just warn & proceed */
       IENG_DBG(("ConnectNBSocket -> setsockopt for SO_REUSESOCK Failed "));
    }


    IENG_DBG(("ConnectNBSocket -> calling setsockopt for SO_LINGER "));

    /* Set the linger option for immediate shutdown of the connection */
        lingerParams.l_onoff = 1;
        lingerParams.l_linger = 0;
    retSockOpt = setsockopt(p_session->sock_num,
                 SOL_SOCKET,
                 SO_LINGER,
                 (PFCCHAR)&lingerParams, sizeof(lingerParams));

    if(retSockOpt != 0)
    {
        /* This is not an Error condition, So just warn & proceed */
        IENG_DBG(("ConnectNBSocket -> setsockopt for SO_LINGER Failed "));
    }


    /* If socket send buffer defined, use it, else defaulted to 8kb */
    #ifdef SOCKET_WRITE_BUFFER_LEN
    {
        int writebuffersize = SOCKET_WRITE_BUFFER_LEN;

        IENG_DBG(("ConnectNBSocket -> calling setsockopt for SO_SNDBUF, SOCKET_WRITE_BUFFER_LEN = %ld ", SOCKET_WRITE_BUFFER_LEN));

        /*Set write buffer size*/
        retSockOpt = setsockopt(p_session->sock_num,
                        SOL_SOCKET,
                        SO_SNDBUF,
                        (PFCCHAR)&writebuffersize, sizeof(int));
        if(retSockOpt != 0)
        {
           /* This is not an Error condition, So just warn & proceed */
           IENG_DBG(("ConnectNBSocket -> setsockopt for SO_SNDBUF Failed "));
        }
    }
    #endif /*SOCKET_WRITE_BUFFER_LEN*/

#ifdef SOCKET_READ_BUFFER_SIZE 
	
	if( SOCKET_READ_BUFFER_SIZE != 0)
	{
		int readbuffersize = SOCKET_READ_BUFFER_SIZE;
		IENG_DBG(("ConnectSocket -> calling setsockopt for SO_RCVBUF, SOCKET_READ_BUFFER_SIZE = %ld ", SOCKET_READ_BUFFER_SIZE));

		retSockOpt = setsockopt(p_session->sock_num,
								SOL_SOCKET,
								SO_RCVBUF,
								(PFCCHAR)&readbuffersize, sizeof(int));
		if(retSockOpt != 0)
		{
		/* This is not an Error condition, So just warn & proceed */
		IENG_DBG(("ConnectSocket -> setsockopt for SO_RCVBUF Failed "));
		}
		
	}

#endif

#if defined(_DEBUG)
		{
		int readbufval = 0;
		int readbufvallen = sizeof(int);
		SHORT  socket_api_status = 0;
	
		socket_api_status = getsockopt( p_session->sock_num,
											 SOL_SOCKET,
											 SO_RCVBUF,
											(PFCHAR)&readbufval,
											(PFINT)&readbufvallen );
		IENG_DBG(("ConnectSocket -> getsockopt with SO_RCVBUF.socket_api_status = %d  readbufval = %d readbufvallen = %d\n", socket_api_status, readbufval, readbufvallen));

		}
#endif
    /* Clearing any errors recorded before */
    IpClearLastError();


    IENG_DBG(("ConnectNBSocket -> setting the socket in non-blocking mode "));

        /* Set socket to Non blocking mode */
    if (ioctlsocket(p_session->sock_num,
                    FIONBIO,
                    (unsigned long *)&nonBlocking) == 0)
    {
            int ret_conn = 0;

            IENG_DBG(("ConnectNBSocket -> calling SocketRegisterEvent,  p_session->sock_num = %d, interestedFlags = 0x%x ",
                    p_session->sock_num, interestedFlags));

            status = SocketRegisterEvent( p_session->sock_num, interestedFlags, APP_EV_QUEUE);
            if (status != OK)
            {

                IENG_ERROR_DBG(("ConnectNBSocket -> SocketRegisterEvent failed, status = %d ", status));

                /* Get errorCode so that we can store it for TM_SOCKET_ERROR */
                status = IpGetLastError();
            }

            IENG_DBG(("ConnectNBSocket -> calling connect, p_session->sock_num = %d ", p_session->sock_num));

            /*
             * As the Socket is set for non blocking it will
             * return immediately from connect call. further
             * the connection status is retrieved by IpGetLastError().
             */
            ret_conn = connect(p_session->sock_num,
                          (PCSOCKADDR)addr,
                          sizeof(struct sockaddr_in));

            if(ret_conn != 0)
            {
                status = IpGetLastError();

                IENG_DBG(("ConnectNBSocket -> connect returned = %d, called IpGetLastError, p_session->sock_num = %d, status= %ld ",
                        ret_conn, p_session->sock_num , status));

                if ((status == E_INPROGRESS) || (status == E_NOERROR) || (status == E_INTR))
                {
                    status = E_NOERROR;
                }
            }
            else
            {
                IENG_DBG(("ConnectNBSocket -> connect succeeded "));
                status = OK;
            }
        }
        else
        {

            IENG_ERROR_DBG(("ConnectNBSocket -> p_session->sock_num = %d, ioctlsocket to set the socket in non-blocking mode failed ",
                                p_session->sock_num));
            status = SOCKET_ERROR_OPERATION_FAILED;
        }

        if (status != OK && ((status != E_INPROGRESS) && (status != E_NOERROR)) )
        {
            IENG_DBG(("ConnectNBSocket -> closing socket, p_session->sock_num = %d, status = %d ", p_session->sock_num, status));

           /*
            * If any error occurs close the open Socket.
            */
            closesocket(p_session->sock_num);
        }

    IENG_EXIT_DBG(("ConnectNBSocket "));

    return (status);
}



/************************************************************************/
/*                                                                      */
/************************************************************************/
           /* InetSocketAddress class calls*/
/************************************************************************/
/*                                                                      */
/************************************************************************/
/******************************************************************************
 * Function     : APISocket_GetAddrsByName
 *
 * Description  : Resolves the given hostname to IP in long format
 *
 * Parameters   : (String hostname,Integer address)
 *              : IN : Socket handle
 *              : OUT: IP address in long format
 *
 * Returns      : STATUS  :   OK or ERROR
 *
 * Note         : Address is in host byte order
 *
 *
 ******************************************************************************/
 STATUS APISocket_GetAddrsByName(UBYTE *hostname, ULONG *address)
 {
     /* Network is not available Default status */
     STATUS status = E_NETDOWN;

     PFHOSTENT host_entry = NULL;
     NET_INFO p_dest_host = {{0}, 0, NULL};

    IENG_ENTRY_DBG(("APISocket_GetAddrsByName "));

     /*
      * Here we are assuming that host name is proper like "x.x.x.x" or nds.com
      * other wise we need to parse the p_relativeUli by using the ResolvePathString if required
      */

     memcpy(p_dest_host.host_id, hostname, MAX_DOMAIN_NAME_LEN);
     p_dest_host.p_relativeUli = NULL;

     /* Whether the host name is resolved */
     host_entry = gethostbyname((PFCHAR)p_dest_host.host_id);

     /* host entry table available, address resolved */
     if (host_entry != NULL )
     {

        IENG_DBG(("APISocket_GetAddrsByName ->  called gethostbyname, status = %d, host_entry = 0x%x, h_name = %s,  host_id = %s, port = %d ",
                status, host_entry, host_entry->h_name, p_dest_host.host_id, p_dest_host.port));

        /* address is in network order */
        *address = ntohl(host_entry->ip_addr.s_un.s_addr);

        if (*address != 0)
        {
            status = OK;
        }
        else
        {
            /* UnKnown Host Error */
            status = E_DESTADDREQ;
        }

     }
     else
     {
        /* UnKnown Host Error */
        status = E_DESTADDREQ;
         /*
          * If host name is not resolved the address need to initialize to zero.
          */
        *address = 0;
     }

    IENG_DBG(("APISocket_GetAddrsByName ->  status = %d", status));

    IENG_EXIT_DBG(("APISocket_GetAddrsByName "));

     return APISocket_ConvertStatusToSocketErrorCode(status);

 }

/*************************************************************************************/

/***********************************************************************************************/

/* Socket ID List maintained for keeping track of number of Socket Created so far.            */

/***********************************************************************************************/
static STATUS addSocket(TAG socketTAG )
{
    /* Adds the SocketID in the linked list. */

    STATUS          status = SOCKET_NO_MEMORY;
    SOCKET_ID_INFO  *socket_info;

    IENG_ENTRY_DBG(("addSocket "));

    if(socketTAG != NULL)
    {
    socket_info = (SOCKET_ID_INFO *)IENG_MALLOC(sizeof(SOCKET_ID_INFO));

        if(socket_info != NULL)
    {
        status = OK;
        socket_info->socketTAG = socketTAG;

        if(f_socketID_list == NULL)
        {
            /* first node */
            f_socketID_list = socket_info;
            socket_info->next = NULL;
        }
        else
        {
            socket_info->next = f_socketID_list;
            f_socketID_list = socket_info;
        }
    }
    }

    IENG_EXIT_DBG(("addSocket "));

    return status;
}

static void removeSocket(TAG socketTAG)
{
    /* removes the socket object from the linked list. */

    SOCKET_ID_INFO *temp_socket_info = NULL, *prev_socket_info = NULL;

    IENG_ENTRY_DBG(("removeSocket "));

    if((socketTAG != NULL) && (f_socketID_list != NULL))
    {
        if (f_socketID_list->socketTAG == socketTAG)
        {
            /* if first socket object to be deleted*/
            temp_socket_info = f_socketID_list->next;
            /*CoreDebug(" --- Removed %x node ", f_socketID_list);*/

            IENG_FREE(f_socketID_list);
            f_socketID_list = temp_socket_info;
        }
        else
        {
			prev_socket_info = f_socketID_list;
            temp_socket_info = f_socketID_list->next;
            while (temp_socket_info != NULL)
            {
                if(temp_socket_info->socketTAG == socketTAG)
                {
                    prev_socket_info->next = temp_socket_info->next;

                    /*CoreDebug(" --- Removed %x node ", temp_socket_info);*/

                    IENG_FREE(temp_socket_info);
                    break;
                }
                prev_socket_info = temp_socket_info;
                temp_socket_info = temp_socket_info->next;
            }
        }
    }

    IENG_EXIT_DBG(("removeSocket "));
}


/************************************************************************/

ULONG APINBSocket_GetSocketObject(int sockNum)
{


    SOCKET_ID_INFO *pSockIDNode = f_socketID_list;
    int found= 0;

    IENG_ENTRY_DBG(("APINBSocket_GetSocketObject "));

    /* Find the linked list entry that relates to this file */

    while (pSockIDNode != NULL)
    {
        if (((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->sock_num== sockNum)
        {
            found = 1 ;
            break;  /* from while */
        }
        pSockIDNode = pSockIDNode->next;
    }

    if(found)
    {
        IENG_EXIT_DBG(("APINBSocket_GetSocketObject "));
        return ((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->sockObj;
    }
    else
    {
        IENG_DBG(("APINBSocket_GetSocketObject -> Object not found for sockNum = %d ", sockNum));

        IENG_EXIT_DBG(("APINBSocket_GetSocketObject "));
        return -1;
    }

 }

/************************************************************************/

STATUS APINBSocket_GetSocketErrorCode(ULONG sockObj)
{



    SOCKET_ID_INFO *pSockIDNode = f_socketID_list;
    int found= 0;

    IENG_ENTRY_DBG(("APINBSocket_GetSocketErrorCode "));

    /* Find the linked list entry that relates to this file */
    while (pSockIDNode != NULL)
    {
        if (((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->sockObj== sockObj)
        {
            found =1 ;
            break;  /* from while */
        }
        pSockIDNode = pSockIDNode->next;
    }

    if(found)
    {
        IENG_EXIT_DBG(("APINBSocket_GetSocketErrorCode "));
        return ((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->last_error;
    }
    else
    {
       IENG_DBG(("APINBSocket_GetSocketObject -> Entry not found for sockObj = %ld ", sockObj));

       IENG_EXIT_DBG(("APINBSocket_GetSocketErrorCode "));
       return 0;
    }


}
/************************************************************************/

void  APINBSocket_UpdatethelastError (ULONG sockObj, int errcode)
{



    SOCKET_ID_INFO *pSockIDNode = f_socketID_list;
    int found= 0;

    IENG_ENTRY_DBG(("APINBSocket_UpdatethelastError "));

    /* Find the linked list entry that relates to this file */
    while (pSockIDNode != NULL)
    {
        if (((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->sockObj== sockObj)
        {
            found =1 ;
            break;  /* from while */
        }
        pSockIDNode = pSockIDNode->next;
    }

    if(found)   ((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->last_error = errcode;
    else        ((SOCKET_SESSION_INFO *)pSockIDNode->socketTAG)->last_error =0;

/*    IENG_DBG(("APINBSocket_UpdatethelastError -> sockObj = %ld, errcode = %ld ", sockObj, errcode)); */

    IENG_EXIT_DBG(("APINBSocket_UpdatethelastError "));

}


/************************************************************************/

/* Is socketTAG in the List  */
static BOOLEAN isSocketIDExist( TAG socketTAG )
{
    BOOLEAN isSocketTAGValid = FALSE;
    SOCKET_ID_INFO *item = f_socketID_list;

    while(item != NULL)
    {
        if((ULONG)(item->socketTAG) == (ULONG)socketTAG)
        {
            isSocketTAGValid = TRUE;
            break;
        }
        item = item->next;
    }

    return isSocketTAGValid;
}

/************************************************************************/
/*                Platform Calls                                        */
/************************************************************************/
/******************************************************************************
 *
 *  Function Name : CloseAllSockets
 *
 *  Description   : All open sockets are closed and a failure response is sent
 *                  the session state.
 *  Context       :
 *                  Input Params  : none
 *
 *                  Output Params : none
 *  Returns       : void
 *  Note          : All the open instances need to be close and memory is
 *                  must be free before exiting from engine.
 ******************************************************************************/
void APISocket_CloseAll(void)
{
    SOCKET_ID_INFO  *tmp_socket_info = f_socketID_list;

    IENG_ENTRY_DBG(("APISocket_CloseAll "));

    if ( tmp_socket_info != NULL ) 
    {
        while( tmp_socket_info != NULL )
        {

            APISocket_Close((TAG)tmp_socket_info->socketTAG,TRUE);

            if (tmp_socket_info == NULL)
            {
                break;
            }

            tmp_socket_info = tmp_socket_info->next;
        }

        tmp_socket_info = NULL;
    }

    IENG_DBG(("APISocket_CloseAll -> finished calling APISocket_Close, f_socketID_list = 0x%x", f_socketID_list));

    IENG_EXIT_DBG(("APISocket_CloseAll "));
}
/************************************************************************/

#ifdef FEATURE_SERVERSOCKET_SUPPORT

static void CBServerSocket(LONG sock_num, LONG flags)
{
	SOCKET_SESSION_INFO *p_session = NULL;
	TAG client_tag = 0;
	
	p_session = (SOCKET_SESSION_INFO*)IENG_MALLOC(sizeof(SOCKET_SESSION_INFO));
	
	if(p_session == NULL)
	{
		IENG_ERROR_DBG(("CBServerSocket -> IENG_MALLOC failed ! "));
		return;
	}

	memset((void*)p_session, 0, (size_t)sizeof(SOCKET_SESSION_INFO));

	p_session->sock_num = sock_num;

	client_tag = (TAG)p_session;

	/* Add SocketID to the List */
    if(addSocket(client_tag) != OK)
    {
        IENG_ERROR_DBG(("APISocket_Connect -> addSocket failed ! "));

        /* Free the Socket related Info */
        IENG_FREE(p_session);
    }
	else
	{
		APISendSelfEvent(EV_SOCKET_ACCEPT,&client_tag,sizeof(client_tag));
	}
	
	return;

}

TAG APIServerSocket_Create(int port_num)
{
	LONG listen_socket = -1;
	struct sockaddr_in RecvAddr;
	int port = DEFAULT_PORT;

	TAG server_socket_tag = 0;

	SOCKET_SESSION_INFO *p_session = NULL;

	listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); /* Open a socket */

    if (listen_socket <0 ) {
        IENG_ERROR_DBG(("APIServerSocket_Create: Error Opening socket: Error\n"));
        return server_socket_tag;
    }

	if(port_num != 0)
		port = port_num;

	RecvAddr.sin_family = AF_INET;
	RecvAddr.sin_port = htons(port);
    RecvAddr.sin_addr = INADDR_ANY;


	if(bind(listen_socket, (struct sockaddr *)&RecvAddr, sizeof(RecvAddr)) < 0)
	{
		 IENG_ERROR_DBG(("APIServerSocket_Create: bind() failed \n"));
		 closesocket(listen_socket);
		return server_socket_tag;
	}


	p_session = (SOCKET_SESSION_INFO*)IENG_MALLOC(sizeof(SOCKET_SESSION_INFO));

    if(p_session == NULL)
    {
        IENG_ERROR_DBG(("APIServerSocket_Create -> IENG_MALLOC failed ! "));
		closesocket(listen_socket);
        return server_socket_tag;
    }

    memset((void*)p_session, 0, (size_t)sizeof(SOCKET_SESSION_INFO));	

	p_session->sock_num = listen_socket;

	server_socket_tag = (TAG)p_session;
	
	
	if(addSocket(server_socket_tag) != OK)
	{
	    IENG_ERROR_DBG(("APIServerSocket_Create -> addSocket failed ! "));

	    /* Free the Socket related Info */
	    IENG_FREE(p_session);

		server_socket_tag = 0;
		
	}

	return server_socket_tag;
}



STATUS APIServerSocket_Accept(TAG server_socket)
{
	STATUS accept_return_status = OK;
	ACCEPT_ASYNC_STATUS acc_status = ACCEPT_ASYNC_NOT_OK;

	SOCKET_SESSION_INFO *p_server_session = (SOCKET_SESSION_INFO *)server_socket;

	listen(p_server_session->sock_num, 5);

	acc_status = accept_async(p_server_session->sock_num, (fp_observer_callback)&CBServerSocket);
	
	if(acc_status != ACCEPT_ASYNC_OK)
		accept_return_status = ERROR;

	IENG_DBG(("APIServerSocket_Accept accept_return_status = %d\n", accept_return_status));

	return accept_return_status;
	
}


STATUS APIServerSocket_Close(TAG server_socket)
{
	STATUS status = OK;
	if (isSocketIDExist(server_socket))
    {
        /* Get the Socket Session data related to this SocketID */
        SOCKET_SESSION_INFO *p_session = (SOCKET_SESSION_INFO *)server_socket;

        /* close normal socket  */
        (void)closesocket(p_session->sock_num);
        //async_close(p_session->sock_num); todo 

        /* Remove from the List */
        removeSocket((TAG)server_socket);

        status = OK;

        /*Free the SOCKET_SESSION_INFO p_session related data*/
        IENG_FREE((TAG)server_socket);
    }
    else
    {
        IENG_ERROR_DBG(("APIServerSocket_Close -> Socket does not exist ! "));
    }

    return status;
}


#endif

#else

 STATUS APISocket_CreateByHostName(TAG *socketID,UBYTE *hostname , USHORT port) { return ERROR; }
 STATUS APISocket_Connect(TAG *socketID, UBYTE *hostname, USHORT port, LONG timeOut) { /*CoreDebug("STUBBED APISocket_Connect called ! ");*/ return ERROR; }
 STATUS APISocket_Close(TAG socketID, BOOLEAN closeState) { return ERROR; }
 STATUS APISocket_ReadBuff(TAG socketID, UBYTE *readBuff, USHORT readBuffLen, LONG *bytesRead) { return ERROR; }
 STATUS APISocket_ReadAvailable(TAG socketID, ULONG *rdAvail) { return ERROR;}
 STATUS APISocket_ReadSetSoTimeout(TAG socketID, LONG timeOutVal) { return ERROR;}
 STATUS APISocket_flush(TAG socketID) { return ERROR;}
 STATUS APISocket_WriteBuff(TAG socketID, UBYTE *writeBuff, USHORT writeLen, LONG *bytesWritten) { return ERROR; }
 STATUS APISocket_GetWriteBufferLength(TAG socketID, unsigned char *sndbufval, int *sndbufvallen) { return ERROR; }
 void   APISocket_CloseAll(void) {}

/* These functions are used in the InetSocketAddress.java native calls and Socket JavaScript Objects */

 STATUS APISocket_GetAddrsByName(UBYTE *hostname, ULONG *address) { return ERROR; }
 STATUS APISocket_GetLastError(TAG socketID, USHORT *errorCode) { return ERROR; }
 STATUS APISocket_GetPeerPort(TAG socketID, USHORT *remotePortNum) { return ERROR; }
 STATUS APISocket_GetLocalPort(TAG socketID, USHORT *localPortNum) { return ERROR; }
 STATUS APISocket_ConvertStatusToSocketErrorCode(STATUS status) { return ERROR; }

/* Non-Blocking related APIs */
 STATUS APINBSocket_Connect(TAG *socketID, UBYTE *hostname, USHORT port, ULONG Sockobj, int iInterested_Flags) { return ERROR; }
 STATUS APINBSocket_Close(TAG socketID, BOOLEAN closeState) { return ERROR; }
 STATUS APINBSocket_Release(TAG socketID) { return ERROR; }
 STATUS APINBSocket_GetSocketErrorCode(ULONG sockObj) { return ERROR; }
 ULONG  APINBSocket_GetSocketObject(int sockNum) { return ERROR; }
 void   APINBSocket_UpdatethelastError (ULONG sockObj, int errcode) {}

#endif /* FEATURE_IP_SUPPORT */



