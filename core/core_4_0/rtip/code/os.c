/*                                                                      */
/* OS.C - functions which interface to the porting layer                */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Module description:                                                 */
/*      This module consists of all the interface routines to the       */
/*      operating systems porting layer                                 */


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
#include "os.h"
#if (MALLOC_PACKET_INIT )
#include <malloc.h>
#endif


/* ********************************************************************   */
#define DEBUG_DCU  0    /* tracks calls to alloc and free DCUs */
#define DEBUG_FREE 0    /* turns on code to check if freeing an already */
                        /* free packet; turn on and set breakpoint at   */
                        /* break_it()                                   */
#define DISPLAY_DCU 0   /* turn on to display addresses of DCUs alloced */
                        /* and freed   */
#define DEBUG_TRACK 0   /* call routine to track packets if cannot */
                        /* allocate a packet; this will display a report   */
                        /* (via DEBUG_ERROR) showing what exchanges, lists */
                        /* etc the DCUs are on                             */
                        /* NOTE: INCLUDE_TRK_PKTS in xnconf.h must also    */
                        /*       be on                                     */
#define TRACK_WAIT 0    /* wait in track packet for return to be  */
                        /* entered; uses tm_getch from EBS's      */
                        /* applications (i.e. it is a routine in  */
                        /* terminal.c in apps directory)          */
#define DEBUG_LIST 0    /* calls to list offset routines are checked before */
                        /* being performed (i.e. makes sure when adding   */
                        /* an entry to a list it is not already on the    */
                        /* list etc, etc); when this is turned on set     */
                        /* a breakpoint at break_list() to stop at any    */
                        /* errors                                         */

#if (DEBUG_FREE)
BOOLEAN check_free(DCU free_msg);
#endif

#if (DEBUG_DCU)
long n_alloc_calls = 0;
long n_free_calls = 0;
#endif

/* ********************************************************************   */
void os_init_packet_pools(void);
void os_init_freelist_entry(int index, PFBYTE pcore, int num_packets, int packet_size);
#if (DEBUG_FREE)
void break_it(void);
#endif

/* ********************************************************************   */
extern POS_LIST root_dcu;
extern POS_LIST root_dcu_array[CFG_NUM_FREELISTS];
extern int  dcu_size_array[CFG_NUM_FREELISTS];
    
#if (MALLOC_PACKET_INIT)
#if (CFG_NUM_PACKETS0)
extern PFBYTE packet_pool0;
#endif
#if (CFG_NUM_PACKETS1)
extern PFBYTE packet_pool1;
#endif
#if (CFG_NUM_PACKETS2)
extern PFBYTE packet_pool2;
#endif
#if (CFG_NUM_PACKETS3)
extern PFBYTE packet_pool3;
#endif
#if (CFG_NUM_PACKETS4)
extern PFBYTE packet_pool4;
#endif
#if (CFG_NUM_PACKETS5)
extern PFBYTE packet_pool5;
#endif

#else
#if (CFG_NUM_PACKETS0)
extern word   packet_pool0[CFG_NUM_PACKETS0][CFG_PACKET_SIZE0/2+PKT_GUARD_SIZE];
#endif
#if (CFG_NUM_PACKETS1)
extern word   packet_pool1[CFG_NUM_PACKETS1][CFG_PACKET_SIZE1/2+PKT_GUARD_SIZE];
#endif
#if (CFG_NUM_PACKETS2)
extern word   packet_pool2[CFG_NUM_PACKETS2][CFG_PACKET_SIZE2/2+PKT_GUARD_SIZE];
#endif
#if (CFG_NUM_PACKETS3)
extern word   packet_pool3[CFG_NUM_PACKETS3][CFG_PACKET_SIZE3/2+PKT_GUARD_SIZE];
#endif
#if (CFG_NUM_PACKETS4)
extern word   packet_pool4[CFG_NUM_PACKETS4][CFG_PACKET_SIZE4/2+PKT_GUARD_SIZE];
#endif
#if (CFG_NUM_PACKETS5)
extern word   packet_pool5[CFG_NUM_PACKETS5][CFG_PACKET_SIZE5/2+PKT_GUARD_SIZE];
#endif

#endif  /* MALLOC_PACKET_INIT */

extern POS_LIST root_udp_port;
#if (INCLUDE_TCP)
extern POS_LIST root_tcp_port;
extern BOOLEAN  free_ooo_lists;
#endif

#if (INCLUDE_TRK_PKTS)
extern int  resource_initialized;
#endif


/* Pools of memory that are threaded onto freelist by os_memory_init(). 
   they may be replaced by calling an allocator function instead of
   declaring them externally. The memory doesnt have to be contiguous 

   Note: Some architectures limit an array size (intel real mode for example)
   We may want to allocate > a segment's worth so to do so we allocate two
   arrays. More could be added if needed
*/
#if (!MALLOC_PACKET_INIT)
    extern EPACKET  tc_dcu_pool[CFG_NDCUS];     /* DCU structures */
#endif      /* MALLOC_PACKET_INIT */

/* pointers to DCUs and packets   */
extern EPACKET  *dcu_pool_ptr;
#if (INCLUDE_UDP || INCLUDE_RAW)
    extern UDPPORT  tc_udpp_pool[CFG_NUDPPORTS];   /* UDP Ports */
#endif
#if (INCLUDE_TCP)
    extern TCPPORT  tc_tcpp_pool[CFG_NTCPPORTS];             /* TCP ports */
#endif

#if (INCLUDE_ARP)
extern ARPCACHE  tc_arpcache[CFG_ARPCLEN];        /* arp cache */
#endif

extern int  lowest_free_packets;
extern int  current_free_packets;

#if (INCLUDE_TRK_PKTS)
#if (INCLUDE_SLIP || defined(INCLUDE_PPP) || INCLUDE_CSLIP)
extern RS232_IF_INFO  rs232_if_info_arry[CFG_NUM_RS232];
#endif
#endif      /* INCLUDE_TRK_PKTS */

extern dword  timer_freq;

#if (MALLOC_PACKET_INIT)
extern int  total_ndcus;
#endif

/* total number of packets and dcus allocated   */
extern int  ndcus_alloced;

/* ********************************************************************   */
/* FUNCTION DECLARATIONS                                                  */

#if (defined(INCLUDE_ERTFS))
void pc_free_user(void);
#endif

#if (DEBUG_LIST)
void break_list(void);
BOOLEAN os_check_list_off(POS_LIST head, POS_LIST entry, int offset);
#endif

/* *********************************************************************   */
/* LIST MANAGEMENT (with offset)                                           */
/*                                                                         */
/* List management code. ADD FRONT, ADD REAR, REMOVE                       */
/*   - lists are doubly linked                                             */
/*   - the lists are circular, i.e. the first entry's prev pointer points  */
/*     to the last entry and the last entry's next pointer points to the   */
/*     head of the list                                                    */
/* ********************************************************************    */

/* macro to access OS_LIST in entry which is at offset instead of      */
/* at the beginning of the structures (the offset are 0 for the first, */
/* 1 for the second, etc)                                              */
/* NOTE: offsets are 0, 1, 2 etc                                       */
#define POS_ENTRY_OFF(entry, offset) ((POS_LIST)entry + offset)

/* ********************************************************************   */
/* os_list_add_front_off() - add an entry to the front of list            */
/*                                                                        */
/*   This function adds the entry (entry) to the front of the doubly list */
/*   list (head).                                                         */
/*                                                                        */
/*   Returns the new head of the list.                                    */
/*                                                                        */

POS_LIST os_list_add_front_off(POS_LIST head, POS_LIST entry, int offset)    /*__fn__*/
{
POS_LIST entry_info;
POS_LIST head_info;

#if (DEBUG_LIST)
    if (os_check_list_off(head, entry, offset))
    {
        break_list();
        return(head);
    }
#endif

    entry_info = POS_ENTRY_OFF(entry, offset);
    head_info  = POS_ENTRY_OFF(head, offset);
    if (head)
    { 
        entry_info->pnext = head;           /* point to the prev head  */
                                            /* of list   */
        entry_info->pprev = head_info->pprev;   /* point to the last entry  */
                                            /* in list   */
        POS_ENTRY_OFF(head_info->pprev, offset)->pnext = entry;         
                                            /* the last entry in the    */
                                            /* list needs to point      */
                                            /* to the new head          */
        head_info->pprev = entry;           /* the old head needs to  */
                                            /* point to new head   */
    }
    else        /* list was empty */
    { 
        entry_info->pnext = entry; 
        entry_info->pprev = entry; 
    }
    return(entry);    
}

/* ********************************************************************   */
/* os_list_add_rear_off() - add an entry to the end of list               */
/*                                                                        */
/*   This function adds the entry (entry) to the end of the doubly list   */
/*   list (head).                                                         */
/*                                                                        */
/*   Returns the head of the list.                                        */
/*                                                                        */

POS_LIST os_list_add_rear_off(POS_LIST head, POS_LIST entry, int offset) /*__fn__*/
{
POS_LIST entry_info;
POS_LIST head_info;

#if (DEBUG_LIST)
    if (os_check_list_off(head, entry, offset))
    {
        break_list();
        return(head);
    }
#endif

    entry_info = POS_ENTRY_OFF(entry, offset);
    head_info  = POS_ENTRY_OFF(head, offset);

    if (!head)      /* if empty list */
        return(os_list_add_front_off(head, entry, offset));
    else
    { 
        entry_info->pprev = head_info->pprev;   /* point to the old end of  */
                                            /* the list   */
        entry_info->pnext = head;           /* the end needs to point to  */
                                            /* the beginning   */
        POS_ENTRY_OFF(head_info->pprev, offset)->pnext = entry;         
                                            /* the old end needs to point    */
                                            /* to new end                    */
        head_info->pprev = entry;           /* the first needs to point  */
                                            /* to new end   */
        return(head);
    }
}

/* ********************************************************************   */
/* os_list_add_middle_off() - add an entry after an specified entry       */
/*                                                                        */
/*   This function adds the entry (entry) after entry_prev in list where  */
/*   list head is head.                                                   */
/*                                                                        */
/*   Returns the new head of the list.                                    */
/*                                                                        */

