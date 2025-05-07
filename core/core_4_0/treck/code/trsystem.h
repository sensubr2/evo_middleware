/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:     System Description Macro's
 * This file is intended for the user to modify for their hardware/os platform
 * Filename:        trsystem.h
 * Author:          Odile & Paul
 * Date Created:    9/22/97
 *
 * Modification History
 * Date: $Date:   Dec 05 2006 21:37:46  $
 * Author:
 * Version:  $Revision:   1.14  $
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trsystem.h
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         :     System Description Macro's

*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.14  $$Author:   aravindan  $$Date:   Dec 05 2006 21:37:46  $
*
******************************************************************************
 */

#ifndef _TRSYSTEM_H_

#define _TRSYSTEM_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Uncomment the following line, if you want to use C library routines,
 * instead of the equivalent library routines provided by the Turbo Treck
 * stack.
 */
#define TM_USE_CLIB

/*
 * Uncomment the following line for SNMPv1 only.
 * (SNMP option only.)
 */
/* #define TM_SNMP_VERSION 1 */

/*
 * Uncomment the following line for SNMPv1 and SNMPv2c (bilingual).
 * (SNMP option only.)
 */
#define TM_SNMP_VERSION 2

/*
 * Uncomment the following line for SNMPv1, SNMPv2c and SNMPv3 (trilingual).
 * (SNMP option only.)
 */
/*#define TM_SNMP_VERSION 3*/

/*
 * Uncomment the TM_SNMP_CACHE macro if you want the stack to keep a cache of
 * the UDP sockets, TCP vectors, ARP table, and Routing table for SNMP.
 * (SNMP option only.)
 */
/* #define TM_SNMP_CACHE */

/*
 * TM_IP_FRAGMENT macro. Enable support for IP fragmentation and reassembly.
 * Comment out to save code space when IP fragmentation and reassembly are
 * not needed.
 */
#define TM_IP_FRAGMENT

/*
 * Define TM_IP_FRAGMENT_NO_COPY, if you want to avoid internal copy
 * when sent, or forwarded IP packets need to be fragmented. Do so only
 * if your device driver supports scattered send.
 */
/* #define TM_IP_FRAGMENT_NO_COPY */

/*
 * Uncomment the TM_DISABLE_TCP_SACK macro, if you want to remove the TCP
 * Selective Acknowlegment Options (RFC2018) code.
 */
/* #define TM_DISABLE_TCP_SACK */

/*
 * Uncomment the TM_DISABLE_TCP_RFC2414 macro, if you want to disable
 * the TCP Initial Send Window Increase as described in RFC 2414.
 */
/* #define TM_DISABLE_TCP_RFC2414 */

/*
 * Comment out the TM_DISABLE_TCP_ACK_PUSH macro, if you want the
 * stack to send an immediate TCP ACK, when receiving a TCP segment with
 * the PUSH bit set.
 * (Important: this macro should be commented out when the peer runs
 *  windows 2000.)
 */
#define TM_DISABLE_TCP_ACK_PUSH

/*
 * Uncomment the TM_DISABLE_PMTU_DISC macro, if you want to disable automatic
 * Path MTU discovery on indirect routes.
 */
/* #define TM_DISABLE_PMTU_DISC */

/*
 * Uncomment the TM_ARP_UPDATE_ON_RECV, if you want to avoid sending an ARP
 * request every 10 minutes on an active ARP entry, i.e. an ARP entry for
 * a destination IP address that the stack is actively sending to.
 * Note that uncommenting out this macro will affect speed and size, since
 * every incoming packet will be checked for an ARP cache match on its
 * destination IP address.
 */
/* #define TM_ARP_UPDATE_ON_RECV */

/*
 * Uncomment the TM_TCP_ANVL macro, if you want the stack to strictly follow
 * the RFC recommendations for the TCP protocol, as checked by the ANVL tools.
 */
/* #define TM_TCP_ANVL */

/*
 * Uncomment the TM_USE_TCP_PACKET macro, if you want to modify the
 * TCP behaviour and force TCP to send data on user send packet boundaries.
 * Warning: uncommenting this macro, will make TCP less efficient, and
 * will also disable Path MTU discovery, and TCP Selective Acknowledgements.
 */
/* #define TM_USE_TCP_PACKET */

/*
 * Uncomment the TM_USE_REUSEADDR_LIST macro, if you want to use the
 * SO_REUSEADDR socket level option with setsockopt(). This enables use of
 * the socket reuse address list, i.e. enable binding on the same port using
 * different local IP addresses.
 */
/* #define TM_USE_REUSEADDR_LIST */

/*
 * Uncomment the TM_USE_AUTO_IP macro, if you want to use Auto configuration,
 * or want to add collision detection.
 */
/* #define TM_USE_AUTO_IP */

/*
 * Uncomment the TM_USE_RAW_SOCKET macro, if you want to use raw sockets.
 * (tfRawSocket() need to be called, instead of socket())
 */
