/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without whose
*  prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE X
*  Task/Module Name    :  CA Interface
*  File Name           :  CA_COMMS.c
*  Author              :  Bernard Wozny
*  Originated          :  January 2000
*
*  Description         :  CA communications interface routines.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*   02.01.96 - v1.0     Initial version.
*
*  $Revision:   1.21  $$Author:   ravis  $$Date:   Jun 07 2007 11:08:06  $
*
******************************************************************************/

/*lint -w0 */
/* ANSI includes */
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"
#include "apicagen.h"

/* Intermodule includes */
#include "_n3t008.h"
#include "n3t009.h"

/* Intramodule includes */
#include "ca_core.h"
#include "coredbg.h"
/*
 * This is needed for the moment, as Treck is not part of the Core 3.5 code,
 * and the EXTENDED CALLBACK code can use the IP stck.
 *
 * The IP stack appears to need some further work before it will link
 * with Core 3.5.
 *
 * Once the IP stack links (and runs?) with Core 3.5, remove this define
 * and all will be hunky-dory. Failure to do so will result in a number
 * of the IP stack functions being multiply defined.
 *
 * IPW 8/11/2001
 */

#define EXTENDED_RETURN_PATH
#include "n3t002.h"
#include "ca_stubs.h"

#include "coresock.h"
#include "ca_diags.h"

/* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
/*
    Uncomment this to get the debug output.

extern void debug_error(const char *string, int type, unsigned long val1, unsigned long val2);
*/
#define debug_error(a,b,c,d)

#ifdef XTRA_CA_DEBUG
/*
 * Don't really want to have to define both on the command line.
 */

#define CB_FLOW_CONTROL
#endif

#ifdef CA_DEBUG
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>


#define NUM_BUFFERS 10
#define STR_BUFFER_LEN 80
#endif


#ifdef EXTENDED_RETURN_PATH
static CBS_STATUS GetReturnBackStatus (USHORT cb_status);
static USHORT ExpandText(char *outbuf, BYTE *cur_txt, char *username, char *password);
#endif

/*lint +w3 */

/*******************************************************************************
 *
 *  Function Name : CaDebugPrintLine
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
/*
 * The supplied verifier appears to be a debug build.
 */
/* #define CA_DEBUG *//* this to be defined on build command line ONLY */

#ifdef CA_DEBUG
#if 0
STATUS CaDebugPrintLine(BYTE *str)
{
    /* static BOOLEAN rs232_initialised = FALSE; */
    static int buffer_idx = 0;
    static char buffer_tbl[NUM_BUFFERS][STR_BUFFER_LEN];
    STATUS status = OK;
    UBYTE str_len;

    /* if (rs232_initialised == FALSE) */
    {
        /* do this bit once only */
        HDISetRS232BaudRate(BAUD_19200);
        HDISetRS232FlowControl(0);
        /* rs232_initialised = TRUE; */
    }

    strncpy(&buffer_tbl[buffer_idx][0], (char *)str, (STR_BUFFER_LEN - 2));

    if ( (str_len = (UBYTE)strlen((char *)str)) > (STR_BUFFER_LEN - 2) )
    {
        /* truncate and append "..<" */
        str_len = STR_BUFFER_LEN - 5;
        buffer_tbl[buffer_idx][str_len++] = '.';
        buffer_tbl[buffer_idx][str_len++] = '.';
        buffer_tbl[buffer_idx][str_len++] = '<';
        status = NOT_OK;
    }

    buffer_tbl[buffer_idx][str_len++] = 13; /* overwrites null termination */
    buffer_tbl[buffer_idx][str_len++] = 10;

    HDIRequestRS232Tx((UBYTE *)&buffer_tbl[buffer_idx][0], str_len, NULL, 0);
    buffer_idx = (buffer_idx+1)%NUM_BUFFERS;

    OSTimeDly(5);
    return(status);
}
#else
extern void CaDebugPrintLine(NDS_BYTE *str);
#endif
#ifdef XTRA_CA_DEBUG

