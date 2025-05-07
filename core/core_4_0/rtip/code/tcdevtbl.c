/*                                                                        */
/* TCDEVTBL.C - Device driver Interface table.                            */
/*                                                                        */
/* EBS - RTIP                                                             */
/*                                                                        */
/* Copyright Peter Van Oudenaren , 1993                                   */
/* All rights reserved.                                                   */
/* This code may not be redistributed in source or linkable object form   */
/* without the consent of its author.                                     */
/*                                                                        */
/*  Module description:                                                   */
/*   One table entry must be supplied for each supported interface.       */
/*   This is the only place in the library where device driver entry      */
/*   points are accessed by name. During initialization (xn_rtip_init()), */
/*   the entry points are copied from this table into the interface       */
/*   structures.                                                          */
/*                                                                        */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"
#include "rtip.h"



/*  Device table set up for use with the packet drivers.    */
/*                                                          */

#define DFLT_PORT   1

#define EN(X) {X}

/*  To use another driver put its entry points here   */
#if (INCLUDE_NIL)
BOOLEAN nil_open(PIFACE pi);
void    nil_close(PIFACE pi);
int     nil_xmit(PIFACE pi, DCU msg);
BOOLEAN nil_statistics(PIFACE  pi);
#endif

#if (INCLUDE_PKT)
BOOLEAN pkt_open(PIFACE pi);
void    pkt_close(PIFACE pi);
int     pkt_xmit(PIFACE pi, DCU msg);
BOOLEAN pkt_setmcast(PIFACE pi);
BOOLEAN pkt_statistics(PIFACE  pi);
#endif

#if (INCLUDE_LOOP)
BOOLEAN loop_open(PIFACE pi);
void    loop_close(PIFACE pi);
int     loop_xmit(PIFACE pi, DCU msg);
BOOLEAN loop_statistics(PIFACE  pi);
#endif

#if (INCLUDE_ED)
BOOLEAN ed_open(PIFACE pi);
void    ed_close(PIFACE pi);
int     ed_xmit(PIFACE pi, DCU msg);
BOOLEAN ed_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
void    ed_proc_interrupts(PIFACE pi);
BOOLEAN ed_statistics(PIFACE  pi);
BOOLEAN ed_setmcast(PIFACE pi);
#endif

#if (INCLUDE_NE2000)
BOOLEAN ne2000_open(PIFACE pi);
void    ne2000_close(PIFACE pi);
int     ne2000_xmit(PIFACE pi, DCU msg);
BOOLEAN ne2000_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN ne2000_statistics(PIFACE  pi);
BOOLEAN ne2000_setmcast(PIFACE pi);
#endif

#if (INCLUDE_ETH360)
BOOLEAN eth360_open(PIFACE pi);
void    eth360_close(PIFACE pi);
int     eth360_xmit(PIFACE pi, DCU msg);
BOOLEAN eth360_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN eth360_statistics(PIFACE  pi);
BOOLEAN eth360_setmcast(PIFACE pi);
#endif

#if (INCLUDE_ETH860)
BOOLEAN eth860_open(PIFACE pi);
void    eth860_close(PIFACE pi);
int     eth860_xmit(PIFACE pi, DCU msg);
BOOLEAN eth860_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN eth860_statistics(PIFACE  pi);
BOOLEAN eth860_setmcast(PIFACE pi);
#endif

#if (INCLUDE_SMC91C9X)
BOOLEAN smc91c9x_open(PIFACE pi);
void    smc91c9x_close(PIFACE pi);
int     smc91c9x_xmit(PIFACE pi, DCU msg);
BOOLEAN smc91c9x_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN smc91c9x_statistics(PIFACE  pi);
BOOLEAN smc91c9x_setmcast(PIFACE pi);
#endif

#if (INCLUDE_I82559)
BOOLEAN i82559_open(PIFACE pi);
void    i82559_close(PIFACE pi);
int     i82559_xmit(PIFACE pi, DCU msg);
BOOLEAN i82559_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN i82559_statistics(PIFACE  pi);
BOOLEAN i82559_setmcast(PIFACE pi);
#endif

