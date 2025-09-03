/*************************************************************************
** 	Broadcom Corp. Confidential
** 	Copyright 1999, 2000, 2001, 2002, 2005 Broadcom Corp.  All Rights Reserved.
**
**  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
**  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
**  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
**
**	File:         	reset.s
**	Description:	low level board dependent startup code
**	Created:      	Min
**
**	REVISION:
**
** nroles: This file was copied from rockford/bsp/bcm97401/no-os/src/sde
**         and modified to call IRQTrap rather than Interrupt handler.
**         Also, a series of control register access functions were adde
**         to conform to the existing HDI code layout.
***************************************************************************/

#ifdef LANGUAGE_C
#undef LANGUAGE_C
#endif

#include "archMips.h"
#include "mips.h"
#include "bchp_fmisc.h"
#include "bcmebi.h"
#include "bcmtimer.h"
#include "bcmuart.h"

#include "board.h"

        /* defines */
#define INITIAL_SR      (SR_CU0 | SR_CU1 | SR_BEV | SR_ERL)
#define BOOT_CLEAR	    0
#define BOOT_NORMAL	    1

/* Control debug output */
#ifdef BDBG_DEBUG_BUILD
#define DEBUG_PRINT(ch) \
	li      a0, ch; \
	bal     _writeasm; \
	nop	
#else
#define DEBUG_PRINT(ch) 
#endif


        /* internals */
        .globl  romInit                /* branch to start of system code    */
        .globl  romReboot               /* direct entry to reboot            */

        /* externals */
        .globl  romStart                /* system initialization routine     */


#ifndef RELOC
#define	RELOC(toreg,address) \
	bal	9f; \
9:; \
	la	toreg,address; \
	addu	toreg,ra; \
	la	ra,9b; \
	subu	toreg,ra
#endif

#define RVECENT(f,n) \
        b f; nop
#define XVECENT(f,bev) \
        b f; li k0,bev


	.text
	.align	4
	.globl	__start
__start:
romInit:
_romInit:

	/* We don't need a vector table -- we're never going to be the bootloader.
	   As such, having a table like this in place is useless. 
	   We explicitely load our ISR vectors below
	*/

/*******************************************************************************
*
* romInit - entry point in ROM
*
* romInit
*     (
*     int startType  /@ only used by 2nd entry point @/
*     )
*/

        .set    noreorder
__romInit:
		/* Before we do anything, capture our current address so we can 
		   figure out:
		   1) if we're executing from ROM or RAM and
		   2) what the source address for our copy will be if we're executing 
		      from ROM 
		*/
		bal		set_ra
		nop
		move    t5, ra               	/* get current PC */
		/* Set the start address to the beginning of our code. We need to know
		   this when we start copying from ROM to RAM.
		   I can't use the labels in this file because the binary was built
		   as a RAM app. If we started in ROM, the addresses won't match.
		*/
		addi	t5, t5, -8

		li		t0, INITIAL_SR /* (SR_CU0|SR_CU1|SR_BEV|SR_ERL) */
		mtc0	t0, C0_SR

        mtc0    zero,C0_CAUSE           # clear software interrupts
        mtc0	zero, C0_WATCHLO
		mtc0	zero, C0_WATCHHI
        nop                             # paranoia


