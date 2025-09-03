/*************************************************************
*
* File: cpu_a.s
*
* uC/OS Real-time multitasking kernel for the MIPS processor.
* Low-level routines.
*
* Written by Phil Bunce (pjb@carmel.com).
* Based on the ARM implementaion by Marco Graziano (marcog@crl.com).
*/
#include "ucos710a.h"		/* defined at nds/kernel/code */

#if 0
*	Functions defined in this module:
*
*	void IRQTrap(void)		/* IRQ trap wrapper */
*	void OSDisableInt(void)		/* disable interrupts when in SVC */
*	void OSEnableInt(void)		/* enable interrupts when in SVC */
*	void OSCtxSw(void)		/* context switch */
*	void OSStartHighRdy(void)	/* start highest priority task */
#endif

	.extern OSTCBCur,4
	.extern OSTCBHighRdy,4
	.extern OSIntNesting, 1
	.extern OSLockNesting, 1
	.extern OSRdyGrp, 2
	.extern OSRdyTbl, 4                        
	.extern OSRunning, 4                        

	.extern  OSUnMapTbl     /* C declared variables not placed in short segment     */
	.extern  OSTCBPrioTbl                        
/*************************************************************
*	IRQTrap - IRQ trap handler
*
*	Wrapper to service the trap and call a high-level handler.
*/
	.globl IRQTrap
	.ent IRQTrap
	.set noat
IRQTrap:
	# At this points IRQs are disabled, so we know that the EPC
	# register will not be trashed by another interrupt.
	# save all registers
	subu	sp,T_SIZE*4
	sw	AT,T_AT*4(sp)
	.set at
	sw	v0,T_V0*4(sp) ; sw	v1,T_V1*4(sp)
	sw	a0,T_A0*4(sp) ; sw	a1,T_A1*4(sp)
	sw	a2,T_A2*4(sp) ; sw	a3,T_A3*4(sp)
	sw	t0,T_T0*4(sp) ; sw	t1,T_T1*4(sp)
	sw	t2,T_T2*4(sp) ; sw	t3,T_T3*4(sp)
	sw	t4,T_T4*4(sp) ; sw	t5,T_T5*4(sp)
	sw	t6,T_T6*4(sp) ; sw	t7,T_T7*4(sp)
	sw	t8,T_T8*4(sp) ; sw	t9,T_T9*4(sp)
	sw	s0,T_S0*4(sp) ; sw	s1,T_S1*4(sp)
	sw	s2,T_S2*4(sp) ; sw	s3,T_S3*4(sp)
	sw	s4,T_S4*4(sp) ; sw	s5,T_S5*4(sp)
	sw	s6,T_S6*4(sp) ; sw	s7,T_S7*4(sp)
	sw	s8,T_S8*4(sp) ; sw	ra,T_RA*4(sp)

	# Grab the stack pointer and adjust to previous context
	move t0, sp
	addu t0, T_SIZE*4
	sw   t0,T_SPARE*4(sp)

	mfhi	t0
	sw	t0,T_HI*4(sp)
	mflo	t0
	sw	t0,T_LO*4(sp)

	# save SR so we can restore it properly
	# put the current value in a1 in order to
	# pass its value to the high-level handler
	.set noreorder
	mfc0	a1,C0_SR
	ssnop
	ssnop
	sw	a1,T_SR*4(sp)

        # push EPC to allow nested interrupts
	mfc0	t0,C0_EPC
	ssnop
	ssnop
	sw	t0,T_ADDR*4(sp)

	# pass cause to high-level handler
	mfc0	a0,C0_CAUSE
	ssnop
	ssnop

 # pass software interrupt argument
	move	a2,v0

 # pass register save area
	move a3, sp

 # call high-level handler
	subu	sp,24
	jal	DispatchIRQ
	nop
	addu	sp,24
	.set reorder

#ifdef DIAG_ON
	move	s0,v0
	subu	sp,24
	li	a0,0x54		# T
	jal	wrdiagc
	addu	sp,24
	move	v0,s0