/* #define TM_USE_RAW_SOCKET */

/*
 * Uncomment the TM_IGMP macro, if you have purchased the IGMP protocol
 */
#define TM_IGMP

/*
 * Uncomment the TM_USE_DRV_ONE_SCAT_SEND macro, if you want to use
 * a single call to the device driver, passing the buffer handle even
 * with scattered sends. Note that to enable this feature, this macro
 * needs to be commented out, and tfUseInterfaceOneScatSend
 * needs to be called on the interface that supports it.
 */
/* #define TM_USE_DRV_ONE_SCAT_SEND */
/*
 * Uncomment the TM_USE_DRV_SCAT_RECV macro, if you want to allow
 * the device driver recv function to pass back scattered buffers
 * in a single call. Note that to enable this feature, this macro
 * needs to be commented out, and  tfUseInterfaceScatRecv()
 * needs to be called on the interface that supports it.
 */
/* #define TM_USE_DRV_SCAT_RECV */

/*
 * Uncomment the TM_LOOP_TO_DRIVER, if you want to loop back all the way
 * to the driver when sending to an Ethernet interface IP address.
 */
/* #define TM_LOOP_TO_DRIVER */

/*
 * Undefine TM_INDRV_INLINE_SEND_RECV, to test loop back/intra machine
 * driver with a RECV task.
 */
#define TM_INDRV_INLINE_SEND_RECV

/*
 * Uncomment the TM_USE_INDRT, if you want to use the GHS INDRT debugging
 * tools . You also need to call tfUseIndrt() on the Ethernet interface
 * you want the INDRT debug messages to be sent and received on.
 */
/* #define TM_USE_INDRT */

/*
 * Uncomment the TM_MULTIPLE_CONTEXT macro, if you want to use multiple
 * instances of the Treck stack.
 */
/* #define TM_MULTIPLE_CONTEXT */

/*
 * Uncomment the TM_PPP_LQM macro, if you want PPP Link Quality Monitoring
 */
/* #define TM_PPP_LQM */

/*
 * Uncoomment the TM_MOBILE_IP4 macro, if you have purchased the Mobile IPv4
 * option.
 */
/* #define TM_MOBILE_IP4 */

/*
 * IPsec Option
 * Uncomment the TM_USE_IPSEC macro, if you have purchased the IPSEC option.
 */
/*#define TM_USE_IPSEC */

/*
 * IKE Option
 * Uncomment the TM_USE_IKE macro, if you are going to use KEY management rather
 * than manual keying
 */
/*#define TM_USE_IKE */

/*
 * By default the prototypes in the header files are not declared extern.
 * If your linker dictates that they should be declared extern, then
 * uncomment the following macro.
 */

/* #define TM_PROTO_EXTERN extern */

/*
 * Uncomment the TM_DISABLE_ANSI_LINE_FILE macro if your compiler does not
 * support the ANSI __LINE__ and __FILE__ macros.
 * The tm_assert() macro will use the ANSI __LINE__ and __FILE__ macros (if
 * available) to print the source line number and source file name identifying
 * where in the code an assertion failure occurred for debugging purposes.
 */
/* #define TM_DISABLE_ANSI_LINE_FILE */

/* Uncomment the TM_PC_LINT macro, if you are using PC-LINT */
/*#define TM_PC_LINT */


/*
 * Thread stop is used to stop a thread which has had an unrecoverable error
 * by default defined to be a forever loop
 *
 * Unrecoverable errors dictate that the system MUST be reset!
 * You can define this to the reset for your board
 */

/* #define tm_thread_stop rtosReset() */


/*
 * Performance Macros
 */

/*
 * If we are using ethernet, we can use it inline to increase speed.
 */
/* #define TM_BYPASS_ETHER_LL */

/*
 * Optimize for speed
 */
/* #define TM_OPTIMIZE_SPEED */

/*
 * Optimize for size
 */
/* #define TM_OPTIMIZE_SIZE */

/*
 * If you have only a single interface, and you only configure a single IP
 * address on that interface (i.e. multi-homing is not required), then
 * uncomment the TM_SINGLE_INTERFACE_HOME macro to reduce code size.
 *
 * Warning: Defining this will prevent addition of the loop back device.
 * 1. Packets sent to the single interface IP address will be sent all the
 *    way to the driver, instead of being loop back by the stack.
 * 2. Packets cannot be sent to the IP loop back address, 127.0.0.1.
 */
/* #define TM_SINGLE_INTERFACE_HOME */

/*
 * User defined checksum routine
 */
/* #define TM_USER_OCS */

/*
 * RTOS/Kernel Macros
 */
