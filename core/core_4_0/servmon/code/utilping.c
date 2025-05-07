/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Core
*  File Name           :  utilping.c
*  Author              :  Madhusudhan Nagaraju
*
*  Description         :  Implementation for PING support.
*                      :
*                      :
*
*
******************************************************************************/
#if defined(ENABLE_PING_UTIL) && defined(CDI)

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* Genereal Includes */
#include "ucos.h"
#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apiofs.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "coresock.h"
#include "rtc.h"
#include "cmi_cmm.h"

/* network wrapper include */
#include "nwtype.h"
#include "nwapi.h"

/* Intramodule includes */
#include "utilevent.h"
#include "ip_util.h"
#include "utilpingint.h"
#include "dnsutil.h"

static UTIL_PING_ENTRY utilpingentries[MAX_NO_PING_ENTRIES];

static USHORT checksum(USHORT *buffer,ULONG size);
static void fill_icmp_data(BYTE *icmpdata,ULONG datasize);
static void UtilPingRecvCB (LONG pingSocketDesc, LONG flags);
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS UtilPingCloseAllSockets(void);
static UTIL_PING_ENTRY* GetFreePingEntry(void);
static UTIL_PING_ENTRY* GetPingEntryByHandle(ULONG handle);
static UTIL_PING_ENTRY* GetPingEntryByAsyncDNSHandle(ULONG handle);
static void PingDNSCallBack(ASYNC_DNS_STATUS dns_status, unsigned long  dns_cb_handle , PFHOSTENT *p_host);

static UTIL_PING_ENTRY* GetPingEntryByTimerid(ULONG timerid);
static UTIL_PING_ENTRY* GetPingEntryBySockdesc(LONG sockdesc);
static void ResetPingEntry(UTIL_PING_ENTRY* pingentry);
static void SendUserRespStatus(UTIL_PING_ENTRY* pingentry,ULONG rtt,PING_STATUS status,PING_ERROR_CODE err_code);

/*******************************************************************************
 *
 * Function Name : InitPing
 * Description   : Initializes all the ping entries.
 *
 * Parameters    : None.
 *
 * Returns       : None.
 *
 ******************************************************************************/

void InitPing()
{
    UBYTE indx;
    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
         memset(utilpingentries[indx].remote_hostname,0,sizeof(utilpingentries[indx].remote_hostname));
         utilpingentries[indx].socketentry = INVALID_SOCKET;
         utilpingentries[indx].timerid = INVALID_TIMER_ID;
         utilpingentries[indx].in_use = FALSE;
         utilpingentries[indx].curr_seq_no = 0;
         utilpingentries[indx].UserCBFunc = NULL;
         utilpingentries[indx].ICMPdatalength = 0;
         utilpingentries[indx].max_retries = 0;
         utilpingentries[indx].retries_done = 0;
         utilpingentries[indx].ping_handle = 0;
         utilpingentries[indx].timeout = 0;
         utilpingentries[indx].dns_response_status = UTIL_DNS_NOT_OK;
         utilpingentries[indx].async_dns_handle = 0;
         memset(&utilpingentries[indx].addr,0,sizeof(utilpingentries[indx].addr));
    }
}
/*******************************************************************************
 *
 * Function Name : ActionHandlePingCloseSockets
 * Description   :UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 * Parameters    :None
 * Returns       : None
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
STATUS ActionHandlePingCloseSockets(void)
{    
    STATUS status; 
    
    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "-> ActionHandlePingCloseSockets", 
                    "Entry"));
    
    status = UtilPingCloseAllSockets();
        
    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "<- ActionHandlePingCloseSockets", 
                    "Exit status=%d",status));

    return status;
}

/*******************************************************************************
 *
 * Function Name : ActionContinuePing
 * Description   : Takes action for UTIL_EV_CONTINUE_PING event.
 *                 Called in utility task context.
 * Parameters    : in -UTIL_PL_PING_REQUEST *req_payload contains
 *                 ULONG ping_dns_handle  used to store the async dns handle
 * Returns       : None
 *
 ******************************************************************************/