#if (INCLUDE_MB86964)
BOOLEAN mb86964_open(PIFACE pi);
void    mb86964_close(PIFACE pi);
int     mb86964_xmit(PIFACE pi, DCU msg);
BOOLEAN mb86964_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN mb86964_statistics(PIFACE  pi);
BOOLEAN mb86964_setmcast(PIFACE pi);
#endif

#if (INCLUDE_DE4X5)
BOOLEAN de4x5_open(PIFACE pi);
void    de4x5_close(PIFACE pi);
int     de4x5_xmit(PIFACE pi, DCU msg);
BOOLEAN de4x5_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN de4x5_statistics(PIFACE  pi);
BOOLEAN de4x5_setmcast(PIFACE pi);
#endif

#if (INCLUDE_3C509)
BOOLEAN el3_open(PIFACE pi);
void    el3_close(PIFACE pi);
int     el3_xmit(PIFACE pi, DCU msg);
BOOLEAN el3_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN el3_statistics(PIFACE  pi);
BOOLEAN el3_setmcast(PIFACE pi);
#endif

#if (INCLUDE_3C589 && INCLUDE_PCMCIA)
BOOLEAN el89_open(PIFACE pi);
void    el89_close(PIFACE pi);
int     el89_xmit(PIFACE pi, DCU msg);
BOOLEAN el89_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN el89_statistics(PIFACE  pi);
BOOLEAN el89_setmcast(PIFACE pi);
#endif

#if (INCLUDE_EEXP)
BOOLEAN eexp_open(PIFACE pi);
void    eexp_close(PIFACE pi);
int     eexp_xmit(PIFACE pi, DCU msg);
BOOLEAN eexp_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN eexp_statistics(PIFACE  pi);
BOOLEAN eexp_setmcast(PIFACE pi);
#endif

#if (INCLUDE_EEPRO)
BOOLEAN eepro_open(PIFACE pi);
void    eepro_close(PIFACE pi);
int     eepro_xmit(PIFACE pi, DCU msg);
BOOLEAN eepro_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN eepro_statistics(PIFACE  pi);
BOOLEAN eepro_setmcast(PIFACE pi);
#endif

#if (INCLUDE_LANCE)
BOOLEAN lance_open(PIFACE pi);
void    lance_close(PIFACE pi);
int     lance_xmit(PIFACE pi, DCU msg);
BOOLEAN lance_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN lance_statistics(PIFACE  pi);
BOOLEAN lance_setmcast(PIFACE pi);
#endif

#if (INCLUDE_RTLANCE)
BOOLEAN rtlance_open(PIFACE pi);
void    rtlance_close(PIFACE pi);
int     rtlance_tx_packet(PIFACE pi, DCU msg);
BOOLEAN rtlance_tx_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN rtlance_statistics(PIFACE  pi);
BOOLEAN rtlance_setmcast(PIFACE pi);
#endif


#if (INCLUDE_XIRCOM)
BOOLEAN xircom_open(PIFACE pi);
void    xircom_close(PIFACE pi);
int     xircom_xmit(PIFACE pi, DCU msg);
BOOLEAN xircom_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN xircom_statistics(PIFACE  pi);
BOOLEAN xircom_setmcast(PIFACE pi);
#endif

#if (INCLUDE_CS89X0)
BOOLEAN cs89x0_open(PIFACE pi);
void    cs89x0_close(PIFACE pi);
int     cs89x0_xmit(PIFACE pi, DCU msg);
BOOLEAN cs89x0_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN cs89x0_statistics(PIFACE  pi);
BOOLEAN cs89x0_setmcast(PIFACE pi);
#endif