#endif

	# restore SR because it may have been changed by the
	# high-level handler. This also disables ints.
	.set noreorder
	lw	t0,T_SR*4(sp)
	or	t0,0x00000002		#or	t0,SR_EXL
	nop
	mtc0	t0,C0_SR
	ssnop
	ssnop
	ssnop
	ssnop
	ssnop
	.set reorder

	# The high-level handler dispatches the IRQ to the proper
	# user defined ISR and returns 1 if pre-emption is needed

	beq	v0,zero,intr_exit		# brif no preemption required
	nop

	lbu  t4,OSIntNesting        /* Decrement nesting level, if 0 and scheduling is  */
	lbu  t5,OSLockNesting       /* enabled then check for pre-emptive context swtch */
	subu t4,t4,1                
	sb   t4,OSIntNesting
	or   t4,t4,t5
	bne  t4,zero,intr_exit        /* otherwise exit                                   */
	nop

	lw   t4, OSRunning
	beq  t4, zero, intr_exit	# OS not start, no switching
	nop

	/* The following code section implements priority checking as _OSIntExit, if a  */
	/* context switch is required then flow will branch to routine, preempt         */

	/* Additional note - this section was first written with k0,k1 but these are    */
	/* destroyed by XVW, so use saved temporaries instead                           */

#if 0
	lbu  t4,OSRdyGrp
	la   t5,OSUnMapTbl
	addu t4,t4,t5
	lbu  t4,(t4)
	la   t1,OSRdyTbl

	sll  t0,t4,3
	addu t1,t1,t4
	lbu  t1,(t1)
	nop
	addu t1,t1,t5
	lbu  t1,(t1)
	nop
	addu t0,t0,t1
	mul  t0,t0,4
	la   t1,OSTCBPrioTbl
	addu t0,t0,t1
	lw   t0,(t0)
	lw   t1,OSTCBCur
	sw   t0,OSTCBHighRdy
	beq  t0,t1,intr_exit
	nop
#else
	/*	if ((OSRdyGrp & 0xff) == 0)
			OSIntExitY = OSUnMapTbl[((OSRdyGrp & 0xff00) >> 8)] +8;
		else
			OSIntExitY = OSUnMapTbl[(OSRdyGrp & 0xff)];
	*/
	lhu		t4, OSRdyGrp
	li		t3, 0xff
	and		t5, t4, t3
	bnez	t5, 1f
	nop

	li		t3, 0xff00
	and		t4, t4, t3
	srl		t4, t4, 8
	la		t5, OSUnMapTbl
	addu	t4, t4, t5
	lbu		t4, (t4)
	nop
	addiu	t4, t4, 8
	j		2f
1:
	and		t4, t4, 0xff
	la		t5, OSUnMapTbl
	addu	t4, t4, t5
	lbu		t4, (t4)

2:
	/*	OSIntExitY is in t4
		if ((OSRdyTbl[OSIntExitY] & 0xff) == 0)
			OSTCBHighRdy = OSTCBPrioTbl[(OSIntExitY << 4) + OSUnMapTbl[((OSRdyTbl[OSIntExitY] & 0xff00)>> 8)] +8];
		else
			OSTCBHighRdy = OSTCBPrioTbl[(OSIntExitY << 4) + OSUnMapTbl[((OSRdyTbl[OSIntExitY]& 0xff)]];
	*/

	move	t5, t4
	sll		t5, t5, 1		/* OSRdyTbl is UHSORT[] */
	la		t1, OSRdyTbl
	addu	t1,	t1, t5
	lhu		t1, (t1)
	li		t3, 0xff
	and		t5, t1, t3
	bnez	t5, 1f
	nop

	/* OSRdyTbl[OSIntExitY] is in t1 */
	li		t3, 0xff00
	and		t1, t1, t3
	srl		t1, t1, 8
	la		t5, OSUnMapTbl
	addu	t5,	t5, t1
	lbu		t5, (t5)		/* t5= OSUnMapTbl[((OSRdyTbl[OSIntExitY] & 0xff00)>> 8)] */
	nop
	addiu	t5, t5, 8		/* t5 = OSUnMapTbl[((OSRdyTbl[OSIntExitY] & 0xff00)>> 8)] +8 */
	sll		t4, t4,	4		/* OSIntExitY << 4 */
	addu	t4, t4, t5		/* t4 = (OSIntExitY << 4) + OSUnMapTbl[((OSRdyTbl[OSIntExitY] & 0xff00)>> 8)] +8 */
	sll		t4, t4, 2
	la		t1, OSTCBPrioTbl
	addu	t0, t4, t1
	lw		t0, (t0)
	j		2f
