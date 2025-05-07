/****************************************************************************/
/* MODEM.C                                                                  */
/* -------                                                                  */
/* The Modem Task contains interface between the HDI Modem Drivers and the  */
/* Verifier Callback Task.                                                  */
/* Interface between Verifier Callback Task and Modem Task is according to  */
/* ND-T008 document.                                                        */
/* Interface between Modem Task and HDI Driver Routines is according to DMV */
/* document "Modem - API Interface".                                        */
/*                                                                          */
/****************************************************************************/

/****************************************************************************/
/*                                                                          */
/*  Modification History                                                    */
/*  --------------------                                                    */
/*  19.2.97 - New File. (Raquel Attia)                                      */
/*                                                                          */
/****************************************************************************/

/* This file is Optimized */
/* ---------------------- */
#ifdef OPT
#pragma option -Og -Os  /* Compiler Optimization */
#endif

/******************/
/* Include Files  */
/******************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* general includes */
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apimodem.h"

/* Intermodule includes */
#include "coretask.h"

/* Intramodule includes */
#include "in_modem.h"
#include "circ_buf.h"
#include "ca_core.h"

/* temporary extern's */
STATUS CarrierDroped(void);

/* temporary defines */
#define RELEASE  0
#define ACCESS   1
/* IssueModemCommand - Command Codes */
#define MODEM_DIAL_COMMAND      0
#define MODEM_ONHOOK_COMMAND    1
#define MODEM_RESET_COMMAND     2

/* IssueModemCommand dial command - dial methods */
#define PULSE_DIAL              0
#define TONE_DIAL               1
#define APP_DIAL_METHOD         2
#define APP_TELEPHONE_NUMBER    0xFF

/* Responses to IssueModemCommand - dial command */
#define NIL_CARRIER              3
#define BAD_MODEM_COMMAND       4
#define NO_DIAL_TONE            6
#define BUSY_SIGNAL             7
#define NO_ANSWER               8
#define CONNECT                 9
#define OS_ERROR_WITH_DIALING   0xFF

/* Return Statuses */
#define MODEM_FAILURE_STATUS    1  
#define ACCESS_MODEM_TIMEOUT    2

/* Modem Status Byte information */
#define CARRIER_PRESENT_MASK        0x01
#define PHONE_OFF_HOOK_MASK         0x02
#define MODEM_PARITY_MASK           0x04
#define MODEM_TIMEOUT_MASK          0x08
#define MODEM_OVERRUN_MASK          0x10
#define MODEM_FRAMING_MASK          0x20
#define OS_ERROR_WITH_MODEM         0x40

#define MODEM_DISCONNECTED          0    /* This value in status indicates
                                            the call has disconnected. */
#define MODEM_TRANSFER_OK           1    /* This value in status indicates
                                            there is still a connection
                                            and there has not been any failure. */
#define MODEM_TRANSFER_TIMEOUT      9    /* This value in status indicates
                                            there is still a connection and
                                            the transfer terminated on timeout. */



/***************************/
/* General Modem Task Info */
/***************************/
#define MODEM_QUEUE_SIZE           15

/* CQ 12118 - The core message buffer needs to be a reasonable number of bytes bigger 
 * than the maximum verifier message length requested from the core, to allow for 
 * non-optimal buffer requests from the drivers.
 *
 * Typical FIFO UARTS can have a 32 byte FIFO so Core buffer should be 321+32 = 353 bytes. 
 * Rounded up to the nearest 16 byte boundary this would be 368 bytes.
 */
#define RX_BUFFER_SIZE             368

typedef enum modem_task_states
{
  idle_st,
  wait_for_modem_tx_complete_st,
  wait_for_modem_rx_complete_st,
  connection_lost_st
} MODEM_TASK_STATE;

#define CLOCK_TICKS_PER_SEC        100 /* Number of system ticks per second
                                          assuming clock tick time is 10 MS. */

static OS_EVENT         *ModemTaskQ;
static void             *ModemQBuff [MODEM_QUEUE_SIZE];
static UBYTE            modem_task_tag;
static OS_EVENT         *modem_wait_sem;
static OSMsg            *event_msg;
static MODEM_TASK_STATE modem_task_state;

