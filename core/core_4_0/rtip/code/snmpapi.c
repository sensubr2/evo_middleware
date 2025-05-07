/*                                                                      */
/* SNMPAPI.C - API for SNMP                                             */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/* Module description:                                                  */
/*   This module contains all the API calls for SNMP including trap     */
/*   generation                                                         */


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"  /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#include "socket.h"
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
	#include "md5.h"
#endif
#include "os.h"
#include "inlines.h"


#define DEBUG_BULK_LEN 0

#define VERIFY_REQUEST 1

#if (INCLUDE_TRAPS)
extern int  trap_socket;
#endif
int snmp_cleanup(struct req_desc *rqdp, int socket);
int snmp_error(struct req_desc *rqd, int udp_socket,
               struct sockaddr_in port, int len);
#if (INCLUDE_TRAPS)
BOOLEAN snmp_trap_setup(void);
#endif
#if (USE_PKT_API)
void snmp_fix_buffer(struct req_desc *rqdp);
#endif

/* ********************************************************************     */
/* xn_snmp_config() - Configure SNMP                                        */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "snmp.h"                                                      */
/*                                                                          */
/*   void xn_snmp_config(snmp_info)                                         */
/*     PSNMPCONFIG snmp_info - configuration information                    */
/*                                                                          */
/* Description:                                                             */
/*   This function initializes configuration information such as            */
/*   system name, location, contact and community fields.                   */
/*                                                                          */
/*   The only mandatory fields are the community names.  The other          */
/*   fields may be set to null strings in which case the information        */
/*   will not be available by Get Requests for these objects.               */
/*                                                                          */
/*   This function must be called prior to xn_snmp_daemon().                */
/*                                                                          */
/*   For more details see RTIP Reference's Manual.                          */
/*                                                                          */
/* Returns:                                                                 */
/*   Returns 0 if successful or -1 if failure                               */
/*                                                                          */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set */
/*   by this function.  For error values returned by this function see      */
/*   RTIP Reference's Manual.                                               */
/*                                                                          */

int xn_snmp_config(PSNMPCONFIG snmp_info)
{
int i;
word comm_len;

    if (!sninit())
        return(-1);

    /* tbd - check for valid lengths   */

    /* MIB variables must use field-length strings   */
    tc_strcpy_fl((PFCHAR)MIB_VAR(SysDescr),    snmp_info->snmp_version);        
    tc_strcpy_fl((PFCHAR)MIB_VAR(SysContact),  snmp_info->snmp_contact);
    tc_strcpy_fl((PFCHAR)MIB_VAR(SysLocation), snmp_info->snmp_location);   
    tc_strcpy_fl((PFCHAR)MIB_VAR(SysName),     snmp_info->snmp_sysname);

    MIB_VAR(SysServices) = (dword)(snmp_info->snmp_services);
    OIDCPY(MIB_VAR(SysObjectID), snmp_info->snmp_sys_objid);

    /* verify number of community names for GET is within limit   */
    if (snmp_info->num_community_get > CFG_SNMP_MAX_COMM_GET)
        return(set_errno(ESNMPFULL));

    for (i=0; i < snmp_info->num_community_get; i++)
    {
        if (tc_strlen((PFCHAR)&(snmp_info->community_get[i][0])) >= 
            CFG_SNMP_COMM_LEN)
            return(set_errno(EFAULT));
        tc_strcpy((PFCHAR)&(snmp_internal_info.community_get[i][0]), 
                  (PFCHAR)&(snmp_info->community_get[i][0]));
    }
    snmp_internal_info.num_community_get = snmp_info->num_community_get;

    /* verify number of community names for SET is within limit   */
    if (snmp_info->num_community_set > CFG_SNMP_MAX_COMM_SET)
        return(set_errno(ESNMPFULL));

    for (i=0; i < snmp_info->num_community_set; i++)
    {
        if (tc_strlen((PFCHAR)&(snmp_info->community_set[i][0])) >= 
            CFG_SNMP_COMM_LEN)
            return(set_errno(EFAULT));
        tc_strcpy((PFCHAR)&(snmp_internal_info.community_set[i][0]), 
                  (PFCHAR)&(snmp_info->community_set[i][0]));
    }
    snmp_internal_info.num_community_set = snmp_info->num_community_set;

    /* save community name for trap messages   */
    tc_strcpy(snmp_internal_info.community_out_trap, 
              snmp_info->community_out_trap);

    /* save trap managers IP addresses   */
    if (snmp_info->num_trap_managers > CFG_MAX_TRAP_MGRS)
        return(set_errno(ESNMPFULL));
    OS_CLAIM_TABLE(SNMP_CONFIG_TABLE_CLAIM)
    snmp_internal_info.num_trap_managers = snmp_info->num_trap_managers;
    for (i=0; i<snmp_internal_info.num_trap_managers; i++)
    {
        tc_mv4((PFBYTE)&(snmp_internal_info.trap_manager[i][0]), 
               (PFBYTE)&(snmp_info->trap_manager[i][0]), IP_ALEN);
    }
    OS_RELEASE_TABLE()

#if (INCLUDE_TRAPS)
    /* set up snvcback_trap; used for output message; set to the version and   */
    /* community fields which are fixed; since creation of output message      */
    /* is done backwards then flipped, snvcback_trap is set up backwards also  */
    comm_len = (word)tc_strlen(snmp_internal_info.community_out_trap);
    for (i=0; i < comm_len; i++)
    {
        snvcback_trap[i] = 
            snmp_internal_info.community_out_trap[comm_len-i-1];
    }
    snvcback_trap[i++] = (char)comm_len;
    snvcback_trap[i++] = ASN1_OCTSTR;
    snvcback_trap[i++] = SVERSION;
    snvcback_trap[i++] = SVERS_LEN;
    snvcback_trap[i++] = ASN1_INT;
    snvcback_trap[i]   = '\0';
    snvclen_trap = comm_len + 5;

    /* set up socket for traps   */
    if (!snmp_trap_setup())
        return(-1);     /* setup will set up errno */

#if (INCLUDE_RTIP_TRAP)
    /* NOTE: return value is ignored   */
    SEND_SNMP_TRAP(TRAP_COLD_START, 0, (POID)0, (struct req_desc *)0);
#endif
#endif /* (INCLUDE_TRAPS) */


#if (INCLUDE_SNMPV2)
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
    snmp_fill_in_agentID();
#endif

    MIB_VAR(AgentBoots) = 5;
    MIB_VAR(AgentSize) = 500; /* tbd: set correct value */
    MIB_VAR(UsecStatsUnsupportedQos) = 0;
    MIB_VAR(UsecStatsNotInWindows) = 0;
    MIB_VAR(UsecStatsUnknownUserNames) = 0;
    MIB_VAR(UsecStatsWrongDigestValues) = 0;
    MIB_VAR(UsecStatsUnknownContexts) = 0;
    MIB_VAR(UsecStatsBadParameters) = 0;
    MIB_VAR(UsecStatsUnauthorizedOperations) = 0;
#endif /* (INCLUDE_SNMPV2) */

    return(0);
}

