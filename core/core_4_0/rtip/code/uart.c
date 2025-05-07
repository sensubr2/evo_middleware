/* ************************************************************************   */
/* UART.C - Interface to HDI Serial Driver                                    */
/* ************************************************************************   */
/*                                                                            */
/* This module replaces the Portable UART driver supplied by EBS              */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"
#include "rtip.h"  
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h" 
#include <string.h>
#include "os.h"

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))

#include "circ_buf.h"
#include "hdiRs232.h"
#include "hdiEvent.h"
#include "uart.h"
#include "ipevent.h"
#include "coretask.h"
#include "xtype.h"
#include "apitype.h"  /* for STATUS - needed by in_modem.h */
#include "apimodem.h" /* needed by in_modem.h */
#include "in_modem.h" /* for CORE_PL_RX_DATA_AVAILABLE */
#include "apiofs.h"   /* needed by ip_util.h */
#include "ip_util.h"  /* for IP_PL_INTERFACE_STATUS */


#ifndef UART_LOGGING    /* may be defined on compiler command line */
#define UART_LOGGING 0  /* 0 disables logging, */
                        /* 1 enables Tx only,  */
                        /* 2 enables Rx only,  */
                        /* 3 enables both      */
#endif


/* Payload for IP_EV_RS232_RX_DATA event - identical to
   CORE_EV_RX_DATA_AVAILABLE payload generated for modem */
typedef CORE_PL_RX_DATA_AVAILABLE IP_PL_RS232_RX_DATA;




#if (UART_LOGGING != 0)

  char debugIndex = 0; /* cyclic pointer */

  struct debugBuf_s
  {
    enum
    {
      eNone = 0,
      eTx,
      eRx
    }
    direction;
    enum
    {
      eVoid = 0,
      eInReq,
      eIn,
      eOut
    }
    event;
    void  *ptr;
    int   len;
    ULONG timestamp;
  }
  debugBuf[256];  /* indexed cyclically by byte-sized pointer */

#define UART_LOG(d, e, p, l) { \
  struct debugBuf_s *pDbg = &debugBuf[debugIndex++]; \
  pDbg->direction = d; \
  pDbg->event = e; \
  pDbg->ptr = (void *)p; \
  pDbg->len = l; \
  pDbg->timestamp = ks_get_ticks(); }
#endif

#if (UART_LOGGING == 1 || UART_LOGGING == 3)
  #define UART_LOG_TX(e, p, l)  UART_LOG(eTx, e, p, l)
#else
  #define UART_LOG_TX(e, p, l)  /* expands to nothing */
#endif

#if (UART_LOGGING == 2 || UART_LOGGING == 3)
  #define UART_LOG_RX(e, p, l)  UART_LOG(eRx, e, p, l)
#else
  #define UART_LOG_RX(e, p, l)  /* expands to nothing */
#endif


/* ********************************************************************   */
/* See uartport.h for description of UART_INFO                            */
/* This structure stores info used by the uart porting layer as well as   */
/* by uart.c itself.  This structure is filled by rtipUartInit() and      */
/* and uart_hw_init()                                                     */
UART_INFO  uart_info_arry[CFG_NUM_RS232];


/* ********************************************************************       */
/* rtipUartInit() - formerly named uart_init()   Initialize the uart driver.  */
/*                                                                            */
/* This function is called when the application calls xn_attach().            */
/* This function calls uart_hw_init() for hardware-specific initialization.   */
/* See UARTPORT.C for porting information.                                    */
/*                                                                            */