POS_LIST os_list_add_middle_off(POS_LIST head, POS_LIST entry, 
                                POS_LIST entry_prev, int offset)    /*__fn__*/
{
POS_LIST entry_info;
POS_LIST entry_prev_info;

#if (DEBUG_LIST)
    if (os_check_list_off(head, entry, offset))
    {
        break_list();
        return(head);
    }
#endif

    entry_info = POS_ENTRY_OFF(entry, offset);
    entry_prev_info = (POS_LIST)0;  /* keep compiler happy */
    if (entry_prev)
        entry_prev_info = POS_ENTRY_OFF(entry_prev, offset);

    /* add to the middle, i.e. after entry_prev   */
    if (head && entry_prev)
    { 
        /* set up new backward pointers   */
        entry_info->pprev = entry_prev;
        POS_ENTRY_OFF(entry_prev_info->pnext, offset)->pprev = entry;

        /* set up new forward pointers   */
        entry_info->pnext = entry_prev_info->pnext;
        entry_prev_info->pnext = entry;

        return(head);
    }
    else if (head)
    {
        return(os_list_add_front_off(head, entry, offset));
    }
    else        /* list was empty */
    { 
        entry_info->pnext = entry; 
        entry_info->pprev = entry; 
    }
    return(entry);    
}

/* ********************************************************************   */
/* os_list_remove_off() - remove an entry from a list                     */
/*                                                                        */
/*   This function removes the entry (entry) from the doubly list         */
/*   list (head).                                                         */
/*                                                                        */
/*   Returns the new head of the list.                                    */
/*                                                                        */

POS_LIST os_list_remove_off(POS_LIST head, POS_LIST entry, int offset) /*__fn__*/
{
POS_LIST ret_val;
POS_LIST entry_info;

#if (DEBUG_LIST)
    if (!os_check_list_off(head, entry, offset))
    {
        break_list();
        return(head);
    }
#endif
    entry_info = POS_ENTRY_OFF(entry, offset);

    /* if no entry is to be removed, just return the head of the list   */
    if (!entry)
    {
        return(head);
    }

    /* if the entry is the only one on the list, the list is now empty   */
    if (entry_info->pprev == entry)  
    {
        ret_val = 0;
    }

    /* if there is more than 1 entry on list   */
    else
    { 
        /* remove the entry from the list   */
        POS_ENTRY_OFF(entry_info->pprev, offset)->pnext = entry_info->pnext;
        POS_ENTRY_OFF(entry_info->pnext, offset)->pprev = entry_info->pprev;

        /* get the new head of the list   */
        if (entry == head)
        {
            ret_val = entry_info->pnext;
        }
        else
        {
            ret_val = head;
        }
    }
    entry_info->pnext = entry_info->pprev = 0;
    return(ret_val);
}

/* ********************************************************************   */
/* os_list_next_entry_off() - returns next entry in a list                */
/*                                                                        */
/*   This function returns the next entry in a list or 0 if               */
/*   there are no more entries.                                           */
/*                                                                        */

POS_LIST os_list_next_entry_off(POS_LIST head, POS_LIST entry, int offset)
{
POS_LIST next;
POS_LIST entry_info;

    entry_info = POS_ENTRY_OFF(entry, offset);
    next = entry_info->pnext;
    if (next == head)
        return((POS_LIST)0);
    return(next);
}

/* ********************************************************************   */
/* os_list_last_off() - return last entry in list                         */
/*                                                                        */
/*   This function returns the last entry in a list.                      */
/*                                                                        */
/*   Returns the last entry in the list.                                  */
/*                                                                        */

POS_LIST os_list_last_off(POS_LIST head, int offset) /*__fn__*/
{
POS_LIST head_info;

    head_info  = POS_ENTRY_OFF(head, offset);

    if (!head)      /* if empty list */
        return((POS_LIST)0);
    return(head_info->pprev);
}

/* ********************************************************************   */
/* os_check_list_off() - checks if an entry is on a list                  */
/*                                                                        */
/*   This function checks if the entry (entry) is on the doubly list      */
/*   list (head).                                                         */
/*                                                                        */
/*   Returns TRUE if entry is on the list or FALSE if it is not.          */
/*                                                                        */

BOOLEAN os_check_list_off(POS_LIST head, POS_LIST entry, int offset) /*__fn__*/
{
POS_LIST cur_entry;
POS_LIST cur_entry_info;

    if (!head)
        return(FALSE);

    cur_entry = head;
    do 
    {
        cur_entry_info = POS_ENTRY_OFF(cur_entry, offset);
        if (cur_entry == entry)
            return(TRUE);
        cur_entry = cur_entry_info->pnext;
    } while (cur_entry != head);
    return(FALSE);
}

#if (DEBUG_LIST)
void break_list(void)
{
}

/* os_cnt_list_off() - counts number of entries is on a list     */
/*                                                               */
/*   This function counts the entries on the doubly list         */
/*   list (head).                                                */
/*                                                               */
/*   Returns TRUE if entry is on the list or FALSE if it is not. */
/*                                                               */

int os_cnt_list_off(POS_LIST head, int offset) /*__fn__*/
{
POS_LIST cur_entry;
POS_LIST cur_entry_info;
int cnt;

    cnt = 0;

    if (!head)
        return(cnt);

    cur_entry = head;
    do 
    {
        cur_entry_info = POS_ENTRY_OFF(cur_entry, offset);
        cnt++;
        cur_entry = cur_entry_info->pnext;
    } while (cur_entry != head);
    return(cnt);
}
#endif

/* ********************************************************************   */
/* MEMORY INITIALIZATION                                                  */
/* ********************************************************************   */

/* ********************************************************************   */
/* os_memory_init() - performs memory initialization                      */
/*                                                                        */
/*   Performs all memory initialization, i.e. links pools (arrays) of     */
/*   data structures togther including ports (sockets), packets,          */
/*   windows.  Initializes routing table, interfaces etc.                 */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */

void os_memory_init(void)                                /*__fn__*/
{
int i;
PIFACE pi;
PANYPORT port;
DCU msg;

    /* UDP PORTS                                                       */
    /* Manually add all entries to their lists. We can't call standard */
    /* calls because they use kernel services which aren't yet set up  */
#if (INCLUDE_UDP || INCLUDE_RAW)
    for (i = 0; i < CFG_NUDPPORTS; i++)
    {
        port = (PANYPORT)&tc_udpp_pool[i];
        tc_memset((PFBYTE)port, 0, sizeof(UDPPORT));
        port->ctrl.index = i;
        alloced_ports[port->ctrl.index] = (PANYPORT)0;
        root_udp_port = os_list_add_front_off(root_udp_port, 
                                              (POS_LIST)port, ZERO_OFFSET);
    }
#endif

    /* TCP PORTS   */
#if (INCLUDE_TCP)
    for (i = 0; i < CFG_NTCPPORTS; i++)
    {
        port = (PANYPORT) &tc_tcpp_pool[i];
        tc_memset((PFBYTE)port, 0, sizeof(TCPPORT));

        /* Note: Add NUDPPORTS so PORT signals & semaphores are contiguos   */
        port->ctrl.index = i+(word)CFG_NUDPPORTS;
        ((PTCPPORT)port)->state = TCP_S_FREE;
        alloced_ports[port->ctrl.index] = (PANYPORT)0;
        root_tcp_port = os_list_add_front_off(root_tcp_port, 
                                              (POS_LIST)port, ZERO_OFFSET);
    }
#endif


    /* SET UP POINTERS TO DCUs (POSSIBLY MALLOC DCUs)   */
#if (MALLOC_PACKET_INIT)
    ndcus_alloced = total_ndcus;
        dcu_pool_ptr = (EPACKET  *)_fmalloc(sizeof(EPACKET) * total_ndcus);
#else
    ndcus_alloced = CFG_NDCUS;
    dcu_pool_ptr = (EPACKET  *)tc_dcu_pool;
#endif

    /* LINK THE DCUs                                          */
    /* We make a list of DCU's here. This list is used        */
    /* by init_packet_pool to assign DCU's to memory regions. */
    /* After that root_dcu is no longer used.                 */
    for (i = 0; i < ndcus_alloced; i++)
    {
        msg = (DCU) &dcu_pool_ptr[i];
        tc_memset((PFBYTE)msg, 0, sizeof(EPACKET));

#if (INCLUDE_TRK_PKTS)
            msg->ctrl.index = i;
            msg->ctrl.requestor = 0;
#endif

        root_dcu = os_list_add_front_off(root_dcu, (POS_LIST) msg, 
                                         ZERO_OFFSET);
    }

    lowest_free_packets = current_free_packets = ndcus_alloced;

    /* Now chop up the packet pool data and assign each packet pool a
       DCU and thread the DCU's together in the freelists at 
       root_dcu_array[]. Each entry in the array is the list head of
       a free list of dcu's pointing to data of a size corresponding to
       dcu_size_array[] */
    os_init_packet_pools();

    /* Zero root DCU. We don't need it any more   */
    root_dcu = 0;

    /* IFACE's   */
#if (CFG_NIFACES == 1)
    i = 0;
#else
    for (i = 0; i < CFG_NIFACES; i++)
#endif
    {
        PI_FROM_OFF(pi, i)
        if (pi)
        {
            tc_memset((PFBYTE) pi, (byte) 0, sizeof(IFACE) );

            /* set the interface number and the device access    */
            pi->ctrl.index = i;
        }
    }

#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
#if (INCLUDE_TRK_PKTS)
    /* RS232 info array - needs to clear for tracking packet code so       */
    /* will not pick up bogas info; normally these info arrays are not     */
    /* looked at until attach interface has been called to alloc the dcu's */
    for (i=0; i < CFG_NUM_RS232; i++) 
    {
        rs232_if_info_arry[i].msg_in = (DCU)0;
    }
#endif
#endif
}

#if (MALLOC_PACKET_INIT)
/* ********************************************************************          */
/* os_memory_free() - free any dynamic memory allocated by memory initialization */
/*                                                                               */
/*   Frees all dynamic memory allocated during initialization.                   */
/*   Call when RTIP is exited.                                                   */
/*                                                                               */
/*   Returns nothing                                                             */
/*                                                                               */