#ifdef INCLUDE_HDICABLEMODEM
BOOLEAN hdicm_open(PIFACE pi);
void    hdicm_close(PIFACE pi);
int     hdicm_xmit(PIFACE pi, DCU msg);
BOOLEAN hdicm_xmit_done(PIFACE pi, DCU msg, BOOLEAN success);
BOOLEAN hdicm_statistics(PIFACE  pi);
BOOLEAN hdicm_setmcast(PIFACE pi);
#endif


#if (INCLUDE_SLIP || INCLUDE_CSLIP) 
BOOLEAN slip_open(PIFACE pi);
void    slip_close(PIFACE pi);
int     slip_xmit(PIFACE pi, DCU msg);
BOOLEAN slip_statistics(PIFACE  pi);
#endif

#if (defined(INCLUDE_PPP))
BOOLEAN ppp_open(PIFACE pi);
void    ppp_close(PIFACE pi);
int     ppp_xmit(PIFACE pi, DCU msg);
BOOLEAN ppp_statistics(PIFACE  pi);
#endif


/* ********************************************************************   */
/* MTU/MSS/WINDOW SIZE defines used in device table entries               */
/* NOTE: window size allows 4 max packets per window;                     */
/*       you may want to change this to increase performance              */
/*       but if you increase it too much you                              */
/*       might need more DCU (see CFG_NUM_PACKETSx and CFG_NDCUS in       */
/*       xnconf.h)                                                        */
/* NOTE: the maximum window size allowed if 0xffff                        */
#define MAX_MSS     1460
#define MAX_MTU     1500
#define MAX_WIN_IN  (MAX_MSS*4)     
#define MAX_WIN_OUT (MAX_MSS*4)     
/*#define MAX_WIN_IN  (MAX_MSS*8)          */
/*#define MAX_WIN_OUT (MAX_MSS*8)          */
/*#define MAX_WIN_IN  (0x37ff)             */
/*#define MAX_WIN_OUT (0x37ff)             */

#define RS232_MSS     MAX_MSS           /* was 216 but max value seems better */
#define RS232_MTU     MAX_MTU           /* was 256 but max value seems better */
#define RS232_WIN_IN  (RS232_MSS*4)   
#define RS232_WIN_OUT (RS232_MSS*4)   

/* ********************************************************************     */
/*  Interface device table.                                                 */
/*                                                                          */
/*  The device drive is attached to the interface structure by copying      */
/*  the function entry points from the dev table to the iface structure.    */
/*  The copy is performed inside tc_interface_open().                       */
/*                                                                          */
/*  NOTE: in order to open more than one interface of the same type there   */
/*        needs to be an entry for each device with a unique minor          */
/*        number;                                                           */
/*  NOTE: NE2000, NE2000 PCMCIA, SMC8XXX and EL3 are all considered the     */
/*        same type since they use the same driver and thus must            */
/*        have unique minor numbers if they are to be opened at the         */
/*        same time                                                         */
/*  NOTE: SLIP, CSLIP and PPP are all considered the                        */
/*        same type since they use the same driver and thus must            */
/*        have unique minor numbers if they are to be opened at the         */
/*        same time                                                         */
/*  NOTE: there needs to be an end of table marker which is used to         */
/*        count to number of devices (total_devices) at initialization      */
/*  NOTE: if you are going to add and delete entries from the device        */
/*        table dynamically you should do the following:                    */
/*        - set up the table to have the maximum number of possible entries */
/*          with a non-zero value in the device_id field (make sure you     */
/*          leave an end-of-table entry last)                               */
/*        - when you add/delete entries make sure you modify total_devices  */
/*          and MIB_VAR(IfNumber) and MIB_VAR(Rs232Number) if you have SNMP */
/*        - when you delete an entry make sure you clear all the fields     */
/*          to 0 except the device_id which should be non-zero              */