#if 0
		/* Reset the hardware blocks so nothing from boot loader is left over */
		/* Don't reset BVN Front (contains MEMC). Don't touch External System Reset */
		li   	t0, BCM_PHYS_TO_K1(BCHP_PHYSICAL_OFFSET + BCHP_SUN_TOP_CTRL_SW_RESET)
		li   	t1, (BCHP_SUN_TOP_CTRL_SW_RESET_ext_sys_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_sata_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_px3d_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_gfx_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_mtp2_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_mtp1_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_bach_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_vec_core_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_vdec_core_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_hdmi_core_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_bvnb_core_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_rfm_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_ifd_sw_reset_MASK | \
					 BCHP_SUN_TOP_CTRL_SW_RESET_enet_sw_reset_MASK)
		sw   	t1, 0(t0) 
		li   	t1, BCHP_SUN_TOP_CTRL_SW_RESET_ext_sys_reset_MASK
		sw   	t1, 0(t0) 

		/* Soft reset portions of the BVN Front block */
		li   	t0, BCM_PHYS_TO_K1(BCHP_PHYSICAL_OFFSET + BCHP_FMISC_SOFT_RESET)
		li		t1, (BCHP_FMISC_SOFT_RESET_RDC_MASK | \
					 BCHP_FMISC_SOFT_RESET_VFD_4_MASK | \
					 BCHP_FMISC_SOFT_RESET_VFD_3_MASK | \
					 BCHP_FMISC_SOFT_RESET_VFD_2_MASK | \
					 BCHP_FMISC_SOFT_RESET_VFD_1_MASK | \
					 BCHP_FMISC_SOFT_RESET_VFD_0_MASK | \
					 BCHP_FMISC_SOFT_RESET_MFD_1_MASK | \
					 BCHP_FMISC_SOFT_RESET_MFD_0_MASK)
		sw   	t1, 0(t0) 
		li   	t1, 0
		sw   	t1, 0(t0) 
#endif


		/* Initialize the UART as soon as possible */
		bal     initSerial7325
		nop

		DEBUG_PRINT('A')

		/* If we're in ROM, copy ourselves to RAM as soon as possible */
		li      t0,0x10000000			/* Check for 0xB or 0x9 */
		and     t0,t0,t5
		bne     $0,t0,jumpToCachedRom   /* We're in ROM - need to copy code */
		nop
		b	    checkForCxxxAddress
		nop

jumpToCachedRom:
		/* Jump into cached ROM space so our loop executes faster */
		bal     set_ra
		nop
		li      t0, ~0x60000000
		and     t0, ra
		addiu	t0, 0x18
		j       t0
		nop
		/* In cached ROM space now... */
		DEBUG_PRINT('B')
		b	    copyRomToRam
		nop

checkForCxxxAddress:
		/* Before we're sure that we're already in RAM, see if we're
		   executing in 0xCXXXXXXX space
		*/
		DEBUG_PRINT('C')

		li      t0,0x40000000
		and     t0,t0,t5
		beq     $0,t0,romContinue       /* code already in RAM */
		nop

		/* We're in ROM -- copy ourselves to RAM */

copyRomToRam:

		/* Put the data cache in WT mode. I don't know what state it was
		   left in, and we don't want to take any chances w/ the dirty tags. 
		   We're going to write to uncached memory, but we need the dcache
		   enabled so we can read from cached ROM space
		*/
		DEBUG_PRINT('D')

		mfc0    t0, C0_CONFIG 
		nop
		and     t0, ~CFG_K0MASK
		or      t0, 1 /* Cache write-through, write-allocate */
		mtc0    t0, C0_CONFIG
		nop

		la      t6,_ftext       // To=   TEXT section SDRAM address
		la      t7,_ftext
		la      t0,_fbss
		subu    t7,t0,t7        // NumBytes = Start Address

		# t5 = From Address
		# t6 = To Address
		# t7 = NumBytes

		/* Force cached ROM data address. We're only reading, and we don't
		   want to do it from uncached space
		*/
		li      t0, ~0x60000000
#		and 	t5,t5,t0
		/* If we want to setup the cache before we do this, we can
		   write to cached space. Until then, use uncached space 
		   for the writes.
		*/
		li      t0,K1BASE
		or      t6,t6,t0		/* Force SDRAM address to kSeg1 (uncached) */

		DEBUG_PRINT('E')

romCopyLoop:
		lw      v1,0(t5)        /* Load from ROM */
		addiu   t7,t7,-4        /* decr byte count */
		sw      v1,0(t6)        /* Write to SDRAM */
		addiu   t5,t5,4         /* incr ROM addr */
		bne     zero,t7,romCopyLoop
		addiu   t6,t6,4     	/* incr SDRAM addr */

		/* Load the link address of our label and jump to it.
		   This will put us into RAM 
		*/
		DEBUG_PRINT('F')

		la		t0, romContinue
		j		t0
		nop