void os_memory_free(void)
{
    /* FREE THE PACKETS   */
#if (CFG_NUM_PACKETS0)
            _ffree((void  *)packet_pool0);
#endif
#if (CFG_NUM_PACKETS1)
            _ffree((void  *)packet_pool1);
#endif
#if (CFG_NUM_PACKETS2)
            _ffree((void  *)packet_pool2);
#endif
#if (CFG_NUM_PACKETS3)
            _ffree((void  *)packet_pool3);
#endif
#if (CFG_NUM_PACKETS4)
            _ffree((void  *)packet_pool4);
#endif
#if (CFG_NUM_PACKETS5)
            _ffree((void  *)packet_pool5);
#endif

    /* FREE THE DCUs   */
        _ffree(dcu_pool_ptr);
}
#endif      /* MALLOC_PACKET_INIT */

/* ********************************************************************   */
/* PACKET ALLOCATION. disable ints. remove the first entry from the dcu free list 
   and then restore interrupts */
/* ********************************************************************   */

/* ********************************************************************       */
/* os_alloc_packet() - allocate a DCU (packet) from the free list             */
/*                                                                            */
/*   Allocates a DCU (packet) from the free list of DCUs.                     */
/*   Keeps track of the current free count as well as low water.              */
/*                                                                            */
/*   Modification of the free list is protected from reentrancy by disabling  */
/*   interrupts.                                                              */
/*                                                                            */
/*   Returns the DCU taken off the free list or 0 if empty.                   */
/*                                                                            */

DCU os_alloc_packet(int nbytes, int who)                        /*__fn__*/
{
DCU r;
int index;
#if (!INCLUDE_TRK_PKTS)
    ARGSUSED_INT(who);
#endif

#if (DEBUG_DCU)
    n_alloc_calls++;
    say_lint2(2, "AL:currfree lowest ", 
        (long)current_free_packets,(long)lowest_free_packets );
    say_lint2(3, "AL:allocs, frees == ", n_alloc_calls, n_free_calls);
    say_int(4, "who == ", who);
#endif

#if (INCLUDE_TCP && INCLUDE_TCP_OUT_OF_ORDER)
    if (current_free_packets < CFG_PKT_LOWWATER_OOO)
    {
        free_ooo_lists = TRUE;
    }
#endif

    /* allocate the DCU   */
    /* Search all of the free lists until we find one that 
       is big enough to hold our request and has a free packet */
    r = 0;
    for (index = 0; index < CFG_NUM_FREELISTS; index++)
    {
        if (nbytes <= dcu_size_array[index])
        {
            OS_ENTER_CRITICAL();
            r = (DCU)(root_dcu_array[index]);
            if (r)
            {
                root_dcu_array[index] = 
                    os_list_remove_off(root_dcu_array[index],
                                       root_dcu_array[index], ZERO_OFFSET);
                current_free_packets -= 1;
                OS_EXIT_CRITICAL();
                break;
            }
            OS_EXIT_CRITICAL();
        }
    }
    if (!r)
    {
        DEBUG_ERROR("ALLOC PKT FAILED: current, low = ", EBS_INT2,
            current_free_packets, lowest_free_packets);
#if (INCLUDE_TRK_PKTS && DEBUG_TRACK)
        track_packet_info(TRUE);
#endif
    }
    else
    {
        /* set up flags for sending packet in case this is an output packet;   */
        /* default is don't keep, don't signal                                 */
        DCUTOCONTROL(r).dcu_flags = NO_DCU_FLAGS;    
        if (current_free_packets < lowest_free_packets)
            lowest_free_packets = current_free_packets;
#if (INCLUDE_TRK_PKTS)
        DCUTOCONTROL(r).requestor = who;
#if (DEBUG_TRACK)
            if (current_free_packets < 5)
                track_packet_info(TRUE);
#endif
#endif
    }

#if (DISPLAY_DCU)
    DEBUG_ERROR("DCU: alloc DCU addr, who = ", DINT2, r, who);
    DEBUG_ERROR("     lowest_free_packets, current_free_packets", EBS_INT2,
        lowest_free_packets, current_free_packets);
#endif
#if (INCLUDE_FRAG)
    if (r)
        DCUTOPACKET(r)->frag_next = (DCU)0;
#endif
    return(r);
}

/* ********************************************************************       */
/* os_alloc_packet_input() - allocate a DCU (packet) from the free list       */
/*                                                                            */
/*   Allocates a DCU (packet) from the free list of DCUs if there             */
/*   is at least CFG_PKT_LOWWATER packets left.  Also keeps                   */
/*   track of the current free count as well as low water.                    */
/*                                                                            */
/*   This routine is called by the drivers.  By limiting allocating packets   */
/*   to a threshold on the input side, output packets should still be able    */
/*   to be sent out.                                                          */
/*                                                                            */
/*   Modification of the free list is protected from reentrancy by disabling  */
/*   interrupts.                                                              */
/*                                                                            */
/*   Returns the DCU taken off the free list or 0 if cannot allocate          */
/*   a DCU.                                                                   */
/*                                                                            */

DCU os_alloc_packet_input(int nbytes, int who)                     /*__fn__*/
{
    if (current_free_packets > CFG_PKT_LOWWATER)
    {
        return(os_alloc_packet(nbytes, who));
    }

    DEBUG_ERROR("ALLOC INPUT PKT FAILED: current, low = ", EBS_INT2,
            current_free_packets, lowest_free_packets);
#if (INCLUDE_TRK_PKTS && DEBUG_TRACK)
        track_packet_info(TRUE);
#endif
    return((DCU)0);
}


/* ********************************************************************       */
/* os_free_packet() - free a DCU (packet)                                     */
/*                                                                            */
/*   Puts a DCU (packet) on the the free list of DCUs.  The DCU is put        */
/*   on the front of the free list.  Also keeps track of the current          */
/*   free count.                                                              */
/*                                                                            */
/*   Modification of the free list is protected from reentrancy by disabling  */
/*   interrupts.                                                              */
/*                                                                            */
/*   Returns nothing.                                                         */
/*                                                                            */

/* Free a packet: put it on the front of the free list   */
void os_free_packet(DCU msg)                                 /*__fn__*/
{
#if (INCLUDE_FRAG)
DCU next_msg;
#endif

#if (DEBUG_DCU)
    n_free_calls += 1;
    say_lint2(2, "FR:currfree lowest ", (long)current_free_packets,(long)lowest_free_packets );
    say_lint2(3, "FR:allocs, frees == ", n_alloc_calls, n_free_calls);
#endif
#if (DISPLAY_DCU)
    DEBUG_ERROR("DCU: free entered", DINT1, msg, 0);
#endif

#if (INCLUDE_FRAG)
    while (msg)
#else
    if (msg)
#endif
    {
#if (DISPLAY_DCU)
            DEBUG_ERROR("DCU: free ", DINT1, msg, 0);
#endif
#if (DEBUG_FREE)
            if (msg->root_dcu_index < 0 || msg->root_dcu_index >= CFG_NUM_FREELISTS)
            {
                DEBUG_ERROR("FREEING a CORRUPTED DCU - addr = ", DINT1, (dword) msg, 0);
            }

            OS_ENTER_CRITICAL();  /* Disable interrupts */
            if (check_free(msg))
            {
#if (INCLUDE_TRK_PKTS)
                    DEBUG_ERROR("FREED AN ALREADY FREED PACKET - who = ",
                        EBS_INT1, msg->ctrl.requestor, 0);
#endif
                OS_EXIT_CRITICAL();
                return;
            }
            OS_EXIT_CRITICAL();
#endif      /* DEBUG_FREE */

#if (INCLUDE_FRAG)
        next_msg = DCUTOPACKET(msg)->frag_next;
        DCUTOPACKET(msg)->frag_next = (DCU)0;
#endif

        /* if xmit of the packet is in progress do not free it now but   */
        /* set flag so IP layer will know to free it when xmit           */
        /* completes (or times out)                                      */
        if (DCUTOCONTROL(msg).dcu_flags & PKT_SEND_IN_PROG)
        {
            DCUTOCONTROL(msg).dcu_flags |= PKT_FREE;
#if (INCLUDE_FRAG)
            msg = next_msg;
            continue;
#else
            return;
#endif
        }

        /* turn off all flags but PKT_FLAG_KEEP   */
        DCUTOCONTROL(msg).dcu_flags &= PKT_FLAG_KEEP;
        current_free_packets += 1;

        OS_ENTER_CRITICAL();  /* Disable interrupts */
        root_dcu_array[msg->root_dcu_index] =
              os_list_add_front_off(root_dcu_array[msg->root_dcu_index],
                                    (POS_LIST)msg, ZERO_OFFSET);
        OS_EXIT_CRITICAL();

#if (INCLUDE_TRK_PKTS)
        msg->ctrl.requestor = -1;
        DCUTOPACKET(msg)->ctrl.list_id = IN_FREE_LIST;
#endif

#if (INCLUDE_FRAG)
        msg = next_msg;
#endif
    }
}