/* #define TM_KERNEL_VISUAL_X86 */
/* #define TM_KERNEL_ELX_86 */
/* #define TM_KERNEL_UCOS_CPU32 */
/* #define TM_KERNEL_UCOS_X86 */
/* #define TM_KERNEL_UCOS_PPC */
#ifndef __SDE_MIPS__
#ifndef _EMMA2
#define TM_KERNEL_UCOS_ST20
#else
#define TM_KERNEL_UCOS_EMMA2
#endif
#elif (defined(CHIP) && (CHIP==BCM503_32))
#define TM_KERNEL_UCOS_BCM
#else
#define TM_KERNEL_UCOS_7115
#endif
/* #define TM_KERNEL_AMX_CPU32 */
/* #define TM_KERNEL_AMX_X86 */
/* #define TM_KERNEL_DOS_X86 */
/* #define TM_KERNEL_THREADX_ARM7 */
/* #define TM_KERNEL_NONE_EZ80 */

/* The following is added on 2002/05/02 by Kuzumaki */
/* #define TM_KERNEL_REALOS_FR */


/*
 * Simple heap size (used by simple heap allocation routines in trsheap.c)
 * This is used by tfSheapMalloc() and tfSheapFree() provided in
 * trsheap.c, and called by tfKernelMalloc() and tfKernelFree() when
 * the RTOS does not provide heap support, and you do not want to use
 * C library malloc and free.
 * This is not documented because it is an OS supplement.
 */

/* CQ 880624: Wenzhou Huawei Libra HDI STB's which run Netfront Browser was
   running short of Heap memory so it is made project configurable to avoid
   too many configurations within core */
#if defined(CORE_CONFIG_IP_TRECK_SIMPLE_HEAP_SIZE)
#define TM_SHEAP_SIZE (CORE_CONFIG_IP_TRECK_SIMPLE_HEAP_SIZE)
#else
#if defined (HTTPC_USED) && !defined(CORE_CONFIG_NO_ETHERNET_INTERFACE)

#if defined(IP_VOD_PLAYER_USED) && !defined(CDI) /* VOD on HDI STBs */
#define TM_SHEAP_SIZE TM_UL(2048)*TM_UL(1024)
#elif defined(ENABLE_PDL_SUPPORT) && !defined(CDI)/* PDL on HDI STBs. To support downloading of assets at high bitrate */
#define TM_SHEAP_SIZE TM_UL(1536)*TM_UL(1024)
#else
/*For Non VOD Projects the heap size is revised*/
#define TM_SHEAP_SIZE TM_UL(512)*TM_UL(1024)
#endif /*IP_STREAMING*/

#else
#ifdef NORTH_AMERICAN_CABLE
#define TM_SHEAP_SIZE TM_UL(128)*TM_UL(1024)
#else
#define TM_SHEAP_SIZE TM_UL(64)*TM_UL(1024)
#endif /* NORTH_AMERICAN_CABLE */
#endif /*  HTTPC_USED && !CORE_CONFIG_NO_ETHERNET_INTERFACE */
#endif /* CORE_CONFIG_IP_TRECK_SIMPLE_HEAP_SIZE */

#define TM_USE_SHEAP                            /* Use Simple Heap Memory */

/*
 * Uncomment the TM_DYNAMIC_CREATE_SHEAP macro if you want the Treck simple
 * heap to be dynamically allocated by calling tfKernelSheapCreate rather
 * than implemented as a static array.
 */
/* #define TM_DYNAMIC_CREATE_SHEAP */

/*
 * Do we have seperate tasks for processing receive or send complete
 */

/*
 * Received packets are processed in a seperate Receive task
 * This all depends on how we setup our device driver and if we
 * are using mode 2 or mode 4 (see below)
 */
/* #define TM_TASK_RECV */

/*
 * By default, packets are sent in the context of the application
 * sending the data, or of the timer task for retransmission of data,
 * or of the receive task for TCP acks, or PING echo replies for
 * example. If you wish to use a separate transmit task to
 * send the data to the driver, then define TM_TASK_XMIT.
 */
/* #define TM_TASK_XMIT */

/*
 * When a send complete occurs, we process it in a seperate task
 * This all depends on how we setup our device driver and if we
 * are using mode 2 or mode 4 (see below)
 */
/* #define TM_TASK_SEND */

/*
 * Device driver macros
 */

/* #define TM_QUICC */


/*
 * Compiler macros to take advantage on inline assembly (when needed)
 */

/* #define TM_COMPILER_SDS */     /* The SDS Crosscode Compiler for 68K */
/* #define TM_COMPILER_DDI_PPC */ /* The Diab Data Compiler for the PPC */
/* #define TM_COMPILER_GHS_PPC */ /* The Green Hills Compiler for the PPC */
/* #define TM_COMPILER_MRI_68K */ /* The MRI Compiler for 68K           */
/* #define TM_COMPILER_GHS_ARM */ /* The Green Hills Compiler for the ARM */


/*--------------------------------------------------------------------------*/

/*
 * The following macros are primitives that can be turned on/off to suite
 * your design (use these if you do NOT use the RTOS macros)
 */