void ActionContinuePing(PING_ASYNC_DNS_HANDLE *req_payload)
{
    UTIL_PING_ENTRY* pingentry;
    STATUS ret_status;
    PING_ERROR_CODE resp_code = PING_ERROR_NONE;
    PINGFNCLBK userCBFun = NULL;
    int32_t handle = 0;

    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ActionContinuePing", "Entering ActionContinuePing"));
    
    if (NULL != req_payload)
    {

        pingentry = GetPingEntryByAsyncDNSHandle(req_payload->ping_dns_handle);

        if (NULL != pingentry)
        {
            if (UTIL_DNS_OK == pingentry->dns_response_status)
            {
                
                ret_status = UtilStartPing(pingentry->ping_handle, &resp_code);

                if(OK != ret_status)
                {
                    UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionContinuePing","UtilStartPing failed with status = %d",ret_status));

                    if(ILLEGAL_PARAMETER == ret_status)
                    {
                        /* This will not happen ,in case an error occured with one of the internal data structure
                         *  making resp_code as PING_INTERNAL_ERROR will be helpful for application */
                        resp_code = PING_INTERNAL_ERROR;
                    }

                 }
            } 
            else if (UTIL_DNS_NAME_RESOLVE_ERROR == pingentry->dns_response_status)
            {
                resp_code = PING_DNS_RESOLUTION_ERROR;
            }

            if(PING_ERROR_NONE != resp_code)
            {

                /* copy the handle and the UserCBFunc before resetting it to default values */
                handle = pingentry->ping_handle;
                userCBFun = pingentry->UserCBFunc;
                ResetPingEntry(pingentry);

                if(NULL != userCBFun)
                {
                    (*userCBFun)(handle, 0, PING_STATUS_NOT_OK, resp_code);
                }
            }
            
        }
    }
    UTIL_PING_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ActionContinuePing" ,"Exiting ActionContinuePing"));
}

/*******************************************************************************
 *
 * Function Name : ActionHandlePingResponse
 * Description   : Takes action for UTIL_EV_HANDLE_PING_RESPONSE event.
 *                 Called in utility task context.
 *
 *
 * Parameters    : in -UTIL_PL_PING_RESPONSE *resp_payload contains
 *                     LONG socketentry - socket on which the response is received.
 * Returns       : None
 *
 ******************************************************************************/
void ActionHandlePingResponse(UTIL_PL_PING_RESPONSE *resp_payload)
{

    UTIL_PING_ENTRY* pingentry = NULL;
    BYTE recvbuf[ICMP_PKTSIZE];
    struct icmphdr *icmphdrptr = NULL;
    struct sockaddr_in dest;
    LONG bytesread = 0;
    LONG destlen = 0;
    USHORT iphdrlen = 0;
    ULONG rtt = 0;
    LONG nbytes = 0;
    BOOLEAN flag = FALSE;

    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ActionHandlePingResponse", "Entering ActionHandlePingResponse"));

    if(NULL != resp_payload)
    {
         pingentry = GetPingEntryBySockdesc(resp_payload->socketentry);

         if(NULL != pingentry)
         {

              UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandlePingResponse" ,"for socket %d",pingentry->socketentry));


              bytesread = nbytes = resp_payload->ping_response_buffer_len;

              /* check if minimum data required is available */
              if(nbytes >= (IP_HDR_MIN + ICMP_MIN))
              {

                   UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandlePingResponse" ,"response buffer  %p", resp_payload->ping_response_buffer));
                   memcpy(&recvbuf[0], resp_payload->ping_response_buffer, resp_payload->ping_response_buffer_len);
                   
                   do
                   {
                       /* retrieve the IP header length */
                       iphdrlen = NWGetIPHeaderLen(recvbuf);

                       if (bytesread < (iphdrlen + ICMP_MIN))
                       {

                            UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"Very less bytes available to read"));
                            break;

                       }
                       else
                       {
                           /* By pass IP header and point to ICMP header */
                           icmphdrptr = (struct icmphdr *)(recvbuf + iphdrlen);

                           /* check if response is of ICMP REPLY type or not */
                           if (icmphdrptr->i_type != ICMP_ECHOREPLY)
                           {

                                UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"NON ECHO type received"));
                                break;
                           }
                           /* check if the response has the correct identifier */
                           else if (icmphdrptr->i_id != OSGetTaskID())
                           {

                                UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"Someone else's packetreceived"));
                                break;
                           }
                           /* check if the sequence number matches */
                           else if(icmphdrptr->i_seq != pingentry->curr_seq_no)
                           {

                                UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"Improper seq no.received"));
                                break;

                           }
                           else
                           {

                                UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionHandlePingResponse" ,"Proper response received"));

                                /* proper response received so clear the timer associated with this request */
                                if(pingentry->timerid != INVALID_TIMER_ID)
                                {
                                    (void)TimerClearTimerEx(UTIL_TASK, pingentry->timerid);
                                    pingentry->timerid = INVALID_TIMER_ID;
                                }

                                /* calculate the round-trip-time */
                                rtt = (((OSTimeGet())-(icmphdrptr->timestamp))*TICKS_TO_MS);

                                /* Unregister the socket callback */
                                tfUnRegisterSocketCB(pingentry->socketentry,TM_CB_RECV);

                                closesocket(pingentry->socketentry);

                                SendUserRespStatus(pingentry,rtt,PING_STATUS_OK,PING_ERROR_NONE);

                           }
                       }
                   }while(flag);
              }
              else
              {
                   UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"very few bytes available to be read = %d",nbytes));
              }
         }
         else
         {
              UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"Pingentry not found"));

              tfUnRegisterSocketCB(resp_payload->socketentry,TM_CB_RECV);

              closesocket(resp_payload->socketentry);
         }
    }
    else
    {
         UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse", "Invalid payload received"));
    }

    /*Free the buffer allocated in UtilPingRecvCB()*/
    APIFree(resp_payload->ping_response_buffer);
    resp_payload->ping_response_buffer = NULL;

    UTIL_PING_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ActionHandlePingResponse", "Exiting ActionHandlePingResponse"));
}

