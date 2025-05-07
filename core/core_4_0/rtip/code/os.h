/*                                                                      */
/* OS.H - defines for layer which interfaces with the porting layer     */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Module description:                                                 */
/*      This module consists of all the macros which interface to the   */
/*      operating systems porting layer.                                */

#ifndef __OS__
#define __OS__ 1


/* Declarations that are common to rtfs/rtip   */

/* ********************************************************************   */
#define KS_INF RTIP_INF

/* ********************************************************************   */
/* SIGNALS                                                                */
/* Define all signals bound to an interface (iface) - signal index
    RARP   - signalled when rarp response has been received (and processed)
    INTERRUPT - signalled when interrupt needs processing (processing
                    done at task layer instead of interrupt layer)
    PPP    - signalled when PPP connection has become established (xn_lcp_open) */
enum iface_signals_enum
{
#if (INCLUDE_ARP)
  KS_IFACE_SIGNAL_RARP,
#endif

#if (INCLUDE_TASK_ISRS)
  KS_IFACE_SIGNAL_INTERRUPT,
#endif

#if (defined(INCLUDE_PPP))
  KS_IFACE_SIGNAL_PPP,
#endif

  NUM_SIG_PER_IFACE      /* This must be LAST in the enum */
};


/* Define all signals bound to a port (socket) - signal index
    0 = READ   - signalled when data available for TCP. Also signaled when
                 UDP packet sent to input exchange 
    1 = WRITE  - signalled when data sent by TCP has been acked 
    2 = SENT   - if requested, ARP signals the port when a packet which 
                 was queued for address resolution is sent
    3 = SELECT - If the port is in a socket select group on of the port's
                 select signal will be used to signal completion */
#define KS_PORT_SIGNAL_READ     0
#define KS_PORT_SIGNAL_WRITE    1
#define KS_PORT_SIGNAL_PING     1
#define KS_PORT_SIGNAL_SENT     2
#define KS_PORT_SIGNAL_SELECT   3
#define NUM_SIG_PER_PORT     4

/* ********************************************************************   */
extern KS_RTIPSIG ifsig[CFG_NIFACES][NUM_SIG_PER_IFACE];
extern KS_RTIPSIG portsig[CFG_NUDPPORTS+CFG_NTCPPORTS][NUM_SIG_PER_PORT];
extern KS_RTIPSEM ifsem[CFG_NIFACES];
extern KS_RTIPSEM udpsem;
extern KS_RTIPSEM tcpsem;
extern KS_RTIPSEM criticalsem;



#if (defined(INCLUDE_WEB_BROWSER) && defined(PEGRTIP))
/* TBDTBD - Move this later   */
#define MAX_GUI_TASKS         4     /* three demo tasks + PegTask */
#define NUM_PEG_EVENTS (MAX_GUI_TASKS + 1)
#define PEG_EV_MSGFREE 0
#define PEG_EV_CONSOLE MAX_GUI_TASKS

#define PEG_RES_MSG     0
#define PEG_RES_TMR     1
#define PEG_RES_SCREEN  2
#define NUM_PEG_SEM 3

#ifdef __cplusplus
extern "C" {
#endif

extern KS_RTIPSIG ks_peg_sig[NUM_PEG_EVENTS];
extern KS_RTIPSEM ks_peg_sem[NUM_PEG_SEM];
#ifdef __cplusplus
}
#endif
#endif







/* ********************************************************************   */
void os_exchange_bind(word sig_handle,  PFVOID pobject);
void os_exchange_send(word sig_handle,  PFVOID pobject, DCU msg);
DCU  os_exchange_rcv(word sig_handle,   PFVOID pobject, word wait_count);
void os_exchange_clear(word sig_handle, PFVOID pobject);
 
/* ********************************************************************   */
/* This mapping scheme reduces the number of entry points                 */

/* Signal and exchange encoding 
    BIT NUMBERS         PURPOSE
    -----------         -------
    0-3 (0x000x)        Which signal or semaphore to use
    4-7 (0x00x0)        Which exchange to use 
    8   (0x0100)        Object is an iface structure
    9   (0x0200)        Object is a port structure
*/

/* defines for the above encoding scheme   */
#define OS_HNDL_TO_SIGNAL(X) (word) (X & 0x0f)        /* Signal index */
#define OS_HNDL_TO_EXCH(X)   (word) (((X & 0xf0)>>4)) /* exchange index */