1:
	li		t3, 0xff
	and		t1, t1, t3		/* t1 = OSRdyTbl[OSIntExitY]& 0xff */
	la		t5, OSUnMapTbl
	addu	t5,	t5, t1
	lbu		t5, (t5)
	nop
	sll		t4, t4,	4		/* OSIntExitY << 4 */
	addu	t4, t4, t5
	sll		t4, t4, 2
	la		t1, OSTCBPrioTbl
	addu	t0, t4, t1
	lw		t0, (t0)
	
2:
	lw		t1, OSTCBCur
	sw		t0, OSTCBHighRdy
	beq		t0, t1, intr_exit
	nop

#endif

	# context switch required
#ifdef DIAG_ON
	subu	sp,24
	li	a0,0x53		# S
	jal	wrdiagc
	addu	sp,24
#endif


	# Get current task TCB address
	# and save sp in the TCB
	lw	t0, OSTCBCur		# get TCB addr
	sw	sp, (t0)		# store sp in preempted tasks's TCB

	# Get highest priority task TCB address
	lw	t0, OSTCBHighRdy	# get TCB addr
	lw	sp, (t0)		# get new task's stack pointer
	sw	t0, OSTCBCur		# set new current task TCB address


intr_exit:	# restore registers
	# restore SR of new active task
	.set noreorder
	lw	t0,T_SR*4(sp)
	or	t0,0x00000002		#or	t0,SR_EXL
	nop
	mtc0	t0,C0_SR
	ssnop
	ssnop
	ssnop
	ssnop
	ssnop
	.set reorder
	
	lw	t0,T_HI*4(sp)
	mthi	t0
	lw	t0,T_LO*4(sp)
	mtlo	t0
	lw	v1,T_V1*4(sp) ; lw	a0,T_A0*4(sp)
	lw	a1,T_A1*4(sp) ; lw	a2,T_A2*4(sp)
	lw	a3,T_A3*4(sp) ; lw	t0,T_T0*4(sp)
	lw	t1,T_T1*4(sp) ; lw	t2,T_T2*4(sp)
	lw	t3,T_T3*4(sp) ; lw	t4,T_T4*4(sp)
	lw	t5,T_T5*4(sp) ; lw	t6,T_T6*4(sp)
	lw	t7,T_T7*4(sp) ; lw	t8,T_T8*4(sp)
	lw	t9,T_T9*4(sp) ; lw	s0,T_S0*4(sp)
	lw	s1,T_S1*4(sp) ; lw	s2,T_S2*4(sp)
	lw	s3,T_S3*4(sp) ; lw	s4,T_S4*4(sp)
	lw	s5,T_S5*4(sp) ; lw	s6,T_S6*4(sp)
	lw	s7,T_S7*4(sp) ; lw	s8,T_S8*4(sp)
	lw	ra,T_RA*4(sp) ; lw	v0,T_V0*4(sp)
	.set noat
	lw	AT,T_AT*4(sp)

	# return to the interrupted thread
	.set noreorder
	lw	k0,T_ADDR*4(sp)
	addu	sp,T_SIZE*4

#    srl a0,k0,16
#	la AT, LED_OUT
#	jal AT
#	nop

#if 0
	j	k0
	rfe
#else
	mtc0 k0, C0_EPC
	mtc0 k0, C0_ERRPC
	ssnop
	ssnop
	ssnop
	ssnop
	eret
#endif
	.set reorder
	.set at
	.end IRQTrap