/*******************************************************************************
 *
 * Function Name : ActionHandlePingTimeout
 * Description   : Takes action for UTIL_EV_HANDLE_PING_RESPONSE event.
 *                 Called in utility task context.
 *
 *
 * Parameters    : in -UTIL_PING_TIMEOUT_RESPONSE *resp_payload contains
 *                     unsigned char timerid - timerid for which the timeout as occured.
 * Returns       : None
 *
 ******************************************************************************/
void ActionHandlePingTimeout(UTIL_PING_TIMEOUT_RESPONSE *resp_payload)
{
    UTIL_PING_ENTRY* pingentry;
    PING_ERROR_CODE err_code = PING_ERROR_NONE;
    STATUS status = OK;

    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ActionHandlePingTimeout", "Entering ActionHandlePingTimeout "));

    if(NULL != resp_payload)
    {
        /* Get the ping entry from timerid */
         pingentry = GetPingEntryByTimerid(resp_payload->timerid);

         if(NULL != pingentry)
         {
              if(pingentry->retries_done < pingentry ->max_retries)
              {

                  ++(pingentry->retries_done);

                  status = UtilPingSendPacket(pingentry->ping_handle,&err_code);

                  if(OK != status)
                  {
                      UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHandlePingTimeout",
                                                "UtilPingSendPacket failed with status = %d",status));

                      tfUnRegisterSocketCB(pingentry->socketentry,TM_CB_RECV);

                      closesocket(pingentry->socketentry);

                      SendUserRespStatus(pingentry,0,PING_STATUS_NOT_OK,err_code);
                  }
              }
              else
              {
                  UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHandlePingTimeout",
                                            "Max retries reached for request with handle = %lu \n",pingentry->ping_handle));

                  tfUnRegisterSocketCB(pingentry->socketentry,TM_CB_RECV);

                  closesocket(pingentry->socketentry);

                  SendUserRespStatus(pingentry,0,PING_STATUS_NOT_OK,PING_ERROR_TIMEOUT);
              }
         }
         else
         {
             UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHandlePingTimeout","Response already received"));
         }
    }
    else
    {
        UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHandlePingTimeout","Invalid input parameter"));
    }

    UTIL_PING_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionHandlePingTimeout","Exiting ActionHandlePingTimeout"));
}

/*******************************************************************************
 *
 * Function Name : UtilStartPing
 * Description   : This function creates starts the ping by creating the socket and
 *                 sending the first packet.
 *
 * Parameters    : in - ULONG handle - identifies the pingentry allocated.
 *                 out - PING_ERROR_CODE *err_code - corresponding error code is set in case of failure.
 * Returns       : OK - successful call
 *                 ILLEGAL_PARAMETER - If illegal parameters are supplied.
 *                 NOT_OK - Failure
 *
 ******************************************************************************/