#define OS_OB_IFACE 0x0100                   /* Encodings */
#define OS_OB_PORT  0x0200

/* Define all signals bound to an interface
    rarp complete sig. 
    interrupt needs processing, 
    PPP open done */

#if (INCLUDE_ARP)
#define IF_SIG_RARP         (OS_OB_IFACE|KS_IFACE_SIGNAL_RARP)
#endif

#if (INCLUDE_TASK_ISRS)
#define IF_SIG_INTERRUPT    (OS_OB_IFACE|KS_IFACE_SIGNAL_INTERRUPT)
#endif

#if (defined(INCLUDE_PPP))
#define IF_SIG_PPP          (OS_OB_IFACE|KS_IFACE_SIGNAL_PPP)
#endif

/* Define all exchanges bound to an interface
    All exchanges have a signal (of the same name) associated with them */

/* Define all signals bound to a port   */
#define PO_SIG_READ   (OS_OB_PORT|KS_PORT_SIGNAL_READ)
#define PO_SIG_WRITE  (OS_OB_PORT|KS_PORT_SIGNAL_WRITE)
#define PO_SIG_SENT   (OS_OB_PORT|KS_PORT_SIGNAL_SENT)
#define PO_SIG_SELECT (OS_OB_PORT|KS_PORT_SIGNAL_SELECT)
#define PO_SIG_PING   (OS_OB_PORT|KS_PORT_SIGNAL_PING)

/* Port exchanges: one for udp input and one for PING (they are
   the same signal and exchange);
    All exchanges have a signal associated with them */
#define PO_EX_UDP  (0x00|PO_SIG_READ)
#define PO_EX_PING (0x00|PO_SIG_PING)

/* ********************************************************************   */
/* SEMAPHORES                                                             */
/* ********************************************************************   */

/* called by rest of rtip   */
#if (!INCLUDE_TRK_PKTS)
#define OS_CLAIM_UDP(X)              KS_SEMAPHORE_GET(udpsem);
#define OS_RELEASE_UDP()             KS_SEMAPHORE_GIVE(udpsem);
#define OS_CLAIM_TCP(X)              KS_SEMAPHORE_GET(tcpsem);
#define OS_RELEASE_TCP()             KS_SEMAPHORE_GIVE(tcpsem);
#define OS_CLAIM_IFACE(IFACE_NO,X)   KS_SEMAPHORE_GET(ifsem[IFACE_NO]);
#define OS_RELEASE_IFACE(IFACE_NO)   KS_SEMAPHORE_GIVE(ifsem[IFACE_NO]);

/* change macro name to avoid confusion with functions of the same name in UCOS kernel 
#define OS_ENTER_CRITICAL(X)         KS_SEMAPHORE_GET(criticalsem);
#define OS_EXIT_CRITICAL()           KS_SEMAPHORE_GIVE(criticalsem);
*/
/* use these macro to replace those above */
#define OS_CLAIM_CRITICAL(X)         KS_SEMAPHORE_GET(criticalsem);
#define OS_RELEASE_CRITICAL()        KS_SEMAPHORE_GIVE(criticalsem);

#if (INCLUDE_MFS)
#define OS_CLAIM_MEMFILE(X)          KS_SEMAPHORE_GET(memfilesem);
#define OS_RELEASE_MEMFILE()         KS_SEMAPHORE_GIVE(memfilesem);
#endif

#else
/* parameters for sem_no   */
#define UDP_CLAIM   1
#define TCP_CLAIM   2
#define IFACE_CLAIM 3
#define CRIT_CLAIM  4
#if (INCLUDE_MFS)
#define MEMFILE_CLAIM  5
#endif

void track_sem_pend(int who, int sem_no);
void track_sem_claim(int who, int sem_no);
void track_sem_rel(int sem_no);
#define OS_CLAIM_UDP(X)              {track_sem_pend(X, UDP_CLAIM);        \
                                      KS_SEMAPHORE_GET(udpsem);            \
                                      track_sem_claim(X, UDP_CLAIM);}
#define OS_RELEASE_UDP()             {track_sem_rel(UDP_CLAIM);            \
                                      KS_SEMAPHORE_GIVE(udpsem);}
#define OS_CLAIM_TCP(X)              {track_sem_pend(X, TCP_CLAIM);        \
                                      KS_SEMAPHORE_GET(tcpsem);            \
                                      track_sem_claim(X, TCP_CLAIM);}