romContinue:
		/* s3 is used in various places to add the offset of a potentially 
		   relocatable text section. In our case it's 0 -- but s3 MUST be
		   set, so don't remove this.
		*/
		DEBUG_PRINT('a')

        la      t1, romInit               
        la      s3, TEXT_START_ADDRESS
        subu    s3, s3, t1

		/**----- Initialize cache ---------------------------------------**/
		
		jal		cacheALibInit
		nop

		DEBUG_PRINT('b')

		/* Initialize and enable the MIPS RAC */
////		jal		rac_init
		nop

////		jal		rac_enable
		nop

		DEBUG_PRINT('c')

        /**----- Initialize EBI -----------------------------------------**/

		/* Clear out any EBI configuration left by the boot loader */
#if 0
		/* Don't do this -- it got us in trouble on H20. Leave BSL mods to 
		   EBI in place until we hear differently.
		*/
		li      t1, BCM_PHYS_TO_K1(BCHP_PHYSICAL_OFFSET)
		sw		zero, BCHP_EBI_CS_BASE_1(t1)
		sw		zero, BCHP_EBI_CS_CONFIG_1(t1)
		sw		zero, BCHP_EBI_CS_BASE_2(t1)
		sw		zero, BCHP_EBI_CS_CONFIG_2(t1)
		sw		zero, BCHP_EBI_CS_BASE_3(t1)
		sw		zero, BCHP_EBI_CS_CONFIG_3(t1)
		sw		zero, BCHP_EBI_CS_BASE_4(t1)
		sw		zero, BCHP_EBI_CS_CONFIG_4(t1)
		sw		zero, BCHP_EBI_CS_BASE_5(t1)
		sw		zero, BCHP_EBI_CS_CONFIG_5(t1)
#endif

		/**----- Initialize pci -----------------------------------------**/

		/* #include "pci_host_init.s" */

		/**----- Set up tlb ---------------------------------------------**/

		.set	noreorder

		/* Don't touch the tlb -- BSL (boot loader) configures it */
		/* #include "tlb.s" */

		DEBUG_PRINT('d')

		DEBUG_PRINT('\r')
		DEBUG_PRINT('\n')
		DEBUG_PRINT('1')

        //
        // Clear the BSS section
        //
        
__ClearBss:
        la      t0,_fbss
        la      t1,end
		or      t0,K1BASE
		or      t1,K1BASE
1:
		sw      $0,0x0(t0)
		sw      $0,0x4(t0)
		sw      $0,0x8(t0)
		sw      $0,0xc(t0)
		addu    t0,16
		bltu    t0,t1,1b
		nop
        
		/* force power-on startType */
		li		a0, BOOT_CLEAR

romReboot:
        /* second entry point -- sw reboot inherits a0 start type            */
		move	s0, a0		/* save startType */

        mtc0    zero, C0_CAUSE          # clear software interrupts
        mtc0	zero, C0_WATCHLO
		mtc0	zero, C0_WATCHHI
		HAZARD_CP_WRITE

		/**----- initialize status register -----------------------------**/
		
		li		t0, (SR_CU0 | SR_CU1 | SR_BEV | SR_ERL)
		mtc0	t0, C0_SR
		HAZARD_INTERRUPT

		DEBUG_PRINT('2')

		/**----- Initialize Timers --------------------------------------**/
		bal     InitTimers
		nop

		DEBUG_PRINT('3')

		/**----- Load the interrupt vectors  ----------------------------**/

		/* TLB Refill, EXL = 0. When EXL == 1, uses general handler */
		ori     a0,$0,0x000
		la      a1,IRQTrap
		bal  	InstallVector
		nop

		/* 64-bit XTLB Refill, EXL = 0. Hook the vector just to be safe */
		ori     a0,$0,0x080
		la      a1,IRQTrap
		bal  	InstallVector
		nop
        
		/* Cache Error */
		ori     a0,$0,0x100
		la      a1,IRQTrap
		bal  	InstallVector
		nop

		/* Interrupt, General -- BEV == 0 */
		ori     a0,$0,0x180
		la      a1,IRQTrap
		bal  	InstallVector
		nop

		/* Interrupt, if Status Register IV == 1 (special interrupt vector) */
		ori     a0,$0,0x200
		la      a1,IRQTrap
		bal  	InstallVector
		nop

		/* Interrupt, General -- if BEV happens to == 1 */
		ori     a0,$0,0x380
		la      a1,IRQTrap
		bal  	InstallVector
		nop

		DEBUG_PRINT('4')

		/* Use RAM vector */
		li		t0, (SR_CU0 | SR_CU1)
		mtc0	t0, C0_SR

		#---- Reset status register to use RAM (BEV 0) exceptions
		mtc0	zero, C0_CAUSE	
		nop


