
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"

#include "socket.h"
#include "http_resp_export.h"
#include "http_socket.h"
#include "httpip.h"
#include "httpsm.h"

extern SOCKET_STATUS InitSecureSocket(SOCKET_OBJECT *socket_obj);
extern SOCKET_STATUS InitV4Socket(SOCKET_OBJECT *socket_obj);
extern SOCKET_STATUS InitV6Socket(SOCKET_OBJECT *socket_obj);
extern SOCKET_STATUS InitTreckSocket(SOCKET_OBJECT *socket_obj);
void ConvertSocketErrorToHttpError(SOCKET_ERROR_VALUE SocketError,HTT_RESULT *HttpError);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
extern BOOLEAN IsIpAddressAcquiredForInterface(NW_DEV_TYPE nw_dev_type);
#endif

/****************************************************************************
*
*  Function Name:  CreateHttpSocket
*  Description   :    initializes http socket and set all required socket option.
*  Parameters    :  http_sock_obj- HTTP_SOCKET_OBJECT
*  Returns       :SOCKET_STATUS
*
*****************************************************************************/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
SOCKET_STATUS CreateHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj, NW_DEV_TYPE *http_int_pref)
#else
SOCKET_STATUS CreateHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj)
#endif
{
    SOCKET_STATUS status = NOT_OK;

    do
    {
        if (NOT_OK == (status = InitializeHttpSocket(http_sock_obj)))
        {
            HTTPC_MSG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CreateHttpSocket",
                        "ERROR : InitializeHttpSocket Failed!"));
            break;
        }
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        if (NOT_OK == (status = SetHttpSocketOption(http_sock_obj, http_int_pref)))
#else
        if (NOT_OK == (status = SetHttpSocketOption(http_sock_obj)))
#endif            
        {
            HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CreateHttpSocket",
                        "ERROR : SetHttpSocketOption Failed!"));
            break;
        }

        http_sock_obj->close_sock_pending = TRUE;
    } while(FALSE);

    return (status);
}

/****************************************************************************
*
*  Function Name :  InitializeHttpSocket
*  Description      :  initializes the socket object based on socket type.
*                          based on socket type function pointers are assigned here.
*  Parameters      :  HTTP_SOCKET_OBJECT
*  Returns           :  SOCKET_STATUS
*
*****************************************************************************/
SOCKET_STATUS InitializeHttpSocket( HTTP_SOCKET_OBJECT *http_sock_obj)
{
    SOCKET_STATUS status        = NOT_OK;
    SOCKET_OBJECT *socket_obj   = &(http_sock_obj->socket_obj);

    socket_obj->socket_number           =   BAD_SOCKET;
    socket_obj->sec_sock_ref            =   NULL;
    socket_obj->last_error              =   0;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
    socket_obj->sock_bound_to_interface = INVALID_DEV; /*Initialise the socket to invalid dev, if bound to an interface, it will be replaced. See SetHttpSocketOption()*/
#endif

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitializeHttpSocket",
                "socket type = [%d]",socket_obj->socket_type));

    if (socket_obj->socket_type == SecureIPV4)
        status = InitSecureSocket(socket_obj);

/* ULive01731433 : Incase of PPP, we need to use Treck */
    #if !defined(CDI) || defined(CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE)
    else if (socket_obj->socket_type == TreckIPV4)
        status = InitTreckSocket(socket_obj);
    #endif

    #ifdef CDI
    else if (socket_obj->socket_type == LinuxIPV4)
        status = InitV4Socket(socket_obj);

    #ifdef ENABLE_IPV6_SUPPORT
    else if (socket_obj->socket_type == LinuxIPV6)
        status = InitV6Socket(socket_obj);
    #endif
    #endif


    else
    {
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitializeHttpSocket",
                    "ERROR : Unable to determine socket type"));
    }

    return status;

}