BOOLEAN rtipUartInit(
    int         minor_number,       /* minor number (index into uart_info_arry) */
    PIFACE      rs232_pi,           /* Pointer to the device driver. */
    char        handshake_type,     /* (N)one (D)tr/Dsr (R)ts/Cts */
    int         baud_rate,          /* Baud rate - see above */
    int         comm_port,          /* Comm Port (1-CFG_COMM_NUM) 
                                       NB: We use this to differentiate 
                                       between RS-232/External Modem and 
                                       Internal Modem */
    byte        framing_char,       /* PPP Framing Character */
    PFBYTE      input_buffer,       /* Pre-allocated buffer       (optional) */
    int         input_buffer_len,   /* Pre-allocated buffer size  (optional) */
    PFBYTE      output_buffer,      /* Pre-allocated buffer       (optional) */
    int         output_buffer_len   /* Pre-allocated buffer size  (optional) */
    )
{
  PUART_INFO uinfo;
  BOOLEAN bRet = TRUE;
  LOW_SPEED_BAUD_RATES hdiBaudRate;
  FLOW_CONTROL_METHODS hdiFlowControl;

  ARGSUSED_INT(framing_char);
  
  uinfo = get_uinfo_struct(minor_number);
  if (!uinfo)
  {
    return FALSE;
  }
  
  tc_memset((PFBYTE)uinfo, 0, sizeof(*uinfo));    /* Start clean  */

  uinfo->comm_port = comm_port; /* already validated in rs232_init() */

  /* Translate params to HDI values */
  switch (baud_rate)
  {
  case 3:
    hdiBaudRate = BAUD_300;
    break;
  case 6:
    hdiBaudRate = BAUD_600;
    break;
  case 12:
    hdiBaudRate = BAUD_1200;
    break;
  case 18:
    hdiBaudRate = BAUD_1800;
    break;
  case 24:
    hdiBaudRate = BAUD_2400;
    break;
  case 36:
    hdiBaudRate = BAUD_3600;
    break;
  case 48:
    hdiBaudRate = BAUD_4800;
    break;
  case 72:
    hdiBaudRate = BAUD_7200;
    break;
  case 96:
    hdiBaudRate = BAUD_9600;
    break;
  case 144:
    hdiBaudRate = BAUD_14400;
    break;
  case 192:
    hdiBaudRate = BAUD_19200;
    break;
  case 288:
    hdiBaudRate = BAUD_28800;
    break;
  case 384:
    hdiBaudRate = BAUD_38400;
    break;
  case 576:
    hdiBaudRate = BAUD_57600;
    break;
  case 768:
    hdiBaudRate = BAUD_76800;
    break;
  case 1152:
    hdiBaudRate = BAUD_115200;
    break;
  default:
    DEBUG_ERROR("rtipUartInit - bad baud rate = ", EBS_INT1, baud_rate, 0);
    hdiBaudRate = BAUD_9600;
    break;
  }

  switch (handshake_type)
  {
  case 'N':    /* None    */
    hdiFlowControl = NO_FLOW_CONTROL;
    break;
  case 'D':    /* DTR/DSR */
  case 'R':    /* RTS/CTS */
    hdiFlowControl = HW_FLOW_CONTROL;
    break;
  default:
    hdiFlowControl = NO_FLOW_CONTROL;
    break;
  }

  /* Now set up the input and output buffers             */
  /* Either use the static method or the dynamic method  */
  if (!input_buffer)
  {
    /* We need to allocate an input buffer */
    input_buffer_len = CFG_ETHERSIZE + CB_OVERHEAD;
    uinfo->input_dcu = os_alloc_packet(input_buffer_len, RS232_BUF_ALLOC);
    if (!uinfo->input_dcu)
    {
      DEBUG_ERROR("rtipUartInit - No buffers = ", NOVAR, 0, 0);
      bRet = FALSE;
    }
    else
    {
      input_buffer = DCUTODATA(uinfo->input_dcu);
    }
  }

  if (input_buffer)
  {
    uinfo->input_queue = CB_INIT(input_buffer, (USHORT)input_buffer_len);
  }

  if (!output_buffer)
  {
    /* We need to allocate an output buffer */
    output_buffer_len = CFG_ETHERSIZE + CB_OVERHEAD;
    uinfo->output_dcu = os_alloc_packet(output_buffer_len, RS232_BUF_ALLOC);
    if (!uinfo->output_dcu)
    {
      DEBUG_ERROR("rtipUartInit - No buffers = ", NOVAR, 0, 0);
      bRet = FALSE;
    }
    else
    {
      output_buffer = DCUTODATA(uinfo->output_dcu);
    }
  }
  
  if (output_buffer)
  {
    uinfo->output_queue = CB_INIT(output_buffer, (USHORT)output_buffer_len);
  }


  if (bRet)
  {
    uinfo->minor_number = minor_number;
    
    if (comm_port == INTERNAL_MODEM_PORT)
    {
      /* Grab the internal modem (if CA isn't hogging it) */
      if (NewAccessModem(&uinfo->modem_tag, IP_EV_QUEUE, input_buffer, (USHORT)input_buffer_len, 5) != OK)
      {
        DEBUG_ERROR("NewAccessModem failed", NOVAR, 0, 0);
        bRet = FALSE;
      }
    }
    else
    {
      bRet = (HDISetRS232BaudRate(hdiBaudRate) == OK &&
              HDISetRS232FlowControl(hdiFlowControl) == OK);
    }
  }

  if (bRet)
  {
    /* delayed this so it can be used to determine when interface
       is open - see uartIsOpen() */
    uinfo->rs232_pi = rs232_pi;
  }
  else
  {
    /* we must release any buffers we allocated */
    if (uinfo->input_dcu)
    {
      os_free_packet(uinfo->input_dcu);
    }

    if (uinfo->output_dcu)
    {
      os_free_packet(uinfo->input_dcu);
    }
  }
  
  return bRet;
}