STATUS UtilStartPing(ULONG handle,PING_ERROR_CODE *resp_code)
{

    UTIL_PING_ENTRY* pingentry = NULL;
    LONG sockdescriptor = INVALID_SOCKET;
    STATUS error_status = OK;
    STATUS ret_status = NOT_OK;
    struct sockaddr_in addr;
    ULONG datasize;
    UBYTE preferInterfaceBuffer[16]={'\0'};
    BOOLEAN flag = FALSE;

    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UtilStartPing" ,"Handle passed =%lu",handle));

    /* Get the ping entry from handle */
    pingentry  = GetPingEntryByHandle(handle);

    if(NULL != pingentry)
    {
      if((0 == pingentry->remote_hostname[0]) ||
         (pingentry->ICMPdatalength > MAX_PACKET_SIZE) ||
         (NULL == resp_code))
        {
             ret_status = ILLEGAL_PARAMETER;
        }
        else
        {
             if(0 == pingentry->ICMPdatalength)
             {
                 datasize = DEF_PACKET_SIZE;
             }
             else
             {
                  datasize = pingentry->ICMPdatalength;
             }

             do
             {
                   if (0 != pingentry->addr.sin_addr)
                   {
                        memset(&addr,0,sizeof(addr));
                        addr.sin_addr = pingentry->addr.sin_addr;
                        addr.sin_family = AF_INET;
                        addr.sin_port = htons(ICMP_PORT);
                        pingentry->addr = addr;
                   }

                   else
                   {

                        UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UtilStartPing" ,"Invalid hostname"));

                        ret_status = NOT_OK;
                        *resp_code = PING_DNS_RESOLUTION_ERROR;
                        break;
                   }

                   /* Separate function used as RAW socket is not POSIX compliant hence it is done in network wrapper */
                   sockdescriptor = NWCreateSocket(SOCK_RAW, IPPROTO_ICMP);

                   if (INVALID_SOCKET == sockdescriptor)
                   {

                        UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilStartPing" ,"Socket creation failed"));

                        ret_status = NOT_OK;
                        *resp_code = PING_SOCKET_ERROR;
                        break;
                   }
                   
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                   if (pingentry->network_device_type == DEVICE_ANY)
                   {
                       UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilStartPing" ," Device Type is not passed "));
                   }
                   else
                   {
                       ret_status = GetIfaceNameByDevType(preferInterfaceBuffer,pingentry->network_device_type);
                       if ( (ret_status ==OK) ) 
                        {
                             if (setsockopt(sockdescriptor, SOL_SOCKET, SO_BINDTODEVICE,
                                   (void *)preferInterfaceBuffer, sizeof(preferInterfaceBuffer)) < 0) 
                             {
                                 UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilStartPing" ," Setsockopt SO_BINDTODEVICE failed "));
                                 ret_status = NOT_OK;
                                 *resp_code = PING_SOCKET_ERROR;
                                 break;
                             }
                        }
                   }
#endif
                   error_status = (STATUS)tfRegisterSocketCB((int)sockdescriptor,(ttUserSocketCBFuncPtr)UtilPingRecvCB, TM_CB_RECV);

                   if(OK == error_status)
                   {

                         pingentry->socketentry = sockdescriptor;
                         pingentry->ICMPdatalength = datasize;

                         error_status = UtilPingSendPacket(handle,resp_code);

                         if(NOT_OK == error_status)
                         {

                              UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilStartPing" ,"SendPacket failed"));

                              tfUnRegisterSocketCB(pingentry->socketentry,TM_CB_RECV);

                              closesocket(pingentry->socketentry);
                              ret_status = NOT_OK;
                         }
                         else
                         {
                              ret_status = OK;
                         }
                   }
                   else
                   {

                        UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilStartPing" ,"NWSocketCallbackRegister failed"));

                        closesocket( pingentry->socketentry);
                        ret_status = NOT_OK;
                        *resp_code = PING_SOCKET_CB_ERROR;
                   }
             }while(flag);
         }
    }
    else
    {
        UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UtilStartPing" ,"ping entry not found"));
    }

    UTIL_PING_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UtilStartPing" ,"return status = %d",ret_status));

    return ret_status;
}


/*******************************************************************************
 *
 * Function Name : UtilPingSendPacket
 * Description   : This function composes a ICMP packet and sends it to the remote host
 *
 * Parameters    : in - ULONG handle - identifies the pingentry allocated.
 *                 out - PING_ERROR_CODE *err_code - corresponding error code is set in case of failure.
 *
 * Returns       : OK - successful call
 *                 NOT_OK - Failure
 *
 ******************************************************************************/

STATUS UtilPingSendPacket(ULONG handle,PING_ERROR_CODE *resp_code)
{

    UTIL_PING_ENTRY* pingentry = NULL;
    struct icmphdr *icmphdrptr;
    struct sockaddr_in dest_addr;
    BYTE icmpdata[ICMP_PKTSIZE];
    LONG error_status = INVALID_SOCKET;
    STATUS ret_status = NOT_OK;

    /* Get the ping entry from handle */
    pingentry  = GetPingEntryByHandle(handle);

    if(NULL != pingentry)
    {

          memset(icmpdata, 0, MAX_PACKET_SIZE);

          /* fill the icmp header and data part */
          fill_icmp_data(icmpdata, pingentry->ICMPdatalength + sizeof(struct icmphdr));

          icmphdrptr = (struct icmphdr *) icmpdata;

          icmphdrptr->i_seq = ++(pingentry->curr_seq_no); /*increement the sequence no. */
          icmphdrptr->timestamp = OSTimeGet(); /* attach timestamp to the header */

          icmphdrptr->i_cksum = checksum((unsigned short *) icmpdata, pingentry->ICMPdatalength + sizeof(struct icmphdr));

          dest_addr = pingentry->addr;

          error_status = sendto(pingentry->socketentry, (PFCHAR)icmpdata,(int)(pingentry->ICMPdatalength + sizeof(struct icmphdr)), 0, (struct sockaddr *) &dest_addr, sizeof(dest_addr));

          if(error_status <= 0)
          {
               UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilPingSendPacket" ,"Sendto failed"));

               ret_status = NOT_OK;
               *resp_code = PING_SOCKET_ERROR;
          }
          else
          {
            if(TimerSetTimerEx(&(pingentry->timerid), pingentry->timeout, UTIL_EV_QUEUE, UTIL_TASK, UTIL_TASK, UTIL_EV_HANDLE_PING_TIMEOUT)==OK)
            {
                 UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UtilPingSendPacket" ,"TimerSetTimerEx Successfully set the timer"));

                 ret_status = OK;
            }
            else
            {

                 UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilPingSendPacket" ,"TimerSetTimerEx failed"));

                 ret_status = NOT_OK;
                 *resp_code = PING_RESOURCE_UNAVAILABLE;
            }
          }
    }
    else
    {

        UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilPingSendPacket" ,"ping entry not found"));
        ret_status = NOT_OK;

    }

    UTIL_PING_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UtilPingSendPacket" ,"return status = %d",ret_status));

    return ret_status;

}