/****************************************************************************
*
*  Function Name:  ConnectHttpSocket
*  Description     :  connect the socket to the server.
*  Parameters     :  HTTP_SOCKET_OBJECT
*  Returns          :  SOCKET_STATUS
*
*****************************************************************************/
SOCKET_STATUS ConnectHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj)
{
    SOCKET_STATUS status = NOT_OK;
    SOCKET_OBJECT *sock_obj = &(http_sock_obj->socket_obj);

    if(NOT_OK == (status = sock_obj->ConnectSocket(sock_obj)))
    {
        status = sock_obj->GetLastSocketError(sock_obj);
    }

    if (sock_obj->IsSocketConnectionInProgress(sock_obj))
    {

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ConnectHttpSocket",
                    "sock_obj->last_error = [%d]  socket_no = %d",
                    sock_obj->last_error,
                    http_sock_obj->socket_obj.socket_number));

        /* default to persistent socket for normal socket type */
        http_sock_obj->close_sock_pending = FALSE;
        http_sock_obj->sock_connect_in_progress = TRUE;
        status = OK;
    }

    return status;
}
/****************************************************************************
*
*  Function Name:  DestroyHttpSocket
*  Description     :  Destroy the socket.
*  Parameters     :  HTTP_SOCKET_OBJECT
*  Returns          :  SOCKET_STATUS
*
*****************************************************************************/

SOCKET_STATUS DestroyHttpSocket(HTTP_SOCKET_OBJECT *http_sock_obj)
{
    SOCKET_STATUS status = NOT_OK;
    SOCKET_OBJECT *sock_obj = &(http_sock_obj->socket_obj);

    status = sock_obj->DestroySocket(sock_obj);
    return status;
}

/****************************************************************************
*
*  Function Name:  SetRecvBufferSize
*  Description   :    sets the size of SK_BUFF which tells the buffer upto which data can be filled
*                         without asking the sender to slowdown.
*  Parameters    :   HTTP_SOCKET_OBJECT
*  Returns       :     void
*
*****************************************************************************/
void SetRecvBufferSize(HTTP_SOCKET_OBJECT *http_sock_obj)
{
    http_sock_obj->socket_obj.sock_send_recv_buf_size = SOCKET_SK_BUFF_SIZE;

#ifdef CORE_IP_HTTP_STREAMING_SOCKET_BUFFER_SIZE
    if(TRUE == http_sock_obj->http_is_streaming_data)
    {
        http_sock_obj->socket_obj.sock_send_recv_buf_size = CORE_IP_HTTP_STREAMING_SOCKET_BUFFER_SIZE;
    }
#endif /*CORE_IP_HTTP_STREAMING_SOCKET_BUFFER_SIZE*/

}
/****************************************************************************
*
*  Function Name:  SetHttpSocketOption
*  Description   :    sets send buffer size,
*                         sets recv buffer size,
*                         make socket non-blocking
*                         make socket reusable
*
*
*  Parameters    : HTTP_SOCKET_OBJECT
*  Returns         : SOCKET_STATUS
*
*****************************************************************************/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
SOCKET_STATUS SetHttpSocketOption(HTTP_SOCKET_OBJECT *http_sock_obj, NW_DEV_TYPE *http_int_pref)
#else
SOCKET_STATUS SetHttpSocketOption(HTTP_SOCKET_OBJECT *http_sock_obj)
#endif
{
    SOCKET_STATUS status = OK;
    SOCKET_OBJECT *socket_obj = &(http_sock_obj->socket_obj);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    USHORT i =0;
    SOCKET_STATUS bind_status = NOT_OK;
#endif

    do {
#ifdef HTTP_OPTIMIZATION
        SetRecvBufferSize(http_sock_obj);
        if (NOT_OK == (status = socket_obj->SetSocketSendBufferSize(socket_obj)))
            break;
        if (NOT_OK == (status = socket_obj->SetSocketRecvBufferSize(socket_obj)))
            break;
        if (NOT_OK == (status = socket_obj->SetSocketTcpDelayedAckTime(socket_obj)))
            break;
        if (NOT_OK == (status = socket_obj->SetSocketTCPNoDelayOption(socket_obj)))
            break;
#endif
        if (NOT_OK == (status = socket_obj->MakeSocketReusable(socket_obj)))
            break;
        if (NOT_OK == (status = socket_obj->MakeSocketNonBlocking(socket_obj)))
            break;

    }while(FALSE);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

    /* If co-existence is enabled , determine if binding to socket is needed as per http_int_pref setting */
    if ((status != NOT_OK) && (IsCoexistenceEnabled() == TRUE) && (IsBindPreferenceSet(http_int_pref) == TRUE))
    {
        for (i=0; i< MAX_NUM_COEXISTING_INTERFACES ; i++)
        {
            if ((http_int_pref[i] < INVALID_DEV) && (IsIpAddressAcquiredForInterface(http_int_pref[i] == TRUE)) )
            {
                /*network preference is valid and available, so bind the socket to it and store the pref setting in the socket object variable*/
                if (OK == (bind_status = socket_obj->BindSocketToInterface(socket_obj,http_int_pref[i])))
                {
                    socket_obj->sock_bound_to_interface = http_int_pref[i];
                    break;
                }
            }
        }
        status = bind_status;
     }
#endif
    return status;
}