romWarm:
		DEBUG_PRINT('5')
		DEBUG_PRINT('\r')
		DEBUG_PRINT('\n')

        .set    reorder

        /* set stack */
        la      gp, _gp                 /* set global ptr from cmplr         */
		/* STACK_START_ADDRESS is defined in the driver build configuration - hdi4_config.inc */
        la      sp, STACK_START_ADDRESS
        subu    sp, 32                  /* give me some room                 */

		move	a0, s0			/* push arg = start type        */
		sync					/* flush any last-minute writes */

        /* calculate C entry point: routine - entry point + ROM base         */
        la      a1, romStart
        la      a2, romInit

        /* If you load the boot code from jtag, use 0x8040,0000 */
        la      a3, TEXT_START_ADDRESS
        subu    a1, a1, a2
        addu    a1, a1, a3

		jal     a1
		nop

		li      ra, R_VEC		/* load prom reset address		*/
		j       ra				/* just in case					*/
		nop
		nop

/*******************************************************************************
*
* BcmMsg - Message that is displayed to serial terminal if _writeasm function
*          enabled.
*
*/
        .align  2
        .ent BcmMsg
BcmMsg:
        move    a1, ra

        DEBUG_PRINT('\r')
        DEBUG_PRINT('\n')
        DEBUG_PRINT('B')
        DEBUG_PRINT('C')
        DEBUG_PRINT('M')
        DEBUG_PRINT('9')
        DEBUG_PRINT('7')
        DEBUG_PRINT('4')
        DEBUG_PRINT('0')
        DEBUG_PRINT('1')

        move    a0, a2                  #Identify msg src
        bal     _writeasm
        nop

        DEBUG_PRINT('\r')
        DEBUG_PRINT('\n')

        move    ra, a1
        jr      ra
        .end BcmMsg

/****************************************************************************
	_writeasm: Write character to Serial Port

	Syntax: _writeasm (char)
	Note:
****************************************************************************/
        .globl _writeasm
        .ent _writeasm

#if 1
_writeasm:  
        li      t0, UART_ADR_BASE

        li      t2, THRE
1:      lw      t1, UART_SDW_LSR(t0)
        and     t1, t1, t2
        bne     t1, t2, 1b
        nop
        #if BCHP_CHIP==7400	|| BCHP_CHIP==7405 || BCHP_CHIP==7325 || BCHP_CHIP==7358
        sw      a0, UART_SDW_THR(t0)
        #else
        sw      a0, UART_TXDATA(t0)
        #endif
        j       ra
        nop

#else
_writeasm:
        li      t0, UART_ADR_BASE
        li      t2, TXDREGEMT
1:      lw      t1, UART_TXSTAT(t0)
        and     t1, t1, t2
        bne     t1, t2, 1b
        nop
        #if BCHP_CHIP==7400	|| BCHP_CHIP==7405 || BCHP_CHIP==7325 || BCHP_CHIP==7358
	        sw      a0, UART_SDW_THR(t0)
        #else
	        sw      a0, UART_TXDATA(t0)
        #endif

        j       ra
        nop