/* *************************************************************************   */
/* uart_close() - Stop the uart driver.  No more interrupts or signals.        */
/*                                                                             */
/* This function is called when xn_interface_close() is called.                */
/*                                                                             */
void uart_close(int minor_number)
{
  PUART_INFO uinfo;
  MODEM_HOOK_STATUSES hook_status;
  
  uinfo = get_uinfo_struct(minor_number);

  if (uinfo)
  {
    if (uinfo->comm_port == INTERNAL_MODEM_PORT)
    {
      if (ReleaseModem(uinfo->modem_tag, &hook_status) != OK || 
          hook_status != MODEM_ON_HOOK)
      {
        DEBUG_ERROR("ReleaseModem failed ", NOVAR, 0, 0);
      }
      else
      {
        uinfo->modem_tag = 0;
      }
    }
    else
    {
      HDICancelRS232Tx();
    }

    /* free any buffers allocated by rtipUartInit */
    if (uinfo->output_dcu)
    { 
      os_free_packet(uinfo->output_dcu);
    }
    if (uinfo->input_dcu) 
    {   
      os_free_packet(uinfo->input_dcu);
    }
    
    tc_memset((PFBYTE)uinfo, 0, sizeof(*uinfo));
  }
}



/* *************************************************************************   */
/* uart_send() - UART Transmit Routine                                         */
/*                                                                             */
/* This routine sends data over the serial port by passing it to the HDI       */
/* driver.                                                                     */
/* It never blocks.  It returns the number of bytes that it was actually       */
/* able to queue up.  Returns -1 on error.                                     */
/*                                                                             */


int uart_send(int minor_number, PFBYTE pb, int length)
{
  PUART_INFO uinfo;
  void *pq;
  int room;
  int partlen;
  int n_to_send;
  int n_sent = 0;
  UBYTE *start_at;
 
  uinfo = get_uinfo_struct(minor_number);

  if (!uinfo)
  {
    return (-1);
  }

  pq = uinfo->output_queue;

  UART_LOG_TX(eInReq, CB_INPOINTER(pq), length);

  room = CB_ROOM(pq); /* No need to lock for this: it can only get bigger */

  n_to_send = length;

  if (n_to_send > room)
  {
    n_to_send = room;  /* Just send what we can fit into the buffer */
  }

  partlen = CB_INBUFFTOEND(pq);

  if (partlen > n_to_send)
  {
    partlen = n_to_send;
  }

  while (partlen)
  {
    start_at = CB_INPOINTER(pq);
    tc_movebytes(start_at, pb, partlen);

    UART_LOG_TX(eIn, start_at, partlen);
    
    /* Pass the queued data to the appropriate HDI driver (it may reject it) 
       put the length in the request tag, so we can de-queue the
       same number of bytes when the Tx Complete event comes back */
    if (uinfo->comm_port == INTERNAL_MODEM_PORT)
    {
      /* We are using the internal PSTN modem */
      if (NewModemTxBuffer(uinfo->modem_tag, start_at, (USHORT)partlen, (TAG)(partlen)) != OK)
      {
        /* Driver rejected the request: stop right here without adjusting pointer */
        break;
      }
    }
    else
    {
      /* We are using RS-232 or External PSTN modem */
      if (HDIRequestRS232Tx(start_at, (USHORT)partlen, (TAG)(partlen), 0) != OK)
      {
        /* Driver rejected the request: stop right here without adjusting pointer */
        break;
      }
    }
    
    /* Driver accepted the data, adjust pointers etc. */
    pb += partlen;
    CB_MOVEINPOINTER(pq, partlen);
    n_sent += partlen;
       
    /* Prepare next part (if any) */
    partlen = n_to_send - n_sent;
  }   

  if (n_sent < length)
  {
    /* CIRCULAR BUFFER IS FULL!!!!!                           */
    /* wake me up (via ks_invoke_output) when there is enough */
    /* room to send the rest of the data                      */
    CB_SETFREETHRESHOLD(pq, length - n_sent);
  }

  return n_sent;
}
  