/*
 * Processor Macros
 */
/* #define TM_EZ80 */
/* #define TM_INTEL_X86 */
/* #define TM_MOTOROLA_CPU32 */
/* #define TM_MOTOROLA_68K */
/* #define TM_MOTOROLA_PPC */
/* #define TM_TMS320_C3 */
/* #define TM_TMS320_C5 */
/* #define TM_TMS320_C6 */

/*
 * Word Order
 */

/* #define TM_LITTLE_ENDIAN */

/* To perform internal checking for the Treck Stack */
#define TM_ERROR_CHECKING

/*
 * Number of milliseconds per tick
 */
/* #define TM_TICK_LENGTH  10 */

/*
 * Mode 1:
 * Treck TCP/IP is used without an RTOS or Kernel
 */
/* #define TM_TRECK_NO_KERNEL */

/*
 * Mode 2:
 * Treck TC/IP is used as a shared library on a non-preemptive RTOS
 */
/* #define TM_TRECK_NONPREEMPTIVE_KERNEL */

/*
 * Mode 3:
 * Treck TCP/IP is used as an independent task on an RTOS
 * (preemptive or nonpreemtive)
 */
/* #define TM_TRECK_TASK */

/*
 * Mode 4:
 * Treck TCP/IP is used as a shared library on a premptive kernel
 */
/* #define TM_TRECK_PREEMPTIVE_KERNEL */


/*
 * Predefined Kernel Macros
 */

/*
 * REALOS/FR
 * FUJITSU iTRON(ver3.0) for the MBxxxxx
 * It runs on a Fujitsu MBxxxxx platform
 */
#ifdef  TM_KERNEL_REALOS_FR
#define TM_BIG_ENDIAN                           /* Use CPU Endian */
#define TM_TRECK_PREEMPTIVE_KERNEL              /* REAL/OS is Pre-Emptive Kernel */
#define TM_TICK_LENGTH  100                     /* number of milliseconds per tick */
/*#define TM_BYPASS_ETHER_LL*/                      /* Use Ethernet Module */
#define TM_TASK_RECV                            /* Use Recieve Task */
#define TM_USE_SHEAP                            /* Use Simple Heap Memory */
#ifdef  TM_USE_SHEAP
#define TM_SHEAP_SIZE TM_UL(256)*TM_UL(1024)    /* Simple Heap Memory Size is 256Kbyte */
#endif /* TM_USE_SHEAP */
#endif /* TM_KERNEL_REALOS_FR */


/*
 * ELX-86
 * This Kernel runs Treck TCP/IP as it's own task
 * It runs on a Intel x86 platform in Real mode
 * It also uses far memory(heap)
 */
#ifdef TM_KERNEL_ELX_86
#define TM_TRECK_TASK
#define TM_TICK_LENGTH  100 /* number of milliseconds per tick */
#define TM_INTEL_X86
#define TM_FAR far
/*
 * Define the ELX movsb for high speed copy
 */
void movsb(void TM_FAR *dest, const void TM_FAR *src, unsigned int len);
/* Use movsb for our tm_bcopy */
#define tm_bcopy(a,b,c) \
        movsb((void TM_FAR *)(b),(const void TM_FAR *)(a),(unsigned int)(c))

#endif /* TM_KERNEL_ELX_86 */



/*
 * uC/OS for the PPC Core of the Motorola processors
 * PPC includes the MPC860
 * uC/OS is preemptive and we use Treck TCP/IP as a shared library
 */
#ifdef TM_KERNEL_UCOS_PPC_RTASK
#define TM_KERNEL_UCOS_PPC
#define TM_TASK_RECV
#endif
/*
 * settings for ST20 and UCOS.
 *
 */

#ifdef TM_KERNEL_UCOS_ST20
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  100 /* number of milliseconds per tick */
#define TM_ST20

/*
 * TM_ETHER_HW_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed recieve buffer to be aligned on a certain boundary.
 */
#define TM_ETHER_HW_ALIGN TM_UL(4) /* Structures are aligned on 4-byte boundaries */

#define TM_BYPASS_ETHER_LL
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_LITTLE_ENDIAN

#endif /*TM_KERNEL_UCOS_ST20 */

/*
 * settings for BCM and UCOS.
 *
 */

#ifdef TM_KERNEL_UCOS_BCM
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  100 /* number of milliseconds per tick */
#define TM_BCM

/*
 * TM_ETHER_HW_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed recieve buffer to be aligned on a certain boundary.
 */
#define TM_ETHER_HW_ALIGN TM_UL(4) /* Structures are aligned on 4-byte boundaries */

#define TM_BYPASS_ETHER_LL
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_LITTLE_ENDIAN

#endif /*TM_KERNEL_UCOS_BCM */



#ifdef TM_KERNEL_UCOS_7115
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  100 /* number of milliseconds per tick */
#define TM_7115