/* ********************************************************************   */
/* VARIABLE PACKET POOL ROUTINES                                          */
/* ********************************************************************   */
/* os_init_packet_pools() - initialize packet pools               */
/*                                                                */
/*    Initialize all the packet pools by putting the packets into */
/*    linked lists.  If MALLOC_PACKET_INIT is set, the packets    */
/*    are allocated using dynamic memory otherwise the packets    */
/*    are defined as arrays.                                      */
/*                                                                */
void os_init_packet_pools(void)
{
#if (MALLOC_PACKET_INIT)
#if (CFG_NUM_PACKETS0)
        /* allocate memory for the packet pools   */
            packet_pool0 = 
                (PFBYTE)malloc((CFG_PACKET_SIZE0+PKT_GUARD_SIZE) * 
                                 CFG_NUM_PACKETS0);
        os_init_freelist_entry( 0, 
                                (PFBYTE)packet_pool0,   
                                CFG_NUM_PACKETS0,
                                CFG_PACKET_SIZE0);
#endif

#if (CFG_NUM_PACKETS1)
            packet_pool1 = 
                (PFBYTE)malloc((CFG_PACKET_SIZE1+PKT_GUARD_SIZE) * 
                                 CFG_NUM_PACKETS1);

        /* Initialize the second free list.    */
        os_init_freelist_entry( 1, 
                                (PFBYTE)packet_pool1,  
                                CFG_NUM_PACKETS1,
                                CFG_PACKET_SIZE1);
#endif
#if (CFG_NUM_PACKETS2)
            packet_pool2 = 
                (PFBYTE)malloc((CFG_PACKET_SIZE2+PKT_GUARD_SIZE) * 
                                 CFG_NUM_PACKETS2);
            os_init_freelist_entry( 2, 
                                    (PFBYTE)packet_pool2,  
                                    CFG_NUM_PACKETS2,
                                    CFG_PACKET_SIZE2);
#endif

#if (CFG_NUM_PACKETS3)
            packet_pool3 = 
                (PFBYTE)malloc((CFG_PACKET_SIZE3+PKT_GUARD_SIZE) * 
                                 CFG_NUM_PACKETS3);
            os_init_freelist_entry( 3, 
                                    (PFBYTE)packet_pool3, 
                                    CFG_NUM_PACKETS3,
                                    CFG_PACKET_SIZE3);
#endif

#if (CFG_NUM_PACKETS4)
            packet_pool4 = 
                (PFBYTE)malloc((CFG_PACKET_SIZE4+PKT_GUARD_SIZE) * 
                                 CFG_NUM_PACKETS4);
            os_init_freelist_entry( 4, 
                                    (PFBYTE)packet_pool4,
                                    CFG_NUM_PACKETS4,
                                    CFG_PACKET_SIZE4);
#endif

#if (CFG_NUM_PACKETS5)
            packet_pool5 = 
                (PFBYTE)malloc((CFG_PACKET_SIZE5+PKT_GUARD_SIZE) * 
                                 CFG_NUM_PACKETS5);
            /* Initialize the sixth free list.    */
            os_init_freelist_entry( 5, 
                                    (PFBYTE)packet_pool5, 
                                    CFG_NUM_PACKETS5,
                                    CFG_PACKET_SIZE5);
#endif

#else           /* MALLOC_PACKET_INIT */

    /* Initialize the first free list.   */
    os_init_freelist_entry( 0, 
                            (PFBYTE)&packet_pool0[0][0],
                            CFG_NUM_PACKETS0,
                            CFG_PACKET_SIZE0);

#if (CFG_NUM_PACKETS1)
    /* Initialize the second free list.  */
    os_init_freelist_entry( 1, 
                            (PFBYTE)&packet_pool1[0][0],
                            CFG_NUM_PACKETS1,
                            CFG_PACKET_SIZE1);
#endif
#if (CFG_NUM_PACKETS2)
    /* Initialize the third free list.   */
    os_init_freelist_entry( 2, 
                            (PFBYTE)&packet_pool2[0][0],
                            CFG_NUM_PACKETS2,
                            CFG_PACKET_SIZE2);
#endif
#if (CFG_NUM_PACKETS3)
    /* Initialize the fourth free list.  */
    os_init_freelist_entry( 3, 
                            (PFBYTE)&packet_pool3[0][0],
                            CFG_NUM_PACKETS3,
                            CFG_PACKET_SIZE3);
#endif
#if (CFG_NUM_PACKETS4)
    /* Initialize the fifth free list.   */
    os_init_freelist_entry( 4, 
                            (PFBYTE)&packet_pool4[0][0],
                            CFG_NUM_PACKETS4,
                            CFG_PACKET_SIZE4);
#endif
#if (CFG_NUM_PACKETS5)
    /* Initialize the sixth free list.  */
    os_init_freelist_entry( 5, 
                            (PFBYTE)&packet_pool5[0][0],
                            CFG_NUM_PACKETS5,
                            CFG_PACKET_SIZE5);
#endif
#endif          /* MALLOC_PACKET_INIT */
}

/* ********************************************************************     */
/* Initialize one free list. Take a piece of core, the size of the core
   and the size of the packet. Chop up the core and initialize the list 
   then use DCUS to build a free list for this region of core 
*/ 
void os_init_freelist_entry(int index, PFBYTE pcore, int num_packets, int packet_size)
{
int i;
#if (CFG_PKT_ALIGNMENT != 1)
int allign_mask;
dword total_core;
#endif
DCU msg;

#if (GUARD_PACKET)
  packet_size += PKT_GUARD_SIZE;
#endif

#if (CFG_PKT_ALIGNMENT != 1)
    /* If the packet core is not on a CFG_PKT_ALIGNMENT byte boundary make it so.    */
    allign_mask = CFG_PKT_ALIGNMENT - 1;
    total_core = (dword) (num_packets * packet_size);
    if ((dword)pcore & allign_mask)
    {
        while((dword)pcore & allign_mask) pcore--;
        pcore += CFG_PKT_ALIGNMENT;
        /* Reduce num_packets by one since we walked into it   */
        num_packets -= 1;
        /* Reduce total core since we moved into the packet   */
        total_core -= CFG_PKT_ALIGNMENT;
    }

    if (packet_size & allign_mask)
    {
        /* Increment packet size until it is alligned   */
        while(packet_size & allign_mask) packet_size++;
        /* Now recalculate number of packets with our new size   */
        num_packets = (int) (total_core / packet_size);
    }
#endif /* (CFG_PKT_ALIGNMENT) */

    /* Remember the size of the data so we can alloc by size in os_alloc_packet   */
#if (GUARD_PACKET)
    dcu_size_array[index] = packet_size - PKT_GUARD_SIZE;
#else
    dcu_size_array[index] = packet_size;
#endif

    /* Build the freelist for these packets   */
    for (i = 0; i < num_packets; i++)
    {
#if (GUARD_PACKET)
        tc_memset(pcore+packet_size-PKT_GUARD_SIZE, 0x29, PKT_GUARD_SIZE);
#endif
        /* Take the DCU off of the original list we allocated and put it
           on the free list array segregated by data size */
        msg = (DCU) root_dcu;
        root_dcu = os_list_remove_off(root_dcu, root_dcu, ZERO_OFFSET);
        /* This should always be true   */
        if (msg)
        {
            /* Attach the core to the DCU   */
            DCUDATA(msg) = (PFBYTE)pcore;
            /* Save which free list we are on. We'll use this in
               os_packet_free */
            msg->root_dcu_index = index;
            root_dcu_array[index]
                = os_list_add_front_off(root_dcu_array[index]
                , (POS_LIST)msg, ZERO_OFFSET);
        }
        else
        {
            DEBUG_ERROR("PANIC: os_init_freelist_entry", NOVAR, 0, 0);
        }
        pcore += packet_size;
    }
}

#if (GUARD_PACKET)
void break_guard(void)
{
}

BOOLEAN check_guard(PFBYTE pcore, int packet_size)
{
int i;
PFBYTE curr_byte_ptr;
byte   curr_byte;

    for (i=0; i < PKT_GUARD_SIZE; i++)
    {
        curr_byte_ptr = pcore+packet_size+i;
        curr_byte = *curr_byte_ptr;
        if (curr_byte != 0x29)
        {
            DEBUG_ERROR("GUARD ERROR: byte = ", EBS_INT1,
                curr_byte, 0);
            DEBUG_ERROR("GUARD ERROR: pcore, bad addr = ", DINT2,
                pcore, curr_byte_ptr);

            break_guard();
            return(FALSE);
        }
    }
    return(TRUE);
}
#endif

#ifdef NDS_UNUSED_CODE
/* ********************************************************************   */
/* ROUTINES the emulate malloc and free using DCU data.                   */
/* ********************************************************************   */

PFBYTE dcu_alloc_core(int size)
{
DCU msg;
PFBYTE p;
DCU *pmsg;

    /* Allocate a DCU of a size (size + 4). We will store the DCU
       address in the beginning of the data area so that we can 
       free it when the dcu_free_core function is called  */
    msg = os_alloc_packet(size+4, DCU_ALLOC_CORE_ALLOC);  
    if (!msg)
        return(0);
    p = (PFBYTE) DCUTODATA(msg);
    pmsg = (DCU *) p;
    *pmsg = msg;

    return ((PFBYTE) p+4);
}

void dcu_free_core(PFBYTE p)
{
DCU *pmsg;

    /* Free a DCU that was alloced by mf_alloc_path()   */
    p -= 4;
    pmsg = (DCU *) p;

    os_free_packet(*pmsg);
}
#endif /* NDS_UNUSED_CODE */




/* ********************************************************************   */
/* SPECIFIC LIST ROUTINES (DCUs)                                          */
/* ********************************************************************   */

#if (INCLUDE_ARP)
/* ********************************************************************   */
/* os_rcvx_arpcache_list() - remove the first DCU from arp cache list     */
/*                                                                        */
/*   This function removes the first DCU off the arpcache list at entry   */
/*   offset.                                                              */
/*                                                                        */
/*   Returns nothing.                                                     */
/*                                                                        */

void os_rmvx_arpcache_list(int index, DCU msg)
{
     OS_CLAIM_CRITICAL(ARPRM_CLAIM_CRITICAL)

     if (os_check_list_off(tc_arpcache[index].ctrl.msg_list, (POS_LIST)msg,
                           ZERO_OFFSET))
        tc_arpcache[index].ctrl.msg_list =
            os_list_remove_off(tc_arpcache[index].ctrl.msg_list, 
                               (POS_LIST)msg, PACKET_OFFSET);
    
     OS_RELEASE_CRITICAL();
}

/* ********************************************************************   */
/* os_sndx_arpcache_list() - remove the first DCU from input list         */
/*                                                                        */
/*   This function adds the DCU to the end of the doubly linked arp       */
/*   cache list at offset index.                                          */
/*                                                                        */
/*   Returns nothing.                                                     */
/*                                                                        */

void os_sndx_arpcache_list(int index, DCU msg)    /*__fn__*/
{
     OS_CLAIM_CRITICAL(ARPS_CLAIM_CRITICAL)
     tc_arpcache[index].ctrl.msg_list = 
         os_list_add_rear_off(tc_arpcache[index].ctrl.msg_list, 
                              (POS_LIST) msg, PACKET_OFFSET);
     OS_RELEASE_CRITICAL();
}

/* ********************************************************************   */
/* os_rcvx_arpcache_list() - remove the first DCU from arp cache list     */
/*                                                                        */
/*   This function removes the first DCU off the arpcache list at entry   */
/*   offset.                                                              */
/*                                                                        */
/*   Returns the removed DCU.                                             */
/*                                                                        */

DCU os_rcvx_arpcache_list(int index)               /*__fn__*/
{
DCU msg;

     msg = 0;
     OS_CLAIM_CRITICAL(ARPRC_CLAIM_CRITICAL)
     if (tc_arpcache[index].ctrl.msg_list)
     {
        msg = (DCU)tc_arpcache[index].ctrl.msg_list;
        tc_arpcache[index].ctrl.msg_list = 
             os_list_remove_off(tc_arpcache[index].ctrl.msg_list, 
                                tc_arpcache[index].ctrl.msg_list, 
                                PACKET_OFFSET);
    }
    OS_RELEASE_CRITICAL();
    return(msg);
}
#endif      /* INCLUDE_ARP */