/* ***********************************************************************   */
void uart_raw_mode(int minor_number, BOOLEAN raw_on)
{
  PUART_INFO uinfo;

  uinfo = get_uinfo_struct(minor_number);

  DEBUG_ASSERT(uinfo,"uart_raw_mode: invalid minor number: ",EBS_INT1,minor_number,0);

  if (uinfo)
  {
    /* Disable interrupts because uinfo->raw_mode is used by the ISR   */
    /* we don't want munging to happen.                                */
    OS_ENTER_CRITICAL();
    uinfo->raw_mode = raw_on;
    OS_EXIT_CRITICAL();
  }
}


/* ***********************************************************************   */
PUART_INFO get_uinfo_struct(int minor_number)
{
  if (minor_number >= CFG_NUM_RS232)
  {
    DEBUG_ERROR("uart: minor number too big (Increase CFG_NUM_RS232?) minor =",EBS_INT1, minor_number, 0);
    return 0;
  }
  return ((PUART_INFO) &uart_info_arry[minor_number]);
}

/* ***********************************************************************   */
/* setup to trigger call to ks_invoke_output when circular buffer            */
/* gets down to trigger characters in it                                     */
void uart_setouttrigger(PRS232_IF_INFO pif_info, int trigger)
{
  PUART_INFO uinfo;
  void *pq;

  uinfo = get_uinfo_struct(pif_info->index);
  if (uinfo)
  {
    pq = uinfo->output_queue;
    CB_SETFREETHRESHOLD(pq, CB_CAPACITY(pq) - trigger);
  }
}

/* *********************************************************************** 
 * NDS Added Functions
 * *********************************************************************** 
 * Function used by low speed data task to determine whether any low speed
 * data can be echoed on the RS232 port. If this function returns TRUE,
 * the RS232 port is in use for PPP, so any low speed data will be
 * silently discarded.
 */
BOOLEAN uartIsOpen(int minor_number)
{
  PUART_INFO uinfo;

  uinfo = get_uinfo_struct(minor_number);

  /* NB. Internal Modem doesn't use this Port, so returns FALSE */
  return (uinfo && uinfo->rs232_pi && uinfo->comm_port == RS_232_PORT);
}


/* *********************************************************************** 
 * Called from IP Event Task to handle the HDI_EV_RS232_TX_COMPLETE and
 * HDI_EV_MODEM_TX_COMPLETE events, indicating a completed buffer
 * transmission.
 *
 * RS232 event:
 * The RS232 event from the HDI driver is forwarded from the Low Speed Task,
 * where it is initially sent.
 * The request_tag in the message was the length of the buffer, the
 * event_qualifier unused.
 */
void handleHdiEvTxComplete(void *payload)
{
  HDI_PL_TX_COMPLETE *pl = (HDI_PL_RS232_TX_COMPLETE *)payload;
  PUART_INFO uinfo;
  void *pq;
  int n_sent;
  
  uinfo = get_uinfo_struct(MINOR_0);
  if (uinfo)
  {
    /* For Internal modem, filter on the qualifier, though we don't expect
       to see any for other (old) modem sessions */
    if (uinfo->comm_port != INTERNAL_MODEM_PORT ||
        uinfo->modem_tag == pl->event_qualifier)
    {
      n_sent = (int)pl->request_tag;
      pq = uinfo->output_queue;

      UART_LOG_TX(eOut, CB_OUTPOINTER(pq), n_sent);
    
      /* Sent data never wraps */
      CB_MOVEOUTPOINTER(pq, n_sent);
                    
      /* If last send was incomplete, trigger will have been set so we must
         wake up the IP stack */
      if (CB_CHECKFREETHRESHOLD(pq))
      {
        CB_CLEARFREETHRESHOLD(pq);
        ks_invoke_output(uinfo->rs232_pi);
      }
    }
  }
}

/* *********************************************************************** 
 * Passed-on call from CORERequestRS232RxDataBuffer in low_spd.c
 * Driver is requesting a buffer for incoming data.
 */
