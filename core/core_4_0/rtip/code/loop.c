/*                                                                      */
/* LOOP.C - LOOP BACK device driver interface                           */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"


#define DEBUG_LOOP 0

#if (INCLUDE_LOOP)
/* ********************************************************************        */
/* Pointer to the interface structure. We look at this inside the xmit routine */
extern PIFACE         loop_pi;
extern unsigned long  loop_packets_in;
extern unsigned long  loop_packets_out;
extern unsigned long  loop_bytes_in;
extern unsigned long  loop_bytes_out;
extern unsigned long  loop_errors_in;
extern unsigned long  loop_errors_out;

extern const byte  phony_en_addr[ETH_ALEN];

/* ********************************************************************    */
/* open the loop back driver interface.                                    */
/*                                                                         */
/* This routine opens a loop back device driver                            */
/*                                                                         */
/* The address of this function must be placed into the "devices" table in */
/* iface.c either at compile time or before a device open is called.       */
/*                                                                         */
BOOLEAN loop_open(PIFACE pi)                            /*__fn_*/
{
    /* say interface structure so xmit knows where to find it   */
    loop_pi = pi;

    /* Now put in a dummy ethernet address        */
    tc_movebytes(pi->addr.my_hw_addr, phony_en_addr, 6); /* Get the ethernet address */

    /* clear statistic information   */
    loop_packets_in = 0L;
    loop_packets_out = 0L;
    loop_bytes_in =  0L;
    loop_bytes_out = 0L;
    loop_errors_in = 0L;
    loop_errors_out = 0L;

    return(TRUE);
}

/* ********************************************************************    */
/* close the packet driver interface.                                      */
/*                                                                         */
/* This routine is called when the device interface is no longer needed    */
/* it should stop the driver from delivering packets to the upper levels   */
/* and shut off packet delivery to the network.                            */
/*                                                                         */
/* The address of this function must be placed into the "devices" table in */
/* iface.c either at compile time or before a device open is called.       */
/*                                                                         */
/*                                                                         */
/*                                                                         */

void loop_close(PIFACE pi)                                /*__fn__*/
{
    ARGSUSED_PVOID( pi );  /* keep compiler happy */
}

/* ********************************************************************      */
/* Transmit. a packet over the packet driver interface.                      */
/*                                                                           */
/* This routine is called when a packet needs sending. The packet contains a */
/* full ethernet frame to be transmitted. The length of the packet is        */
/* provided.                                                                 */
/*                                                                           */
/* The address of this function must be placed into the "devices" table in   */
/* tcdevtbl.c.                                                               */
/*                                                                           */
/* Returns 0 if successful or errno if unsuccessful                          */
/*                                                                           */
int loop_xmit(PIFACE pi, DCU msg)    /*__fn__*/
{
DCU   lb_msg;
dword length;

#if (DEBUG_LOOP)
    DEBUG_ERROR("loop_xmit: packet,len = ", DINT2, DCUTODATA(msg), length);
    DEBUG_ERROR("loop_xmit: PACKET = ", PKT, DCUTODATA(msg), length);
#endif

    length = (dword)(DCUTOPACKET(msg)->length);

    /* allocate DCU for msg;                                                  */
    /* For non loopback case, msg will be queued and freed when               */
    /* sent out only if PKT_FLAG_KEEP is not set.                             */
    /* But for loopback, msg will not go thru the output queue, but           */
    /* will go straight to IP and TCP tasks which will free it                */
    /* after interpreting it.  Therefore, copy it to                          */
    /* a new allocated DCU and the new DCU will be freed after                */
    /* it is processed on the input side                                      */
    /* IN OTHER WORDS, the packet could have been allocated by the            */
    /* application who would be the only task which should free the           */
    /* packet and the IP task will always free an incoming packet when        */
    /* done, therefore, allocate a new one                                    */
    /* NOTE: the new packet has flags 0, i.e. do not keep, do not signal      */
    /* NOTE: netwrite() will call tc_release_message for the origional packet */
    /*       which will signal and free it if requested                       */
    lb_msg = os_alloc_packet((int)length, LOOP_ALLOC); 

    if (!lb_msg)
    {
        DEBUG_LOG("loop_xmit - os_alloc_packet failed", LEVEL_3, NOVAR, 0, 0);
        return(ENOPKTS);
    }

    /* copy msg to lbmsg which was just allocated (set flags to no keep,   */
    /* no signal)                                                          */
    COPY_DCU_FLAGS(lb_msg, msg)

#if (DEBUG_LOOP)
    DEBUG_ERROR("loop_xmit: new pkt = ", PKT, DCUTODATA(lb_msg), length);
    DEBUG_ERROR("           addr = ", DINT1, DCUTODATA(lb_msg), 0);
    DEBUG_ERROR("           length = ", DINT1, length, 0);
#endif


    /* send packet to ip task                           */
    /* NOTE: interface number is put in DCU by ip tasks */
    ks_invoke_input(pi, lb_msg);
    DEBUG_LOG("loop_xmit - sent lb to ip task", LEVEL_3, NOVAR, 0, 0);

    /* ******            */
    /* update statistics */
    loop_packets_out += 1;
    loop_bytes_out += length;

    loop_packets_in += 1;
    loop_bytes_in += length;

#if (1)
    /* signal IP layer that send is done                              */
    ks_invoke_output(pi);

    /* ******   */
    return (0);
#else
    return(0x3fff);         /* return xmit done */
#endif

}


/* ********************************************************************          */
/* Statistic. return statistics about the device interface                       */
/*                                                                               */
/* This routine is called by user code that wishes to inspect driver statistics. */
/* We call this routine in the demo program. It is not absolutely necessary      */
/* to implement such a function (Leave it empty.), but it is a handy debugging   */
/* tool.                                                                         */
/*                                                                               */
/* The address of this function must be placed into the "devices" table in       */
/* iface.c either at compile time or before a device open is called.             */
/*                                                                               */
/*                                                                               */
/* Non packet drivers should behave the same way.                                */
/*                                                                               */

BOOLEAN loop_statistics(PIFACE pi)                       /*__fn__*/
{
#if (!INCLUDE_KEEP_STATS)
    ARGSUSED_PVOID(pi)
#endif

    UPDATE_SET_INFO(pi, interface_packets_in, loop_packets_in)
    UPDATE_SET_INFO(pi, interface_packets_out, loop_packets_out)
    UPDATE_SET_INFO(pi, interface_bytes_in, loop_bytes_in)
    UPDATE_SET_INFO(pi, interface_bytes_out, loop_bytes_out)
    UPDATE_SET_INFO(pi, interface_errors_in, loop_errors_in)
    UPDATE_SET_INFO(pi, interface_errors_out, loop_errors_out)
    UPDATE_SET_INFO(pi, interface_packets_lost, 0L)
    return(TRUE);
}
#endif