/* Receive Buffer Declarations. The buffer has to be ULONG because we are going
to place an structure at the beginning and it has to be aligned */
ULONG Rx_Buffer[(RX_BUFFER_SIZE + CB_OVERHEAD + 3) / 4];
static USHORT  expected_rx_length;    /* This is the requested bytes given by GetModemString.
                                         This is needed when GetModemSString was called, 
                                         and Modem Task is waiting for the requested bytes to
                                         arrive */

/********************/
/* Local Prototypes */
/********************/
void   InitModemTask (void);
STATUS Handle_Core_Rx_Data_Available(CORE_PL_RX_DATA_AVAILABLE *pl);
STATUS AccessModem (UBYTE modem_access, USHORT timeout);
STATUS IssueModemCommand (UBYTE *command_string); 
STATUS GetModemStatus (void);
STATUS PutModemString (UBYTE *string, USHORT length, USHORT *actual_len);
STATUS GetModemString (UBYTE *string, USHORT length, USHORT timeout, USHORT *actual_len);

/****************************************************************************/
/*                                                                          */
/* TaskModem: Modem Task. Main routine.                                     */
/* ----------                                                               */
/****************************************************************************/
void TaskModem (void *data) 
{
  UBYTE    err;
  void *payload;
  
  /*******************/
  /* Init Modem Task */
  /*******************/
  InitModemTask ();

  /* Sync of tasks done by all tasks Pending on the same semaphore. Tasks
     will thus run in order of their priority. After receiving the semaphore
     the task immediately POSTs it back, thus  continuing the chain */
  OSSemPend (task_sync_sem, 0, &err);
  OSSemPost (task_sync_sem);
  
  /*************/
  /* Main Loop */
  /*************/
  do
  {
    event_msg = OSQPend (ModemTaskQ, 0, &err);    
    if (err == OS_NO_ERR ) 
    {
      /********************************/
      /* Process the received event.  */
      /********************************/
      payload = event_msg->msg_pl;

      switch (event_msg->msg_ev) 
      {
      
        case HDI_EV_MODEM_TX_COMPLETE:
          /******************************/
          if (modem_task_state == wait_for_modem_tx_complete_st &&
              modem_task_tag == ((HDI_PL_MODEM_TX_COMPLETE *)payload)->event_qualifier) 
          {
            /* Wake the PutModemString routine by release of the wait semaphore. */
            OSSemPost (modem_wait_sem); 
          }
          break;

        case CORE_EV_RX_DATA_AVAILABLE:
          /******************************/
          Handle_Core_Rx_Data_Available((CORE_PL_RX_DATA_AVAILABLE *)payload);
          break;

        case HDI_EV_MODEM_CONNECTION_LOST:
           /***********************************/
          if (modem_task_state != idle_st) 
          { 
            modem_task_state = connection_lost_st;
            /* Wake the currently waiting routine, by release of the wait semaphore. */
            OSSemPost (modem_wait_sem);
          }
          /* Call the Verifier Callback Task with "CarrierDropped" */
          (void)CarrierDroped ();
          break;

        default:
           /********/
            break;

      }  /* switch */
    }  /* if */
    OSFreeMsgBuffer (event_msg); 
  } while (1);

} /* TaskModem */



/****************************************************************************/
/* InitModemTask: Initialization routine for Modem Task.                    */
/*                                                                          */
/* Input:                                                                   */             
/*                                                                          */
/* Output:                                                                  */
/*                                                                          */
/****************************************************************************/
void InitModemTask (void) 
{
   modem_task_state = idle_st;
   modem_task_tag = 0;

   /* Create OS Queues */
   ModemTaskQ = OSQCreate (ModemQBuff, MODEM_QUEUE_SIZE);

   /* Create Semaphores */
   modem_wait_sem = OSSemCreate (0);  			/* CQ6124 - changed to 0 so callback is answered on first request. IB 23/1/02 */

}  /* InitModemTask */