#if (INCLUDE_TRAPS)
/* ********************************************************************       */
/* xn_snmp_config_trap() - Add or delete a snmp trap manager                  */
/*                                                                            */
/* Summary:                                                                   */
/*   #include "snmp.h"                                                        */
/*                                                                            */
/*   int xn_snmp_config_trap(trap_manager, add)                               */
/*     PFBYTE trap_manager - trap manager IP address                          */
/*     BOOLEAN add         - add manager if ADD_ENTRY, delete if DELETE_ENTRY */
/*                                                                            */
/* Description:                                                               */
/*   This function adds (add = TRUE) or deletes (add = FALSE) a trap          */
/*   managers address from list of trap managers.                             */
/*                                                                            */
/*   For more details see RTIP Reference's Manual.                            */
/*                                                                            */
/* Returns:                                                                   */
/*   Returns 0 if successful or -1 if failure                                 */
/*                                                                            */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set   */
/*   by this function.  For error values returned by this function see        */
/*   RTIP Reference's Manual.                                                 */
/*                                                                            */

int xn_snmp_config_trap(PFBYTE trap_manager, BOOLEAN add)
{
int i, j;

    /* find the trap managers IP addresses   */
    OS_CLAIM_TABLE(SNMP_CONFIGT_TABLE_CLAIM)
    for (i=0; i<snmp_internal_info.num_trap_managers; i++)
    {
        if (!tc_comparen((PFBYTE)&(snmp_internal_info.trap_manager[i][0]), 
                         (PFBYTE)trap_manager, IP_ALEN))
        {
            continue;
        }

        /* found the manager in the table; if requested to add,    */
        /* it is an error                                          */
        if (add == ADD_ENTRY)
        {
            OS_RELEASE_TABLE()
            return(set_errno(ESNMPFOUND));
        }

        /* delete: pointing to entry to delete; remove the current    */
        /*         entry by ripple copying the rest of the            */
        /*         table up 1 entry                                   */
        else
        {
            for (j=i; j<(snmp_internal_info.num_trap_managers-1); j++)
            {
                tc_mv4((PFBYTE)(snmp_internal_info.trap_manager[j]), 
                       (PFBYTE)(snmp_internal_info.trap_manager[j+1]), 
                       IP_ALEN);
            }
            snmp_internal_info.num_trap_managers--;
            OS_RELEASE_TABLE()
            return(0);      /* success */
        }
    }

    /* add: if here then IP address was not in the list; if is within   */
    /*      the table it will be the first free entry                   */
    if (add == ADD_ENTRY)
    {
        j = snmp_internal_info.num_trap_managers;
        if (j >= CFG_MAX_TRAP_MGRS)
        {
            OS_RELEASE_TABLE()
            return(set_errno(ESNMPFULL));
        }

        tc_mv4((PFBYTE)&(snmp_internal_info.trap_manager[j][0]), 
               (PFBYTE)trap_manager, IP_ALEN);
        snmp_internal_info.num_trap_managers++;
    }

    /* delete: entry not found, return error   */
    else
    {
        OS_RELEASE_TABLE()
        return(set_errno(ESNMPNOTFOUND));
    }

    OS_RELEASE_TABLE()
    return(0);
}
#endif