SOCKET_ERROR_VALUE ConvertLastErrorToSocketError(int last_err)
{
    SOCKET_ERROR_VALUE SocketErr = UNSPECIFIED_ERROR;
    switch (last_err)
    {
      case E_BADF:
      case E_FAULT:
      case E_NOTSOCK:
      case E_ISCONN:
      case E_CONNREFUSED:
      case E_ADDRINUSE:
      case E_AFNOSUPPORT:
      case E_ACCESS:
      case E_ADDRNOTAVAIL:
      case E_PPPNOTOPEN:
      case E_NETDOWN:
      case E_NOSERVERS:
      case E_NOTCONN:
      case E_TIMEDOUT:
      case E_NETUNREACH:
      case E_IFACECLOSED:
         SocketErr = CONNECTION_ERROR;
      break;
      case E_MFILE:
      case E_NOPKTS:
      case E_TNOSUPPORT:
          SocketErr = INTERNAL_ERROR;
          break;
      default:
          SocketErr = UNSPECIFIED_ERROR;
      break;
    }
    return SocketErr;
}
/******************************************************************************
 *
 *  Function Name : ProcSocketIfaceErr
 *  Description   : retrieves what kind of socket error has occurred, and
 *                      relinguishes socket if appropriate
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : HttpSession     HTTP_SESSION pointer
 *
 *  Output Params : none
 *
 *  Changes       :
 *  Returns       : SOCKET_STATUS
 *
 ******************************************************************************/
HTT_RESULT ProcessHttpSocketError(HTTP_SOCKET_OBJECT *http_sock_obj)
{

    HTT_RESULT              HttpError = HTT_UNSPECIFIED_ERROR;
    SOCKET_ERROR_VALUE      SocketError = 0 ;
    SOCKET_OBJECT           *sock_obj = NULL;
    int                     last_err = 0;

    if(http_sock_obj != NULL)
    {
        sock_obj = &(http_sock_obj->socket_obj);
        SocketError = sock_obj->GetSocketError(sock_obj);
        last_err = sock_obj->last_error;
    }
    else
    {
        last_err = IpGetLastError();
        SocketError = ConvertLastErrorToSocketError(last_err);
    }

    ConvertSocketErrorToHttpError(SocketError,&HttpError);


    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessHttpSocketError",
                "HttpError = %d last_err = %d",HttpError,last_err));

    SetExtendedError(FAULT_HTTP, (UBYTE)last_err);

    return HttpError;

}

void ConvertSocketErrorToHttpError(SOCKET_ERROR_VALUE SocketError,HTT_RESULT *HttpError)
{
    switch(SocketError)
    {
        case CONNECTION_ERROR:
            {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                if ((IsNetworkInterfaceDown(IP_IF_ETHERNET) == TRUE) && (IsNetworkInterfaceDown(IP_IF_WIFI) == TRUE)) 
#else
                if (IsNetworkInterfaceDown() == TRUE)
#endif                    
                {
                    *HttpError = HTT_IP_NETWORK_DOWN;     /* no IP Network connection  */
                }
                else
                {
                    *HttpError = HTT_SOCKET_CONNECTION_ERROR;
                }
                break;
            }
        case INTERNAL_ERROR:
            {
                *HttpError = HTT_NO_INTERNAL_RESOURCE;
            }
                break;

        case UNSPECIFIED_ERROR:
        default:
                *HttpError = HTT_UNSPECIFIED_ERROR;
            break;
    }

}