/* ********************************************************************   */
/* GENERAL EXCHANGE ROUTINES                                              */
/* ********************************************************************   */

/* ********************************************************************   */
/* os_exchange_bind() - bind an exchange                                  */
/*                                                                        */
/*   This function binds an exchange to a task.  This is necessary for    */
/*   kernels which must must specify a task id when setting a signal.     */
/*   For kernels which do not require spicifying a task id, this routine  */
/*   does nothing (i.e. bind macros are defined as do nothing)            */
/*                                                                        */
/*   Returns nothing.                                                     */
/*                                                                        */

void os_exchange_bind(word sig_handle, PFVOID pobject)        /*__fn__*/
{
    ARGSUSED_PVOID(pobject);

    if (sig_handle &  OS_OB_IFACE)
    {
        OS_IFACE_SIGNAL_BIND(OS_HNDL_TO_SIGNAL(sig_handle), (PIFACE) pobject);
    }
#if (USE_PORT_EXCHANGE)
    else
    {
        OS_PORT_SIGNAL_BIND(OS_HNDL_TO_SIGNAL(sig_handle), pobject);
    }
#endif
}

/* ********************************************************************   */
/* os_exchange_send() - send a DCU to an exchange                         */
/*                                                                        */
/*   This function sends a DCU to an exchange, i.e. the DCU is added      */
/*   at the end of the exchange linked list and the associated signal     */
/*   is set.  Exchanges can be attached to an interface structure or a    */
/*   port structure.                                                      */
/*                                                                        */
/*   Returns nothing.                                                     */
/*                                                                        */

void os_exchange_send(word sig_handle, PFVOID pobject, DCU msg)        /*__fn__*/
{
word exchange;
#if (USE_PORT_EXCHANGE)
PANYPORT port;
#endif
PIFACE pi;

    if (!msg)       
        return;

#if (INCLUDE_TRK_PKTS)
        switch (sig_handle)
        {
        case PO_EX_PING:
            DCUTOPACKET(msg)->ctrl.list_id = IN_PING_LIST;
            break;
        case PO_EX_UDP:
            DCUTOPACKET(msg)->ctrl.list_id = IN_UDP_LIST;
            break;
        }
#endif

    exchange = OS_HNDL_TO_EXCH(sig_handle); /* Index into the exch table
                                               for the IFACE or port */
    if (sig_handle & OS_OB_IFACE)           /* Put msg on the right list*/
    {
        pi = (PIFACE) pobject;
        OS_ENTER_CRITICAL();  /* Disable interrupts */;
        pi->ctrl.exch_list[exchange]=
            os_list_add_rear_off(pi->ctrl.exch_list[exchange], (POS_LIST) msg, 
                                 PACKET_OFFSET);
        OS_EXIT_CRITICAL();
        /* Signal the correct signal   */
        OS_IFACE_SIGNAL_SET(OS_HNDL_TO_SIGNAL(sig_handle), pi);
    }
#if (USE_PORT_EXCHANGE)
    else /* if (sig_handle & OS_OB_PORT) */    
    {
        port = (PANYPORT) pobject;
        OS_ENTER_CRITICAL();  /* Disable interrupts */;
        port->ctrl.exch_list[exchange] =
            os_list_add_rear_off(port->ctrl.exch_list[exchange], (POS_LIST) msg, 
                                 PACKET_OFFSET);
        OS_EXIT_CRITICAL(); 
        OS_PORT_SIGNAL_SET(OS_HNDL_TO_SIGNAL(sig_handle), pobject);
     }
#endif
}

/* ********************************************************************       */
/* os_exchange_rcv() - receive a DCU on an exchange                           */
/*                                                                            */
/*   This function receives a DCU to an exchange, i.e. this function          */
/*   blocks at most wait_count ticks for a DCU to be put on the exchange.     */
/*   If a DCU is put on or already on the exchange then this function removes */
/*   the DCU from the exchanges and is returned to the caller.  Exchanges     */
/*   can be attached to an interface structure or a port structure.           */
/*                                                                            */
/*   Returns the DCU from the exchange or 0 if a timeout occurs.              */
/*                                                                            */

DCU  os_exchange_rcv(word sig_handle, PFVOID pobject, word wait_count) /*__fn__*/
{
DCU msg;
word exchange;
#if (USE_PORT_EXCHANGE)
PANYPORT port;
#endif
PIFACE pi;
BOOLEAN signalled = FALSE;

    /* first wait for a signal    */
    if (sig_handle &  OS_OB_IFACE) 
        signalled = OS_IFACE_SIGNAL_TEST(OS_HNDL_TO_SIGNAL(sig_handle), (PIFACE) pobject, wait_count);
#if (USE_PORT_EXCHANGE)
    else
        signalled = OS_PORT_SIGNAL_TEST(OS_HNDL_TO_SIGNAL(sig_handle), pobject, wait_count);
#endif

    if (!signalled)
        msg = (DCU) 0;
    else
    {
        exchange = OS_HNDL_TO_EXCH(sig_handle);   /* Index into the exch table
                                                     for the IFACE or port */
        if (sig_handle & OS_OB_IFACE)         /* Get msg from the right list*/
        {
            pi = (PIFACE) pobject;
            OS_ENTER_CRITICAL(); /* Disable interrupts */;
            msg = (DCU) pi->ctrl.exch_list[exchange];
            if (msg)
            {
                pi->ctrl.exch_list[exchange] = 
                    os_list_remove_off(pi->ctrl.exch_list[exchange], 
                                    (POS_LIST)msg, 
                                    PACKET_OFFSET);
                OS_EXIT_CRITICAL();
            }
            else
            {
                OS_EXIT_CRITICAL();
                DEBUG_ERROR("WARNING: os_exchange_rcv: signalled but exchange empty", NOVAR,
                    0, 0);
            }
        }
#if (USE_PORT_EXCHANGE)
        else /* if (sig_handle & OS_OB_PORT)*/
        {
            port = (PANYPORT) pobject;
            OS_ENTER_CRITICAL(); /* Disable interrupts */;
            msg = (DCU) port->ctrl.exch_list[exchange];
            if (msg)
            {
                port->ctrl.exch_list[exchange] = 
                    os_list_remove_off(port->ctrl.exch_list[exchange], (POS_LIST)msg, 
                                       PACKET_OFFSET);
                OS_EXIT_CRITICAL();
            }
            else
            {
                OS_EXIT_CRITICAL();
                DEBUG_ERROR("WARNING: os_exchange_rcv: port signalled but exchange empty", NOVAR,
                    0, 0);
            }

         }
#endif
    }
    return(msg);
}


/* ********************************************************************   */
/* os_exchange_clear() - clears an exchange                               */
/*                                                                        */
/*   This function removes all the DCU from and exchange and frees them.  */
/*   It also clears all the signals set for the exchange.                 */
/*                                                                        */
/*   Returns nothing.                                                     */
/*                                                                        */

void os_exchange_clear(word sig_handle, PFVOID pobject)                /*__fn__*/
{
DCU msg;
word exchange;
#if (USE_PORT_EXCHANGE)
PANYPORT port;
#endif
PIFACE pi;

    exchange = OS_HNDL_TO_EXCH(sig_handle);   /* Index into the exch table
                                                 for the IFACE or port */
    if (sig_handle & OS_OB_IFACE)
    {
        pi = (PIFACE) pobject;
        while(pi->ctrl.exch_list[exchange])
        {
            /* Note funky use of disable/enable We are reenabling 
               interrupts as often as possible to allow isrs to run */
            OS_ENTER_CRITICAL();
            msg = (DCU) pi->ctrl.exch_list[exchange];
            if (msg)
            {
                pi->ctrl.exch_list[exchange] = 
                    os_list_remove_off(pi->ctrl.exch_list[exchange],
                                       (POS_LIST)msg, PACKET_OFFSET);
                OS_EXIT_CRITICAL();
                /* Let ISRs run. It is safe   */
                OS_ENTER_CRITICAL();
                os_free_packet(msg);
                OS_EXIT_CRITICAL();
            }
            else
            {
                OS_EXIT_CRITICAL();
            }

        }
    }
#if (USE_PORT_EXCHANGE)
    else /* if (sig_handle & OS_OB_PORT) */
    {
        port = (PANYPORT) pobject;
        while(port->ctrl.exch_list[exchange])
        {
            OS_ENTER_CRITICAL();
            msg = (DCU) port->ctrl.exch_list[exchange];
            if (msg)
            {
                port->ctrl.exch_list[exchange] = 
                    os_list_remove_off(port->ctrl.exch_list[exchange], 
                                       (POS_LIST) msg, PACKET_OFFSET);
                OS_EXIT_CRITICAL();
                /* Let ISRs run   */
                OS_ENTER_CRITICAL();
                os_free_packet(msg);
                OS_EXIT_CRITICAL();
            }
            else
            {
                OS_EXIT_CRITICAL();
            }
        }
    }
#endif

    /* clear the correct signal   */
    if (sig_handle & OS_OB_IFACE)
    {
        OS_IFACE_SIGNAL_CLEAR(OS_HNDL_TO_SIGNAL(sig_handle), (PIFACE) pobject);
    }
#if (USE_PORT_EXCHANGE)
    else
    {
        OS_PORT_SIGNAL_CLEAR(OS_HNDL_TO_SIGNAL(sig_handle), pobject);
    }
#endif
}

/* ********************************************************************   */
/* SPECIFIC EXCHANGE ROUTINES                                             */
/* ********************************************************************   */

#if (INCLUDE_UDP || INCLUDE_RAW)

/* ********************************************************************   */
/* os_clear_udpapp_exchg() - clear the UDP exchange                       */
/*                                                                        */
/*    Frees packets on the UDP application (input packets) exchange       */
/*    and clears all associated signals.                                  */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_clear_udpapp_exchg(PUDPPORT port)           /*__fn__*/
{
    DEBUG_LOG("os_clear_udpapp_exchg called", LEVEL_3, NOVAR, 0, 0);
    port->no_udp_que = 0;
    os_exchange_clear(PO_EX_UDP, (PFVOID) port);
}