/* ********************************************************************        */
/* xn_snmp_daemon() - Start the SNMP daemon                                    */
/*                                                                             */
/* Summary:                                                                    */
/*   #include "snmp.h"                                                         */
/*                                                                             */
/*   int xn_snmp_daemon(buffer, buf_len)                                       */
/*      PFBYTE buffer  - buffer used to read request and to format response    */
/*                       if 0, a DCU will be allocated                         */
/*      int buf_len    - length of buffer                                      */
/*                                                                             */
/* Description:                                                                */
/*   This function starts the SNMP daemon which processes SNMP requests        */
/*   from an SNMP manager.                                                     */
/*                                                                             */
/*   xn_snmp_config() must be called after this function.                      */
/*                                                                             */
/*   For more details see RTIP Reference's Manual.                             */
/*                                                                             */
/* Returns:                                                                    */
/*   This function returns only if an error is detected in which case          */
/*   -1 is returned.                                                           */
/*                                                                             */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set by */
/*   this function.  For error values returned by this function see            */
/*   RTIP Reference's Manual.                                                  */
/*                                                                             */
int xn_snmp_daemon(PFBYTE buffer, int buf_len)   /*__fn__*/
{
DCU msg, msg_rqd;
struct sockaddr_in port; 
int ret_val;
int snmp_udp_socket;
struct req_desc * snmp_rqdp;

    if (!snmpinitialized)
        return(set_errno(ENOTINITIALIZED));

    msg = msg_rqd = (DCU)0;
    if (!buffer || !buf_len)
    {
        msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_IO_ALLOC);
        if (!msg)
            return(set_errno(ENOPKTS));

        buffer = DCUTODATA(msg);
        buf_len = CFG_ETHERSIZE;
    }

    /* allocate a DCU for msg_rqd since it is too large for stack   */
    msg_rqd = os_alloc_packet(sizeof(struct req_desc), 
                              SNMP_RQD_ALLOC);
    if (!msg_rqd)
    {
        if (msg)
            os_free_packet(msg);
        return(set_errno(ENOPKTS));
    }
    snmp_rqdp = (struct req_desc *)DCUTODATA(msg_rqd);

    snmp_rqdp->msg_rqd = msg_rqd;

    /* save info   */
    snmp_rqdp->root_dcu    = (POS_LIST)0;
    snmp_rqdp->curr_offset = 0;
    snmp_rqdp->buffer1     = buffer;
    snmp_rqdp->buf_len     = (word)buf_len;
    snmp_rqdp->msg         = msg;

    /* Allocate a master socket for the SNMP server.   */
    snmp_udp_socket = socket(AF_INET, SOCK_DGRAM, 0);

    /* If we cannot allocate the socket, bail.   */
    if (snmp_udp_socket < 0)  
    {
        if (msg)
            os_free_packet(msg);
        if (msg_rqd)
            os_free_packet(msg_rqd);
        DEBUG_ERROR("Could not allocate a socket in the SNMP server",
                    NOVAR, 0, 0);
        return(-1);
    }

    /* Bind it to the SNMP Port and any IP address (i.e. IP address on any   */
    /* interface)                                                            */
    port.sin_family = AF_INET;
    port.sin_port = hs2net(SNMPPORT);
    port.sin_addr = INADDR_ANY;

    if (bind(snmp_udp_socket, (PSOCKADDR)&port, sizeof(port)) < 0) 
    {
        DEBUG_ERROR("Could not bind socket in SNMP server.", NOVAR, 0, 0);
        return(snmp_cleanup(snmp_rqdp, snmp_udp_socket));
    }

    DEBUG_LOG("SNMP Server: Waiting For a connection", LEVEL_3, 
         NOVAR, 0, 0);

    for(;;)
    {
        ret_val = process_one_snmp_request(snmp_udp_socket, snmp_rqdp);
        if (ret_val == -1)
        {
            os_free_packet(msg_rqd);
                /* only returns if there is an error            */
                /* NOTE: msg already freed and socket is closed */
                return(ret_val);
        }
    }
}