/****************************************************************************/
/* AccessModem: To access or release the modem for Verifier use.            */
/*                                                                          */
/* Called by: Verifier Callback Task.                                       */
/*                                                                          */
/* Input:                                                                   */             
/*       modem_access: release or access.                                   */
/*       timeout: in units of 10 msec.                                      */                                                                 
/*                                                                          */
/* Note: Be aware that the timeout parameter received here (Nd-T008) is in  */
/*       units of 10 msec, and the timeout parameter when calling to        */
/*       NewAccessModem is in units "no of clock ticks". In our case, tick  */
/*       time is 10 msec, so that we don't need to convert.                 */
/****************************************************************************/
STATUS AccessModem (UBYTE modem_access, USHORT timeout) 
{
  STATUS              stat;
  MODEM_HOOK_STATUSES hook_status;

  switch (modem_access) 
  {
  case ACCESS:
  /************/
    stat = NewAccessModem(&modem_task_tag, ModemTaskQ, (UBYTE *)Rx_Buffer,
                          (USHORT)(sizeof(Rx_Buffer)), timeout);
    if ( stat != OK )
    {
    	if (stat == ALREADY_IN_USE)
    	  stat = ACCESS_MODEM_TIMEOUT ;
    	else 
	      stat = MODEM_FAILURE_STATUS;
    }
    return (STATUS)stat;
    
  case RELEASE:
  /*************/
    stat = ReleaseModem (modem_task_tag, &hook_status);
    modem_task_tag = 0;
    if (stat != OK)
      stat = MODEM_FAILURE_STATUS;
    else if (hook_status != MODEM_ON_HOOK)
      stat = MODEM_FAILURE_STATUS;
    return (STATUS)stat;

  default:
  /********/
    return (STATUS)MODEM_FAILURE_STATUS;
  }  /* switch */

}  /* AccessModem */



/****************************************************************************/
/* IssueModemCommand: Issues a command to the Modem Driver. Used to call    */
/*                    standard modem commands (Dial, Hook, reset).          */
/*                                                                          */
/* Called by: Verifier Callback Task.                                       */
/*                                                                          */
/* Input:                                                                   */             
/*       modem_string                                                       */
/*                                                                          */
/* Output:                                                                  */
/*                                                                          */
/****************************************************************************/
STATUS IssueModemCommand (UBYTE *command_string) 
{
  STATUS                       status;
  MODEM_DIAL_METHODS           new_dial_method;
  BYTE                         dial_method;
  MODEM_HOOK_STATUSES          hook_status;
  CONNECTION_SPEEDS            connection_speed; /* unused by verifier */
  switch (*command_string++) 
  {
  /************************************************************************/
  case MODEM_DIAL_COMMAND:
  /************************************************************************/
    dial_method = (BYTE)*command_string++;
    /* Convert dial method to hdi dial method format */
    switch (dial_method) 
    {
    case PULSE_DIAL:
      new_dial_method = USE_PULSE_MODE;
      break;
    case TONE_DIAL:
      new_dial_method = USE_TONE_MODE;
      break;
    case APP_DIAL_METHOD:
      new_dial_method = USE_DEFAULT;
      break;
    default:
      new_dial_method = USE_PULSE_MODE;
      break;
    }  /* switch */

      
    status = NewModemDialNumber(modem_task_tag, command_string,
                                new_dial_method, &connection_speed);
    /* map CORE modem return values to ND-T008 verifier/CORE interface */
    switch(status)
    {
    case OK:
      status = CONNECT;
      break;
    case MODEM_NO_DIAL_TONE:    /* The modem could not detect a dial tone */
      status = NO_DIAL_TONE;
      break;
    case MODEM_LINE_BUSY:       /* The line is busy */
      status = BUSY_SIGNAL;
      break;
    case MODEM_NO_CARRIER:      /* The modem could not detect a carrier signal */                                
      status = NIL_CARRIER;
      break;
    case MODEM_NO_CONNECTION:   /* The modem was unable to make a connection */
      status = NO_ANSWER;
      break;
    case MODEM_OS_ERROR:
      status = OS_ERROR_WITH_DIALING;
      break;
    case NOT_OK:
    case FEATURE_NOT_SUPPORTED:
    case PARAMETER_ERROR:
    case MODEM_BUSY:
    case TAG_ERROR:                                
    default:
      status = BAD_MODEM_COMMAND;
      break;
    }    
    break;


  
  /************************************************************************/
  case MODEM_ONHOOK_COMMAND:
  /************************************************************************/
    status = (STATUS) HDIPlaceModemOnHook (&hook_status);
    if ((status != OK) || (hook_status != MODEM_ON_HOOK))
      status = MODEM_FAILURE_STATUS;
    break;


  /************************************************************************/
  case MODEM_RESET_COMMAND:
  /************************************************************************/
    status = ResetModem (modem_task_tag);
    if (status != OK)
      status =  MODEM_FAILURE_STATUS;
    modem_task_state = idle_st;
    break;



  /************************************************************************/
  default:
  /************************************************************************/
    status =  MODEM_FAILURE_STATUS;
    break;

  }  /* switch */

  return (STATUS)status;

}   /* IssueModemCommand */