/* ********************************************************************     */
/* os_sndx_udpapp_exchg() - send IP packet to the UDP exchange              */
/*                                                                          */
/*    Queues a input UDP packet on the IP exchange and signal the exchange. */
/*    The UDP exchange is attached to the port (socket).                    */
/*                                                                          */
/*    Returns nothing                                                       */
/*                                                                          */

void os_sndx_udpapp_exchg(PUDPPORT port, DCU msg)           /*__fn__*/
{
    port->no_udp_que++;
    os_exchange_send(PO_EX_UDP, (PFVOID) port, msg);
    if ( (port->ap.ctrl.select_root) && 
         (port->ap.ctrl.select_flags & READ_SELECT) )
        os_set_select_signal((PANYPORT)port);
}

/* ********************************************************************   */
/* os_udp_pkt_avail() - checks if a UDP packet is on the UDP exchange     */
/*                                                                        */
/*    Checks if a UDP IP packet is queued on the UDP exchange.            */
/*                                                                        */
/*    Returns TRUE if there are any packets on the UDP exchange or FALSE  */
/*    if the UDP exchange is empty.                                       */
/*                                                                        */

BOOLEAN os_udp_pkt_avail(PUDPPORT pport)    /*__fn__*/
{
word exchange;

    exchange = OS_HNDL_TO_EXCH(PO_EX_UDP); /* Index into the exch table
                                               for the port */
    if (pport->ap.ctrl.exch_list[exchange])
        return(TRUE);
    else
        return(FALSE);
}

/* ********************************************************************   */
/* os_udp_first_pkt_size() - returns packet size of first UDP packet      */
/*                                                                        */
/*    Returns packet size of first packet queued on the UDP exchange.     */
/*                                                                        */
/*    Returns packet size of first packet if there are any packets on     */
/*    the UDP exchange or 0 if the UDP exchange is empty.                 */
/*                                                                        */

int os_udp_first_pkt_size(PUDPPORT pport)    /*__fn__*/
{
word exchange;
DCU msg;

    exchange = OS_HNDL_TO_EXCH(PO_EX_UDP); /* Index into the exch table
                                               for the port */
    msg = (DCU)(pport->ap.ctrl.exch_list[exchange]);
    if (msg)
        return(xn_pkt_data_size(msg, TRUE));
    else
        return(0);
}

/* ********************************************************************   */
/* os_rcvx_udpapp_exchg() - receive a IP packet from the UDP exchange     */
/*                                                                        */
/*    Dequeues a input UDP packet from the IP exchange.  If there are     */
/*    no packets on the exchange, this function will block until          */
/*    a packet is queued (i.e. until the exchange is signalled).  This    */
/*    function will block at most wait_count ticks.                       */
/*    The UDP exchange is attached to the port (socket).                  */
/*                                                                        */
/*    Returns the dequeued packet or 0 if a timeout occurs                */
/*                                                                        */

DCU os_rcvx_udpapp_exchg(PUDPPORT pport, word wait_count)   /*__fn__*/
{
DCU msg;

    msg = os_exchange_rcv(PO_EX_UDP, (PFVOID) pport, wait_count);

    if (msg)
    {
        pport->no_udp_que--;
    }
    return(msg);
}

#endif /* INCLUDE_UDP || INCLUDE_RAW */

/* ********************************************************************   */
/* SIGNAL ROUTINES                                                        */
/* ********************************************************************   */

/* ********************************************************************   */
/* os_set_sent_signal() - signal the sent signal                          */
/*                                                                        */
/*    Signals the sent signal associated with a port.                     */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_set_sent_signal(PANYPORT port, BOOLEAN success)           /*__fn__*/
{
    if (!success)
        port->ctrl.sent_status = port->ctrl.rtip_errno;
    else
        port->ctrl.sent_status = 0;    /* success */
    OS_PORT_SIGNAL_SET(OS_HNDL_TO_SIGNAL(PO_SIG_SENT), (PFVOID) port);
}

/* ********************************************************************   */
/* os_set_write_signal() - signal the write signal                        */
/*                                                                        */
/*    Signals the write signal associated with a port.                    */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_set_write_signal(PANYPORT port, BOOLEAN success)         /*__fn__*/
{
    if (!success)
        port->ctrl.write_status = port->ctrl.rtip_errno;
    else
        port->ctrl.write_status = 0;    /* success */

    OS_PORT_SIGNAL_SET(OS_HNDL_TO_SIGNAL(PO_SIG_WRITE), (PFVOID) port);

    /* set select signal only if select is blocked and if flag indicates   */
    /* it should be set                                                    */
    if ( (port->ctrl.select_root) &&
         (port->ctrl.select_flags & WRITE_SELECT) &&
         (((PTCPPORT)port)->interp_port_flags & SELECT_WRITE_WAKEUP) )
    {
        os_set_select_signal(port);
    }
}

/* ********************************************************************   */
/* os_set_read_signal() - signal the read signal                          */
/*                                                                        */
/*    Signals the read signal associated with a port.                     */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_set_read_signal(PANYPORT port, BOOLEAN success)          /*__fn__*/
{
    if (!success)
        port->ctrl.read_status = port->ctrl.rtip_errno;
    else
        port->ctrl.read_status = 0;    /* success */

    OS_PORT_SIGNAL_SET(OS_HNDL_TO_SIGNAL(PO_SIG_READ), (PFVOID) port);

    if ( (port->ctrl.select_root) &&
         (port->ctrl.select_flags & READ_SELECT) )
    {
        os_set_select_signal(port);
    }
}

/* ********************************************************************   */
/* os_set_select_signal() - signal the select signal                      */
/*                                                                        */
/*    Signals the select signal associated with a port.                   */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_set_select_signal(PANYPORT port)          /*__fn__*/
{
PANYPORT root_port;

    root_port = port->ctrl.select_root;
    if (root_port)
    {
        OS_PORT_SIGNAL_SET(OS_HNDL_TO_SIGNAL(PO_SIG_SELECT), 
                                             (PFVOID)root_port);
    }
}

/* ********************************************************************   */
/* PORT AND TCP WINDOW ALLOCATION ROUTINES                                */
/* ********************************************************************   */

#if (INCLUDE_UDP || INCLUDE_RAW)
/* ********************************************************************   */
/* os_alloc_udpport() - allocate a UDP port (socket)                      */
/*                                                                        */
/*    Allocates a UDP port from the free list.  Performs any required     */
/*    initialization including clearing all the fields and signals        */
/*    associated with the port.  Then it sets up some of the fields       */
/*    such as port type and index.                                        */
/*                                                                        */
/*    Returns the allocated port                                          */
/*                                                                        */

PUDPPORT os_alloc_udpport(void)                                     /*__fn__*/
{
PUDPPORT port;
int      i;

    OS_CLAIM_CRITICAL(ALLOCU_CLAIM_CRITICAL)
    DEBUG_LOG("os_alloc_udpport - enter - root_udp_port = ", LEVEL_3,
        DINT1, root_udp_port, 0);
    if (root_udp_port)
    {
        port = (PUDPPORT) root_udp_port;
        root_udp_port = os_list_remove_off(root_udp_port, root_udp_port, 
                                           ZERO_OFFSET);
        DEBUG_LOG("os_alloc_udpport - just removed - root_udp_port = ", LEVEL_3,
            DINT1, root_udp_port, 0);
        i = port->ap.ctrl.index;     /* save index before clear */
        tc_memset((PFBYTE) port, 0, sizeof(*port));         /* (required) */

        /* set port type; assume UDP (used for RAW also) so if INCLUDE_RAW   */
        /* is not set only need to do this once (i.e. not every time the     */
        /* socket is allocated)                                              */
        port->ap.port_type = UDPPORTTYPE;                 
        port->ap.ctrl.index = i;     /* restore index */
        alloced_ports[i] = (PANYPORT)port;

        /* Now "bind" the current task to the udp port so kernels that   */
        /* need a destination task id for signals will work..            */
        OS_BIND_SENT_SIGNAL((PANYPORT)port);
        OS_BIND_WRITE_SIGNAL((PANYPORT) port);
        /* NOTE: caller will set list type   */

        /* clear signals   */
        OS_CLEAR_WRITE_SIGNAL((PANYPORT) port);
        /* Not needed right now since arp is asynchronous   */
        /* will need it later                               */
        OS_CLEAR_SENT_SIGNAL((PANYPORT) port);
    }
    else
        port = (PUDPPORT) 0;
    OS_RELEASE_CRITICAL();

    /* set up udp exchange after exiting critical since exchange routines   */
    /* use enter and exit critical also                                     */
    if (port)
    {
        OS_BIND_UDPAPP_EXCHG(port);
        os_clear_udpapp_exchg(port);   
    }
    return(port);
}

/* ********************************************************************   */
/* os_free_udpport() - frees a UDP port                                   */
/*                                                                        */
/*    Frees a UDP port by putting in on the free list of UDP ports        */
/*    (root_udp_port).                                                    */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_free_udpport(PUDPPORT port)                               /*__fn__*/
{
    OS_CLAIM_CRITICAL(FREEU_CLAIM_CRITICAL)
    alloced_ports[port->ap.ctrl.index] = (PANYPORT)0;
    port->ap.port_flags = 0;                /* reset bound flag */
    port->udp_connection.udp_source = 0;    /* reset port number  */
    root_udp_port = os_list_add_front_off(root_udp_port, (POS_LIST) port, 
                                          ZERO_OFFSET);
    OS_RELEASE_CRITICAL();
}
#endif

#if (INCLUDE_TCP)
/* ********************************************************************   */
/* os_alloc_tcpport() - allocate a TCP port (socket)                      */
/*                                                                        */
/*    Allocates a TCP port from the free list.  Performs any required     */
/*    initialization including clearing all the fields and signals        */
/*    associated with the port.  Then it sets up some of the fields       */
/*    such as port type and index.                                        */
/*                                                                        */
/*    Returns the allocated port                                          */
/*                                                                        */