/* processes one SNMP request                                                 */
/* results: 0  - ok or error                                                  */
/*          -1 - fatal error, end snmp server                                 */
/*          -2 - POLLOS ONLY; no request has arrived or daemon is not running */
int process_one_snmp_request(int udp_socket, struct req_desc *rqdp)
{
int len;
dword sin_len;
int send_len;
struct sockaddr_in sin; 
dword max_resp_len;
dword head_size;
#if (USE_PKT_API)
    unsigned long arg;
    PUDPPORT pport;
    word exchange;
    DCU msg_pkt_api;
    PUDPPKT pu;
#endif

    sin.sin_family = AF_INET;
    sin_len = sizeof(sin);
#if (USE_PKT_API)
    /* wait until a packet arrives   */
    if (!do_read_select(udp_socket, RTIP_INF))
    {
        DEBUG_ERROR("process_one_snmp_request: select failed", NOVAR, 0, 0);
    }

    /* find out the size of the packet   */
    if (ioctlsocket(udp_socket, FIONREAD, 
                    (unsigned long  *)&arg) != 0)  /* all options off */
    {
        DEBUG_ERROR("ioctlsocket (FIONREAD) Failed", NOVAR, 0, 0);
    }

    pport = (PUDPPORT)sock_to_port(udp_socket);
    exchange = OS_HNDL_TO_EXCH(PO_EX_UDP); 
    msg_pkt_api = (DCU)(pport->ap.ctrl.exch_list[exchange]);
    pu = DCUTOUDPPKT(msg_pkt_api);
    rqdp->msg_pkt_api = (DCU)0;
    len = 0;

    if ( (arg <= xn_pkt_data_max(udp_socket, pu->ip.ip_src)) && 
          !is_frag(msg_pkt_api) )
    {
        rqdp->msg_pkt_api = xn_pkt_recv_from(udp_socket, (PFBYTE)&sin.sin_addr, 
                                             (PFINT)&(sin.sin_port), 0);
        if (rqdp->msg_pkt_api)
            len = xn_pkt_data_size(rqdp->msg_pkt_api, TRUE);
        rqdp->buffer1_save = rqdp->buffer1;
        rqdp->buffer1 = xn_pkt_data_pointer(udp_socket, rqdp->msg_pkt_api,
                                            INPUT_PKT);
    }
    else
#endif
    len = recvfrom(udp_socket, (PFCHAR)rqdp->buffer1, rqdp->buf_len, 
                    0, (PSOCKADDR)&sin, (PFINT)&sin_len);
    if (len <= 0)
    {
#if (USE_PKT_API)
        snmp_fix_buffer(rqdp);
#endif
        ks_sleep((word)(2*ks_ticks_p_sec()));
        return(0);
    }

    INCR_SNMP(SnmpInPkts)

    DEBUG_LOG("SNMP - REQUEST RECEIVED", LEVEL_2, NOVAR, 0, 0);

    /* parse the packet into the request desc. structure, rqd   */
    /* NOTE: sets up rqdp->err_idx_pos, rqdp->err_stat_pos and  */
    /*       rqdp->err_stat_pos                                 */
    if (snparse(rqdp, rqdp->buffer1, (dword)len) == -1) 
    {
        DEBUG_LOG("snparse failed", LEVEL_3, NOVAR, 0, 0);

        /* free memory   */
        os_snmp_mem_free(rqdp);

        /* NOTE: do not send error response; see RFC 1157  section 4.1   */
        /*       for community error snparse might have sent trap        */
        return(0);
    }

    /* convert ASN.1 representations to internal forms, i.e. extract
        the sequence of object ids from the message and convert them
        into a linked list */
    if (sna2b(rqdp) < 0) 
    {
        DEBUG_LOG("sna2b failed", LEVEL_3, NOVAR, 0, 0);

        /* send error response; NOTE: Comer did not send response   */
        /* for this error                                           */
        if (snmp_error(rqdp, udp_socket, sin, len) == -1)
            return(-1);  /* clean up done by snmp_error */
        return(0);
    }

#if (VERIFY_REQUEST)
    /* verify all the entries in the set request; to not set any   */
    /* of the values if any of the requests are illegal;           */
    /* if a verify routine does not exist, that means there is no  */
    /* need to verify                                              */
    if (snverify(rqdp) == -1) 
    {
        DEBUG_LOG("snverify failed", LEVEL_3, NOVAR, 0, 0);

        if (snmp_error(rqdp, udp_socket, sin, len) == -1)
            return(-1);  /* clean up done by snmp_error */
        return(0);
    }
#endif

    /* calculate maximum possible size of response                   */
    /* if frag is on and the user supplied a buffer which could lead */
    /* to frag then use that length; if we allocated a buffer, avoid */
    /* fragmentation                                                 */
#if (INCLUDE_FRAG)
    max_resp_len = (dword)xn_pkt_data_max(udp_socket, (PFBYTE)&sin.sin_addr);
    if ( !(rqdp->msg) || (max_resp_len > rqdp->buf_len) )
        max_resp_len = rqdp->buf_len;
#else
    max_resp_len = (dword)xn_pkt_data_max(udp_socket, (PFBYTE)&sin.sin_addr);
    if (max_resp_len > rqdp->buf_len)
        max_resp_len = rqdp->buf_len;
#endif

    head_size = calc_snmp_head_size(rqdp);

#if (DEBUG_BULK_LEN)
    DEBUG_ERROR("head_size, max_resp_len = ", EBS_INT2, head_size, max_resp_len);
#endif

    /* resolve all the requests from the client, i.e. perform GET,   */
    /* SET or GET-NEXT for each id on the list                       */
    DEBUG_LOG(":::::::rslv request::::::::::::", LEVEL_3, NOVAR, 0, 0);
    if (snrslv(rqdp, head_size, max_resp_len) == -1) 
    {
        DEBUG_LOG("snrslv failed", LEVEL_3, NOVAR, 0, 0);

        if (snmp_error(rqdp, udp_socket, sin, len) == -1)
            return(-1);  /* clean up done by snmp_error */
        return(0);
    }

    /* check if the response will be too big to fit in buffer or   */
    /* in MTU                                                      */
    if (check_size_mksnmp(rqdp, max_resp_len) == -1)
    {
        DEBUG_LOG("check_size_mksnmp failed", LEVEL_3, NOVAR, 0, 0);

        if (snmp_error(rqdp, udp_socket, sin, len) == -1)
            return(-1);  /* clean up done by snmp_error */
        return(0);
    }
    
    /* make the response   */
    len = mksnmp(rqdp, rqdp->buffer1);
    if (len == -1) 
    {
        DEBUG_LOG("mksnmp failed", LEVEL_3, NOVAR, 0, 0);

        if (snmp_error(rqdp, udp_socket, sin, len) == -1)
            return(-1);  /* clean up done by snmp_error */
        return(0);
    }

    /* send the response to the client   */
    INCR_SNMP(SnmpOutPkts)
    INCR_SNMP(SnmpOutGetResponses)
#if (USE_PKT_API)
    if (rqdp->msg_pkt_api)
    {
        if (xn_pkt_send_to(udp_socket, rqdp->msg_pkt_api, len,                    
                           (PFBYTE)&sin.sin_addr, 
                           sin.sin_port, RTIP_INF) == 0)
            send_len = len;
        else
            send_len = 0;
    }
    else
#endif
    send_len = sendto(udp_socket, (PFCCHAR)rqdp->buffer1, len,
                      0, (PSOCKADDR)&sin, sizeof(sin));
    if (send_len != len)
    {
        if (send_len != -1)
            set_errno(ESNMPSEND);
        snmp_cleanup(rqdp, udp_socket);
        return(-1);
    }
    DEBUG_LOG("SNMP - RESPONSE SENT", LEVEL_2, NOVAR, 0, 0);
    DEBUG_LOG(" ", LEVEL_2, NOVAR, 0, 0);

    /* free the memory used to hold the request in internal format   */
    os_snmp_mem_free(rqdp);

#if (USE_PKT_API)
    snmp_fix_buffer(rqdp);
#endif

    return(0);
}