/*******************************************************************************
 *
 * Function Name : UtilPingRecvCB
 * Description   : Socket Callback function that is called when data is ready to be read
 *                 on the socket that was registered to be monitored.
 *
 * Parameters    : in - pingSocketDesc - to identify the socket on which the callback
 *                                      happened.
 *                 flags - flag on which the callback occured.
 * Returns       :
 *
 ******************************************************************************/

static void UtilPingRecvCB (LONG pingSocketDesc, LONG flags)
{

     UTIL_PING_ENTRY* pingentry = NULL;
     UTIL_PL_PING_RESPONSE resp_payload;
     BYTE recvbuf[ICMP_PKTSIZE];
     struct icmphdr *icmphdrptr = NULL;
     struct sockaddr_in dest;
     LONG bytesread = 0;
     LONG destlen = 0;
     LONG nbytes = 0;

     if(TM_CB_RECV&flags)/* check whether the call back was for the flags that were registered */
     {
          UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UtilPingRecvCB" ," UtilPingRecvCB- for socket %d",pingSocketDesc));

          /* Get the ping entry from socket descriptor */
          pingentry = GetPingEntryBySockdesc(pingSocketDesc);

          if(NULL != pingentry)
          {
               resp_payload.socketentry = pingSocketDesc;

              /* check number of bytes available to be read from the socket */
              nbytes = tfGetWaitingBytes(pingentry->socketentry);

              /* check if minimum data required is available */
              if (nbytes >= (IP_HDR_MIN + ICMP_MIN))
              {
                   destlen = sizeof(dest);

                   (void)memset(recvbuf, 0, ICMP_PKTSIZE);

                   bytesread = recvfrom(pingentry->socketentry, (PFCHAR)recvbuf, MAX_PACKET_SIZE, 0, (struct sockaddr *)&dest, (int*)&destlen);

                   if (bytesread < 0)
                   {
                        UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UtilPingRecvCB" ,"recvfrom failed error no = %lu", IpGetLastError()));
                   }
                   else if (dest.sin_addr != pingentry->addr.sin_addr) /* Compare the source address with the stored address */
                   {
                         UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionHandlePingResponse" ,"source address doesn't match"));
                   }
                   else
                   {
                       resp_payload.ping_response_buffer = (UBYTE*)APIMalloc(bytesread);
                       if (NULL != resp_payload.ping_response_buffer)
                       {
                           UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UtilPingRecvCB" ,"response buffer  %p", resp_payload.ping_response_buffer));
                           memcpy(resp_payload.ping_response_buffer, recvbuf, bytesread);
                           resp_payload.ping_response_buffer_len = bytesread;
                           /* post an event to Util task so the handle it in its context */
                           if (OSQEasyPost(&resp_payload, sizeof(resp_payload), UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_HANDLE_PING_RESPONSE) != OS_NO_ERR)
                           {
                                UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UtilPingRecvCB" ,"SUSPICIOUS!!!Posting Section failed"));
                                APIFree(resp_payload.ping_response_buffer);
                           }
                       }
                   }
              }
          }
     }
}



/*******************************************************************************
 *
 * Function Name : UtilPingCloseAllSockets
 * Description   : Closes all the sockets used by ping utility.
 * Parameters    :None
 * Returns       : None
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS UtilPingCloseAllSockets(void)
{
    UBYTE indx;
    UTIL_PING_ENTRY ping_entry;
    
    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"-> UtilPingCloseAllSockets", "Entry"));
    
    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
        ping_entry = utilpingentries[indx];
        
        if((INVALID_SOCKET != ping_entry.socketentry) && (TRUE == ping_entry.in_use))
        {
            sal_closesocket(utilpingentries[indx].socketentry);                   

            /* Make the socket invalid, to avoid any misuse of it somewhere else further */
            ping_entry.socketentry = INVALID_SOCKET;
            ping_entry.in_use = FALSE;
        }
    }
    
    UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"<- UtilPingCloseAllSockets", "Exit"));
    
    return OK;
}