#define OS_RELEASE_TCP()             {track_sem_rel(TCP_CLAIM);            \
                                      KS_SEMAPHORE_GIVE(tcpsem);}
#define OS_CLAIM_IFACE(IFACE_NO,X)   {track_sem_pend(X, IFACE_CLAIM);      \
                                      KS_SEMAPHORE_GET(ifsem[IFACE_NO]);   \
                                      track_sem_claim(X, IFACE_CLAIM);}
#define OS_RELEASE_IFACE(IFACE_NO)   {track_sem_rel(IFACE_CLAIM);          \
                                      KS_SEMAPHORE_GIVE(ifsem[IFACE_NO]);}
#define OS_CLAIM_CRITICAL(X)         {track_sem_pend(X, CRIT_CLAIM);       \
                                      KS_SEMAPHORE_GET(criticalsem);       \
                                      track_sem_claim(X, CRIT_CLAIM);}
#define OS_RELEASE_CRITICAL()           {track_sem_rel(CRIT_CLAIM);           \
                                      KS_SEMAPHORE_GIVE(criticalsem);}
#if (INCLUDE_MFS)
#define OS_CLAIM_MEMFILE(X)              {track_sem_pend(X, MEMFILE_CLAIM);        \
                                      KS_SEMAPHORE_GET(memfilesem);            \
                                      track_sem_claim(X, MEMFILE_CLAIM);}
#define OS_RELEASE_MEMFILE()             {track_sem_rel(MEMFILE_CLAIM);            \
                                      KS_SEMAPHORE_GIVE(memfilesem);}
#endif /* INCLUDE_MFS */
#endif /* INCLUDE_TRK_PKTS */

/* ********************************************************************   */
/* SIGNALS                                                                */
/* ********************************************************************   */

/* map iface signals to kernel specific   */
#define OS_IFACE_SIGNAL_BIND(SIGNAL, PI)                                    \
        KS_SIGNAL_BIND(ifsig[(PI)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)])
#define OS_IFACE_SIGNAL_SET(SIGNAL, PI)                                     \
        KS_SIGNAL_SET(ifsig[(PI)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)])
#define OS_IFACE_SIGNAL_CLEAR(SIGNAL, PI)                                   \
        KS_SIGNAL_CLEAR(ifsig[(PI)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)])
#define OS_IFACE_SIGNAL_TEST(SIGNAL, PI, WAIT_COUNT)                        \
        KS_SIGNAL_GET(ifsig[(PI)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)],   \
                      WAIT_COUNT)

/* map port signals to kernel specific   */
#define OS_PORT_SIGNAL_BIND(SIGNAL, PO)             \
        KS_SIGNAL_BIND(portsig[((PANYPORT) PO)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)])
#define OS_PORT_SIGNAL_SET(SIGNAL, PO)              \
        KS_SIGNAL_SET(portsig[((PANYPORT) PO)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)])
#define OS_PORT_SIGNAL_CLEAR(SIGNAL, PO)            \
        KS_SIGNAL_CLEAR(portsig[((PANYPORT) PO)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)])
#define OS_PORT_SIGNAL_TEST(SIGNAL, PO, WAIT_COUNT) \
        KS_SIGNAL_GET(portsig[((PANYPORT) PO)->ctrl.index][OS_HNDL_TO_SIGNAL(SIGNAL)], WAIT_COUNT)

/* ********************************************************************   */
/* called by rest of rtip                                                 */
#if (INCLUDE_ARP)
#define OS_TEST_RARP_SIGNAL(PI,WAIT_COUNT)  \
    OS_IFACE_SIGNAL_TEST((IF_SIG_RARP),  PI, WAIT_COUNT)
#define OS_BIND_RARP_SIGNAL(PI)             \
    OS_IFACE_SIGNAL_BIND((IF_SIG_RARP),  PI) 
#define OS_CLEAR_RARP_SIGNAL(PI)            \
    OS_IFACE_SIGNAL_CLEAR((IF_SIG_RARP),  PI) 
#define OS_SET_RARP_SIGNAL(PI)              \
    OS_IFACE_SIGNAL_SET((IF_SIG_RARP),  PI) 
#endif /* INCLUDE_ARP */

#if (INCLUDE_TASK_ISRS)
#define OS_TEST_INTERRUPT_SIGNAL(PI, WAIT_COUNT)    \
    OS_IFACE_SIGNAL_TEST((IF_SIG_INTERRUPT),  PI, WAIT_COUNT)