int snmp_cleanup(struct req_desc *rqdp, int sock)
{
    DEBUG_LOG("snmp_cleanup called - socket = ", LEVEL_3, EBS_INT1, sock, 0);
    os_snmp_mem_free(rqdp);

    DEBUG_LOG("returned from os_snmp_mem_free - socket = ", LEVEL_3, EBS_INT1, sock, 0);

    /* Close the socket to release the socket resource.   */
    closesocket(sock);

    if (rqdp->msg)
        os_free_packet(rqdp->msg);

#if (USE_PKT_API)
    snmp_fix_buffer(rqdp);
#endif

    /* NOTE: this frees rqdp so it must be done last       */
    /* NOTE: for POLLOS, a global is used instead of a DCU */
    if (rqdp->msg_rqd)
        os_free_packet(rqdp->msg_rqd);
    return(-1);
}

/* snmp_error() - send error response to the manager                     */
/*                                                                       */
/*   Sends an error response back to the manager.  The buffer with       */
/*   the origional request is in rqdp->buffer1.  This routine fills      */
/*   in the error code fields of the request before sending it back      */
/*   to the manager.                                                     */
/*                                                                       */
/* Return value of -1 means api should return to caller; return value of */
/* 0 means can continue processing requests                              */
int snmp_error(struct req_desc *rqdp, int udp_socket, 
               struct sockaddr_in sin, int len)
{
int send_len;

    DEBUG_LOG("snmp_error called - socket = ", LEVEL_3, EBS_INT1, udp_socket, 0);

    switch (rqdp->err_stat)
    {
    case SERR_TOO_BIG:              /* reply would be too long  */
        DEBUG_ERROR("snmp_error: too big", NOVAR, 0, 0);
        INCR_SNMP(SnmpOutTooBigs)
        break;
    case SERR_NO_SUCH:              /* no such object id exists - or not writeable*/
        DEBUG_ERROR("snmp_error: no such", NOVAR, 0, 0);
        INCR_SNMP(SnmpOutNoSuchNames)
        break;
    case SERR_BAD_VALUE:            /* bad value in a set operation */
        DEBUG_ERROR("snmp_error: bad value", NOVAR, 0, 0);
        INCR_SNMP(SnmpOutBadValues)
        break;
    case SERR_BAD_VERS:
        DEBUG_ERROR("snmp_error: bad version", NOVAR, 0, 0);
        INCR_SNMP(SnmpInBadVersions);
        rqdp->err_stat = SERR_GEN_ERR;
        break;
    case SERR_READ_ONLY:            /* read-only error */
        DEBUG_ERROR("snmp_error: read only", NOVAR, 0, 0);
        INCR_SNMP(SnmpInReadOnlys)
        break;
    case SERR_GEN_ERR:              /* other errors */
        DEBUG_ASSERT(rqdp->err_stat != SERR_GEN_ERR, 
                     "snmp_error: other error", NOVAR, 0, 0);
        /* fall through */
    case SERR_ALLOC_FAIL:           /* alloc of DCU failed - NOTE: same value */
        DEBUG_ASSERT(rqdp->err_stat != SERR_ALLOC_FAIL, 
                     "snmp_error: alloc fail", 
                     NOVAR, 0, 0);
        INCR_SNMP(SnmpOutGenErrs)
        rqdp->err_stat = SERR_GEN_ERR;
        break;
    default:
        DEBUG_ERROR("snmp_error: unknown error =", EBS_INT1, rqdp->err_stat, 0);
        INCR_SNMP(SnmpOutGenErrs)
        rqdp->err_stat = SERR_GEN_ERR;
        break;    
    }