#endif
		.set   reorder
        .end _writeasm

/****************************************************************************
****************************************************************************/
#if 0
		.align  2
        .globl uartb_out
        .ent uartb_out

uartb_out:
        li      t0, UARTB_ADR_BASE
        li      t2, TXDREGEMT
1:      lw      t1, UART_TXSTAT(t0)
        and     t1, t1, t2
        bne     t1, t2, 1b
        nop
        sw      a0, UART_TXDATA(t0)
        j       ra
        nop

		.set   reorder
        .end uartb_out

/****************************************************************************
****************************************************************************/
      .align  2
        .globl uartc_out
        .ent uartc_out

uartc_out:
        li      t0, UARTC_ADR_BASE
        li      t2, TXDREGEMT
1:      lw      t1, UART_TXSTAT(t0)
        and     t1, t1, t2
        bne     t1, t2, 1b
        nop
        sw      a0, UART_TXDATA(t0)
        j       ra
        nop

		.set   reorder
        .end uartc_out
#endif

/************************************************************************
 *                                                                      *
 *     uart_out_hex32:  Print out a 32-bit value in hex                *
 *                                                                      *
 *     SYNTAX: void  uart_out_hex32(unsigned short s)                  *
 *     RETURNS:                                                         *
 *                                                                      *
 ************************************************************************/
#ifdef CN
	.globl	uart_out_hex32
 	.ent	uart_out_hex32
uart_out_hex32:

   .set noreorder
   li    t0, 32
   li    t3, UART_ADR_BASE
   li    t4, 1
uart_out_hex32_1:
   addiu t0, t0, -4
   srlv  t1, a0, t0   // t1=a0>>t0
   andi  t1, t1, 0xf  // t1=(a0>>t0) && 0xf
   addi  t2, t1, -10
   bgez  t2, uart_out_hex32_2
	nop
   addi  t2, t1, '0'
   b     uart_out_hex32_3
	nop
uart_out_hex32_2:
   addi  t2, t2, 'A'

uart_out_hex32_3:
   //output t2
   lw    t1, UART_TXSTAT(t3)
   and   t1, t1, t4
   bne   t1, t4, uart_out_hex32_3
    nop
   sw    t2, UART_TXDATA(t3)

   bne   t0, $0, uart_out_hex32_1
	nop
   jr    ra
    nop
   .set reorder
	.end	uart_out_hex32
#endif


#if 0
/************************************************************************
 *                                                                      *
 *     uart_out_str:  Print out NULL terminated string                 *
 *                                                                      *
 *     SYNTAX: void  uart_out_str(char *s)                             *
 *     RETURNS:                                                         *
 *                                                                      *
 ************************************************************************/

	.globl uart_out_str
	.ent uart_out_str
uart_out_str:
   li    t0, UART_ADR_BASE
   li    t2, 0x1
uart_out_str_0:
   lb    t3, 0(a0)
   bne   t3, $0, uart_out_str_1
   nop
   jr    ra
   nop
uart_out_str_1:
   lb      t1, UART_TXSTAT(t0)
   and     t1, t1, t2
   bne     t1, t2, uart_out_str_1
   nop
   sb      t3, UART_TXDATA(t0)
   addiu   a0, a0, 1
   b   uart_out_str_0
   nop
   .end uart_out_str
#endif

/****************************************************************************
	InitTimers: Initialize timers to a disabled state

	Syntax: void TimerInit()
       Note:
****************************************************************************/
        .ent    InitTimers
InitTimers:
        .set    noreorder
		li		t0, TIMR_ADR_BASE
		sw		zero, TIMER_TIMER0_CTRL(t0)   /* disable timer 0 */
		sw		zero, TIMER_TIMER1_CTRL(t0)   /* disable timer 1 */
		sw		zero, TIMER_TIMER2_CTRL(t0)   /* disable timer 2 */
		sw		zero, TIMER_TIMER3_CTRL(t0)   /* disable timer 3 */
		sw		zero, TIMER_TIMER_IE0(t0)     /* disable timer interrupts */
		li		v0, 0x0f
		sw		v0, TIMER_TIMER_IS(t0)        /* reset/clear timer */
        j       ra
        .set    reorder
        .end    InitTimers