/****************************************************************************/
/* GetModemStatus: retrieves the current modem status byte.                 */
/*                                                                          */
/* Called by: Verifier Callback Task.                                       */
/*                                                                          */
/* Input:                                                                   */             
/*                                                                          */
/* Output:                                                                  */
/*                                                                          */
/****************************************************************************/
STATUS GetModemStatus (void) 
{
    STATUS        stat; 
    LINE_STATUSES line_status;
    ULONG return_status = MODEM_DISCONNECTED;
    
    stat = NewModemGetLineStatus (modem_task_tag, &line_status);
    
    if (stat == OK)
    {
        switch (line_status)
        {
#ifdef CDI
            case LINE_NOT_IN_USE:
                return_status = CARRIER_PRESENT_MASK;
                break;
            
            case LINE_NOT_CONNECTED_TO_MODEM:
                return_status = MODEM_DISCONNECTED;
                break;
#endif
            
            case LINE_IN_USE_CONNECTED:
                return_status = (CARRIER_PRESENT_MASK | PHONE_OFF_HOOK_MASK);
                break;
            
            case LINE_IN_USE_NOT_CONNECTED:
            case LINE_IN_USE_OTHER:
                return_status = CARRIER_PRESENT_MASK;
                break;                
        }
    }
    
    return ( return_status );    
}



/****************************************************************************/
/* PutModemString: send string of specified length to modem.                */
/*                                                                          */
/* Called by: Verifier Callback Task.                                       */
/*                                                                          */
/* Input:                                                                   */             
/*       string: string to be sent.                                         */
/*       length: string length.                                             */
/*                                                                          */
/* Output:                                                                  */
/*       actual_len: actual length sent.                                    */ 
/*                                                                          */
/****************************************************************************/
STATUS PutModemString (UBYTE *string, USHORT length, USHORT *actual_len)
{
  STATUS  stat;
  UBYTE   sem_count;


  *actual_len = 0;

  /* CQ 11879
   * CP 11/09/02
   *
   * The modem task may handle the Tx in the context of the HDI
   * call within NewModemTxBuffer, so lets set the state to pend
   * for before the call to Tx.
   *
   */
  if (modem_task_state != idle_st)
    return (OS_ERROR_WITH_MODEM);

  modem_task_state = wait_for_modem_tx_complete_st;

  stat = NewModemTxBuffer(modem_task_tag, string, (USHORT)length, (TAG)1);
  if (stat != OK)
    return (MODEM_DISCONNECTED);

  /* CQ 11879
   * CP 11/09/02
   *
   * see comment above

  if (modem_task_state != idle_st)
    return (OS_ERROR_WITH_MODEM);

  modem_task_state = wait_for_modem_tx_complete_st;

   */

  /* Request the modem wait semaphore, in order to wait for the
     event "HDI_EV_MODEM_TX_COMPLETE". Time out after 2 minutes.
     If timed out terminate the procedure.  */            
  OSSemPend (modem_wait_sem, 120 * CLOCK_TICKS_PER_SEC, &sem_count);

  if (sem_count == OS_TIMEOUT) 
    stat = OS_ERROR_WITH_MODEM;
  else if (modem_task_state == connection_lost_st) 
  stat = MODEM_DISCONNECTED;
  else
  {
    stat = MODEM_TRANSFER_OK;
    *actual_len = length;
  }

  modem_task_state = idle_st;
  return (STATUS)stat;

}  /* PutModemstring */