/*
 * TM_ETHER_HW_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed recieve buffer to be aligned on a certain boundary.
 */
#define TM_ETHER_HW_ALIGN TM_UL(4) /* Structures are aligned on 4-byte boundaries */

#define TM_BYPASS_ETHER_LL
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_BIG_ENDIAN

#endif /*TM_KERNEL_UCOS_7115 */


#ifdef TM_KERNEL_UCOS_EMMA2
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  100 /* number of milliseconds per tick */
#define TM_EMMA2

/*
 * TM_ETHER_HW_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed recieve buffer to be aligned on a certain boundary.
 */
#define TM_ETHER_HW_ALIGN TM_UL(4) /* Structures are aligned on 4-byte boundaries */

#define TM_BYPASS_ETHER_LL
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_BIG_ENDIAN

#endif /* TM_KERNEL_UCOS_EMMA2 */




#ifdef TM_KERNEL_UCOS_PPC
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  10 /* number of milliseconds per tick */
#define TM_MOTOROLA_PPC

/*
 * TM_ETHER_HW_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed recieve buffer to be aligned on a certain boundary.
 */
#define TM_ETHER_HW_ALIGN TM_UL(16) /* The MPC860 requires 16-byte alignment */

#define TM_BYPASS_ETHER_LL
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_SHEAP_SIZE TM_UL(256)*TM_UL(1024)
#define TM_USE_SHEAP
#endif /*TM_KERNEL_UCOS_PPC */



/*
 * uC/OS for the PPC Core of the Motorola processors
 * PPC includes the MPC860
 * uC/OS is NON-Preemptive and we use Treck TCP/IP as a shared library
 */
#ifdef TM_KERNEL_NP_UCOS_PPC_RTASK
#define TM_KERNEL_NP_UCOS_PPC
#define TM_TASK_RECV
#endif

#ifdef TM_KERNEL_NP_UCOS_PPC
#define TM_TRECK_NONPREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  10 /* number of milliseconds per tick */
#define TM_MOTOROLA_PPC

/*
 * TM_ETHERNET_ALIGN specifies what type of boundary (4 byte, 16 byte, etc)
 * the ethernet buffer is aligned on.  This is useful for devices that require
 * a DMA'ed recieve buffer to be aligned on a certain boundary.
 */
#define TM_ETHERNET_ALIGN TM_UL(16) /* The MPC860 requires 16-byte alignment */
#define TM_BYPASS_ETHER_LL
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_SHEAP_SIZE TM_UL(256)*TM_UL(1024)
#define TM_USE_SHEAP
#endif /*TM_KERNEL_NP_UCOS_PPC */




/*
 * uC/OS for the CPU32 Core of the Motorola 68K processors
 * CPU32 includes 68332 and 68360
 * uC/OS is preemptive and we use Treck TCP/IP as a shared library
 */
#ifdef TM_KERNEL_UCOS_RTASK
#define TM_KERNEL_UCOS_CPU32
#define TM_TASK_RECV
#endif

#ifdef TM_KERNEL_UCOS_CPU32
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  10 /* number of milliseconds per tick */
#define TM_MOTOROLA_CPU32
#ifdef TM_QUICC
#ifndef TM_SOC_SEND_Q_BYTES
/* Default send queue size in bytes */
#define TM_SOC_SEND_Q_BYTES 16384
#endif /* TM_SOC_SEND_Q_BYTES */

#define TM_BYPASS_ETHER_LL
#endif /* TM_QUICC */

/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_SHEAP_SIZE TM_UL(256)*TM_UL(1024)
#define TM_USE_SHEAP
#endif /*TM_KERNEL_UCOS_CPU32 */

/*
 * Non Preemptive uC/OS for the CPU32 Core of the
 * Motorola 68K processors
 * CPU32 includes 68332 and 68360
 * uC/OS is non-preemptive and we use Treck TCP/IP as a shared library
 */
#ifdef TM_KERNEL_NP_UCOS_RTASK
#define TM_KERNEL_NP_UCOS_CPU32
#define TM_TASK_RECV
#endif

#ifdef TM_KERNEL_NP_UCOS_CPU32
#define TM_TRECK_NONPREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  10 /* number of milliseconds per tick */
#define TM_MOTOROLA_CPU32
#ifdef TM_QUICC
#ifndef TM_SOC_SEND_Q_BYTES
/* Default send queue size in bytes */
#define TM_SOC_SEND_Q_BYTES 16384
#endif /* TM_SOC_SEND_Q_BYTES */

#define TM_BYPASS_ETHER_LL
#endif /* TM_QUICC */
/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_SHEAP_SIZE TM_UL(256)*TM_UL(1024)
#define TM_USE_SHEAP
#endif /*TM_KERNEL_NP_UCOS_CPU32 */