#define DEBUG_ENTER(x)  \
    XtraPrintLine("Enter: %s", #x);\
    XtraPrintLine("\t%ld ticks", OSTimeGet());
#define DEBUG_EXIT(x)   \
    XtraPrintLine("Exit: %s", #x);\
    XtraPrintLine("\t%ld ticks", OSTimeGet());

void XtraPrintLine(const char *str_format, ...)
{
    char str_buffer[STR_BUFFER_LEN];
    va_list p_arg;

    va_start(p_arg, str_format);
    vsprintf(str_buffer, str_format, p_arg);
    va_end(p_arg);
    CaDebugPrintLine((NDS_BYTE *)str_buffer);
}
void XtraPrintLine2(const char *str_format, const char *s)
{
    XtraPrintLine(str_format, s);
}
void XtraPrintLine1(const char *str_format, int d)
{
    XtraPrintLine(str_format, d);
}
#endif /* XTRA_CA_DEBUG */
#endif

#ifndef DEBUG_ENTER

#define DEBUG_ENTER(x)
#define DEBUG_EXIT(x)

#endif

#ifndef XTRA_CA_DEBUG
/*
 * If no extra debug, then generate no code.
 */
#define XtraPrintLine(x)
#define XtraPrintLine1(x, a)
#define XtraPrintLine2(x, b)
#endif
/***********************************

                        EXTENDED RETURN PATH

                                    *******************************/


/*
 * My notes about the implementation.
 *
 * GENERAL
 * -------
 * TCP/UDP connections are done through the sockets interface.
 * Sockets are created in blocking mode. This may change.
 * The maximum host name is assumed to be 255 chars (MAX_HOST_LENGTH).
 * Although the params structure supplied by the verifier carries
 * the name, it may have the port number included - www.myhost.com:443
 *
 * OPENING
 * -------
 * N3-T007 does not specify an end point port number. I presume that it
 * will be NOT be included in the URL - 'www.ndsuk.com'. However, a default
 * port number is still required - an extra parameter is required in the
 * RP_PARAMS structure.
 * There appears to be no timeout when opening the PSTN modem. For now, this
 * has been 'def'd to be MODEM_ACCESS_TIMEOUT
 *
 * CLOSING
 * -------
 * Closing a socket connection is with SO_LINGER set, and a zero timeout.
 * This is a 'hard' close. Pending data is lost. Any attempt to read at
 * from the socket at the remote end results in ECONNRESET.
 *
 * SENDING
 * -------
 * The send data function for IP connections returns as soon as all the
 * outgoing data is transferred to the output window. Any application should
 * check that the data has been received by the remote end, before calling
 * the close function. Alternatively, the sockets could be amended to the
 * type where data in the output window is transmitted before the socket closed.
 *
 * RECEIVING
 * ---------
 *
 * For the TcpUdp receive, the code waits until the buffer is full, or the expected
 * number of bytes have been received, or the timeout elapses.
 * The Harvey Goldstand code that waited for the ETX field has been
 * removed - the later verifiers now this.
 *
 * Ian Walker.
 */

#ifdef EXTENDED_RETURN_PATH

#define DEFAULT_TCP_PORT    0x1234
#define DEFAULT_UDP_PORT    0x1234
#define MODEM_ACCESS_TIMEOUT    200  /* ticks */
/*
 * I can see no way that the interface specifies a port number,
 * in the case of a socket connection. For the moment, this is
 * hard coded as DEFAULT_PORT - 0x1234.
 */
/*
 * End of notes.
 */

/*
 * Forward declarations
 */
#define MAX_CONNECTIONS 1
#define OS_TICKS_PER_SECOND     (100)


NDS_STATUS PlayLoginScript(SCRIPT_COMMAND * cur_command, char * username, char * password);
static USHORT   ParseName(char *host_server, char *host_name);
static NDS_STATUS LscriptWaitExact (USHORT timeout, BYTE *wait_string);
static NDS_STATUS LscriptWaitQuick (USHORT timeout, BYTE *wait_string);
static NDS_STATUS LscriptWaitFor (USHORT timeout, BYTE *wait_string);
static BOOLEAN TimedOut(unsigned long start_ticks, unsigned long total_ticks);

typedef enum {
    RP_FREE = 0,
    RP_ACTIVE
} RP_STATE;

typedef enum {
    RTIP_ERROR = 0,
    MODEM_ERROR
} ERROR_DOMAIN;

typedef struct _CONN_INFO{
    RP_STATE    state;
    BYTE        connect_type;
    int         socket;
    NDS_STATUS      (*send_func)(UBYTE *data, USHORT *length, struct _CONN_INFO *psConnInfo);
    NDS_STATUS      (*receive_func)(struct _CONN_INFO *psConnInfo, UBYTE *data, USHORT *length, USHORT timeout);
    BYTE        protocol_type;
  BYTE    connection;
} CONNECTION_INFO, *PSCONNECTION_INFO;

CONNECTION_INFO connection_info[1];

#ifndef INVALID_SOCKET
#define INVALID_SOCKET  (-1)
#endif

#define MAX_HOST_LENGTH 255
#define MAX_PORT_LENGTH 10
PSCONNECTION_INFO   GetConnectionInfo(void);
NDS_STATUS  TranslateErrorCode( ERROR_DOMAIN domain, int error_code );
PSCONNECTION_INFO   LookupConnectionInfo(ULONG connection);
static  ULONG   connection_count = 0L;

NDS_STATUS  DoRawConnect(PSCONNECTION_INFO psConnInfo,
                     UBYTE connect_type,
                     UBYTE protocol_type,
                     RPCONNECTPARAMS *params,
                     RPSECURITY *security);

NDS_STATUS  DoTcpUdpConnect(PSCONNECTION_INFO psConnInfo,
                        UBYTE connect_type,
                        UBYTE protocol_type,
                        RPCONNECTPARAMS *params,
                        RPSECURITY *security);

NDS_STATUS  DoTcpUdpReceive(PSCONNECTION_INFO psConnInfo,
                        UBYTE *rx_data,
                        USHORT *length,
                        USHORT timeout);
NDS_STATUS  DoTcpUdpSend(UBYTE * send_data,
                     USHORT * length,
                     PSCONNECTION_INFO psConnInfo);

NDS_STATUS  DoRawReceive(PSCONNECTION_INFO psConnInfo,
                     UBYTE *rx_data,
                     USHORT *length,
                     USHORT timeout);
NDS_STATUS  DoRawSend(UBYTE * send_data,
                  USHORT * length,
                  PSCONNECTION_INFO psConnInfo);

#endif

/*
 * Added support for Extended return path as per N3-T007.
 *
 * IPW 14th March 2001.
 */

/*******************************************************************************
 *
 *  Function Name : CarrierDroped
 *  Description   : Handles the 'Carrier lost' case, and informs the verifier
 *
 *  Parameters    : None
 *  Changes       : Nothing
 *  Returns       : OK (always)
 *
 ******************************************************************************/
#ifdef EXTENDED_RETURN_PATH
static  BOOLEAN carrier_present;  /* Only used to keep track of 'card removed' */
                /* during raw_data login scripts  */
/* CQ631857[Tatasky] Temporary solution to avoid compilation error -
   multiple definition of CarrierDroped in CASM & Verfier */
#ifndef USE_CARRIER_DROP_MODEM_SERVICE_ROUTINE_FROM_VERIFIER
NDS_STATUS CarrierDroped(void)
{
    BYTE cindex = 0;
    /*
     * Only a single connection is supported.
     */
    carrier_present = FALSE;
    if (connection_info[cindex].state != RP_FREE)
        ReturnPath_Notify(0, RP_EVENT_CONNECTION_LOST, (NDS_ULONG) CB_CARRIER_DROPED);

    return ( (NDS_STATUS) OK );
}
#endif
#endif

/*********************************************

                    EXTENDED RETURN PATH ENTRY POINTS

                                    ****************************************/

/*******************************************************************************
 *
 *  Function Name : ReturnPath_Connect
 *  Description   : Opens the connection between the verifier
 *                  and the head-end. Exact operation depends on the
 *                  type of the connection.
 *
 *  Parameters    : connection (out) - the identifier for this specific connection.
 *                : connect_type - dialup, cable, satellite
 *                : protocol_type - raw, http, tcp. udp.....
 *                : params - assorted parameters for the connection
 *                : security - authentication/encryption/signature
 *  Changes       : Updates various entries in the connection_info table
 *  Returns       : OK or failure code
 *
 ******************************************************************************/
#ifdef EXTENDED_RETURN_PATH
#define MAX_MODEM_COMMAND_LEN   30

static CBS_STATUS GetReturnBackStatus (USHORT cb_status)
{
    return ((CBS_STATUS)(cb_status));
}

NDS_STATUS ReturnPath_Connect (NDS_ULONG * connection, NDS_UBYTE connect_type, NDS_UBYTE protocol_type, RPCONNECTPARAMS * params, RPSECURITY * security)
{
    PSCONNECTION_INFO psConnInfo = NULL;
    NDS_STATUS return_code = OK, link_status = NOT_OK;

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Connect", "connect_type 0x%x", connect_type));


    DEBUG_ENTER(RP_Connect)

    SetCaDiagnosticAttribute(DIAG_LAST_CALLBACK, NULL);

    if ( connection_count < MAX_CONNECTIONS )
    {
        /*
         * If we ever support more than a single callback connection,
         * get a new entry to the table.
         */
        if ( NULL != (psConnInfo = GetConnectionInfo()) )
        {
            switch(connect_type)
            {
                case RP_DIALUP:
                    switch(protocol_type)
                    {
                        case RP_RAW:
                            /*
                             * This should perform the same operation as the old
                             * callback mechanism.
                             */
                            return_code = DoRawConnect(psConnInfo,
                                             connect_type,
                                             protocol_type,
                                             params,
                                             security);
                            break;
                        default:
                            XtraPrintLine("Invalid protocol");
                            return_code = (NDS_STATUS) CB_INVALID_PROTOCOL;
                            break;
                    }
                    break;

                case RP_ETHERNET:
#ifndef ENABLE_IP_MPF_SUPPORT
                    if(CORE_GetEthernetInterfaceStatus())
#else
                    //TODO: Proper implementation using NCM.
                    if (1)
#endif
                    {
                        switch(protocol_type)
                        {
                            case RP_TCP:
                            case RP_UDP:
                                return_code = DoTcpUdpConnect(psConnInfo,
                                                      connect_type,
                                                      protocol_type,
                                                      params,
                                                      security);
                                break;
                            default:
                                XtraPrintLine("Invalid protocol");
                                return_code = (NDS_STATUS) CB_INVALID_PROTOCOL;
                                break;
                        }
                    }
                    else
                    {
                        return_code = CB_LINK_DOWN;
                    }
                    break;

                case RP_ETHERNET_DIALUP:
                     /* Do the link layer switching here */
#ifndef ENABLE_IP_MPF_SUPPORT
                    if(!CORE_GetEthernetInterfaceStatus())
                    {
                        return_code = CORE_EthernetConnect((BYTE *)params->username, (BYTE *)params->password, (UBYTE *)params->phone_no, (USHORT *)&link_status);
                        /*Converting to CASM return code*/
                        if(return_code != OK)
                        {
                            return_code = CB_LINK_DOWN;
                        }
                    }
                    else
#else
                    //TODO: Proper implementation using NCM.
#endif
                    {
                        /* Ethernet is alive */
                        link_status = OK;
                    }

                     if(OK == link_status)
                     {
                        switch(protocol_type)
                        {
                            case RP_TCP:
                            case RP_UDP:
                                return_code = DoTcpUdpConnect(psConnInfo,
                                                                                       connect_type,
                                                                                       protocol_type,
                                                                                       params,
                                                                                       security);
                                break;
                            default:
                                XtraPrintLine("Invalid protocol");
                                return_code = (NDS_STATUS) CB_INVALID_PROTOCOL;
                                break;
                        }
                     }
                    break;

                case RP_CABLE:
                    switch(protocol_type)
                    {
                        case RP_TCP:
                        case RP_UDP:
                            return_code = DoTcpUdpConnect(psConnInfo,
                                                  connect_type,
                                                  protocol_type,
                                                  params,
                                                  security);
                            break;
                        default:
                            XtraPrintLine("Invalid protocol");
                            return_code = (NDS_STATUS) CB_INVALID_PROTOCOL;
                            break;
                    }
                    break;
                default :
                    break;
            }
        }
    }
    else
    {
        /*
         * Max number of connections already open.
         */
        XtraPrintLine("Link in use");
        return_code = CB_LINK_IN_USE;
    }

  if ( return_code == OK )
  {
     *connection = (ULONG)psConnInfo->connection;
  }

/*  SetCaDiagnosticAttribute(DIAG_LAST_CALLBACK_STATUS, (TAG)&return_code);*/
    CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReturnPath_Connect","with status %u",GetReturnBackStatus(return_code)));
    SetLastReportBackStatus(RETPATH_CONNECT, GetReturnBackStatus(return_code));
    DEBUG_EXIT(RP_Connect)

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Connect", "connect_type 0x%x, return status=%u", connect_type, GetReturnBackStatus(return_code)));

    return(return_code);
}
#endif


/*******************************************************************************
 *
 *  Function Name : ReturnPath_Send
 *  Description   : Sends the actual data via the chosen mechanism.
 *
 *  Parameters    : connection - the identifier for this specific connection.
 *  Changes       : Updates various entries in the connection_info table
 *  Returns       : OK
 *
 ******************************************************************************/
#ifdef EXTENDED_RETURN_PATH
NDS_STATUS ReturnPath_Send (NDS_ULONG connection, NDS_UBYTE * send_data, NDS_USHORT * length)
{
    NDS_STATUS return_code;
    PSCONNECTION_INFO psConnInfo = NULL ;
    /*
     * Start by checking the state of this connection.
     */
    DEBUG_ENTER(RP_Send)
    if ( ( psConnInfo = LookupConnectionInfo(connection) ) != NULL )
    {
        IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Send", "connect_type 0x%x", psConnInfo->connect_type));

        return_code = (*psConnInfo->send_func)(send_data, length, psConnInfo);
    }
    else
    {
        XtraPrintLine("Link in use");
        return_code = CB_LINK_IN_USE; /* NOT AN ACTIVE CONNECTION */
    }

/*  SetCaDiagnosticAttribute(DIAG_LAST_CALLBACK_STATUS, (TAG)&return_code);*/
    CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReturnPath_Send","with status %u",GetReturnBackStatus(return_code)));
    SetLastReportBackStatus(RETPATH_SEND, GetReturnBackStatus(return_code));

    DEBUG_EXIT(RP_Send)

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Send", "connect_type 0x%x, return status=%u", psConnInfo->connect_type, GetReturnBackStatus(return_code)));

    return(return_code);
}
#endif


/*******************************************************************************
 *
 *  Function Name : ReturnPath_Receive
 *  Description   : Waits for the set amount of data.
 *
 *  Parameters    : connection - the identifier for this specific connection,
 *                  receive_data - the buffer to place the data
 *                  length - the number of bytes in the buffer (in & out)
 *                  timeout - number of seconds to wait
 *
 *  Changes       : Updates various entries in the connection_info table
 *  Returns       : OK
 *
 ******************************************************************************/
#ifdef EXTENDED_RETURN_PATH
NDS_STATUS ReturnPath_Receive (NDS_ULONG connection, NDS_UBYTE * receive_data,  NDS_USHORT * length, NDS_USHORT timeout)
{
    NDS_STATUS  return_code;
    PSCONNECTION_INFO psConnInfo = NULL;

    DEBUG_ENTER(RP_Receive)
    if ( ( psConnInfo = LookupConnectionInfo(connection) ) != NULL )
    {
        IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Receive", "connect_type 0x%x", psConnInfo->connect_type));

        switch (psConnInfo->protocol_type)
        {
            case RP_RAW:
            case RP_TCP:
            case RP_UDP:
            return_code = (*psConnInfo->receive_func)(psConnInfo,
                                        receive_data,
                                        length, timeout);
            break;

            default:
            /*
             * Unknown protocol type.
             * Something is corrupt -we should never have created a connection
             * with an unknown protocol type ....
             */
            XtraPrintLine("Unknown protocol");
            return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
            break;
        }
    }
    else
    {
        /*
         * Something wrong with the connection.
         */
        XtraPrintLine("Connection fail");
        return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
    }

    /*SetCaDiagnosticAttribute(DIAG_LAST_CALLBACK_STATUS, (TAG)&return_code);*/
    CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReturnPath_Receive","with status %u",GetReturnBackStatus(return_code)));
    SetLastReportBackStatus(RETPATH_RECEIVE, GetReturnBackStatus(return_code));
    DEBUG_EXIT(RP_Receive)

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Receive", "connect_type 0x%x, return status=%u",  psConnInfo->connect_type, GetReturnBackStatus(return_code)));

    return(return_code);
}
#endif


/*******************************************************************************
 *
 *  Function Name : ReturnPath_Disconnect
 *  Description   : Closes down the connection between the verifier
 *                  and the head-end. Exact operation depends on the
 *                  type of the connection.
 *
 *  Parameters    : connection - the identifier for this specific connection.
 *  Changes       : Updates various entries in the connection_info table
 *  Returns       : OK
 *
 ******************************************************************************/
#ifdef EXTENDED_RETURN_PATH
NDS_STATUS ReturnPath_Disconnect(NDS_ULONG connection)
{
    NDS_STATUS  return_code = NOT_OK;
    PSCONNECTION_INFO psConnInfo = NULL ;

    DEBUG_ENTER(RP_Disconnect)
    if ( ( psConnInfo = LookupConnectionInfo(connection) ) != NULL )
    {

        IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Disconnect", "connect_type 0x%x", psConnInfo->connect_type));

        /* CQ6264 - if statement removed - IB 30/1/02 */
        switch(psConnInfo->connect_type)
        {
            case RP_DIALUP:
                switch (psConnInfo->protocol_type)
                {
                    case RP_RAW:
                        carrier_present = FALSE;
                        /* Removed lines calling IssueModemCommand() with MODEM_ONHOOK_COMMAND as it is called in AccessModem() in a more controlled manner - CQ11879 - IB 15/10/2002 */
                        AccessModem((NDS_BYTE)RELEASE_MODEM, (NDS_USHORT)0);
                        return_code = OK;
                    break;
                    default :
                    break;
                }
            break;

            case RP_ETHERNET:
            /* CQ 978413 : Socket was not closed after reportback for RP_CABLE connection type */
            case RP_CABLE:
                switch(psConnInfo->protocol_type)
                {
                    case RP_TCP:
                    case RP_UDP:
                        if ( closesocket(psConnInfo->socket) == 0 )
                        {
                            return_code = OK;
                        }
                        else
                        {
                            return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
                            XtraPrintLine1("closesocket failed: %d", return_code);
                        }
                    break;
                default :
                    break;
                }
            break;

            case RP_ETHERNET_DIALUP:
                switch(psConnInfo->protocol_type)
                {
                    case RP_TCP:
                    case RP_UDP:
                        if ( closesocket(psConnInfo->socket) == 0 )
                        {
                            return_code = OK;
                        }
                        else
                        {
                            return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
                            XtraPrintLine1("closesocket failed: %d", return_code);
                        }
                    break;
                default :
                    break;
                }
#ifndef ENABLE_IP_MPF_SUPPORT
                CORE_EthernetDisconnect();
#else
                //TODO: Proper implementation using NCM.
#endif
            break;
        default :
            break;
        }
        /*
             * Clear down the connection state info
             *  (whether it worked or not).
             */
            if(psConnInfo->state != RP_FREE )   /* CQ6264 - make sure that the connection_count is not decremented when a successful connection was not made - IB 30/1/02 */
            {
                psConnInfo->state = RP_FREE;
                if(connection_count > 0 )
                {
                    connection_count--;
                }
            }
            psConnInfo->send_func    = NULL;
            psConnInfo->receive_func = NULL;
            psConnInfo->socket = INVALID_SOCKET;
    }

    /*SetCaDiagnosticAttribute(DIAG_LAST_CALLBACK_STATUS, (TAG)&return_code);*/
    CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReturnPath_Disconnect","RetPath Send with Disconnect %u",GetReturnBackStatus(return_code)));
    SetLastReportBackStatus(RETPATH_DISCONNECT, GetReturnBackStatus(return_code));
    DEBUG_EXIT(RP_Disconnect)

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ReturnPath_Connect", "connect_type 0x%x, return status=%u", psConnInfo->connect_type, GetReturnBackStatus(return_code)));

    return (return_code);
}
/***********************************

                EXTENDED RETURN PATH - second level functions

                                    *******************************/

/*******************************************************************************
 *
 *  Function Name : GetConnectionInfo
 *  Description   : Finds a free slot in the array of connection info,
 *                  initialises it, and returns a pointer to it.
 *
 *  Parameters    : None
 *  Changes       : ConnectionInfoTable
 *  Returns       : pointer to a table entry. or NULL
 *
 ******************************************************************************/
PSCONNECTION_INFO   GetConnectionInfo(void)
{
    PSCONNECTION_INFO   psConnInfo = NULL;
    int i;

    DEBUG_ENTER(ConnectionInfo)
    for ( i=0, psConnInfo = connection_info ; i<MAX_CONNECTIONS ; i++, psConnInfo++ )
    {
        if (psConnInfo->state == RP_FREE)
        {
            /*
             * Insert any special initialisation here.
             */
             XtraPrintLine("ConnectInfo OK");
             return psConnInfo;
        }
    }
    XtraPrintLine("ConnectInfo failed - no free slot");
    return (PSCONNECTION_INFO)NULL;
}

/*******************************************************************************
 *
 *  Function Name : LookupConnectionInfo
 *  Description   : Finds a matching slot in the array of connection info,
 *                  and returns a pointer to it.
 *
 *  Parameters    : Connection number
 *  Changes       : Nothing
 *  Returns       : pointer to a table entry. or NULL
 *
 ******************************************************************************/
PSCONNECTION_INFO   LookupConnectionInfo(ULONG connection)
{
    PSCONNECTION_INFO   psConnInfo = NULL ;
    int i;

    DEBUG_ENTER(LookConnInfo)
    for ( i=0, psConnInfo = connection_info ; i<MAX_CONNECTIONS ; i++, psConnInfo++ )
    {
        if ( (psConnInfo->connection == (BYTE)connection) )  /* CQ6264 - removed a test for RP_FREE - IB 30/1/02 */
        {
            /*
             * Insert any special initialisation here.
             */
            XtraPrintLine("LookConnInfo OK");
             return psConnInfo;
        }
    }
    XtraPrintLine("LookConnInfo failed");
    return (PSCONNECTION_INFO)NULL;
}

/*******************************************************************************
 *
 *  Function Name : DoTcpUdpReceive
 *  Description   : Does the receive data functionality for the IP type
 *                  connections.
 *
 *  Parameters    : psConnInfo - pointer to the connection info structure
 *                              for this connection
 *                  rx_data - the buffer where the received data goes
 *                  length (IN) - length of buffer
 *                  length (OUT) - number of bytes received
 *                  timeout - number of seconds to wait for the data
 *  Changes       :
 *  Returns       : A status code indicating success or failure.
 *
 ******************************************************************************/
NDS_STATUS  DoTcpUdpReceive(PSCONNECTION_INFO psConnInfo,
                        UBYTE *rx_data, USHORT *length, USHORT timeout)
{
    int             nBytesRxdTotal, nBufferLeft;
    int             nBytesRxdNow, select_val = 1;
    BOOLEAN         bFinished;
    NDS_STATUS      return_code;
    int             IpError;
    struct timeval  wait_time;
    struct  fd_set  f_read;

    nBufferLeft = (int)(*length); /* initialise buffer length */
    return_code = OK;             /* preset return status */


    DEBUG_ENTER(DoTcpUdpRx)
    /*
     * We attempt to get enough data to fill the buffer, or wait until
     * the timeout has expired. What we have received so far is passed
     * back to the caller.
     *
     * No need to validate params - we will only have got
     * here if everything is hunky-dory.
     */

    for ( nBytesRxdTotal = 0, bFinished = FALSE ; bFinished == FALSE ; )
    {
        if ( nBufferLeft )
        {
            /*
             * The receive buffer has not been filled, so try to read
             * some data.
             *
             * This is a blocking socket, so we use ioctlsocket to see how
             * many bytes are available in the input window, first.
             */
            /*
             * Zero the list of sockets to wait on, then include the one of interest.
             */
            FD_ZERO((PFDSET)&f_read);
            FD_SET(psConnInfo->socket, (PFDSET)&f_read);
            wait_time.tv_sec = timeout;   /* initialise waiting duration */
            wait_time.tv_usec = 0;

            select_val = select(psConnInfo->socket + 1,
                                (PFDSET)&f_read,
                                (PFDSET)0,
                                (PFDSET)0,
                                (PCTIMEVAL)&wait_time);

            if ( select_val == 1 )
            {
                if ( ( nBytesRxdNow = recv( psConnInfo->socket,
                                            (PFCHAR)&rx_data[nBytesRxdTotal],
                                            nBufferLeft,
                                            0) ) != INVALID_SOCKET)
                {
                    if ( nBytesRxdNow )
                    {
                        nBufferLeft -= nBytesRxdNow;
                        nBytesRxdTotal += nBytesRxdNow;
                    }
                    else
                    {
                    /* end of file received */
                        bFinished = TRUE;
                    }
                }
                else
                {
                /*
                 * Socket error of some sort.
                 *   EARPFULL - ARP cache is full ?? (We don't use ARP)
                 *   EFAULT - invalid parameter
                 *   EIFACECLOSED - interface is closed
                 *   ENETDOWN - network is down
                 *   ENETUNREACH - network unreachable
                 *   ENOPKTS - ran out of DCUs
                 *   ENOTCONN - socket not connected
                 *   ENOTSOCK - invalid socket
                 *   ESHUTDOWN - socket is shutting down
                 *   ETIMEDOUT - operation timed out
                 *   ENOTINITIALIZED - RTIP not initialized - should not occur
                 *   EINVAL - invalid command or socket - should not occur
                 *   ENOTSUPPORT - can't do this for this socket ????
                 */
                    bFinished = TRUE;
                    return_code = TranslateErrorCode( RTIP_ERROR, IpError = IpGetLastError() );
                /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
                    debug_error(" DoTcpUdpReceive: recv failed, code - ", 1, IpError, 0);
                }
            }
            else
            {
                /*
                 * Select returned 0 (timeout) or -1 (error)
                 * We're waiting for data - check the time out.
                 */
                CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DoTcpUdpReceive","DoTcpUdpReceive:select_val %d",select_val));
                if ( select_val == 0 )
                {
                    /* waiting duration is up */
                    bFinished = TRUE;

                    if ( nBytesRxdTotal == 0 )
                    {
                        /* no data arrived, set the error code & give up */
                        return_code = CB_TIMEOUT_EXCEEDED/*NOT_OK*/; /* Timed out, but no error code for it */
                        /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
                        debug_error(" DoTcpUdpReceive: Timed out on data", 0,0,0);
                    }
                }
                else
                {
                /*
                 * Select returned an error.
                 */
                    bFinished = TRUE;
                    return_code = TranslateErrorCode( RTIP_ERROR, IpError = IpGetLastError() );
                    /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
                    debug_error(" DoTcpUdpReceive: select failed, code - ", 1, IpError, 0);
                }
            }
        }
        else
        {
        /*
         * The receive buffer has been filled.
         */
            bFinished = TRUE;
        }
    } /* end of 'for' loop */

    *length = (unsigned)nBytesRxdTotal; /* return number of bytes received */
    DEBUG_EXIT(DoTcpUdpRx)
    return return_code;
}

/*******************************************************************************
 *
 *  Function Name : DoRawReceive
 *  Description   : Does the receive data functionality for the raw protocol.
 *
 *  Parameters    : psConnInfo - pointer to the connection info structure
 *                              for this connection
 *                  rx_data - the buffer where the received data goes
 *                  length (IN) - length of buffer
 *                  length (OUT) - number of bytes received
 *                  timeout - number of seconds to wait for the data
 *  Changes       :
 *  Returns       : A status code indicating success or failure.
 *
 ******************************************************************************/
#define ACC_PACKET_HEADER_SIZE (4)
#define TICKS_PER_SEC   (100)
#define WAIT_FOR_ACC_TIME (timeout*TICKS_PER_SEC)
#define STX (17)
#define WAIT_FOR_REST_OF_PACKET (timeout*TICKS_PER_SEC)
#define SESSION_PACKET_FROM_ACC (13)

NDS_STATUS  DoRawReceive(PSCONNECTION_INFO psConnInfo,
                        UBYTE *rx_data, USHORT *length, USHORT timeout)
{
    NDS_STATUS stat;
    USHORT r_len = 0;

    DEBUG_ENTER(DoRawRx)

    XtraPrintLine1("\ttimeout %d sec", timeout);
    XtraPrintLine1("\tlength %d", *length);
#if 0
    /*
     * Handling ETX/STX should not be done in the CA_COMMS module.
     * N3-T008 requires to receive data transparently.
     */
    stat = GetModemString(rx_data, ACC_PACKET_HEADER_SIZE, WAIT_FOR_ACC_TIME, &r_len);
    if ( !(stat & (NDS_STATUS)CARRIER_PRESENT) )
    {
        XtraPrintLine("Carrier dropped");
        return ( (NDS_STATUS) /* CB_CARRIER_DROPPED */ NOT_OK );
    }

    if ( r_len != ACC_PACKET_HEADER_SIZE )
    {
        XtraPrintLine("Carrier timeout");
        return((NDS_STATUS) /* CB_TIMEOUT_EXCEEDED */ NOT_OK);
    }

    if ( rx_data[0] != (BYTE) STX )
    {
        XtraPrintLine("Framing error");
        return((NDS_STATUS) /* CB_FRAMING_ERROR */ NOT_OK);
    }

    if ( rx_data[1] != (BYTE) SESSION_PACKET_FROM_ACC )
    {
        XtraPrintLine("Invalid packet");
        return((NDS_STATUS) /* CB_INVALID_PACKET */ NOT_OK);
    }

    /* The message length is as calculated below, but because the Sequece and the
    Last Sequence numbers are included in it, we should substract these 2 bytes */

    message_len = (USHORT)((rx_data[2] << 8) + rx_data[3] - 2);

    /* The next line waits for the message body and LRC and ETX bytes */
    stat = GetModemString(&rx_data[ACC_PACKET_HEADER_SIZE], (NDS_USHORT)(message_len + 2),
                                    WAIT_FOR_REST_OF_PACKET, &r_len);
    *length = r_len + ACC_PACKET_HEADER_SIZE;

#endif /* if 0 */
    /*
     * Wait the specified time for the number of characters,
     * or timeout.
     */
    timeout = timeout * TIMER_TICKS_P_SEC; /* GetModemString expects a timeout in clock ticks CQ13743 & 13687 - 4/11/2002 - IB  */
    stat = GetModemString(rx_data, *length, timeout, &r_len);
    *length = r_len;
    XtraPrintLine1("DoRawRx, rxd %d", *length);
    if ( (stat & CARRIER_PRESENT_MASK) != (NDS_STATUS)CARRIER_PRESENT )
    {
        XtraPrintLine1("DoRawRx Carrier dropped: status %d", stat);
        if ( r_len == 0 )
            return((NDS_STATUS)/* CB_CARRIER_DROPPED */ NOT_OK);
        else
            return ((NDS_STATUS)CB_CARRIER_DROPED);
    }
    /* CQ 8052 Recognise that a timeout occurred and return the correct error code  */
    if ( ( stat & OS_ERROR_WITH_MODEM ) /*&& ( r_len == 0 ) */)
    {
        XtraPrintLine1("DoRawRx timed out: status %d", stat);
        return( (NDS_STATUS)CB_TIMEOUT_EXCEEDED );
    }


    DEBUG_EXIT(DoRawRx)

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : DoRawConnect
 *  Description   : Handles the Return Path connect for the RP_RAW protocol
 *                  case.
 *
 *  Parameters    : TBD
 *  Changes       :
 *  Returns       : A status code indicating success or failure.
 *
 ******************************************************************************/
extern HDI_STATUS HDIDisableOffHookDetection (BOOLEAN disabled);
NDS_STATUS  DoRawConnect(PSCONNECTION_INFO psConnInfo,
                     UBYTE connect_type,
                     UBYTE protocol_type,
                     RPCONNECTPARAMS *params,
                     RPSECURITY *security)
{
    NDS_BYTE mod_command[MAX_MODEM_COMMAND_LEN];
    NDS_STATUS stat;
    NDS_STATUS  return_code = OK;

    /*
     * The following code is just cut & paste from the original.
     */
    DEBUG_ENTER(DoRawConn)

    stat = HDIDisableOffHookDetection(FALSE);
    if ( connect_type != RP_DIALUP )
    {
        XtraPrintLine("DoRawConn - bad conn");
        return (NDS_STATUS) CB_MODEM_ACCESS_ERROR;
    }

    carrier_present = FALSE;
    XtraPrintLine("AccMod..");
    stat = AccessModem((NDS_BYTE)ACCESS_MODEM, (NDS_USHORT)MODEM_ACCESS_TIMEOUT);
    XtraPrintLine("\tdone");
    if ( stat != (NDS_STATUS) OK )
    {
        XtraPrintLine("DoRawConn - bad access");
        return( (NDS_STATUS) CB_MODEM_ACCESS_ERROR );
    }

    mod_command[0] = (NDS_BYTE) RESET_COMMAND;

    XtraPrintLine("IssMod(r)..");
    stat = IssueModemCommand(mod_command);
    XtraPrintLine("\tdone");

    if ( stat != (NDS_STATUS) RESET_SUCCESS )
    {
        return( (NDS_STATUS) CB_MODEM_RESET_ERROR );
    }
    /*
     * TODO: remove this bit
     */
    XtraPrintLine("OffHk..");
    XtraPrintLine("\tdone");

    mod_command[0] = (NDS_BYTE) DIAL_COMMAND;
    mod_command[1] = (NDS_BYTE) DEFAULT_DIAL_METHOD;
    (void)strcpy((char *)&(mod_command[2]), (const char *)params->phone_no);

    XtraPrintLine("IssMod(d)..");
    stat = IssueModemCommand(mod_command);
    XtraPrintLine("\tdone");

    if ( stat == (NDS_STATUS) CONNECT )
    {
        carrier_present = TRUE;

        XtraPrintLine("PLS..");
        stat = PlayLoginScript((SCRIPT_COMMAND *)(params->login_script), params->username, params->password);
        XtraPrintLine("\tdone");

        if ( stat != (NDS_STATUS) OK )
        {
            return_code = ( (NDS_STATUS) CB_LOGIN_FAIL );
        }
        else
        {
            /*
             * Looks like all hunky-dory, so change state.
             */
            psConnInfo->state = RP_ACTIVE;
            psConnInfo->connection = (BYTE)++connection_count;
            psConnInfo->send_func = DoRawSend;
            psConnInfo->receive_func = DoRawReceive;
            psConnInfo->connect_type = connect_type;
            psConnInfo->protocol_type = protocol_type;
        }
    }
    else
    {
        /*
         * Convert modem error code to internal error code
         */
        switch ( stat )
        {
            case NIL_CARRIER:
                /*
                 * CQ 12072 : was NO_CARRIER but that is an HDIMODEM
                 * enum, not the exact type returned by IssueModemCommand.
                 * IW 3-9-2002
                 */
            XtraPrintLine("RawConn no carrier");
            return_code = ( (NDS_STATUS) CB_MODEM_NO_CARRIER );
            break;

            case NO_DIAL_TONE:
                /*
                 * CQ 12072 : was NO_DIALTONE but that is an HDIMODEM
                 * enum (=1), OR N3T008.H defined as 6 !!
                 * NO_DIAL_TONEis returned by IssueModemCommand.
                 * IW 3-9-2002
                 */
            XtraPrintLine("RawConn no dial tone");
            return_code = ( (NDS_STATUS) CB_MODEM_NO_DIALTONE );
            break;

            case BUSY_SIGNAL:
                /*
                 * CQ 12072 : was BUSY but that is #defined in N3T008.H
                 * BUSY_SIGNAL is the exact type returned by IssueModemCommand.
                 * IW 3-9-2002
                 */
            XtraPrintLine("RawConn modem busy");
            return_code = ( (NDS_STATUS) CB_MODEM_BUSY );
            break;

            case NO_ANSWER:
            XtraPrintLine("RawConn no answer");
            return_code = ( (NDS_STATUS) CB_MODEM_NO_ANSWER );
            break;

            case OS_ERROR_WITH_DIALING:
                /*
                 * CQ 12072 : added as not previously supported
                 * returned CB_MODEM_DIAL_ERROR
                 * IW 3-9-2002
                 */
            XtraPrintLine("RawConn error dialling");
            return_code = ( (NDS_STATUS) CB_GENERAL_ERROR);
            break;

            default:
            XtraPrintLine("RawConn dial error");
            return_code = ( (NDS_STATUS) CB_MODEM_DIAL_ERROR );
            break;
        }
    }

    if(stat != OK ) /* Unable to connect for some reason, and as the verifier does not tidy up after itself */
    {               /* we have to put the modem back on hook  CQ 8285   IB 16/4/2002 */
        XtraPrintLine("tidying up after verifier...disconnecting modem");
        /*
         * CQ 12072
         * In some cases, DoRawConnect can 'AccessModem' OK, (denying
         * the modem to the IP stack), but then fail in the reset or dial phases,
         * which leaves the modem 'got', but didn't fill in the ConnInfo structure,
         * so no mechanism for ReturnPath_Disconnect to release it.
         * IW 3-9-2002
        ReturnPath_Disconnect(psConnInfo->connection);
        */
        AccessModem( (NDS_BYTE)RELEASE, (NDS_USHORT)MODEM_ACCESS_TIMEOUT);
    }

    DEBUG_EXIT(DoRawConn)
    return return_code;
}

#ifdef ENABLE_IPV6_SUPPORT
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
/*******************************************************************************
 *
 *  Function Name : DoTcpUdpConnect
 *  Description   : Handles the Return Path connect for the RP_TCP & RP_UDP
 *                  protocols case.
 *
 *  Parameters    : psConnInfo - the connection structure for this
 *                  connection - (OUT) connection number
 *                  protocol_type - UDP or TCP
 *                  params - assorted callback parameters
 *                  security - the (unused) security structure
 *  Changes       : Updates the connection structure
 *  Returns       : A status code indicating success or failure.
 *
 ******************************************************************************/
    NDS_STATUS  DoTcpUdpConnect(PSCONNECTION_INFO psConnInfo,
                            UBYTE connect_type,
                            UBYTE protocol_type,
                            RPCONNECTPARAMS *params,
                            RPSECURITY *security)
    {
        NDS_STATUS      return_code = NOT_OK;
        char            host_name[MAX_HOST_LENGTH],host_port[MAX_PORT_LENGTH];
        USHORT          return_port,connected = 0;
        int	            sock_desc = -1;
        addrinfo        hint_struct,*serv_info = NULL,*p = NULL;
        NDS_STATUS   return_value = 1;
    
        
        memset(&hint_struct,0,sizeof(hint_struct));
        
        hint_struct.ai_family = AF_UNSPEC;
            /*
             * AF_UNSPEC : get both IPV4 and IPV6 address
             * AF_INET   : get only IPV4 address 
             * AF_INET6  : get only IPV6 address 
             */
    
        if (RP_TCP == protocol_type)
        {
            hint_struct.ai_socktype = SOCK_STREAM;
            hint_struct.ai_protocol = IPPROTO_TCP;
        }
        else
        {
            hint_struct.ai_socktype = SOCK_DGRAM;
            hint_struct.ai_protocol = IPPROTO_UDP;  
        }
        return_port = ParseName(params->host_server,host_name);
        if ( !return_port )
        {
          return_port =
            (protocol_type == RP_UDP) ? DEFAULT_UDP_PORT : DEFAULT_TCP_PORT;
        }
        sprintf(host_port,"%d",return_port);
        return_value = getaddrinfo(host_name,host_port,&hint_struct,&serv_info);
        if (0 != return_value)
        {
                CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DoTcpUdpConnect","server info is NULL"));       
        }
        else
        {
            for(p = serv_info;p != NULL;p = p->ai_next)
            {
            
                if ((sock_desc = socket(p->ai_family,p->ai_socktype,p->ai_protocol)) == -1 )
                {
                    debug_error("Socket Error:",0,0,0);
                    continue;
                }    
               
               if (connect(sock_desc,(struct sockaddr*)p->ai_addr,p->ai_addrlen)== -1)
                {
                    debug_error("Connect Error:",0,0,0);
                    continue;
                }
                else
                {
                    psConnInfo->state = RP_ACTIVE;
                    psConnInfo->connection = (BYTE)++connection_count;
                    psConnInfo->connect_type = connect_type;
                    psConnInfo->socket = sock_desc;
                    psConnInfo->protocol_type = protocol_type;
                    psConnInfo->send_func = DoTcpUdpSend;
                    psConnInfo->receive_func = DoTcpUdpReceive;
                    connected = 1;
                    return_code = OK; 
                }
                break;/*we have got connect succeeded,so no need to check with further resolved ipaddress*/
           }
            if (-1 == sock_desc) 
            {
                /*
                * Could not open a socket after looping through serv_info. Return an error.
                */
                return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
                if(NOT_OK == return_code)
                {
                    return_code = CB_SOCKET_INVALID;
                }
          /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
                debug_error(" DoTcpUdpConnect: socket open failed", 0,0,0);
            }
            else if (0 == connected)
            {
              /*
               * The connect failed even after getting a valid socket descriptor. Return an error code.
               */
                return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
                if(NOT_OK == return_code)
                {
                    return_code = CB_SOCKET_CONNECT_FAIL;
                }
                /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
                debug_error(" DoTcpUdpConnect: connect failed", 0,0,0);
            }
        
        /* close socket if failed to complete open */
            if (return_code != OK )
            {
                closesocket(sock_desc);
            }
        }
        DEBUG_EXIT(DoTcpUdpConn)
		if (NULL != serv_info)	
		freeaddrinfo(serv_info);
		
        return return_code;
    }


/*******************************************************************************
 *
 *  Function Name : ParseName
 *  Description   : Sorts the verifier supplied host name into name and port number
 *
 *  Parameters    : IN: host_server name from the verifier
 *                  OUT: host name stripped of port
 *  Changes       : Nothing
 *  Returns       : port number (or 0 - not a valid port)
 *
 ******************************************************************************/
 USHORT  ParseName(char *host_server, char *host_name)
    {
        char    *source = NULL, *dest = NULL;
        int     length;
        USHORT  port = 0;
        ULONG   is_ipv6 = 0;
        
        if (!host_server)
        {
            /*
             * Verifier failed to give us a string, so give up now.
             */
            *host_name = '\0';
            return 0;
        }
        for (source = host_server, dest = host_name, length = 0 ; length < MAX_HOST_LENGTH-1 ;length++)
        {
            if ( ('[' == *source) || (']' == *source) )
            {
                is_ipv6 = ('[' == *source)?1:0;
                source++;
                continue;
            }
            *dest = *source;
            if ( (*dest == '\0') || ((*dest == ':') && (0 == is_ipv6)) ) 
            {
                break;
            }
            source++;
            dest++;      
        }

        /*dest should be made '\0' when we break out of the for loop regardless of whether *source is ':' or not*/
        *dest = '\0';   
        
        if (*source == ':')
        {
            /*
             * Into the port number bit, so terminate the host string.
             * NOTE: not allowed spaces between the ':' and the port number
             */
             source++;
             while ( isdigit(*source) )
             {
                port = port*10 + *source++ - '0';
             }
        } 
        else if (MAX_HOST_LENGTH-1 == length)
        {
            CASM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ParseName","Host Name Length Exceeded"));
        }
        return port;
    }
#else


/*******************************************************************************
 *
 *  Function Name : DoTcpUdpConnect
 *  Description   : Handles the Return Path connect for the RP_TCP & RP_UDP
 *                  protocols case.
 *
 *  Parameters    : psConnInfo - the connection structure for this
 *                  connection - (OUT) connection number
 *                  protocol_type - UDP or TCP
 *                  params - assorted callback parameters
 *                  security - the (unused) security structure
 *  Changes       : Updates the connection structure
 *  Returns       : A status code indicating success or failure.
 *
 ******************************************************************************/

NDS_STATUS  DoTcpUdpConnect(PSCONNECTION_INFO psConnInfo,
                        UBYTE connect_type,
                        UBYTE protocol_type,
                        RPCONNECTPARAMS *params,
                        RPSECURITY *security)
{
    NDS_STATUS   return_code;
    sockaddr_in     in_addr;
    PFHOSTENT     host_entry;
    char               host_name[MAX_HOST_LENGTH];
    USHORT          host_port;

  int s;

    DEBUG_ENTER(DoTcpUdpConn)
    s = socket(AF_INET,((protocol_type == RP_UDP) ? SOCK_DGRAM : SOCK_STREAM),  0);
    if ( s != INVALID_SOCKET )
    {
        /*
        * Got a socket OK, now fill in the address info
        *
        * The addr structure is supposed to be a PCSOCKADDR.
        * In fact, it's a PSOCKADDR_IN !!!
        */
        in_addr.sin_family = AF_INET;
        /*
        * Parse the params->host_server field for the name & port no.
        */
        host_port = ParseName(params->host_server, host_name);
        if ( !host_port )
        {
          host_port =
            (protocol_type == RP_UDP) ? DEFAULT_UDP_PORT : DEFAULT_TCP_PORT;
        }
        in_addr.sin_port = htons(host_port);

        if ( 0 != (host_entry = gethostbyname((PFCHAR)host_name) ) )
        {
          /*
           * gethostbyname returns the IP adddress in network byte order.
           */
          (void)memcpy((BYTE*)&in_addr.sin_addr, &(host_entry->ip_addr), 4);                   /* IP address  */
          if ( connect(s, (PSOCKADDR)&in_addr, sizeof(in_addr)) == 0 )
          {
            psConnInfo->state = RP_ACTIVE;
            psConnInfo->connection = (BYTE)++connection_count;
            psConnInfo->connect_type = connect_type;
            psConnInfo->socket = s;
            psConnInfo->protocol_type = protocol_type;
            psConnInfo->send_func = DoTcpUdpSend;
            psConnInfo->receive_func = DoTcpUdpReceive;

            return_code = OK;
          }
          else
          {
            /*
             * The connect failed. Return an error code.
            */
            return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
            if(NOT_OK == return_code)
            {
                return_code = CB_SOCKET_CONNECT_FAIL;
            }
            /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
            debug_error(" DoTcpUdpConnect: connect failed", 0,0,0);
          }
        }
        else
        {
          /*
           * gethostbyname failed - probably couldn't find the DNS server.
           */
          return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
          /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
          debug_error(" DoTcpUdpConnect: DNS failed", 0,0,0);
        }
    }
        else
        {
            /*
             * Could not open a socket. Return an error.
             */
            return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
            if(NOT_OK == return_code)
            {
                return_code = CB_SOCKET_INVALID;
            }
      /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
           debug_error(" DoTcpUdpConnect: socket open failed", 0,0,0);
        }
    /* close socket if failed to complete open */
    if (return_code != OK )
    {
      closesocket(s);
    }
    DEBUG_EXIT(DoTcpUdpConn)
    return return_code;
}

/*******************************************************************************
 *
 *  Function Name : ParseName
 *  Description   : Sorts the verifier supplied host name into name and port number
 *
 *  Parameters    : IN: host_server name from the verifier
 *                  OUT: host name stripped of port
 *  Changes       : Nothing
 *  Returns       : port number (or 0 - not a valid port)
 *
 ******************************************************************************/
USHORT  ParseName(char *host_server, char *host_name)
{
    char    *source, *dest;
    int     length;
    USHORT  port = 0;

    if (!host_server)
    {
        /*
         * Verifier failed to give us a string, so give up now.
         */
        *host_name = '\0';
        return 0;
    }
    for (source = host_server, dest = host_name, length = 0 ; length < MAX_HOST_LENGTH ; source++, dest++, length++)
    {
        *dest = *source;
        if ( (*dest == '\0') || (*dest == ':') )
        {
            break;
        }
    }
    if (*source == ':')
    {
        /*
         * Into the port number bit, so terminate the host string.
         * NOTE: not allowed spaces between the ':' and the port number
         */
         *dest = '\0';
         source++;
         while ( isdigit(*source) )
         {
            port = port*10 + *source++ - '0';
         }
    }
    return port;
}
#endif
/*******************************************************************************
 *
 *  Function Name : DoTcpUdpSend
 *  Description   : Does the actual send function for IP type data.
 *
 *  Parameters    : data buffer, length, and the connection info
 *  Changes       : Very little
 *  Returns       : OK if data sent, other wise network error code
 *
 ******************************************************************************/
NDS_STATUS DoTcpUdpSend( UBYTE * send_data, USHORT * length, PSCONNECTION_INFO psConnInfo)
{
    NDS_STATUS  return_code = OK;
    int nBytesSentTotal, nBytesSentNow;

    /*
     * It's unlikely, but possible, that all the data to be sent won't go
     * in the first call to 'socket', so we need to use a loop here.
     *
     * No need to validate params - we will only have got
     * here if everything is hunky-dory.
     */


    DEBUG_ENTER(DoTcpUdpSend)
    for ( nBytesSentTotal = 0 ; nBytesSentTotal < *length ; )
    {
        /*
         * In current version of N3-T007, functions are expected to block until
         * all the data sent, so these sockets can block OK.
         */
        if ( INVALID_SOCKET == (nBytesSentNow = send( psConnInfo->socket,
                        (PFCHAR)send_data, *length,
                        0 ) ) )
        {
            /*
             * Something went wrong, so translate the error code and
             * return to the verifier.
             */
            return_code = TranslateErrorCode( RTIP_ERROR, IpGetLastError() );
      /* BUGFIX: 13/6/2001 use RTIP debug function to aid debugging ("rbs1" is not transferring data) */
            debug_error(" DoTcpUdpSend: send failed", 0,0,0);

            break;
        }
        else
        {
            nBytesSentTotal += nBytesSentNow;
            /*BUGFIX CQ 875334 : Change the data pointer for packets after the first packet*/
            send_data = send_data + nBytesSentNow;
        }
    } /* End of the 'for' loop */

    *length = nBytesSentTotal;
    DEBUG_EXIT(DoTcpUdpSend)
    return return_code;
}
/*******************************************************************************
 *
 *  Function Name : DoRawSend
 *  Description   : Does the actual send function for raw data.
 *
 *  Parameters    : data buffer, length, and the connection info
 *  Changes       : Very little
 *  Returns       : OK if data sent, other wise error code
 *
 ******************************************************************************/
NDS_STATUS DoRawSend( UBYTE * send_data, USHORT * length, PSCONNECTION_INFO psConnInfo)
{
    NDS_STATUS  return_code = OK;

    DEBUG_ENTER(DoRawSend)
    XtraPrintLine1("DoRawSend send %d", *length);
    return_code = PutModemString(send_data, *length, length);
/*
 * BUGFIX: CQ: 5541
 * On successful send, return OK, not MODEM_TRANSFER_OK.
 */
    if ( return_code == MODEM_TRANSFER_OK )
    {
        return_code = OK;
    }
    else
    {
        return_code = NOT_OK;
    }
    XtraPrintLine1("DoRawSend ret code %d", return_code);
    return return_code;
}

/**********************************************

                    UTILITY FUNCTIONS

                            ************************************************/

/*******************************************************************************
 *
 *  Function Name : CompareServiceRef
 *  Description   : Compares service references
 *
 *  Parameters    : NDS_SERVICE_REF
 *  Changes       :
 *  Returns       : int; 0 = not identical, 1 = identical
 *
 ******************************************************************************/
#if 0
int CompareServiceRef(NDS_SERVICE_REF *service1, NDS_SERVICE_REF *service2)
{
#define NOT_IDENTICAL   0
#define IDENTICAL       1
/*
   The reasoning behind this function is that the verifier may not know
   proprietary service reference definitions,
   so why are they using NDS_SERVICE_REF? (& int returns?)
   I don't like this function (bpw)
*/

    if ((service1->service_id == service2->service_id) &&
        (service1->xponder_id == service2->xponder_id) &&
        (service1->network_id == service2->network_id)    )
        return(IDENTICAL);
    else
        return(NOT_IDENTICAL);
}


void GetSecureAdr(void)
{
    /* should return LONG - does this matter? */
    return;
}
#endif

/*******************************************************************************
 *
 *  Function Name : TranslateErrorCode
 *  Description   : Maps general error codes to the nearest verifer error.
 *
 *  Parameters    : Domain, error code
 *  Changes       : Nothing
 *  Returns       : Nearest verifier error code
 *
 ******************************************************************************/
NDS_STATUS TranslateErrorCode( ERROR_DOMAIN domain, int error_code )
{
    NDS_STATUS verifier_error;
    /*
     * This routine maps error codes to the nearest verifier code.
     * It supports the concept of domains - ie where the error code
     * was generated.
     * Currently, only RTIP originated error codes are mappoed.
     */
    if ( domain == RTIP_ERROR )
    {
        /*
         * When mode error codes are defined, add them here.
         */
        switch(error_code)
        {
            /*CQ-UK 150690 fix*/
            case E_NOTSOCK:
            verifier_error = CB_SOCKET_INVALID;
            break;
            case E_ADDRINUSE:
            verifier_error= CB_SOCKET_IN_USE;
            break;
            case E_ADDRNOTAVAIL:
            verifier_error = CB_SOCKET_CONNECT_FAIL;
            break;
            default:
            verifier_error = NOT_OK;
            break;
        }
    }
    else
    {
        /*
         * Unknown source of the error message.
         */
        verifier_error = NOT_OK;
    }
    return verifier_error;
}

/*******************************************************************************
 *
 *  Function Name : GetSmsCallbackData
 *  Description   : I have no idea. This is to cure a link fail.
 *
 *  Parameters    : None
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

/* commented out to cure multiple definition

NDS_STATUS GetSmsCallbackData ( NDS_BYTE *data, int *data_length )
{
    return OK;
}
*/

/*******************************************************************************
 *
 *  Function Name : ExpandText
 *  Description   : Expands out the string to include password, user etc.
 *
 *  Parameters    : outbuf - the buffer to hold the expanded string
 *                  username - the username (doh!)
 *                  password - the password
 *
 *  Changes       : Nothing
 *  Returns       : the number of characters in the output buffer
 *
 ******************************************************************************/
static USHORT ExpandText(char *outbuf, BYTE *cur_txt, char *username, char *password)
{
#define MAXPARM 5
    char *inbuf;
    char *parm[MAXPARM];
    char sempty[] = "";
    UBYTE i;
    USHORT len;

    DEBUG_ENTER(ExpandText)
    inbuf = (char *)cur_txt;
    for (i=0; i<MAXPARM; i++)
        parm[i]=sempty;
    i=0;
    if (*inbuf==':')
    {
        while (*(++inbuf)!=':')
        {
            if (i<MAXPARM)
            {
                switch (toupper(*inbuf))
                {
                    case 'U':
                    parm[i++]=username;
                    break;
                    case 'P':
                    parm[i++]=password;
                    break;
                    case '\0':
                    inbuf = (char *)cur_txt-1;
                    default:
                        ;
                }
            }
        }
        inbuf++;
    }
    len = (USHORT)sprintf(outbuf,inbuf,parm[0],parm[1],parm[2],parm[3],parm[4]);

    XtraPrintLine2("Exp %s", outbuf);
    return len;
}

NDS_STATUS PlayLoginScript(SCRIPT_COMMAND * cur_command, char * username, char * password)
{
    NDS_STATUS stat;
    int timeout;
    BYTE *cur_txt, *base_txt;
    USHORT len, tr_len;
    char outbuf[132];

    DEBUG_ENTER(PlayLoginScript)
    if ( cur_command == NULL )
    {
        return( (NDS_STATUS) OK );
    }

    base_txt = (BYTE *) cur_command;

    while ( cur_command->opcode != (BYTE)SCRIPTEND )
    {
        /*
         * If the card was removed anywhere during the session,
         * carrier_dropped variable will be set to FALSE.
         * If carrier was dropped by the ACC then carrier_present will
         * reflect this.
         */
        if (carrier_present == FALSE)
        {
            return( (NDS_STATUS) NOT_OK );
        }
        /*
         * Timeout in 10s miliseconds
         */
        timeout = ((cur_command->timeout[0] << 8) + cur_command->timeout[1]);

        cur_txt = base_txt + (int) cur_command->param;

        switch (cur_command->opcode)
        {
            case PAUSE:
            /*
             * Calculate an amount of timer tickes to wait
             */
            XtraPrintLine("PLS wait");
            OSTimeDly ( (USHORT)((TIMER_TICKS_P_SEC * timeout)/100L ));
            break;

            case TRANSMIT:
            len = ExpandText(outbuf,cur_txt,username,password);
            stat = PutModemString ((NDS_BYTE *)outbuf, len, &tr_len);
/* *** Verifier debug output *** */
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef CB_FLOW_CONTROL                  /* Feature control level */
            {
                NDS_BYTE prn_buf[64];
                sprintf((char *)prn_buf, "NDS. Callback TRANSMIT len = %d, stat = %X", (int)len, (int)stat);
                CaDebugPrintLine(prn_buf);
            }
#endif
#endif

            if ( stat != (NDS_STATUS)CARRIER_PRESENT )
            {
                XtraPrintLine("PLS not ok (carrier)");
                return ( (NDS_STATUS) NOT_OK );
            }
            XtraPrintLine("PLS tx ok");
            break;

            case WAITEXACT:
            stat = LscriptWaitExact ((USHORT)timeout, cur_txt);
            if ( stat != (NDS_STATUS) OK )
            {
                XtraPrintLine("PLS not ok (w xct)");
                return ( (NDS_STATUS) NOT_OK );
            }
            XtraPrintLine("PLS w xct ok");
            break;

            case WAITQUICK:
            stat = LscriptWaitQuick ((USHORT)timeout, cur_txt);
            if ( stat != (NDS_STATUS) OK )
            {
                XtraPrintLine("PLS not ok (w qu)");
                return ( (NDS_STATUS) NOT_OK );
            }
            XtraPrintLine("PLS w qu ok");
            break;

            case WAITFOR:
            stat = LscriptWaitFor ((USHORT)timeout, cur_txt);
            if ( stat != (NDS_STATUS) OK )
            {
                XtraPrintLine("PLS not ok (w 4)");
                return ( (NDS_STATUS) NOT_OK );
            }
            XtraPrintLine("PLS w4 ok");
            break;

            default:
            XtraPrintLine("PLS not ok (?)");
            return ( (NDS_STATUS) NOT_OK );
        } /* switch */

        cur_command++;
    } /* while */

    DEBUG_EXIT(PlayLoginScript)
    return ( (NDS_STATUS) OK );
}

/**************************************************************************/
/* WaitExact:   Wait for an exact string to be received over the modem.   */
/*                                                                        */
/*      Input:                                                            */
/*         timeout          Command timeout paramter.                     */
/*         *wait_string       Pointer to string to wait for.              */
/*                                                                        */
/*      Output:                                                           */
/*                                                                        */
/*      Returns:   Status indicating success or failure.                  */
/*                                                                        */
/**************************************************************************/
static NDS_STATUS LscriptWaitExact (USHORT timeout, BYTE *wait_string)
{
    /*
     * This routine performs the WAITEXACT script command. It waits for
     * exactly the specified string to be received from the host computer
     * over the modem. It returns either as soon as the specified string is
     * received, after the specified timeout, or on an error condition.
     *
     * This primitive is used when expecting an exact string and not a
     * substring within other valid data. Therefore, it tolerates only
     * a maximum number of incorrect characters before the expected string,
     * since they may be caused by noise, and then fails.
     *
     * The number of incorrect characters is set arbitarily set to 3,
     * according to N3-T003.
     */
    USHORT  r_len = 0;       /* Actual length returned by GetModemString. */
    UBYTE    inchar = 0;     /* Character read from modem. */
    BYTE    *string_ptr;    /* Pointer to specified wait string. */
    NDS_STATUS  stat;

    unsigned long start_ticks; /* Time stamp at start of procedure in OS
                  tick time units. Used to measure total elapsed
                  time waiting for string. */

    unsigned long total_ticks;      /* The timeout parameter in timer ticks */

    DEBUG_ENTER(WaitExact)
    /*
     * The procedure is as follows:
     *
     * Read one character at a time. If the received character matches the
     * next character in the waitquick string, expect the next character in the
     * string. If it does not match go back to looking for the first character
     * in the wait string. If all the characters in the waitquick string are
     * received consecutively, return success.
     *
     * Each character is read via GetModemString. The timeout parameter used
     * in the first read is the total timeout parameter specified to this
     * routine. (This timeout parameter is in OS tick time units.)
     * For each successive read the remaining time until timeout is used.
     */
    if ( *wait_string == '\0' )
    {
        DEBUG_EXIT(WaitExact)
        return ( (NDS_STATUS) OK );
    }
    /*
     * Setup.
     */
    string_ptr = wait_string;
    start_ticks = OSTimeGet();

    total_ticks = (unsigned long)(TIMER_TICKS_P_SEC * timeout); /* GetModemString expects a timeout in clock ticks CQ13743 & 13687 - 4/11/2002 - IB  */
    /*
     * Read single characters from the modem and compare to the waitquick
     * string until the entire string is received, there is a modem failure
     * or the maximum number of characters has been read.
     */
/* *** Verifier debug output *** */
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef CB_FLOW_CONTROL                  /* Feature control level */
{
    NDS_BYTE prn_buf[64];
    sprintf((char *)prn_buf, "NDS. Callback WaitExact->GetModemString ");
    CaDebugPrintLine(prn_buf);
}
#endif
#endif

    for (;;)
    {
        stat = GetModemString(&inchar, 1, (USHORT)(total_ticks), &r_len);
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef CB_FLOW_CONTROL                  /* Feature control level */
 {
    NDS_BYTE prn_buf[64];
    sprintf((char *)prn_buf, "\tr_len=%d, stat=%d", (int)r_len, (int)stat);
    CaDebugPrintLine(prn_buf);
 }
#endif
#endif
        if ( !(stat & (NDS_STATUS)CARRIER_PRESENT) )
        {
            return ( (NDS_STATUS) NOT_OK );
        }
        if ( r_len == 1 )
        {
            if (inchar == *string_ptr)
            {
        /* Characters match. Expect the next character in the string. */
                ++string_ptr;
                if ( *string_ptr == '\0' )
        /* End of waitquick string. String has been received. */
                return( (NDS_STATUS) OK );
            }
            else
            {
        /* No match. Start again from beginning of string. */
                string_ptr = wait_string;
            }
        }
        if ( TimedOut(start_ticks, total_ticks) || (carrier_present == FALSE) )
        {
            return( (NDS_STATUS) NOT_OK );
        }
    }
}

/**************************************************************************/
/* WaitQuick:  Wait for a particular string to be received over the modem.*/
/*             This string may be embedded in a larger string. Return     */
/*             immediately upon receipt of the string.                    */
/*                                                                        */
/*      Input:                                                            */
/*         timeout          Command timeout paramter.                     */
/*         *wait_string       Pointer to string to wait for.              */
/*                                                                        */
/*      Output:                                                           */
/*                                                                        */
/*      Returns:   Status indicating success or failure.                  */
/*                                                                                                                                                */
/**************************************************************************/
static NDS_STATUS LscriptWaitQuick (USHORT timeout, BYTE *wait_string)
{
    /*
     * This routine performs the WAITQUICK script command. It waits for the
     * specified string to be received from the host computer over the modem.
     * It returns either when the specified string is received, when the
     * specified string is not received during the specified timeout, or on an
     * error condition.
     *
     * This primitive is used when the expected string is a substring within
     * other valid data.
     *
     * Characters that arrive prior to the expected string, or before the
     * timeout occurs, are swallowed.
     */
    USHORT  r_len = 0;       /* Actual length returned by GetModemString. */
    UBYTE    inchar = 0;     /* Character read from modem. */
    BYTE    *string_ptr;    /* Pointer to specified wait string. */
    NDS_STATUS  stat;

    unsigned long start_ticks; /* Time stamp at start of procedure in OS
                  tick time units. Used to measure total elapsed
                  time waiting for string. */

    unsigned long total_ticks;      /* The timeout parameter in timer ticks */

    /*
     * The procedure is as follows:
     *
     * Read one character at a time. If the received character matches the
     * next character in the waitquick string, expect the next character in the
     * string. If it does not match go back to looking for the first character
     * in the wait string. If all the characters in the waitquick string are
     * received consecutively, return success.
     *
     * Each character is read via GetModemString. The timeout parameter used
     * in the first read is the total timeout parameter specified to this
     * routine. (This timeout parameter is in OS tick time units.)
     * For each successive read the remaining time until timeout is used.
     */
    if ( *wait_string == '\0' )
    {
        return ( (NDS_STATUS) OK );
    }
    /*
     * Setup.
     */
    string_ptr = wait_string;
    start_ticks = OSTimeGet();

    total_ticks = (unsigned long)(TIMER_TICKS_P_SEC * timeout);  /* GetModemString expects a timeout in clock ticks CQ13743 & 13687 - 4/11/2002 - IB  */
    /*
     * Read single characters from the modem and compare to the waitquick
     * string until the entire string is received, there is a modem failure
     * or the maximum number of characters has been read.
     */
/* *** Verifier debug output *** */
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef CB_FLOW_CONTROL                  /* Feature control level */
{
    NDS_BYTE prn_buf[64];
    sprintf((char *)prn_buf, "NDS. Callback WaitQuick");
    CaDebugPrintLine(prn_buf);
}
#endif
#endif

    for (;;)
    {
        stat = GetModemString(&inchar, 1, (USHORT)(total_ticks), &r_len);
        if ( !(stat & (NDS_STATUS)CARRIER_PRESENT) )
        {
            return ( (NDS_STATUS) NOT_OK );
        }
        if ( r_len == 1 )
        {
            if (inchar == *string_ptr)
            {
        /* Characters match. Expect the next character in the string. */
                ++string_ptr;
                if ( *string_ptr == '\0' )
        /* End of waitquick string. String has been received. */
                    return( (NDS_STATUS) OK );
            }
            else
            {
        /* No match. Start again from beginning of string. */
                string_ptr = wait_string;
            }
        }
        if ( TimedOut(start_ticks, total_ticks) || (carrier_present == FALSE) )
        {
            return( (NDS_STATUS) NOT_OK );
        }
    }
}


/**************************************************************************/
/* WaitFor:   Wait for a particular string to be received over the modem. */
/*            This string may be embedded in a larger string.             */
/*                                                                        */
/*      Input:                                                            */
/*         timeout          Command timeout paramter.                     */
/*         *wait_string       Pointer to string to wait for.              */
/*                                                                        */
/*      Output:                                                           */
/*                                                                        */
/*      Returns:   Status indicating success or failure.                  */
/*                                                                        */
/**************************************************************************/
static NDS_STATUS LscriptWaitFor (USHORT timeout, BYTE *wait_string)
{
    /*
     * This routine performs the WAITFOR script command. According to N3-T003A
     * it must wait for the given string from the modem, or for 240 chars, or
     * until the timeout period.
     *
     * Apparently, even if the string IS received, then still wait for the timeout.
     */
    USHORT  r_len = 0;      /* Actual length returned by GetModemString. */
    UBYTE   inchar = 0;     /* Character read from modem. */
    BYTE    *string_ptr;    /* Pointer to specified wait string. */
    NDS_STATUS  stat;

    unsigned long start_ticks; /* Time stamp at start of procedure in OS
                  tick time units. Used to measure total elapsed
                  time waiting for string. */

    unsigned long total_ticks;      /* The timeout parameter in timer ticks */
    /*
     * The procedure is as follows:
     *
     * Read one character at a time. If the received character matches the
     * next character in the waitfor string, expect the next character in the
     * string. If it does not match go back to looking for the first character
     * in the wait string. If all the characters in the waitquick string are
     * received consecutively, return success.
     *
     * Each character is read via GetModemString. The timeout parameter used
     * in the first read is the total timeout parameter specified to this
     * routine. (This timeout parameter is in OS tick time units.)
     * For each successive read the remaining time until timeout is used.
     */
    if ( *wait_string == '\0' )
    {
        return ( (NDS_STATUS) OK );
    }
    /*
     * Setup.
     */
    string_ptr = wait_string;
    start_ticks = OSTimeGet();

    total_ticks = (unsigned long)(TIMER_TICKS_P_SEC * timeout);  /* GetModemString expects a timeout in clock ticks CQ13743 & 13687 - 4/11/2002 - IB  */
    /*
     * Read single characters from the modem and compare to the waitquick
     * string until the entire string is received, there is a modem failure
     * or the maximum number of characters has been read.
     */
/* *** Verifier debug output *** */
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef CB_FLOW_CONTROL                  /* Feature control level */
{
    NDS_BYTE prn_buf[64];
    sprintf((char *)prn_buf, "NDS. Callback WaitFor->GetModemString ");
    CaDebugPrintLine(prn_buf);
}
#endif
#endif

    for (;;)
    {
        stat = GetModemString(&inchar, 1, (USHORT)(total_ticks), &r_len);
#ifdef DEBUG_OUTPUT_ON                  /* Debug output enabled */
#ifdef CB_FLOW_CONTROL                  /* Feature control level */
 {
        NDS_BYTE prn_buf[64];
        sprintf((char *)prn_buf, "\tr_len=%d, stat=%d ", (int)r_len, (int)stat);
        CaDebugPrintLine(prn_buf);
 }
#endif
#endif
        if ( !(stat & (NDS_STATUS)CARRIER_PRESENT) )
        {
            return ( (NDS_STATUS) NOT_OK );
        }
        if ( r_len == 1 )
        {
            if (inchar == *string_ptr)
            {
        /* Characters match. Expect the next character in the string. */
                ++string_ptr;
                if ( *string_ptr == '\0' )
        /* End of waitquick string. String has been received. */
                    return( (NDS_STATUS) OK );
            }
            else
            {
        /* No match. Start again from beginning of string. */
                string_ptr = wait_string;
            }
        }
        if ( TimedOut(start_ticks, total_ticks) || (carrier_present == FALSE) )
        {
            return( (NDS_STATUS) NOT_OK );
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : TimedOut
 *  Description   : A utility function to determine if the time out has
 *                  expired. Slightly expanded to handle the wrap around
 *                  every 11 minutes. Fails for timeout > 20 mins.
 *
 *  Parameters    : start_ticks - the OS tick count when the timeout started
 *                  total_ticks - the length of the timeout in OS ticks
 *
 *  Changes       : Nothing
 *  Returns       : TRUE - the timeout has expired
 *                  FALSE - keep waiting
 *
 ******************************************************************************/
BOOLEAN TimedOut(unsigned long start_ticks, unsigned long total_ticks)
{
    unsigned long curr_ticks;       /* Time stamp after receiving of char . */
    unsigned long ticks_elapsed;    /* Number of ticks waited so far */
    /*
     * Now check the timeout stuff. The slightly convoluted logic is
     * to handle the case where the OSTimeGet ticks has overflowed.
     * With a 10ms tick, this occurs after 655 seconds = 11 mins !!!
     */
    curr_ticks = OSTimeGet();
    if ( curr_ticks >= start_ticks )
    {
        ticks_elapsed = curr_ticks - start_ticks;
    }
    else
    {
        ticks_elapsed = ( (ULONG)(-1) - start_ticks + curr_ticks );
    }
    if ( ticks_elapsed > total_ticks )
        return TRUE;
    else
        return FALSE;
}
#endif /*EXTENDED_RETURN_PATH*/