PTCPPORT os_alloc_tcpport(void)                                       /*__fn__*/
{
PTCPPORT port;
int      i;

    OS_CLAIM_CRITICAL(ALLOCT_CLAIM_CRITICAL)
    if (root_tcp_port)
    {
        port = (PTCPPORT)root_tcp_port;
        root_tcp_port = os_list_remove_off(root_tcp_port, root_tcp_port, 
                                           ZERO_OFFSET);
        i = port->ap.ctrl.index;
        tc_memset((PFBYTE) port, 0, sizeof(*port));         /* (required) */
        port->ap.port_type = TCPPORTTYPE;                   /* (required) */
        port->ap.ctrl.index = i;                            /* (required) */

        alloced_ports[i] = (PANYPORT)port;

        /* bind signals   */
        OS_BIND_READ_SIGNAL((PANYPORT) port);
        OS_BIND_WRITE_SIGNAL((PANYPORT) port);
        /* Not needed right now since arp is asynchronous   */
        /* will need it later                               */
        OS_BIND_SENT_SIGNAL((PANYPORT) port);

        /* clear signals   */
        OS_CLEAR_READ_SIGNAL((PANYPORT) port);
        OS_CLEAR_WRITE_SIGNAL((PANYPORT) port);
        /* Not needed right now since arp is asynchronous   */
        /* will need it later                               */
        OS_CLEAR_SENT_SIGNAL((PANYPORT) port);

        /* a socket is allocated, so set timer frequency based upon config   */
        /* parameter                                                         */
        timer_freq = CFG_TIMER_FREQ;
    }
    else
        port = (PTCPPORT)0;
    OS_RELEASE_CRITICAL();
    /* DEBUG_LOG("os_alloc_tcpport - port = ", LEVEL_3, LINT1, (long)port, 0);   */
    return(port);
}

/* ********************************************************************   */
/* os_free_tcpport() - frees a TCP port                                   */
/*                                                                        */
/*    Frees a TCP port by putting in on the free list of TCP ports        */
/*    (root_tcp_port).                                                    */
/*                                                                        */
/*    Returns nothing                                                     */
/*                                                                        */

void os_free_tcpport(PTCPPORT port)                              /*__fn__*/
{
    OS_CLAIM_CRITICAL(FREET_CLAIM_CRITICAL)

    alloced_ports[port->ap.ctrl.index] = (PANYPORT)0;
    port->state = TCP_S_FREE;
    port->ap.port_flags = 0;        /* reset bound flag */

    root_tcp_port = os_list_add_front_off(root_tcp_port, (POS_LIST) port, 
                                          ZERO_OFFSET);

    OS_RELEASE_CRITICAL();
}
#endif

#if (INCLUDE_TRK_PKTS)

/* ********************************************************************   */
/* TRACKING PACKETS ROUTINES - DEBUG ROUTINES (normally disabled;         */
/*                             (see xnconf.h)                             */
/* ********************************************************************   */

#if (!MALLOC_PACKET_INIT)
extern BOOLEAN  dcu_table[CFG_NDCUS];
#endif
extern BOOLEAN  *dcu_table_ptr;
extern int  num_dropped;
extern int  frag_tbl;
extern int  udp_exch;
extern int  out_wind;
extern int  in_wind;
extern int  ip_exch;
extern int  ping_exch;
extern int  input_list;
extern int  output_list;
extern int  free_list;
extern int  arp_cache;
extern int  rs232_info;

void track_frags(void);
void track_udp_exch(void);
void track_window(void);
void track_input_list(void);
void track_output_list(void);
void track_free(void);
void track_ip_exch(void);
void track_arp_cache(void);
void track_rs232_info(void);

#if (INCLUDE_FRAG)
extern IP_FRAGLIST  frag_table[CFG_MAXFRAGS];
#endif

/* ********************************************************************   */
void alloc_dcu_table(void)
{
#if (MALLOC_PACKET_INIT)
        dcu_table_ptr = (BOOLEAN *)_fmalloc(sizeof(BOOLEAN) * total_ndcus);
#else
    dcu_table_ptr = dcu_table;
#endif
}

#if (INCLUDE_TRK_PKTS && MALLOC_PACKET_INIT)
void free_dcu_table(void)
{
        _ffree(dcu_table_ptr);
}
#endif


/* ********************************************************************   */
/* tracks all the packets (DCUs) by searching thru all the queues and     */
/* keeping track of which queue they are on.  Then loops thru all the     */
/* packets to check that all the packets are accounted for                */
/*                                                                        */
/* if the parameter display is TRUE, a summary of the queues the packets  */
/* are on will be displayed (using DEBUG_ERROR).  In either case,         */
/* it will print a error message (using DEBUG_LOG) if any packets are     */
/* lost                                                                   */
/*                                                                        */
/* returns TRUE if a lost packet is detected                              */

BOOLEAN track_packet_info(BOOLEAN display)
{
int i;
PIFACE pi;
int who;
BOOLEAN ret_val;
int dcu_flags;

    ret_val = FALSE;

    /* allocate a table to track the DCUs   */
    alloc_dcu_table();

    frag_tbl    = 0;
    udp_exch    = 0;
    out_wind    = 0;
    in_wind     = 0;
    ip_exch     = 0;
    ping_exch   = 0;
    input_list  = 0;
    output_list = 0;
    free_list   = 0;
    arp_cache   = 0;
    rs232_info  = 0;

    for (i = 0; i < ndcus_alloced; i++)
        dcu_table_ptr[i] = FALSE;

    /* **************************************************   */
    track_frags();
    track_udp_exch();
    track_window();
    track_input_list();
    track_output_list();
    track_free();
    track_ip_exch();
    track_arp_cache();
    track_rs232_info();

    /* **************************************************   */
    num_dropped = 0;
    for (i = 0; i < ndcus_alloced; i++)
    {
        if (!dcu_table_ptr[i])
        {
            ret_val = TRUE;
            num_dropped++;
            who       = dcu_pool_ptr[i].ctrl.requestor;
            dcu_flags = dcu_pool_ptr[i].ctrl.dcu_flags;

            DEBUG_ERROR("OOPS - lost packet; index, who = ", EBS_INT2, i, who);
            DEBUG_ERROR("OOPS - lost packet; dcu_flags  = ", EBS_INT1, dcu_flags, 0);
        }
    }
    if (display)
    {
        if (num_dropped > 0)
        {
            DEBUG_ERROR("OOPS - number of lost packets = ", EBS_INT1, num_dropped, 0);
        }
        else
        {
            DEBUG_ERROR("all packets accounted for", NOVAR, 0, 0);
        }
    }

#if (TRACK_WAIT)
    tm_cputs("Press any key to continue . . .");
    tm_getch();
#endif
    if (display)
    {
        if (frag_tbl > 0)
        {
            DEBUG_ERROR("fragment table's number of packets = ",    EBS_INT1, frag_tbl, 0);
        }
        if (out_wind > 0)
        {
            DEBUG_ERROR("TCP output window's number of packets = ", EBS_INT1, out_wind, 0);
        }
        if (in_wind > 0)
        {
            DEBUG_ERROR("TCP input window's number of packets = ",  EBS_INT1, in_wind, 0);
        }
        if (ip_exch  > 0)
        {
            DEBUG_ERROR("IP exchange's number of packets = ",       EBS_INT1, ip_exch , 0);
        }
        if (udp_exch > 0)
        {
            DEBUG_ERROR("UDP exchange number of packets = ",        EBS_INT1, udp_exch, 0);
        }
        if (ping_exch > 0)
        {
            DEBUG_ERROR("PING exchange's number of packets = ",     EBS_INT1, ping_exch, 0);
        }
        if (input_list > 0)
        {
            DEBUG_ERROR("INPUT list's number of packets = ",        EBS_INT1, input_list, 0);
        }
        if (output_list > 0)
        {
            DEBUG_ERROR("OUTPUT list's number of packets = ",       EBS_INT1, output_list, 0);
        }
        if (arp_cache > 0)
        {
            DEBUG_ERROR("ARP cache's number of packets = ",         EBS_INT1, arp_cache, 0);
        }
        if (rs232_info > 0)
        {
            DEBUG_ERROR("RS232 INFO array's number of packets = ",  EBS_INT1, rs232_info, 0);
        }
        if (free_list > 0)
        {
            DEBUG_ERROR("FREE packets = ",                          EBS_INT1, free_list, 0);
        }
        DEBUG_ERROR("packet counts: current, low = ",           EBS_INT2,
            current_free_packets, lowest_free_packets);
    }

#if (TRACK_WAIT)
    tm_cputs("Press any key to continue . . .");
    tm_getch();
#endif

    if (display)
        track_sem_info();

    if (display)
    {
#if (CFG_NIFACES == 1)
        i = 0;
#else
        for (i=0; i < CFG_NIFACES; i++)
#endif
        {
            pi = tc_ino2_iface(i, DONT_SET_ERRNO);
            if (pi)
            {
#if (INCLUDE_XMIT_QUE)
                DEBUG_ERROR("XMIT DCU: interface, xmit dcu", DINT2, 
                             i, pi->ctrl.list_xmit);
#else
                DEBUG_ERROR("XMIT DCU: interface, xmit_dcu", DINT2, 
                             i, pi->xmit_dcu);
#endif
                DEBUG_ERROR("XMIT DCU: xmit_done, xmit_done_timer", EBS_INT2, 
                            pi->xmit_done, pi->xmit_done_timer);
            }
        }
    
    }

    return(ret_val);
}

/* ********************************************************************   */
void update_dcu_table(DCU msg)
{
int index;

    index = DCUTOPACKET(msg)->ctrl.index;
    if (index < ndcus_alloced)
        dcu_table_ptr[index] = TRUE;
    else
    {
        DEBUG_ERROR("update_dcu_table - out of range index = ", EBS_INT1,
            index, 0);
    }
}

/* ********************************************************************   */
void cnt_pos_list(int *cnt, DCU msg, DCU root_msg)
{
POS_LIST entry;
DCU frag_msg;

    if (!msg)
        return;

    do          /* loop thru the pos_list */
    {
        /* loop thru fragments - only udpapp exchange (UDP input) and TCP input   */
        /* window can have fragments but it is easiest to do it for all           */
        frag_msg = msg;
        while (frag_msg)
        {
            (*cnt)++;
            update_dcu_table(frag_msg);
#if (INCLUDE_FRAG)
                frag_msg = DCUTOPACKET(frag_msg)->frag_next;
#else
                frag_msg = (DCU)0;
#endif

        }

        entry = (POS_LIST)DCUTOPACKET(msg);
        entry = entry->pnext;
        msg = (DCU)entry;
    } while (msg != root_msg);
}