    INCR_SNMP(SnmpOutPkts)
    INCR_SNMP(SnmpOutGetResponses)

    /* set up error response information                                   */
    /* NOTE: rqdp->err_stat_pos, rqdp->err_idx_pos and rqdp->err_stat_pos  */
    /*       where setup by snparse()                                      */
    rqdp->buffer1[rqdp->pdutype_pos] = PDU_RESP;
    rqdp->buffer1[rqdp->err_stat_pos] = rqdp->err_stat;
    rqdp->buffer1[rqdp->err_idx_pos] = (byte)(rqdp->err_idx);
#if (USE_PKT_API)
    if (rqdp->msg_pkt_api)
    {
        if (xn_pkt_send_to(udp_socket, rqdp->msg_pkt_api, len,                   
                           (PFBYTE)&sin.sin_addr, 
                           sin.sin_port, RTIP_INF) == 0)
            send_len = len;
        else
            send_len = 0;
    }
    else
#endif
    send_len = sendto(udp_socket, (PFCCHAR)rqdp->buffer1, len,
                      0, (PSOCKADDR)&sin, sizeof(sin));
    if (send_len != len)
    {
        DEBUG_ERROR("snmp_error - send_len, len = ", EBS_INT2, send_len, len);
        if (send_len != -1)     /* if errno not set by send */
            set_errno(ESNMPSEND);
        return(snmp_cleanup(rqdp, udp_socket));  /* returns -1; caller  */
                                                 /* must return; send       */
                                                 /* returned -1, therefore, */
                                                 /* errno is set            */
    }
    os_snmp_mem_free(rqdp);
#if (USE_PKT_API)
    snmp_fix_buffer(rqdp);
#endif
    return(0);                  /* ok to continue */
}