/*******************************************************************************
 *
 * Function Name : SendUserRespStatus
 * Description   : Calls the user callback function with the corresponding response status.
 *
 *
 * Parameters    : in - pingentry - pointer to the pingentry
 *                      rtt -  round-trip-time .
 *                      PING_STATUS status - status of the response.
 *                      PING_ERROR_CODE err_code - error code for the response.
 * Returns       : None
 *
 ******************************************************************************/

static void SendUserRespStatus(UTIL_PING_ENTRY* pingentry,ULONG rtt,PING_STATUS status,PING_ERROR_CODE err_code)
{
    PINGFNCLBK userCBFun;
    ULONG handle;

    if(NULL != pingentry)
    {
        UTIL_PING_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"SendUserRespStatus" ,
                      " handle = %lu  rtt = %d  ping_status = %d  ping_error_code = %d",pingentry->ping_handle,rtt,status,err_code));

        if(NULL != pingentry->UserCBFunc)
        {
             /* copy the handle and the UserCBFunc before resetting it to default values */
             handle = pingentry->ping_handle;

             userCBFun = pingentry->UserCBFunc;

             ResetPingEntry(pingentry);

             (*userCBFun)(handle,rtt,status,err_code);
        }
    }
}
/*******************************************************************************
 *
 * Function Name : GetFreePingEntry
 * Description   : Gives a pointer to a pingentry if it is free to be used.
 *
 *
 * Parameters    : None
 *
 * Returns       : UTIL_PING_ENTRY* - pointer to the pingentry if successful
 *                 NULL - in failure
 *
 ******************************************************************************/

static UTIL_PING_ENTRY* GetFreePingEntry()
{
    UBYTE indx;
    UTIL_PING_ENTRY* ret_ptr = NULL;

    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
        if(utilpingentries[indx].in_use == FALSE)
        {
            ret_ptr = (&utilpingentries[indx]);
            break;
        }
    }
    return ret_ptr;
}

/*******************************************************************************
 *
 * Function Name : GetPingEntryBySockdesc
 * Description   : Gives a pointer to a pingentry corresponding to the sockdesc.
 *
 *
 * Parameters    : LONG sockdesc - to identify the pingentry
 *
 * Returns       : UTIL_PING_ENTRY* - pointer to the pingentry if successful.
 *                 NULL - in failure
 *
 ******************************************************************************/

static UTIL_PING_ENTRY* GetPingEntryBySockdesc(LONG sockdesc)
{
    UBYTE indx;
    UTIL_PING_ENTRY* ret_ptr = NULL;

    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
        if(utilpingentries[indx].socketentry == sockdesc)
        {
            ret_ptr = (&utilpingentries[indx]);
            break;
        }
    }
    return ret_ptr;
}
/*******************************************************************************
 *
 * Function Name : GetPingEntryByHandle
 * Description   : Gives a pointer to a pingentry corresponding to the handle.
 *
 *
 * Parameters    : ULONG handle - to identify the pingentry
 *
 * Returns       : UTIL_PING_ENTRY* - pointer to the pingentry if successful.
 *                 NULL - in failure
 *
 ******************************************************************************/

static UTIL_PING_ENTRY* GetPingEntryByHandle(ULONG handle)
{
    UBYTE indx;
    UTIL_PING_ENTRY* ret_ptr = NULL;

    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
        if(utilpingentries[indx].ping_handle == handle)
        {
             ret_ptr = (&utilpingentries[indx]);
             break;
        }
    }
    return ret_ptr;
}

/*******************************************************************************
 *
 * Function Name : GetPingEntryByAsyncDNSHandle
 * Description   : Gives a pointer to a pingentry corresponding to the async dns handle.
 *
 *
 * Parameters    : ULONG handle - to identify the pingentry
 *
 * Returns       : UTIL_PING_ENTRY* - pointer to the pingentry if successful.
 *                 NULL - in failure
 *
 ******************************************************************************/
static UTIL_PING_ENTRY* GetPingEntryByAsyncDNSHandle(ULONG handle)
{
    UBYTE indx;
    UTIL_PING_ENTRY* ret_ptr = NULL;

    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
        if(utilpingentries[indx].async_dns_handle == handle)
        {
             ret_ptr = (&utilpingentries[indx]);
             break;
        }
    }
    return ret_ptr;
}

/*******************************************************************************
 *
 * Function Name : GetPingEntryByTimerid
 * Description   : Gives a pointer to a pingentry corresponding to the timerid.
 *
 *
 * Parameters    : ULONG timer_id - timerid assoicated with pingentry.
 *
 * Returns       : UTIL_PING_ENTRY* - pointer to the pingentry if successful.
 *                 NULL - in failure
 *
 ******************************************************************************/