#ifdef TM_KERNEL_AMX_CPU32
#define TM_TASK_RECV
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  10 /* number of milliseconds per tick */
#define TM_MOTOROLA_CPU32
#ifdef TM_QUICC            /* defined in sds360cc.bat */
#ifndef TM_SOC_SEND_Q_BYTES
/* Default send queue size in bytes */
#define TM_SOC_SEND_Q_BYTES 16384
#endif /* TM_SOC_SEND_Q_BYTES */

#define TM_BYPASS_ETHER_LL
#endif /* TM_QUICC */

/*
 * large heap size because of the large numbers of driver receive and
 * transmit descriptors.
 */
#define TM_SHEAP_SIZE TM_UL(256)*TM_UL(1024)
/* Use AMX memory pool code. Do not use our SHEAP (Simple HEAP) */
#endif /*TM_KERNEL_AMX_CPU32 */


#ifdef TM_KERNEL_AMX_X86
#define TM_TASK_RECV
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  55 /* number of milliseconds per tick */
#define TM_INTEL_X86
#endif /*TM_KERNEL_AMX_X86 */


#ifdef TM_KERNEL_DOS_X86
#define TM_TICK_LENGTH 55
#define TM_TRECK_NO_KERNEL
#define TM_INTEL_X86
/* #define TM_USE_SHEAP */
/* #define TM_SHEAP_SIZE TM_UL(54)*TM_UL(1024) */
/* #define TM_BYPASS_ETHER_LL */
#define TM_FAR far
#endif /* TM_KERNEL_DOS_X86 */


/*
 * uC/OS for the Intel Family
 * uC/OS is preemptive and we use Treck TCP/IP as a shared library
 */
#ifdef TM_KERNEL_UCOS_X86
#define TM_TICK_LENGTH  55 /* number of milliseconds per tick */
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TASK_RECV
#define TM_INTEL_X86
#define TM_OPTIMIZE_SIZE
#define TM_BYPASS_ETHER_LL
#define TM_SHEAP_SIZE TM_UL(29)*TM_UL(1024)
#define TM_USE_SHEAP
#define TM_FAR far
#endif /*TM_KERNEL_UCOS_X86 */

/*
 * Loop back testing using Microsoft Visual C++
 */
#ifdef TM_KERNEL_VISUAL_X86
#define TM_FAR
#define TM_TICK_LENGTH  55 /* number of milliseconds per tick */
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_OPTIMIZE_SPEED
#define TM_TASK_RECV
#define TM_LITTLE_ENDIAN
#define TM_X86_ASM_SWAP
#define TM_BYPASS_ETHER_LL
#define TM_SHEAP_SIZE   TM_UL(64)*TM_UL(1024)
#define TM_USE_SHEAP
#endif /*TM_KERNEL_VISUAL_X86 */

/* Linux Raw_socket Driver */
#ifdef TM_KERNEL_LINUX_APP
/* For swap macro definitions, Linux socket calls */
#define TM_KERNEL_LINUX
#ifdef TM_INTEL_GNU_ASM_SWAP
#define TM_FAR
#define TM_TICK_LENGTH  10 /* number of milliseconds per tick */
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_OPTIMIZE_SPEED
#define TM_TASK_RECV
#define TM_LITTLE_ENDIAN
#define TM_BYPASS_ETHER_LL
#define TM_SHEAP_SIZE   TM_UL(256)*TM_UL(1024)
#define TM_USE_SHEAP
#define TM_DYNAMIC_CREATE_SHEAP
#define TM_DEBUG_LOGGING
#define TM_TRACE_LOGGING
#define TM_ERROR_LOGGING
#define TM_DEF_MAX_LOG_MSG_LEN 4096
#define TM_DEF_NUM_LOG_MSGS 10
#endif /*TM_INTEL_GNU_ASM_SWAP */
#endif /*TM_KERNEL_LINUX_APP */

/*
 * Nucleus RTX for the TI TMS320C3x Family
 * Running Nucleus RTX in non-preemptive mode
 */
#ifdef TM_KERNEL_NP_NUCLEUSRTX_C3X
#define TM_TRECK_NONPREEMPTIVE_KERNEL
#define TM_TICK_LENGTH  10
#define TM_TMS320_C3
#define TM_BYPASS_ETHER_LL
#endif /* TM_KERNEL_NUCLEUSRTX_C3X */

/*
 * ThreadX for the ARM7
 */
#ifdef TM_KERNEL_THREADX_ARM7
#define TM_ARM7
#define TM_TICK_LENGTH 10
#define TM_TRECK_PREEMPTIVE_KERNEL
#define TM_TASK_RECV
#define TM_BYPASS_ETHER_LL
#endif /* TM_KERNEL_THREADX_ARM7 */

/*
 * EZ80 evaluation board, no kernel
 */