HDI_STATUS uartRequestRxDataBuffer(USHORT length,
                                   PACKET_TRANSFER_PARAMS *buffer_params_p)
{
  HDI_STATUS status = NOT_OK;
  PUART_INFO uinfo;
  void *pq;
  USHORT partlen;
  
  uinfo = get_uinfo_struct(MINOR_0);

  if (uinfo && length)
  {
    pq = uinfo->input_queue;

    UART_LOG_RX(eInReq, CB_INPOINTER(pq), length);

    if (length <= CB_ROOM(pq))
    {
      partlen  = CB_INBUFFTOEND(pq);
      
      if (partlen > length)
      {
        partlen = length;
      }
      
      /* IMPORTANT: note that we do NOT adjust the buffer pointers until
         the Driver returns the buffer to us (see uartRxDataTransferred) */

      buffer_params_p->write_p = CB_INPOINTER(pq);
      buffer_params_p->main_transfer_size = partlen;
      buffer_params_p->buffer_start_p = CB_STARTPOINTER(pq);
      buffer_params_p->additional_transfer_size = length - partlen;

      status = OK;
    }
    else
    {
      status = NO_SPACE;
    }
  }
  else
  {
    status = PARAMETER_ERROR;
  }

  return status;
}

/* *********************************************************************** 
 * Passed-on call from CORERS232RxDataTransferred() in low_spd.c
 * Driver is passing up a (partially) filled buffer of received data.
 *
 * This function executes in the HDI Driver's context and needs to
 * complete fairly quickly, so that the driver can get another buffer
 * and resume operation before the UART overruns.
 *
 * Simply update the buffer pointers and send an event to the IP task
 * to process the data through the PPP layer. The event is handled by
 * handleIpEvRs232RxData().
 */
HDI_STATUS uartRxDataTransferred(USHORT num_bytes_transferred)
{
  PUART_INFO uinfo;
  IP_PL_RS232_RX_DATA payload;
  void *pq;
  
  uinfo = get_uinfo_struct(MINOR_0);
  
  if (uinfo && num_bytes_transferred)
  {
    pq = uinfo->input_queue;

    UART_LOG_RX(eIn, CB_INPOINTER(pq), num_bytes_transferred);

    /* Increment the buffer's write pointer (see uartRequestRxDataBuffer) */
    CB_MOVEINPOINTER(pq, num_bytes_transferred);

    payload.pq = pq;
    payload.num_bytes_ready = num_bytes_transferred;
    
    OSQEasyPostDlyLoop(&payload, sizeof(IP_PL_RS232_RX_DATA), IP_EV_QUEUE, 
                       OSGetTaskID(), IP_TASK, IP_EV_RS232_RX_DATA, 1, 0);
  }

  return OK;
}

/* *********************************************************************** 
 * Called in the IP task context, we process the received data through the
 * PPP layer.  If this completes a PPP frame, it will cause a further
 * event to be posted to the IP task, containing the packet to be processed.
 */
void handleIpEvRs232RxData(void *payload)
{
  void *pq = ((IP_PL_RS232_RX_DATA *)payload)->pq;
  USHORT     nReady;
  USHORT     partlen;
  
   
  nReady = ((IP_PL_RS232_RX_DATA *)payload)->num_bytes_ready;  /* find out how much is currently ready */
  
  while (nReady != 0)     /* while data remains... */
  {
    partlen = CB_OUTBUFFTOEND(pq);

    if (partlen > nReady)
    {
      partlen = nReady;
    }
    
    UART_LOG_RX(eOut, CB_OUTPOINTER(pq), partlen);
    
    rs232_give_string(MINOR_0, CB_OUTPOINTER(pq), partlen);
    CB_MOVEOUTPOINTER(pq, partlen);

    nReady -= partlen;
  }
}
      
/* *********************************************************************** 
 * Handler for modem connection lost event, called in the IP Task context.
 *
 * We cannot close the interface in this context, so we send an event to
 * the HTTP task to prompt it to do so.
 */
void handleHdiEvModemConnectionLost(void)
{
  PUART_INFO uinfo;
  IP_PL_INTERFACE_STATUS pl;
  
  uinfo = get_uinfo_struct(MINOR_0);
  
  /* signal xn_ppp_wait_down that connect is terminating   */
  OS_SET_PPP_SIGNAL(uinfo->rs232_pi);

  /* signal IP layer to do callback to application   */
  /* (i.e. call rs232_connection_drop)               */
  signal_ip_via_dcu(uinfo->rs232_pi, MODEM_DROP);

  /* Send event to HTTP task to tell it the interface is down. */
  /* HTTP task should then call ipIfaceHangUp() to tidy up the interface */
  pl.ifType = IP_IF_INT_PSTN;
  pl.operStatus = IP_IF_DOWN;
  
  OSQEasyPostDlyLoop(&pl, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE, 
                     IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);
}


#endif  /* end of #if (INCLUDE_SLIP || INCLUDE_CSLIP || INCLUDE_PPP) */