static UTIL_PING_ENTRY* GetPingEntryByTimerid(ULONG timer_id)
{
    UBYTE indx;
    UTIL_PING_ENTRY* ret_ptr = NULL;

    for(indx = 0;indx < MAX_NO_PING_ENTRIES; indx++)
    {
         if(utilpingentries[indx].timerid == timer_id)
         {
              ret_ptr = (&utilpingentries[indx]);
              break;
         }
    }
    return ret_ptr;
}

/*******************************************************************************
 *
 * Function Name : ResetPingEntry
 * Description   : Resets the pingentry to default values.
 *
 * Parameters    : in - UTIL_PING_ENTRY* pingentry - pingentry to be reset
 *
 * Returns       :
 *
 ******************************************************************************/
static void ResetPingEntry(UTIL_PING_ENTRY* pingentry)
{
    if(NULL != pingentry)
    {
         UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ResetPingEntry",
                                   "resetting the ping entry with request handle = %lu",pingentry->ping_handle));

         memset(pingentry->remote_hostname,0,sizeof(pingentry->remote_hostname));
         pingentry->socketentry = INVALID_SOCKET;
         pingentry->timerid = INVALID_TIMER_ID;
         pingentry->in_use = FALSE;
         pingentry->curr_seq_no = 0;
         pingentry->UserCBFunc = NULL;
         pingentry->ICMPdatalength = 0;
         pingentry->max_retries = 0;
         pingentry->retries_done = 0;
         pingentry->ping_handle = 0;
         pingentry->timeout = 0;
         pingentry->async_dns_handle = 0;
         pingentry->dns_response_status = UTIL_DNS_NOT_OK;
         memset(&pingentry->addr,0,sizeof(pingentry->addr));
    }
}
/*******************************************************************************
 *
 * Function Name : checksum
 * Description   : Calculates the checksum for the ICMP packet
 *
 * Parameters    : in - buffer
 *                      buffer to the data for which checksum is calculated.
 *                 in - buff_size
 *                      size of data in the buffer.
 * Returns       :
 *
 ******************************************************************************/

/* calculates checksum */
static USHORT checksum(USHORT *buffer,ULONG buff_size)
{

  /*
    * The algorithm is simple, using a 32 bit accumulator (sum), we add
    * sequential 16 bit words to it, and at the end, fold back all the
    * carry bits from the top 16 bits into the lower 16 bits.
    */

    ULONG cksum = 0;

    while (buff_size > 1)
    {
      cksum += *buffer++;
      buff_size -= sizeof(USHORT);
    }

    /* mop up an odd byte, if necessary */

    if (buff_size)
    {
        cksum += *(USHORT *) buffer;
    }
  /* add back carry outs from top 16 bits to low 16 bits */

    cksum = (cksum >> 16) + (cksum & 0xffff); /* add high 16 to low 16 */
    cksum += (cksum >> 16);                   /* add carry */
    return (USHORT) (~cksum);                 /* truncate to 16 bits and return*/
}

/*******************************************************************************
 *
 * Function Name : fill_icmp_data
 * Description   : Adds the initial icmp header and fills the data bytes.
 *
 * Parameters    : in - char *icmpdata
 *                      buffer to the icmp data packet.
 *                 in - datasize
 *                      size of data in the buffer.
 * Returns       :
 *
 ******************************************************************************/

static void fill_icmp_data(BYTE *icmpdata,ULONG datasize)
{
    struct icmphdr *icmp_hdr = NULL;
    BYTE *datapart = NULL;

    icmp_hdr = (struct icmphdr *) icmpdata;

    icmp_hdr->i_type = ICMP_ECHO;       /*fill in type (8) for ICMP echo */
    icmp_hdr->i_code = 0;               /* code is always 0 */
    icmp_hdr->i_id = OSGetTaskID();     /* fill in the identifier */
    icmp_hdr->i_cksum = 0;              /* initialize check sum field to 0 */
    icmp_hdr->i_seq = 0;                /* Initialize seq no. to 0 */

    datapart = icmpdata + sizeof(struct icmphdr);

    /* Setting ICMP data part to 'E' */

    memset(datapart, 'E', (datasize - sizeof(struct icmphdr)));
}

/*******************************************************************************
 *
 * Function Name : ActionStartPing
 * Description   : Takes action for UTIL_EV_START_PING event.
 *                 Called in utility task context.
 * Parameters    : in -UTIL_PL_PING_REQUEST *req_payload contains
 *                     MEMORY_TAG remote_host_tag;   Memory tag storing to retreive the host address
 *                     USHORT  timeout;              timeout between nex retry
 *                     USHORT max_retries;           max no. of retries
 *                     PINGFNCLBK ping_callback_fn;  callback function to be called when response is received
 *                     PING_HANDLE ping_handle;      handle to identify the request.
 *
 * Returns       : None
 *
 ******************************************************************************/