#if (INCLUDE_TRAPS)
/* ********************************************************************         */
/* xn_snmp_send_trap() - Send an SNMP trap to the manager                       */
/*                                                                              */
/* Summary:                                                                     */
/*   #include "snmp.h"                                                          */
/*                                                                              */
/*   int xn_snmp_send_trap(int sp_trap_no, int gn_trap_no, POID enterprise_oid, */
/*                         struct req_desc *rqdp)                               */
/*      int sp_trap_no      -   specific trap number                            */
/*      int gn_trap_no      -   generic trap number                             */
/*      POID enterprise_oid -   enterprise oid to be put in the enterprise      */
/*                              field of the trap message                       */
/*                              (if 0 uses SysObjectID from the mib table)      */
/*      struct req_desc *rqdp - contains variable binding list                  */
/*      PFBYTE buffer1      - buffer used to format data, same size as buffer2; */
/*                            if 0, a DCU will be allocated                     */
/*      PFBYTE buffer2     - buffer used to format data, same size as buffer1;  */
/*                           if 0, a DCU will be allocated                      */
/*      int buf_len        - length of buffer1 and buffer2                      */
/*      BOOLEAN use_v2     - set to TRUE if should send V2 trap instead of      */
/*                           V1 trap                                            */
/*                                                                              */
/* Description:                                                                 */
/*   This function sends an SNMP trap message as specified by the parameters    */
/*   to the SNMP manager.                                                       */
/*                                                                              */
/*   NOTE: this routine might allocate DCU's and attach them to the rqdp        */
/*         structure.  If you supply a rqdp structure, you must call            */
/*         xn_snmp_mem_free to free them.                                       */
/*                                                                              */
/*   For more details see RTIP Reference's Manual.                              */
/*                                                                              */
/* Returns:                                                                     */
/*   This function returns 0 if successful, 1 if trap not sent due to           */
/*   traps not enabled or trap socket not being set up, or -1 if an error       */
/*   occurred.                                                                  */
/*                                                                              */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set by  */
/*   this function.  For error values returned by this function see             */
/*   RTIP Reference's Manual.                                                   */
/*                                                                              */
int xn_snmp_send_trap(int sp_trap_no, int gn_trap_no, POID enterprise_oid,
                   struct req_desc *in_rqdp, PFBYTE buffer1, PFBYTE buffer2,
                   int buf_len, BOOLEAN use_v2)
{
struct req_desc rqd;
struct req_desc *rqdp;
struct sockaddr_in sin;
DCU       msg;
byte      my_ip[IP_ALEN];
byte      trap_ip[IP_ALEN];
int       len;
PIFACE    pi;
int       i;
int       ret_val;
int       final_ret_val;

    msg = (DCU)0;
    final_ret_val = 0;

    /* in rqdp structure was passed in, use it; if not use local one   */
    if (in_rqdp)
        rqdp = in_rqdp;
    else
    {
        rqdp = (struct req_desc *)&rqd;
        xn_snmp_rqd_init(rqdp);
    }

    if (trap_socket != -1)
    {
        OS_CLAIM_TABLE(SNMP_TRAP1_TABLE_CLAIM)
        for (i=0; i<snmp_internal_info.num_trap_managers; i++)
        {
            /* get my ip address based upon interface sending trap out on   */
            /* NOTE: if fails still send trap with 0 for my IP address      */
            tc_mv4((PFBYTE)my_ip, ip_nulladdr, IP_ALEN);
            tc_mv4((PFBYTE)trap_ip, &(snmp_internal_info.trap_manager[i][0]),
                   IP_ALEN);
            OS_RELEASE_TABLE();
            pi = tc_get_src_ip((PFBYTE)my_ip, (PFBYTE)trap_ip);
            if (!pi || !pi->open_count)
            {
                DEBUG_ERROR("xn_snmp_send_trap - could not get my IP address",
                    NOVAR, 0, 0);
                return(set_errno(EADDRNOTAVAIL));
            }

            if (!buffer1 || !buf_len)
            {
                msg = os_alloc_packet(CFG_ETHERSIZE, SNMP_IO_ALLOC);
                if (!msg)
                {
                    DEBUG_ERROR("xn_snmp_send_trap - out of packets", NOVAR, 0, 0);
                    return(set_errno(ENOPKTS));
                }
#if (USE_PKT_API)
                buffer1 = xn_pkt_data_pointer(trap_socket, msg, INPUT_PKT);
                buf_len = xn_pkt_data_max(trap_socket, trap_ip);
                if (buf_len+sizeof(UDPPKT) > CFG_ETHERSIZE)
                    buf_len = CFG_ETHERSIZE - sizeof(UDPPKT);
#else
                buffer1 = DCUTODATA(msg);
                buf_len = CFG_ETHERSIZE;
#endif
                buffer2 = (PFBYTE)0;    /* make sure they both are allocated */
                                        /* so they will be the same length   */
            }

            if (!use_v2)
            {
                len = mktrap(buffer1, buffer2, buf_len, rqdp, enterprise_oid, 
                             sp_trap_no, gn_trap_no, my_ip);
            }
#if (INCLUDE_SNMPV2)
            else
            {
                len = mk_v2trap(buffer1,rqdp,enterprise_oid,  
                                sp_trap_no,gn_trap_no);
            }
#else
            else
            {
                return(set_errno(EINVAL));
            }

#endif
            if (len < 0)
                return(-1);     /* mktrap failed */

            /* send to all the trap managers configured   */
            sin.sin_family = AF_INET;
            sin.sin_port = hs2net(SNMPTRAPPORT);

            tc_mv4((PFBYTE)&sin.sin_addr, (PFBYTE)trap_ip, IP_ALEN);
#if (USE_PKT_API)
            if (msg)
            {
                ret_val = xn_pkt_send_to(trap_socket, msg, len, 
                                         (PFBYTE)&sin.sin_addr, 
                                         sin.sin_port, RTIP_INF);
            }
#else
            ret_val = sendto(trap_socket, (PFCCHAR)buffer1, len, 0,
                             (PSOCKADDR)&sin, sizeof(sin));
#endif

            /* if one send fails, continue to try to send to every   */
            /* trap manager but return the failure                   */
            if (ret_val < 0)
                final_ret_val = ret_val;
            OS_CLAIM_TABLE(SNMP_TRAP2_TABLE_CLAIM)
        }       /* end of for loop thru trap managers */
        OS_RELEASE_TABLE()

        /* free any dynamic memory (i.e. DCU) attached to the local    */
        /* structure                                                   */
        if (!in_rqdp)
            xn_snmp_mem_free(rqdp);

        INCR_SNMP(SnmpOutTraps)
        if (msg)
            os_free_packet(msg);
        return(final_ret_val);
    }
    else
    {
        DEBUG_ERROR("xn_snmp_send_trap() - could not send trap- sp, gen trap numbers = ", 
            EBS_INT2, sp_trap_no, gn_trap_no);
        DEBUG_ERROR("                                         - trap_socket, enable = ",
            EBS_INT2, trap_socket, MIB_VAR(SnmpOutEnableAuthTraps));
    }
    return(1);
}
#endif



/* ********************************************************************             */
/* xn_snmp_rqd_init() - Initialize a req_desc structure                             */
/*                                                                                  */
/* Summary:                                                                         */
/*   #include "snmp.h"                                                              */
/*                                                                                  */
/*   int xn_snmp_rqd_init(rqdp)                                                     */
/*      struct req_desc *rqdp   -   contains pointers to variable binding list, etc */
/*                                                                                  */
/* Description:                                                                     */
/*   This function initializes a req_desc structure.  It needs to be called         */
/*   before calling snmp_add_binding().                                             */
/*                                                                                  */
/*   For more details see RTIP Reference's Manual.                                  */
/*                                                                                  */
/* Returns:                                                                         */
/*   Nothing                                                                        */

void xn_snmp_rqd_init(struct req_desc *rqd)
{
    tc_memset((PFBYTE)rqd, 0, sizeof(struct req_desc));
}

#if (INCLUDE_TRAPS)
/* ********************************************************************    */
/* xn_snmp_add_binding() - Add a binding; used for setting up a trap       */
/*                                                                         */
/* Summary:                                                                */
/*   #include "snmp.h"                                                     */
/*                                                                         */
/*   int xn_snmp_add_binding(rqdp, var_oid, param, var_type)               */
/*      struct req_desc *rqdp   -   contains pointers to variable binding  */
/*                                  list where entry is to be added        */
/*      struct oid *var_oid     -   OID of binding entry                   */
/*      char *param             -   value of variable binding entry        */
/*      int var_type            -   type of the variable binding           */
/*                                  (ASN1_INT etc)                         */