/* ********************************************************************   */
void track_frags(void)
{
#if (INCLUDE_FRAG)
int i;
DCU msg;

    for (i=0; i < CFG_MAXFRAGS; i++)
    {
        /* if entry is empty   */
        if (!frag_table[i].ipf_next)
            continue;

        msg = frag_table[i].ipf_next;

        while (msg)
        {
            frag_tbl++;
            update_dcu_table(msg);
            msg = DCUTOPACKET(msg)->frag_next;
        }
    }
#endif
}

/* ********************************************************************   */
void track_udp_exch(void)
{
#if (INCLUDE_UDP)
int i;
DCU msg;
DCU root_msg;
PANYPORT port;
word exchange;

    /* UDP PORTS (NOTE: includes PING exchange also)   */
    exchange = OS_HNDL_TO_EXCH(PO_EX_UDP); 
    for (i = 0; i < CFG_NUDPPORTS; i++)
    {
        port = (PANYPORT) &tc_udpp_pool[i];
        root_msg = msg = (DCU) port->ctrl.exch_list[exchange];
        cnt_pos_list(&udp_exch, msg, root_msg);
    }
#endif
}

/* ********************************************************************   */
void track_window(void)
{
#if (INCLUDE_TCP)
int i;
DCU msg;
PTCPPORT port;

    /* TCP PORTS   */
    for (i = 0; i < CFG_NTCPPORTS; i++)
    {
        port = (PTCPPORT) &tc_tcpp_pool[i];

        msg = (DCU)(port->out.dcu_start); 
        while (msg)
        {
            out_wind++;
            update_dcu_table(msg);
            msg = (DCU)
                os_list_next_entry_off((POS_LIST)port->out.dcu_start,
                                       (POS_LIST)msg,
                                        TCP_WINDOW_OFFSET);
        }

        msg = (DCU)(port->in.dcu_start); 
        while (msg)
        {
            DEBUG_ERROR("TCP INPUT WINDOW: index, state = ", EBS_INT2,
                port->ap.ctrl.index, port->state);
            in_wind++;
            update_dcu_table(msg);
            msg = (DCU)
                os_list_next_entry_off((POS_LIST)port->in.dcu_start,
                                       (POS_LIST)msg,
                                        TCP_WINDOW_OFFSET);
        }
    }
#endif
}

/* ********************************************************************   */
void track_free(void)
{
DCU msg;
DCU root_msg;
int i;
int temp;


    OS_ENTER_CRITICAL();  /* Disable interrupts */

    for ( i = 0; i < CFG_NUM_FREELISTS; i++)
    {
        msg = root_msg = (DCU)root_dcu_array[i];
        if (msg)
        {
            cnt_pos_list(&temp, msg, root_msg);
            temp += free_list;
        }
    }

    OS_EXIT_CRITICAL();
}

/* ********************************************************************   */
void track_ip_exch(void)
{
int iface_off;
DCU msg;
DCU root_msg;
word ex1;
PIFACE pi;

    ex1 = OS_HNDL_TO_EXCH(IF_EX_IP); 
#if (CFG_NIFACES == 1)
    iface_off = 0;
#else
    for (iface_off = 0; iface_off < CFG_NIFACES; iface_off++)
#endif
    {
        PI_FROM_OFF(pi, iface_off)
        if (pi)
        {
            root_msg = msg = (DCU) pi->ctrl.exch_list[ex1];
            cnt_pos_list(&ip_exch, msg, root_msg);
        }

    }
}

/* ********************************************************************   */
void track_input_list(void)
{
int iface_off;
DCU msg;
DCU root_msg;
PIFACE pi;

#if (CFG_NIFACES == 1)
    iface_off = 0;
#else
    for (iface_off = 0; iface_off < CFG_NIFACES; iface_off++)
#endif
    {
        PI_FROM_OFF(pi, iface_off)
        if (pi)
        {
            root_msg = msg = (DCU) pi->ctrl.list_input;
            cnt_pos_list(&input_list, msg, root_msg);
        }
    }
}

/* ********************************************************************   */
void track_output_list(void)
{
int iface_off;
DCU msg;
PIFACE pi;

    for (iface_off = 0; iface_off < CFG_NIFACES; iface_off++)
    {
        PI_FROM_OFF(pi, iface_off)
        if (pi)
        {
            msg = (DCU) pi->ctrl.list_output;
            while (msg)
            {
                output_list++;
                update_dcu_table(msg);
                msg = (DCU)
                    os_list_next_entry_off((POS_LIST)pi->ctrl.list_output,
                                           (POS_LIST)msg,
                                            OUTPUT_LIST_OFFSET);
            }
        }
    }
}

/* ********************************************************************   */
void track_arp_cache(void)
{
#if (INCLUDE_ARP)
int i;
DCU msg;
DCU root_msg;

    for (i=0; i < CFG_ARPCLEN; i++) 
    {
        msg = root_msg = (DCU)tc_arpcache[i].ctrl.msg_list;
        cnt_pos_list(&arp_cache, msg, root_msg);
    }
#endif
}

/* ********************************************************************   */
void track_rs232_info(void)
{
#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
int i;
DCU msg;

    for (i=0; i < CFG_NUM_RS232; i++) 
    {
        msg = rs232_if_info_arry[i].msg_in;
        if (msg)
        {
            rs232_info++;
            update_dcu_table(msg);
        }
    }
#endif
}

/* ********************************************************************   */
/* TRACK SEMAPHORE STUFF                                                  */
/* ********************************************************************   */

#define NUM_SEMS 6
#define NUM_TRACK_PEND 6
int  sem_who_claim[NUM_SEMS] = {-1,-1,-1,-1,-1,-1};
int  sem_who_pend[NUM_SEMS][NUM_TRACK_PEND] = 
{
    {-1,-1,-1,-1,-1,-1},        /* TABLE */
    {-1,-1,-1,-1,-1,-1},        /* UDP */
    {-1,-1,-1,-1,-1,-1},        /* TCP */
    {-1,-1,-1,-1,-1,-1},        /* IFACE */
    {-1,-1,-1,-1,-1,-1},        /* CRITICAL */
    {-1,-1,-1,-1,-1,-1}         /* MEMFILE */
};

/* who just claimed sem_no   */
void track_sem_claim(int who, int sem_no)
{
int i;

    if (resource_initialized != INIT_DONE)
        return;
    /* take who out of pending list   */
    for (i=0; i<NUM_TRACK_PEND; i++)
    {
        if (sem_who_pend[sem_no][i] == who)
        {
            sem_who_pend[sem_no][i] = -1;
            break;
        }
    }
    /* put who in the claimed list   */
    sem_who_claim[sem_no] = who;
}

/* who is about to claim sem_no   */
void track_sem_pend(int who, int sem_no)
{
int i;

    if (resource_initialized != INIT_DONE)
        return;

    for (i=0; i<NUM_TRACK_PEND; i++)
    {
        if (sem_who_pend[sem_no][i] == -1)
        {
            sem_who_pend[sem_no][i] = who;
            return;
        }
    }
    DEBUG_ERROR("track_sem_pend: NUM_TRACK_PEND is not large enough", NOVAR,
        0, 0);
}

/* sem_no about to be released   */
void track_sem_rel(int sem_no)
{
    if (resource_initialized != INIT_DONE)
        return;
    sem_who_claim[sem_no] = -1;
}

void track_sem_info(void)
{
int i;
int sem_no;

    /* claimed and pending calls to claim sems   */
    for (sem_no=0; sem_no<NUM_SEMS; sem_no++)
    {
        if (sem_who_claim[sem_no] < 0)
        {
/*          DEBUG_ERROR("sem NOT claimed", EBS_INT1, sem_no, 0);   */
        }
        else
        {
            DEBUG_ERROR("sem claimed: sem, who", EBS_INT2, 
                sem_no, sem_who_claim[sem_no]);
        }

        for (i=0; i<NUM_TRACK_PEND; i++)
        {
            if (sem_who_pend[sem_no][i] >= 0)
            {
                DEBUG_ERROR("sem, who pending", EBS_INT2, sem_no, 
                    sem_who_pend[sem_no][i]);
            }
        }
    }
}
#endif      /* INCLUDE_TRK_PKTS */

/* ********************************************************************   */
/* DEBUG DCU stuff - checks if freeing a packet which is already free     */
/* ********************************************************************   */
#if (DEBUG_FREE)
/* called if trying to free an already freed packet   */
void break_it(void)
{
    DEBUG_ERROR("FREED AN ALREADY FREED PACKET - set breakpoint at break_it",
        NOVAR, 0, 0);
}

/* assumes offset is 0     */
/* returns TRUE if on list */
BOOLEAN check_pos_list(DCU msg, DCU root_msg, DCU check_msg)
{
POS_LIST entry;
DCU frag_msg;

    if (!msg)
        return(FALSE);

    do          /* loop thru the pos_list */
    {
        /* loop thru fragments - only udpapp exchange (UDP input) and TCP input   */
        /* window can have fragments but it is easiest to do it for all           */
        frag_msg = msg;
        while (frag_msg)
        {
            if (frag_msg == check_msg)
            {
                break_it();     /* oops - packet already on list */
                return(TRUE);   /* on list */
            }
#if (INCLUDE_FRAG)
                frag_msg = DCUTOPACKET(frag_msg)->frag_next;
#else
                frag_msg = (DCU)0;
#endif

        }

        entry = (POS_LIST)DCUTOPACKET(msg);
        entry = entry->pnext;
        msg = (DCU)entry;
    } while (msg != root_msg);

    return(FALSE);      /* not on list */
}

/* returns TRUE if already on free list   */
BOOLEAN check_free(DCU free_msg)
{
DCU msg;
DCU root_msg;
BOOLEAN ret_val;
int i;

    if (!free_msg)
        break_it();

    if (!DCUTODATA(free_msg))
        break_it();

    for ( i = 0; i < CFG_NUM_FREELISTS; i++)
    {
        msg = root_msg = (DCU)root_dcu_array[i];
        if (msg)
        {
            ret_val = check_pos_list(msg, root_msg, free_msg);
            if (ret_val)
            {
                DEBUG_ERROR("ATTEMPT TO FREE ALREADY FREE PKT", NOVAR, 0, 0);
            }
            return(ret_val);
        }
    }
    return(0);
}

#endif