/*CQ 997762 - Ping support using Asynchronous DNS */
void ActionStartPing(UTIL_PL_PING_REQUEST *req_payload)
{
    char *hostname;
    UTIL_PING_ENTRY* pingentry;
    STATUS ret_status; 
    PING_ERROR_CODE resp_code = PING_ERROR_NONE;
    ASYNC_DNS_QUERY async_dns_query;
    SHORT status;
    if (NULL != req_payload)
    {
        
        pingentry = GetFreePingEntry();
        if (NULL != pingentry)
        {
            ret_status = CMIMemoryLock(req_payload->remote_host_tag,(void**)&hostname);
            if (OK == ret_status)
            {
                memset(pingentry->remote_hostname,0,MAX_HOSTNAME_LEN);
                strncpy((char *)pingentry->remote_hostname,(const char*)hostname,(MAX_HOSTNAME_LEN - 1));

                async_dns_query.dns_resp_callback = PingDNSCallBack;

                status = gethostbynameAsync((BYTE*)pingentry->remote_hostname,&async_dns_query);

                if (OK == status)
                {
                    pingentry->async_dns_handle = async_dns_query.dns_handle;

                    pingentry->in_use = TRUE;
                    /* convert timeout in secs to rtc ticks and store */
                    pingentry->timeout = (req_payload->timeout* 1000)/RTC_TIMER_UNITS_MS;
                    pingentry->max_retries = req_payload->max_retries;
                    pingentry->ping_handle = req_payload->ping_handle;
                    pingentry->UserCBFunc = req_payload->ping_callback_fn;
                    pingentry->network_device_type = req_payload->network_device_type;
                }
                else
                {
                    resp_code = PING_DNS_RESOLUTION_ERROR;
                    UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionInitiatePing","gethostbynameAsync returns status %d",status));
                }
                CMIMemoryUnlock(req_payload->remote_host_tag);

                CMIMemoryRelease(&req_payload->remote_host_tag);
            }
            else
            {
                UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionInitiatePing","Memory lock failed"));
                
                if (OK != CMIMemoryRelease(&req_payload->remote_host_tag))
                {
                    UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionInitiatePing","Memory Release failed"));
                }
                resp_code = PING_INTERNAL_ERROR;
            }
        }
        else
        {
            UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionInitiatePing","No free ping entry available" ));

            if (OK != CMIMemoryRelease(&req_payload->remote_host_tag)) 
            {
                UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionInitiatePing","Memory Release failed"));
            }
            resp_code = PING_MAX_REQ_REACHED;
        }

        if(PING_ERROR_NONE != resp_code)
        {
            (*req_payload->ping_callback_fn)(req_payload->ping_handle, 0, PING_STATUS_NOT_OK, resp_code);
        }
    }
    else
    {
        UTIL_PING_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionInitiatePing", "Invalid payload" )); 
    }

}

/*******************************************************************************
 *
 * Function Name : PingDNSCallBack
 * Description   : Callback function registered for gethostbynameasync
 *                 Called in utility task context.
 * Parameters    : in -ASYNC_DNS_STATUS dns_status;  status of dnsresolution                    
 *                 unsigned long  dns_cb_handle; Handle for which the dns request was sent   
 *                 PFHOSTENT *p_host;            ip address of the server in network byte order is present in p_host
 *
 * Returns       : None
 *
 ******************************************************************************/

static void PingDNSCallBack(ASYNC_DNS_STATUS dns_status, unsigned long  dns_cb_handle , PFHOSTENT *p_host)
{
    UTIL_PING_ENTRY* pingentry = NULL;
    PING_ASYNC_DNS_HANDLE payload;
    
    pingentry = GetPingEntryByAsyncDNSHandle(dns_cb_handle);  
    if (NULL != pingentry)
    {
        
        pingentry->dns_response_status = dns_status ;
        if (UTIL_DNS_OK == dns_status)
        {
            pingentry->addr.sin_addr = (*p_host)->ip_addr.s_un.s_addr;
        }    
        payload.ping_dns_handle = dns_cb_handle;
             
        if (OSQEasyPost(&payload, sizeof(payload), UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_CONTINUE_PING) != OK)
        {
            UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PingDNSCallBack","OSQEasyPost failed"));
        }
    }
    else
    {
        UTIL_PING_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PingDNSCallBack","ping entry NULL for dns handle = %d ",dns_cb_handle));
    }
}


#else
static char dummy = 0;
#endif /* (ENABLE_PING_UTIL) && (CDI) */