#ifdef TM_KERNEL_NONE_EZ80
#define TM_EZ80
#define TM_USE_SHEAP
#define TM_SHEAP_SIZE TM_UL(64)*TM_UL(1024)
#define TM_ERROR_CHECKING
#define TM_TRECK_NO_KERNEL
#define TM_BYPASS_ETHER_LL
#endif/*TM_KERNEL_NONE_EZ80 */


/*
 * Intel x86
 */
#ifdef TM_INTEL_X86
#define TM_LITTLE_ENDIAN
#ifdef __BORLANDC__
/* In line assembly critical section */
#define TM_X86_ASM_CRITICAL
/* In line network byte ordering */
#define TM_X86_ASM_SWAP
/* Use assembly checksum routine */
#define TM_BORLAND_ASM_OCS
#endif /* __BORLANDC__ */
#ifdef _MSC_VER
/* In line assembly critical section */
#define TM_X86_ASM_CRITICAL
/* In line network byte ordering */
#define TM_X86_ASM_SWAP
#endif /* _MSC_VER */
#endif /* TM_INTEL_X86 */


/*
 * Motorola Power PC Core
 */
#ifdef TM_MOTOROLA_PPC
#undef TM_LITTLE_ENDIAN
/* In line assembly critical section */
#ifdef TM_COMPILER_DDI_PPC
#define TM_DDIPPC_ASM_CRITICAL
#define TM_DDIPPC_ASM_OCS
#endif /* TM_COMPILER_DDI_PPC */

#ifdef TM_COMPILER_GHS_PPC
#define TM_GHSPPC_ASM_CRITICAL
#define TM_GHSPPC_ASM_OCS
#endif /* TM_COMPILER_GHS_PPC */
#endif /* TM_MOTOROLA_PPC */

/*
 * Motorola CPU32 Core (68332 & 68360)
 */
#ifdef TM_MOTOROLA_CPU32
#undef TM_LITTLE_ENDIAN
/* In line assembly critical section */
#ifdef TM_COMPILER_SDS
#define TM_SDS68K_ASM_CRITICAL
#define TM_SDS68K_ASM_OCS
#endif /* TM_COMPILER_SDS */

#ifdef TM_COMPILER_MRI
#define TM_MRI_ASM_CRITICAL
#endif /* TM_COMPILER_MRI */

#endif /* TM_MOTOROLA_CPU32 */



/*
 * Motorola 68000 (EC) Core
 */
#ifdef TM_MOTOROLA_68K
#undef TM_LITTLE_ENDIAN

#ifdef TM_COMPILER_SDS
#define TM_SDS68K_ASM_CRITICAL
#endif /* TM_COMPILER_SDS */

#ifdef TM_COMPILER_MRI
#define TM_MRI_ASM_CRITICAL
#endif /* TM_COMPILER_MRI */

#endif /* TM_MOTOROLA_68K */

/*
 * ARM7 Core
 */
#ifdef TM_ARM7
#define TM_LITTLE_ENDIAN

#ifdef TM_COMPILER_GHS_ARM
#define TM_GHSARM7_ASM_CRITICAL
#define TM_GHSARM7_ASM_OCS
#endif /* TM_COMPILER_GHS_ASM */

#endif /* TM_ARM7 */

/*
 * Texas Instruments TMS320C3x Core
 */
#ifdef TM_TMS320_C3
/*
 * The TMS320C3X processor accesses memory in 32 bit chunks.
 * But, the ethernet driver wants to set the data in the words
 * in a little endian way with the least significant data byte in
 * the most significant byte of the word, etc.  Therefore, we
 * define little endian for network to host conversions.
 */
#undef TM_LITTLE_ENDIAN
#define TM_SOC_SEND_APPEND_THRESHOLD 0

/*
 * By default, the sockets API expects data to be byte packed.  This behavior
 * can be changed by enabling the SO_UNPACKEDDATA option per socket.  Uncomment
 * the line below to enable this option for all sockets.
 */
/* #define TM_SOC_DEF_OPTIONS SO_UNPACKEDDATA */

#endif /* TM_TMS320_C3 */

/*
 * Texas Instruments TMS320C5x Core
 */
#ifdef TM_TMS320_C5

#undef TM_LITTLE_ENDIAN
#define TM_SOC_SEND_APPEND_THRESHOLD 0
/*
 * By default, the sockets API expects data to be byte packed.  This behavior
 * can be changed by enabling the SO_UNPACKEDDATA option per socket.  Uncomment
 * the line below to enable this option for all sockets.
 */
/* #define TM_SOC_DEF_OPTIONS SO_UNPACKEDDATA */

#endif /* TM_TMS320_C5 */

/*
 * Texas Instruments TMS320C6000 core
 */
#ifdef TM_TMS320_C6

#define TM_USER_32BIT_TYPE
#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t ttUser32Bit;
typedef int32_t   ttUserS32Bit;
#else
typedef unsigned int ttUser32Bit;
typedef signed int   ttUserS32Bit;
#endif

#define TM_UL(x) x##U
#define TM_L(x) x