EDEVTABLE  devices[] = 
{
#if (INCLUDE_NE2000)
    {ne2000_open, ne2000_close, ne2000_xmit, ne2000_xmit_done,
     NULLP_FUNC, ne2000_statistics, ne2000_setmcast, 
     NE2000_DEVICE, "NE2000", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_NE2000, CFG_SPEED_NE2000)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0x0), EN(5)},     
    {ne2000_open, ne2000_close, ne2000_xmit, ne2000_xmit_done,
     NULLP_FUNC, ne2000_statistics, ne2000_setmcast, 
     NE2000_DEVICE, "NE2000-MINOR 1", MINOR_1, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_NE2000, CFG_SPEED_NE2000)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x320), EN(0x0), EN(10)},     
#endif
#if (INCLUDE_NE2000 && INCLUDE_PCMCIA)
    {ne2000_open, ne2000_close, ne2000_xmit, ne2000_xmit_done,
     NULLP_FUNC, ne2000_statistics, ne2000_setmcast, 
     NE2000_PCMCIA_DEVICE, "NE2000 PCMCIA", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_NE2000, CFG_SPEED_NE2000)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0x0), EN(5)},     
#endif
#if (INCLUDE_ED)
#if (INCLUDE_ED_NE2000)
    {ed_open, ed_close, ed_xmit, ed_xmit_done,
     ed_proc_interrupts, ed_statistics, ed_setmcast, 
     NE2000_DEVICE, "NE2000", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_NE2000, CFG_SPEED_NE2000)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0x0), EN(5)},     
#endif
#if (INCLUDE_ED_NE2000 && INCLUDE_PCMCIA)
    {ed_open, ed_close, ed_xmit, ed_xmit_done,
     ed_proc_interrupts, ed_statistics, ed_setmcast, 
     NE2000_PCMCIA_DEVICE, "NE2000 PCMCIA", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_NE2000, CFG_SPEED_NE2000)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0x0), EN(5)},     
#endif
#if (INCLUDE_SMC8XXX)
    {ed_open, ed_close, ed_xmit, ed_xmit_done, 
     ed_proc_interrupts, ed_statistics, ed_setmcast, 
     SMC8XXX_DEVICE, "SMC8XXX", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_SMC8X, CFG_SPEED_SMC8X)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x280), EN(0xD000), EN(5)},     
#endif
#if (INCLUDE_3C503)
    {ed_open, ed_close, ed_xmit, ed_xmit_done,
     ed_proc_interrupts, ed_statistics, ed_setmcast, 
     EL3_DEVICE, "3COM3C503", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_EL3, CFG_SPEED_EL3)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x280), EN(0xD800), EN(5)},     
#endif
#endif

#if (INCLUDE_PKT)
    {pkt_open, pkt_close, pkt_xmit, NULLP_FUNC, NULLP_FUNC, pkt_statistics, pkt_setmcast, 
     PKT_DEVICE, "PACKET", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_PKT, CFG_SPEED_PKT)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0), EN(0), EN(0)},         
#endif

#if (INCLUDE_I82559)
    {i82559_open, i82559_close, i82559_xmit, i82559_xmit_done,
     NULLP_FUNC, i82559_statistics, i82559_setmcast, 
     I82559_DEVICE, "Intel82559", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_I82559, CFG_SPEED_I82559)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0xa)},     
#endif


#if (INCLUDE_MB86964)
    {mb86964_open, mb86964_close, mb86964_xmit, mb86964_xmit_done,
     NULLP_FUNC, mb86964_statistics, mb86964_setmcast, 
     MB86964_DEVICE, "MB86964", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_SMC9X, CFG_SPEED_SMC9X)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(5)},     
#endif

#if (INCLUDE_SMC91C9X)
    {smc91c9x_open, smc91c9x_close, smc91c9x_xmit, smc91c9x_xmit_done,
     NULLP_FUNC, smc91c9x_statistics, smc91c9x_setmcast, 
     SMC91C9X_DEVICE, "SMC91C9X", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_SMC9X, CFG_SPEED_SMC9X)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(5)},     
#endif