/* Description:                                                                */
/*   This function adds an entry to a variable binding list.  It is used       */
/*   to setup a trap message to be sent to the SNMP manager.                   */
/*                                                                             */
/*   NOTE: you should call xn_snmp_rqd_init() to initialize rqdp before the    */
/*         first call to xn_snmp_rqd_init.                                     */
/*   NOTE: you must call os_snmp_mem_free after you are done with the          */
/*         binding list (probably after sending the trap) if you called        */
/*         xn_snmp_add_binding.  This will free up memory used for the         */
/*         variable bindings (the dynamic memory is actually the data area     */
/*         of DCUs)                                                            */
/*                                                                             */
/*   For more details see RTIP Reference's Manual.                             */
/*                                                                             */
/* Returns:                                                                    */
/*   This function returns 0 if successful, -1 if an error occurred.           */
/*                                                                             */
/*   Upon error, xn_getlasterror() may be called to retrieve error code set by */
/*   this function.  For error values returned by this function see            */
/*   RTIP Reference's Manual.                                                  */
/*                                                                             */

int xn_snmp_add_binding(struct req_desc *rqdp, struct oid *var_oid, 
                        char *param, int var_type)
{
PSNBENTRY bl, lastbl;
word        len;
byte        *strp;
struct oid  *oip;

    /* allocate the new entry   */
    bl = (PSNBENTRY)os_snmp_mem_alloc(sizeof(struct snbentry), rqdp);
    if (!bl)
    {
        return(set_errno(ENOPKTS));
    }
    bl->sb_next = 0;
    bl->sb_prev = 0;

    /* put the new entry in the linked list   */
    lastbl = rqdp->bindle;
    if (rqdp->bindlf)   /* if not first entry */
    {
        lastbl->sb_next = bl;
        bl->sb_prev = lastbl;
        rqdp->bindle = bl;
    } 
    else                /* if first entry */
    {
        rqdp->bindlf = rqdp->bindle = bl;
    }

    /* **************************************************   */
    SVTYPE(bl) = (byte)var_type;

    OIDCPY(bl->sb_oid, (*var_oid));

    switch(var_type) 
    {
    case ASN1_INT:
    case ASN1_TIMETICKS:
    case ASN1_GAUGE:
    case ASN1_COUNTER:
        SVINT(bl) = (long)byte_to_long((PFDWORD) param); /* 5-20-99 use byte_to_long */
        break;
    case ASN1_OCTSTR:
        strp = (byte *)param;
        if (strp == (byte *)0) 
        {
            SVSTRLEN(bl) = 0;
            SVSTR(bl) = (PFCHAR)0;
            break;
        }
        len = (word)tc_strlen((char *)strp);
        SVSTRLEN(bl) = len;
        SVSTR(bl) = (PFCHAR)os_snmp_mem_alloc(len, rqdp);
        if (!SVSTR(bl))
            return(SERR_ALLOC_FAIL);
        tc_movebytes((PFBYTE)SVSTR(bl), strp, len);
        break;
    case ASN1_OBJID:
        oip = (POID) param;
        SVOIDLEN(bl) = oip->len;
        tc_movebytes((PFBYTE)SVOID_ID(bl), (PFBYTE)oip->id, oip->len * 2);
        break;
    case ASN1_IPADDR:
        tc_movebytes((PFBYTE)SVIPADDR(bl), (PFBYTE)param, IP_ALEN);
        break;
    default:
        DEBUG_ERROR("xn_snmp_add_binding: unsupported ASN1 type =", EBS_INT1, var_type, 0);
        break;
    }
    return(0);
}

/* ********************************************************************             */
/* xn_snmp_free_mem() - Free dynamic memory (DCUs) from binding list                */
/*                                                                                  */
/* Summary:                                                                         */
/*   #include "snmp.h"                                                              */
/*                                                                                  */
/*   int xn_snmp_free_mem(struct req_desc *rqdp)                                    */
/*      struct req_desc *rqdp   -   contains pointers to variable binding list, etc */
/*                                                                                  */
/* Description:                                                                     */
/*   This function frees dynamic memory which was allocated by calls to             */
/*   xn_snmp_add_binding.  Dynamic memory is space in the DCUs which is             */
/*   allocated when needed.                                                         */
/*                                                                                  */
/*   This routine needs to be called after use of binding list created by           */
/*   snmp_add_binding() is no longer needed (usually after sending the              */
/*   trap).                                                                         */
/*                                                                                  */
/*   For more details see RTIP Reference's Manual.                                  */
/*                                                                                  */
/* Returns:                                                                         */
/*   Nothing                                                                        */

void xn_snmp_mem_free(struct req_desc *rqd)
{
    os_snmp_mem_free(rqd);
}

#endif

#if (USE_PKT_API)
void snmp_fix_buffer(struct req_desc *rqdp)
{
    xn_pkt_free(rqdp->msg_pkt_api);
    rqdp->buffer1 = rqdp->buffer1_save;
}

#endif