#endif /* TM_TMS320_C6 */

/*
 * Zilog eZ80 processor
 */
#ifdef TM_EZ80
#define TM_FAR
#define TM_TICK_LENGTH  55 /* number of milliseconds per tick */
#define TM_LITTLE_ENDIAN
#endif /*TM_EZ80 */


#ifndef TM_TICK_LENGTH
#define TM_TICK_LENGTH 0
#endif /* TM_TICK_LENGTH */


/*
 * NAT Options
 */

/* Enable NAT progress display with TM_ERROR_LOGGING, TM_DEBUG_LOGGING */
/* and/or TM_TRACE_LOGGING.  (TM_NAT_TRACE used to do this.)           */

/* To enable tfNatDump(), which can display a list of NAT triggers,    */
/* define TM_DEBUG_LOGGING in this file (TM_NAT_DUMP used to do this)  */

/* Discard packets that NAT does not transform */
#define TM_NAT_STRICT



/*
 * IPsec and IKE Options
 */


/*
 * For IPsec sequence, define the following to allow sequence overflow.
 * Default is not defined, i.e. Not allowed
 */

/*#define TM_IPSEC_SEQUENCE_RESET_ALLOWED */

/*
 * For IKE responder, when received the third message from the initiator,
 * define the following macro to verify if the cookie was generated by
 * us.
 */
/*#define TM_COOKIE_VERIFY_REQUIRED */

/*
 * If we don't want to do ICMP incoming policy check at all, define this
 */
#define TM_IPSEC_INCOMING_ICMP_BYPASS_CHECKING

/*
 * If a router is tunneling ICMP packet generated by other
 * routers, the source address of the inner header will not
 * be the tunnel ends address, the source address check at the destination
 * will fail. Define TM_IPSEC_INCOMING_ICMP_SRCCHECK_SKIPPED to skip ICMP
 * source address checking,

 * If TM_IPSEC_INCOMING_ICMP_BYPASS_CHECKING is defined, we don't do
 * ICMP policy check at all
 */

/*#define TM_IPSEC_INCOMING_ICMP_SRCCHECK_SKIPPED */


/*
 * The replay window size, default is 32
 */
#define TM_IPSEC_DEFAULT_REPLAY_SIZE          32

/* Diffe-Hellman local secret size, NIST value = 256bits */
#define TM_IKE_DHSECRET_DEFAULT_SIZE          32

/* TM_IKE_PFS_KEY is set to require phase 2 PFS of key.
 * PFS of identity is set to require PFS of identity
 */
#define TM_IKE_PFS_KEY_ENABLED

/* if want PFS for IDENTITY, define the following */
/*#define TM_IKE_PFS_IDENTITY_ENABLED*/

/* define AGGRESSIVE mode to use AGGRESSIVE mode rather than
 * MAIN_MODE if we are the initiator for phase 1 negotiation
 */
/*#define TM_IKE_PHASE1_AGGRESSIVE_ENABLED*/

/* INITIAL_CONTACT will be sent after we have encryption and
 * auth keys, and we only accept protected INITIAL_CONTACT message
 */
#define TM_IKE_INITIAL_CONTACT_ENABLED

/* Linux IPSEC|IKE implementation (called FreeSWAN) interprets
 * proposal number and transform number in different way. They
 * start from #0, rather than #1. Define this macro to accept
 * their proposals if Linux is the initiator.
 * Meanwhile, we are also ready to accept other
 * IKE messages initiated from other source (first proposal and
 * transform number may be #1). When we reply to a #0 started
 * message, we use #0 as the first proposal and transform number;
 * when we reply to a #1 started message, we use #1 as the first
 * proposal and transform number
 *
 * NOTE: If Elmic IKE is the initiator, no matter this macro
 * is defined or not, we always use #1 to start, and expect the
 * peer to reply in this same way.(Elmic IKE will verify this to
 * make sure it is Elmic IKE's proposal.)
 */

#define TM_IKE_ALLOW_FREESWAN


/* For phase 1 negotiation, and use pre-sharedkey as the
 * authentication method, Elmic IKE will try to find the
 * pre-shared key for specified identification, if no pre-shared
 * key found, and if TM_IKE_USE_DEFAULT_PRESHARED_KEY is defined,
 * Elmic IKE will use the default preshared key to negotiate.
 * If it is not defined and no preshared key is found, error will
 * be returned.
 */

/* #define TM_IKE_USE_DEFAULT_PRESHARED_KEY */

/*define the following ESP and AH algorithms */
#define TM_AH_USE_RMD160
#define TM_ESP_USE_BLOWFISH
#define TM_ESP_USE_RC5
#define TM_ESP_USE_CAST128
#define TM_ESP_USE_RIJNDAEL
#define TM_ESP_USE_TWOFISH

#ifdef __cplusplus
}
#endif

#endif /* _TRSYSTEM_H_ */