#if (INCLUDE_SMC91C9X && INCLUDE_PCMCIA)
    {smc91c9x_open, smc91c9x_close, smc91c9x_xmit, smc91c9x_xmit_done,
     NULLP_FUNC, smc91c9x_statistics, smc91c9x_setmcast, 
     SMC91C9X_PCMCIA_DEVICE, "SMC91C9X PCMCIA", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_SMC9X, CFG_SPEED_SMC9X)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(5)},     
#endif

#if (INCLUDE_DE4X5)
    {de4x5_open, de4x5_close, de4x5_xmit, de4x5_xmit_done,
     NULLP_FUNC, de4x5_statistics, de4x5_setmcast, 
     DE4X5_DEVICE, "DE4X5", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_DE4X5, CFG_SPEED_DE4X5)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0xFC80), EN(0), EN(0xa)},     
#endif

#if (INCLUDE_3C509)
    {el3_open, el3_close, el3_xmit, el3_xmit_done,
     NULLP_FUNC, el3_statistics, el3_setmcast, 
     EL9_DEVICE, "3COM3C509", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_EL9, CFG_SPEED_EL9)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0xa)},     
#endif

#if (INCLUDE_3C589 && INCLUDE_PCMCIA)
    {el89_open, el89_close, el89_xmit, el89_xmit_done,
     NULLP_FUNC, el89_statistics, el89_setmcast, 
     EL89_PCMCIA_DEVICE, "3COM3C589 PCMCIA", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_EL89, CFG_SPEED_EL89)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(TENBASET), EN(0x3)},     
#endif

#if (INCLUDE_LANCE)
    {lance_open, lance_close, lance_xmit, lance_xmit_done,
     NULLP_FUNC, lance_statistics, lance_setmcast, 
     LANCE_DEVICE, "LANCE", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_LANCE, CFG_SPEED_LANCE)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0x0), EN(0x5)},     
#endif

#if (INCLUDE_RTLANCE)
    {rtlance_open, rtlance_close, rtlance_tx_packet, rtlance_tx_done,
     NULLP_FUNC, rtlance_statistics, rtlance_setmcast, 
     LANCE_DEVICE, "LANCE", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_LANCE, CFG_SPEED_LANCE)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, {0x300}, {0x0}, {0x5}},     
#endif

#if (INCLUDE_XIRCOM)
    {xircom_open, xircom_close, xircom_xmit, xircom_xmit_done,
     NULLP_FUNC, xircom_statistics, xircom_setmcast, 
     CE3_PCMCIA_DEVICE, "XIRCOM CE3 PCMCIA", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_XIRCOM, CFG_SPEED_XIRCOM)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(TENBASET), EN(0x3)},
#endif

#if (INCLUDE_CS89X0)
    {cs89x0_open, cs89x0_close, cs89x0_xmit, cs89x0_xmit_done,
     NULLP_FUNC, cs89x0_statistics, cs89x0_setmcast, 
     CS89X0_DEVICE, "CS89X0", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_CS89X0, CFG_SPEED_CS89X0)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0xa)},     
#endif

#if (INCLUDE_EEXP)
    {eexp_open, eexp_close, eexp_xmit, eexp_xmit_done,
     NULLP_FUNC, eexp_statistics, eexp_setmcast, 
     EEXP_DEVICE, "ETHER EXPRESS", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_EEXP, CFG_SPEED_EEXP)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0x3)},     
#endif

#if (INCLUDE_EEPRO)
    {eepro_open, eepro_close, eepro_xmit, eepro_xmit_done,
     NULLP_FUNC, eepro_statistics, eepro_setmcast, 
     EEPRO_DEVICE, "ETHER EXPRESS PRO", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_EEPRO, CFG_SPEED_EEPRO)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0x3)},     
#endif

#if (INCLUDE_ETH360)
    {eth360_open, eth360_close, eth360_xmit, eth360_xmit_done,
     NULLP_FUNC, eth360_statistics, eth360_setmcast, 
     ETH360_DEVICE, "ETH360", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_ETH360, CFG_SPEED_ETH360)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0xa)},     