/****************************************************************************
  initSerial:  Initialize Serial Port to 115200,N,8,1
		There are three UART ports and UART1/B is recommended to be used
		for debug port
     Syntax: initSerial(void)
       Note:
****************************************************************************/
#ifdef CN
        .ent initSerial
initSerial:
        .set    noreorder

		/* Set MUX to select UART1/B pin functions */
		li   t0,BCM_PHYS_TO_K1(BCHP_PHYSICAL_OFFSET+BCHP_SUN_TOP_CTRL_PIN_MUX_CTRL_7)
		lw   t3, 0(t0)
		ori  t3, t3, 0x1200 /* 11:9 = 1 (uart_txd_1) 12:14 = 1 (uart_rxd_1) */
		sw   t3,0(t0)

		/* set baud rate */
		li		t0, UART_ADR_BASE
		li		t3, BAUD_115200_LO
		sw		t3, UART_BAUDLO(t0)
		li		t3, BAUD_115200_HI
		sw		t3, UART_BAUDHI(t0)

		/* 8 bits, 1 stop, no parity, enable tx/rx */
		move	t1, zero
		sw		t1, UART_RXSTAT(t0)
		sw		t1, UART_TXSTAT(t0)
		li		t1, BITM8 | RXEN | TXEN
		sw		t1, UART_CONTROL(t0)

        j		ra
        nop
        .set reorder
        .end initSerial
#endif

        .ent initSerial7325
initSerial7325:
        .set    noreorder

		/* set baud rate */
		li		t0, UART_ADR_BASE
		li		t3, DLAB
		sw		t3, UART_SDW_LCR(t0)
		sw		zero, UART_SDW_DLH(t0)
		li		t3, 44	/* baud rate = 81MHz / (16 *44) = 115200 approx */
		sw		t3, UART_SDW_DLL(t0)

		/* 8 bits, 1 stop, no parity, enable tx/rx */
		li		t1, DLS_8BITS
		sw		t1, UART_SDW_LCR(t0)

		/* set baud rate for UART1 */
		li		t0, UARTB_ADR_BASE
		li		t3, DLAB
		sw		t3, UART_SDW_LCR(t0)
		sw		zero, UART_SDW_DLH(t0)
		li		t3, 44	/* baud rate = 81MHz / (16 *44) = 115200 approx */
		sw		t3, UART_SDW_DLL(t0)

		/* 8 bits, 1 stop, no parity, enable tx/rx */
		li		t1, DLS_8BITS
		sw		t1, UART_SDW_LCR(t0)

        j		ra
        nop
        .set reorder
        .end initSerial7325

/*******************************************************************************
*
* set_ra -  to get the current pc from ra register
*
*/
		.ent	set_ra
set_ra:
		j		ra
		nop
		.end	set_ra

#********************************************************
# *  void InstallVector(unsigned long offset,unsigned long isr_addr);
#********************************************************
        .globl  InstallVector
	.ent    InstallVector
InstallVector:
	.set    noreorder
	lui     t1,0x3c1a              	# opcode for lui $k0,IMM
	lui     t2,0x375a   			# opcode for ori $k0,$k0,IMM
	li      t3,0x03400008          	# opcode for jr $k0
	ori     v0,zero,16              # extract upper half
	srlv    v0,a1,v0                # of ISR_ADDR
	or      v0,t1,v0                # create opcode
	ori     v1,zero,0xffff          # extract lower half
	and     v1,a1,v1                # of ISR_ADDR
	or      v1,v1,t2                # create opcode
	li      t0,K1BASE               # store to SDRAM K1 segment
	addu    t0,t0,a0                # add offset to vector table base
	sw      v0,0(t0)                # store: lui $k0,IMM
	sw      v1,4(t0)                # store: ori $k0,$k0,IMM
	sw      t3,8(t0)                # store: jr $k0
	sw      zero,0xc(t0)            # store: nop
	jr      ra
	nop
	.set    reorder
	.end    InstallVector