#define OS_BIND_INTERRUPT_SIGNAL(PI)                \
    OS_IFACE_SIGNAL_BIND((IF_SIG_INTERRUPT),  PI) 
#define OS_CLEAR_INTERRUPT_SIGNAL(PI)               \
    OS_IFACE_SIGNAL_CLEAR((IF_SIG_INTERRUPT),  PI) 
#define OS_SET_INTERRUPT_SIGNAL(PI)             \
    OS_IFACE_SIGNAL_SET((IF_SIG_INTERRUPT),  PI) 
#endif /* INCLUDE_TASK_ISRS */


#if (defined(INCLUDE_PPP))
#define OS_TEST_PPP_SIGNAL(PI, WAIT_COUNT)  \
    OS_IFACE_SIGNAL_TEST((IF_SIG_PPP),  PI, WAIT_COUNT)
#define OS_BIND_PPP_SIGNAL(PI)  \
    OS_IFACE_SIGNAL_BIND((IF_SIG_PPP),  PI)
#define OS_CLEAR_PPP_SIGNAL(PI) \
    OS_IFACE_SIGNAL_CLEAR((IF_SIG_PPP),  PI)
#define OS_SET_PPP_SIGNAL(PI)   \
    OS_IFACE_SIGNAL_SET((IF_SIG_PPP),  PI)
#endif /* defined(INCLUDE_PPP) */

#define OS_TEST_SENT_SIGNAL(PORT, WAIT_COUNT)   \
    OS_PORT_SIGNAL_TEST((PO_SIG_SENT),  PORT, WAIT_COUNT)
#define OS_BIND_SENT_SIGNAL(PORT)   \
    OS_PORT_SIGNAL_BIND((PO_SIG_SENT),  PORT)
#define OS_CLEAR_SENT_SIGNAL(PORT)  \
    OS_PORT_SIGNAL_CLEAR((PO_SIG_SENT),  PORT)

#define OS_TEST_WRITE_SIGNAL(PORT, WAIT_COUNT)  \
    OS_PORT_SIGNAL_TEST((PO_SIG_WRITE),  PORT, WAIT_COUNT)
#define OS_BIND_WRITE_SIGNAL(PORT)              \
    OS_PORT_SIGNAL_BIND((PO_SIG_WRITE),  PORT)
#define OS_CLEAR_WRITE_SIGNAL(PORT)             \
    OS_PORT_SIGNAL_CLEAR((PO_SIG_WRITE),  PORT)

#define OS_TEST_READ_SIGNAL(PORT, WAIT_COUNT)   \
    OS_PORT_SIGNAL_TEST((PO_SIG_READ),  PORT, WAIT_COUNT)
#define OS_BIND_READ_SIGNAL(PORT)               \
    OS_PORT_SIGNAL_BIND((PO_SIG_READ),  PORT)
#define OS_CLEAR_READ_SIGNAL(PORT)              \
    OS_PORT_SIGNAL_CLEAR((PO_SIG_READ),  PORT)

#define OS_TEST_SELECT_SIGNAL(PORT, WAIT_COUNT) \
    OS_PORT_SIGNAL_TEST((PO_SIG_SELECT),  PORT, WAIT_COUNT)
#define OS_BIND_SELECT_SIGNAL(PORT)             \
    OS_PORT_SIGNAL_BIND((PO_SIG_SELECT),  PORT)
#define OS_CLEAR_SELECT_SIGNAL(PORT)            \
    OS_PORT_SIGNAL_CLEAR((PO_SIG_SELECT),  PORT)

/* ********************************************************************   */
/* EXCHANGES                                                              */
/* ********************************************************************   */


/* Note: these procedures are functions in os_.c not macros...
**  void os_clear_udpapp_exchg(PUDPPORT port) 
**  void os_sndx_udpapp_exchg(PUDPPORT port, DCU msg)
**  DCU os_rcvx_udpapp_exchg(PUDPPORT pport, word wait_count)
*/

#define OS_BIND_UDPAPP_EXCHG(PORT)  \
    os_exchange_bind(PO_EX_UDP, (PFVOID) PORT)

#define OS_CLEAR_PING_EXCHG(PORT)   \
    os_exchange_clear(PO_EX_PING, (PFVOID) PORT)
#define OS_BIND_PING_EXCHG(PORT)    \
    os_exchange_bind(PO_EX_PING, (PFVOID) PORT)
#define OS_SNDX_PING_EXCHG(PORT, MSG)   \
    os_exchange_send(PO_EX_PING, (PFVOID) PORT, MSG)