#endif

#if (INCLUDE_ETH860)
    {eth860_open, eth860_close, eth860_xmit, eth860_xmit_done,
     NULLP_FUNC, eth860_statistics, eth860_setmcast, 
     ETH860_DEVICE, "ETH860", MINOR_0, ETHER_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_ETH860, CFG_SPEED_ETH860)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x300), EN(0), EN(0xa)},     
#endif

#ifdef INCLUDE_HDICABLEMODEM
    {hdicm_open, hdicm_close, hdicm_xmit, hdicm_xmit_done,
     NULLP_FUNC, hdicm_statistics, hdicm_setmcast, 
     HDICM_DEVICE, "HDI CABLE MODEM", MINOR_0, CABLE_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_HDICM, CFG_SPEED_HDICM)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0), EN(0), EN(0)},     
#endif

#if (INCLUDE_SLIP) 
    {slip_open, slip_close, slip_xmit, rs232_xmit_done,
     NULLP_FUNC, slip_statistics, NULLP_FUNC, 
     SLIP_DEVICE, "SLIP-UART", MINOR_0, RS232_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_SLIP, 0)
     RS232_MTU, MAX_MSS, RS232_WIN_IN, RS232_WIN_OUT, EN(DFLT_PORT), EN(96), EN('N')},
#endif

#if (INCLUDE_CSLIP) 
    {slip_open, slip_close, slip_xmit, rs232_xmit_done,
     NULLP_FUNC, slip_statistics, NULLP_FUNC, 
     CSLIP_DEVICE, "CSLIP-UART", MINOR_0, RS232_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_CSLIP, 0)
     RS232_MTU, MAX_MSS, RS232_WIN_IN, RS232_WIN_OUT, EN(DFLT_PORT), EN(96), EN('N')},
#endif

#if (defined(INCLUDE_PPP))
    {ppp_open, ppp_close, ppp_xmit, rs232_xmit_done,
     NULLP_FUNC, ppp_statistics, NULLP_FUNC, 
     PPP_DEVICE, "PPP-UART", MINOR_0, RS232_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_PPP, 0)
     RS232_MTU, MAX_MSS, RS232_WIN_IN, RS232_WIN_OUT, EN(DFLT_PORT), EN(96), EN('N')},
#endif

#if (INCLUDE_LOOP)
    {loop_open, loop_close, loop_xmit, NULLP_FUNC,
     NULLP_FUNC, loop_statistics, NULLP_FUNC, 
     LOOP_DEVICE, "LOOPBACK", MINOR_0, LOOP_IFACE, 
     SNMP_DEVICE_INFO(CFG_OID_LOOP, CFG_SPEED_LOOP)
     MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0), EN(0), EN(0)},        
#endif

#if (INCLUDE_NIL)
    {nil_open, nil_close, nil_xmit, NULLP_FUNC, NULLP_FUNC, nil_statistics,
     NULLP_FUNC, NIL_ETHER_DEVICE, "NIL ETHERNET", MINOR_0, ETHER_IFACE,
    SNMP_DEVICE_INFO(CFG_OID_NE2000, CFG_SPEED_NE2000)
    MAX_MTU, MAX_MSS, MAX_WIN_IN, MAX_WIN_OUT, EN(0x000), EN(0x0), EN(0)},
#endif

    /* end of table marker (device_id = ) - DO NOT REMOVE!!!!!!   */
    {NULLP_FUNC, NULLP_FUNC, NULLP_FUNC, NULLP_FUNC, 
     NULLP_FUNC, NULLP_FUNC, NULLP_FUNC, 
     0, "", MINOR_0, 0, 
     SNMP_DEVICE_INFO(CFG_OID_LOOP, 0)
     0, 0, 0, 0, EN(0), EN(0), EN('\0')}
};



/* Pointer to structure; this is done this way due to avoid some compilers   */
/* giving you an error if you extern an array without its size               */
EDEVTABLE  *devices_ptr = devices;