/****************************************************************************/
/* GetModemString: Get string of specified length from Modem. Returns after */
/*                 receiving specified number of bytes or after timeout.    */
/*                 Returns the actual number of bytes received.             */
/*                                                                          */
/* Called by: Verifier Callback Task.                                       */
/*                                                                          */
/* Input:                                                                   */             
/*       length: string length.                                             */
/*       timeout: in units of 10 msec.                                      */                                                                 
/* Output:                                  */
/*       actual_len: actual length received.                                */
/*                                                                          */
/****************************************************************************/
STATUS GetModemString (UBYTE *string, USHORT length, USHORT timeout, USHORT *actual_len) 
{
  UBYTE     sem_count;
  STATUS    stat;
  USHORT    nReady;
  USHORT    partlen;
  USHORT    len;

  /* Enter default value to stat */
  stat = CARRIER_PRESENT_MASK;

  /* ********************************************************************** */
  /* If all bytes have not been received already, wait until all expected * */
  /* bytes received or timeout                                            * */
  /* ********************************************************************** */
  if (CB_COUNT(Rx_Buffer) < length) 
  {
    if (modem_task_state != idle_st)
      return (OS_ERROR_WITH_MODEM);
    modem_task_state = wait_for_modem_rx_complete_st;
    expected_rx_length = length;

    /* Request the modem wait semaphore, in order to wait for the
       expected string to be received from Modem.
       Timeout value, in terms of 10ms clock ticks, supplied by verifier.
       If timed out terminate the procedure.  */            
    OSSemPend(modem_wait_sem, timeout, &sem_count);
 
    if (modem_task_state == connection_lost_st) 
    {
      modem_task_state = idle_st;
      return (MODEM_DISCONNECTED);
    }

    modem_task_state = idle_st;
      
    if (sem_count == OS_TIMEOUT) 
      stat = stat | OS_ERROR_WITH_MODEM;
  }
   
  /************************************************************************ */
  /* Return the string received, the actual length received, and the status */
  /************************************************************************ */
  nReady = CB_COUNT(Rx_Buffer);

  if (nReady > length)
  {
    nReady = length;
  }

  len = 0;
  
  while (nReady != 0)     /* while data remains... */
  {
    partlen = CB_OUTBUFFTOEND(Rx_Buffer);

    if (partlen > nReady)
    {
      partlen = nReady;
    }
    
    memcpy(string + len, CB_OUTPOINTER(Rx_Buffer), partlen);
    CB_MOVEOUTPOINTER(Rx_Buffer, partlen);

    nReady -= partlen;
    len += partlen;
  }

  /* Set actual len */
  *actual_len = len;


  /* Return status */
  /*****************/
  return (STATUS)stat;
     
}   /* GetModemString */



/****************************************************************************/
/* Handle_Core_Rx_Data_Available: handle the event sent by the HDI Modem    */
/*       Driver "CORE_EV_RX_DATA_AVAILABLE". This event is received when    */
/*       data has been received by the Modem Driver and is available for    */
/*       the application to read.                                           */
/*                                                                          */
/* Input:   CORE_PL_RX_DATA_AVAILABLE payload                               */
/*                                                                          */
/* Output:  OK if successful, NOT_OK if message seems to belong to a        */
/*          different (old?) session                                        */
/*                                                                          */
/****************************************************************************/
STATUS Handle_Core_Rx_Data_Available(CORE_PL_RX_DATA_AVAILABLE *pl) 
{
  STATUS status = NOT_OK;
  
  /* Validate that this event relates to the current RxBuffer */
  if (pl->pq == Rx_Buffer)
  {
    /* If GetModemString was called and the expected data length has been received,
       wake the GetModemString routine by release of the wait semaphore. */
    if (modem_task_state == wait_for_modem_rx_complete_st)
    { 
      if (CB_COUNT(Rx_Buffer) >= expected_rx_length) 
      {
        OSSemPost (modem_wait_sem); 
      }
    }

    status = OK;
  }
  return status;
  
} /* Handle_Core_Rx_Data_Available */