#define OS_RCVX_PING_EXCHG(PORT, WAIT_COUNT)    \
    os_exchange_rcv(PO_EX_PING, (PFVOID) PORT, WAIT_COUNT)




#if (defined(INCLUDE_ERTFS))
/* used by ERTFS/PCMCIA   */

#define OS_CLAIM_DRIVE_IO(CONTROLLERNO)    KS_SEMAPHORE_GET(fs_iosem[(CONTROLLERNO)]);
#define OS_RELEASE_DRIVE_IO(CONTROLLERNO)  KS_SEMAPHORE_GIVE(fs_iosem[(CONTROLLERNO)]);

#if (defined(USE_FLOPPY))
extern KS_RTIPSIG floppysig[N_FLOPPY_UNITS];
#endif

#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
extern KS_RTIPSIG idesig[N_ATA_UNITS];
#endif

extern KS_RTIPSEM   fs_drivesem[NDRIVES];
extern KS_RTIPSEM   fs_iosem[NDRIVES];
extern KS_RTIPSEM   fs_critsem;

/* used by ERTFS   */
#define OS_FS_ENTER()
#define OS_FS_EXIT()
#define OS_CLAIM_LOGDRIVE(DRIVENO)    KS_SEMAPHORE_GET(fs_drivesem[(DRIVENO)]);
#define OS_RELEASE_LOGDRIVE(DRIVENO)  KS_SEMAPHORE_GIVE(fs_drivesem[(DRIVENO)]);
#define OS_CLAIM_FSCRITICAL()         KS_SEMAPHORE_GET(fs_critsem);
#define OS_RELEASE_FSCRITICAL()       KS_SEMAPHORE_GIVE(fs_critsem);

    /* Build RTFS Interrupt signals if the file system is included   */
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
/* map iface signals to kernel specific   */
#define OS_IDE_SIGNAL_BIND(CONTROLLER)                                  \
        KS_SIGNAL_BIND(idesig[(CONTROLLER)])
#define OS_IDE_SIGNAL_SET(CONTROLLER)                                   \
        KS_SIGNAL_SET(idesig[(CONTROLLER)])
#define OS_IDE_SIGNAL_CLEAR(CONTROLLER)                                     \
        KS_SIGNAL_CLEAR(idesig[(CONTROLLER)])
#define OS_IDE_SIGNAL_TEST(CONTROLLER, WAIT_COUNT)                      \
        KS_SIGNAL_GET(idesig[(CONTROLLER)], WAIT_COUNT)
#endif /*(USE_PCMCIA_ATA || USE_TRUE_IDE)*/

#if (defined(USE_FLOPPY))
#define OS_FLOPPY_SIGNAL_BIND(CONTROLLER)                                   \
        KS_SIGNAL_BIND(floppysig[(CONTROLLER)])
#define OS_FLOPPY_SIGNAL_SET(CONTROLLER)                                    \
        KS_SIGNAL_SET(floppysig[(CONTROLLER)])
#define OS_FLOPPY_SIGNAL_CLEAR(CONTROLLER)                                  \
        KS_SIGNAL_CLEAR(floppysig[(CONTROLLER)])
#define OS_FLOPPY_SIGNAL_TEST(CONTROLLER, WAIT_COUNT)                       \
        KS_SIGNAL_GET(floppysig[(CONTROLLER)], WAIT_COUNT)
#endif /* (USE_FLOPPY)*/

#endif /* ERTFS */

extern KS_RTIPSEM tablesem;
#if (INCLUDE_MFS)
extern KS_RTIPSEM memfilesem;
#endif

#if (!(INCLUDE_TRK_PKTS))
#define OS_CLAIM_TABLE(X)            KS_SEMAPHORE_GET(tablesem);
#define OS_RELEASE_TABLE()           KS_SEMAPHORE_GIVE(tablesem);
#else
#define TABLE_CLAIM					 0
#define OS_CLAIM_TABLE(X)            {track_sem_pend(X, TABLE_CLAIM);      \
                                      KS_SEMAPHORE_GET(tablesem);            \
                                      track_sem_claim(X, TABLE_CLAIM);}
#define OS_RELEASE_TABLE()           {track_sem_rel(TABLE_CLAIM);          \
                                      KS_SEMAPHORE_GIVE(tablesem);}
#endif /* INCLUDE_TRK_PKTS */

#endif /* __OS__ */