# Added by Nigel from HDI version
    .globl GetEPC
    .ent GetEPC
GetEPC:
    .set noreorder
    mfc0    v0, C0_EPC              /* read exception pc    */
    jr ra
    nop
    .set reorder
    .end GetEPC

    .globl GetErrEPC
    .ent GetErrEPC
GetErrEPC:
    .set noreorder
    mfc0    v0, C0_ERRPC              /* read error exception pc    */
    jr ra
    nop
    .set reorder
    .end GetErrEPC

    .globl GetECC
    .ent GetECC
GetECC:
    .set noreorder
    mfc0    v0, C0_ECC              /* read error checking  */
    jr ra
    nop
    .set reorder
    .end GetECC

    .globl GetCacheERR
    .ent GetCacheERR
GetCacheERR:
    .set noreorder
    mfc0    v0, C0_CACHEERR              /* read error checking  */
    jr ra
    nop
    .set reorder
    .end GetCacheERR

    .globl GetBadVAddr
    .ent GetBadVAddr
GetBadVAddr:
    .set noreorder
    mfc0    v0, C0_BADVADDR              /* read error checking  */
    jr ra
    nop
    .set reorder
    .end GetBadVAddr

    .globl GetContext
    .ent GetContext
GetContext:
    .set noreorder
    mfc0    v0, C0_CTXT              /* read error checking  */
    jr ra
    nop
    .set reorder
    .end GetContext

    .globl GetTLBL
    .ent GetTLBL
GetTLBL:
    .set noreorder
    mfc0    v0, C0_TLBLO0              /* read error checking  */
    jr ra
    nop
    .set reorder
    .end GetTLBL

    .globl GetTLBH
    .ent GetTLBH
GetTLBH:
    .set noreorder
    mfc0    v0, C0_TLBLO1              /* read error checking  */
    jr ra
    nop
    .set reorder
    .end GetTLBH

#************************************************************************
#*     ReadSR : Read the SR (Status Register)                           *
#*                                                                      *
#*      SYNTAX: unsigned long ReadSR(void);                             *
#*     RETURNS: SR value                                                *
#*                                                                      *
#************************************************************************
LEAF(ReadSR)
        .frame sp,0,ra
        .set    noreorder
        mfc0    v0, C0_SR
        nop
        j       ra
        nop
	.set    reorder
END(ReadSR)

#***********************************************************************
#*     SetSR  : Set the SR (Status Register)
#*
#*      SYNTAX: unsigned long SetSR(unsigned long);
#*     RETURNS: SR value
#*
#***********************************************************************
LEAF(SetSR)
        .frame sp,0,ra
        .set    noreorder
        mfc0    v0, C0_SR
        nop
        mtc0    a0, C0_SR
        nop
        j       ra
        nop
        .set    reorder
END(SetSR)

# end add

.globl wait
.ent wait
.set noreorder
.set at
wait:

    /* Set CPU clock to 1/8th speed: Bits 23:24 = 11 */
	mfc0    a0, $22, 4        # 22,4
	li		a1,0x01800000
	or		a0,a0,a1
	mtc0    a0, $22, 4        # 22,4

    wait
    nop
    j 		ra
    nop

.set noat
.set reorder
.end wait


.globl power_up_mips
.ent power_up_mips
.set noreorder
.set at
power_up_mips:

    /* Set CPU clock to 1/8th speed: Bits 23:24 = 11 */
	mfc0    a0, $22, 4        # 22,4
	li		a1,~0x01800000
	and		a0,a0,a1
	mtc0    a0, $22, 4        # 22,4
    nop
    j 		ra
    nop

.set noat
.set reorder
.end power_up_mips

	.data
	.globl allocp1
	.word _ftext
/*	.word etext */
allocp1: .word  end

