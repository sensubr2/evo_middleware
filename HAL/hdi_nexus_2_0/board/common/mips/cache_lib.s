/***************************************************************************
 *     Copyright (c) 2009-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
***************************************************************************/

#ifndef __ASSEMBLER__
#define __ASSEMBLER__
#endif

#include "bmips.h"
#include "bmips3300.h"
#include "mips_config.h"

.text        
.word   0xf0f1f2f3      /* signature */

.align 2
/******************************************************************************
 * Function: size_i_cache
 * Arguments: 	None
 * Returns:		v0, v1
 * Description: v0 = i cache size, v1 = I cache line size
 * Trashes:		v0,v1,a0,a1, t7
 *
 *	pseudo code:
 *	
 ******************************************************************************/
         
LEAF(size_i_cache)

	.set    noreorder
	mfc0    a0, CP0_CONFIG1		//.word 0x40048001 /*
        nop
        nop
        
        move	t7, a0

        /* Determine sets per way: IS
         *
         * This field contains the number of sets (i.e., indices) per way of
	 * the instruction cache:
	 * i) 0x0: 64, ii) 0x1: 128, iii) 0x2: 256, iv) 0x3: 512, v) 0x4: 1k
	 * vi) 0x5 - 0x7: Reserved.
	 */
		
        li      a1, CP0_CONFIG1_IS_MASK              	
        and     a0, a0, a1
        li	a1, CP0_CONFIG1_IS_SHIFT              	
        srl     a0, a0, a1
        
        /* sets per way = (64<<IS) */
        
        li	v0, 0x40 	
        sllv    v0, v0, a0             	
        
        /* determine line size 
         * This field contains the line size of the instruction cache:
	 * i) 0x0: No I-cache present, i) 0x3: 16 bytes, ii) 0x4: 32 bytes, iii)
	 * 0x5: 64 bytes, iv) the rest: Reserved.
	 */
        
        move	a0, t7

        li	a1, CP0_CONFIG1_IL_MASK 	
        and	a0, a0, a1
        li	a1, CP0_CONFIG1_IL_SHIFT
        srl	a0, a0, a1	

        beqz     a0, no_i_cache   
        nop  
                              	

        /* line size = 2 ^ (IL+1) */
        
        addi    a0, a0, 1
        li	v1, 1
        sll	v1, v1, a0
        
         
        /* v0 now have sets per way, multiply it by line size now
         * that will give the set size
         */
         
         sll	v0, v0, a0
        
        /* determine set associativity 
         * This field contains the set associativity of the instruction cache.
	 * i) 0x0: Direct mapped, ii) 0x1: 2-way, iii) 0x2: 3-way, iv) 0x3:
	 * 4-way, v) 0x4 - 0x7: Reserved.
	 */
		 
	move	a0, t7
     	
	li	a1, CP0_CONFIG1_IA_MASK 
	and	a0, a0, a1
	li	a1, CP0_CONFIG1_IA_SHIFT
	srl	a0, a0, a1
	addi	a0, a0, 0x1
       
        /* v0 has the set size, multiply it by
         * set associativiy, to get the cache size
         */
		
		
	multu	v0, a0	/*multu is interlocked, so no need to insert nops */                	
        mflo    v0	
     	b	1f
     	nop
        

no_i_cache:
        move    v0, zero              	
        move	v1, zero	        
1:
        jr       ra
        nop
	.set    reorder
       
END(size_i_cache)    

/******************************************************************************
 * Function: size_d_cache
 * Arguments: 	None
 * Returns:		v0, v1
 * Description: v0 = d cache size, v1 = d cache line size
 * Trashes:		v0,v1,a0,a1, t7
 *
 *	pseudo code:
 *	
 ******************************************************************************/
         
LEAF(size_d_cache)

	.set    noreorder
	mfc0    a0, CP0_CONFIG1		//.word 0x40048001 /*
        nop
        nop
        
        move	t7, a0

        /* Determine sets per way: IS
         *
         * This field contains the number of sets (i.e., indices) per way of
	 * the instruction cache:
	 * i) 0x0: 64, ii) 0x1: 128, iii) 0x2: 256, iv) 0x3: 512, v) 0x4: 1k
	 * vi) 0x5 - 0x7: Reserved.
	 */
		
        li      a1, CP0_CONFIG1_DS_MASK              	
        and     a0, a0, a1
        li	a1, CP0_CONFIG1_DS_SHIFT              	
        srl     a0, a0, a1
        
        /* sets per way = (64<<IS) */
        
        li	v0, 0x40 	
        sllv    v0, v0, a0             	
        
        /* determine line size 
         * This field contains the line size of the instruction cache:
	 * i) 0x0: No I-cache present, i) 0x3: 16 bytes, ii) 0x4: 32 bytes, iii)
	 * 0x5: 64 bytes, iv) the rest: Reserved.
	 */
        
        move	a0, t7

        
        li	a1, CP0_CONFIG1_DL_MASK 	
        and	a0, a0, a1
        li	a1, CP0_CONFIG1_DL_SHIFT
        srl	a0, a0, a1	

        beqz    a0, no_d_cache   
        nop  
                                 	
        /* line size = 2 ^ (IL+1) */
        
        addi    a0, a0, 1
        li	v1, 1
        sll	v1, v1, a0
        
        /* v0 now have sets per way, multiply it by line size now
         * that will give the set size
         */
         
         sll	v0, v0, a0
        
        /* determine set associativity 
         * This field contains the set associativity of the instruction cache.
	 * i) 0x0: Direct mapped, ii) 0x1: 2-way, iii) 0x2: 3-way, iv) 0x3:
	 * 4-way, v) 0x4 - 0x7: Reserved.
	 */
		 
	move	a0, t7
     	
	li	a1, CP0_CONFIG1_DA_MASK 
	and	a0, a0, a1
	li	a1, CP0_CONFIG1_DA_SHIFT
	srl		a0, a0, a1
	addi	a0, a0, 0x1
       
        /* v0 has the set size, multiply it by
         * set associativiy, to get the cache size
         */
	multu	v0, a0	/*multu is interlocked, so no need to insert nops */                	
        mflo    v0	
        
        b	1f
        nop
        
no_d_cache:
        move    v0, zero              	
        move	v1, zero	
        
1:	jr       ra
        nop
	.set    reorder
       
END(size_d_cache)        

/******************************************************************************
 * Function: cache_init
 * Arguments: 	None
 * Returns:		None
 * Description: 
 * Trashes:		a0, a1, a2,v0,v1,t0, t1, t2, t7, s0, s4, s5, s6, s7
 *
 *	pseudo code:
 *	
 ******************************************************************************/
	.global	cache_init
	.ent	cache_init
cache_init:
	.set    noreorder

        move    s0, ra

        bal	size_i_cache
        nop
        
        /* move the result in s6,s7  */
        move	s4, v0
        move	s5, v1
        
        bal	size_d_cache
        nop
        
        /* move the result in s6,s7  */
        move	s6, v0
        move	s7, v1
        
        /* Now s4 contains the i-cache size, s5 contains the i-cache line size
         * s6 contains the d-cache size and s7 contains the d-cache line size.
         */
        
        /* initialize TAGLO  */ 
        mtc0    zero, CP0_TAG_LO
        nop
        nop
        
        /* initialize DATALO */
	mtc0	zero, CP0_TAG_LO, 1		/*.word 0x4080E001 */
        nop
        nop
        
        /* Enable Caches before Clearing. If the caches are disabled
         * then the cache operations to clear the cache will be ignored
         */
         
        mfc0    t1, CP0_BRCM_CONFIG0
	nop
	nop
		
        li	t2, (CP0_BRCM_CONFIG0_ICE_MASK | CP0_BRCM_CONFIG0_DCE_MASK)
        or	t1, t1, t2
        mtc0    t1, CP0_BRCM_CONFIG0
        nop
        nop
        
        mfc0    t1, CP0_CONFIG 
	nop
	nop
		
        and     t1, t1, ~CP0_CONFIG_K0_MASK
        or      t1, t1, K0_CACHE_MODE
        mtc0    t1, CP0_CONFIG
	nop
	nop		

		
        /* initialise  instruction cache. */
        li      a0, K0_BASE
        move	a1, s4		/* i-cache size */
        move	a2, s5		/* i-cache line size */
.set push
.set mips3
        cacheop(a0, a1, a2, Index_Store_Tag_I)
.set pop 
        
        /* initialize data cache */
        
        li      a0, K0_BASE
        move	a1, s6		/* d-cache size */
        move	a2, s7		/* d-cache line size */
.set push
.set mips3
        cacheop(a0, a1, a2, Index_Store_Tag_D)
.set pop 
        
        jr       s0
        nop
	.set    reorder
	.end cache_init

/******************************************************************************
 * Function: invalidate_all_i
 * Arguments: 	None
 * Returns:		None
 * Description: Invalidates(Index_Invalidate_I) complete i-cache
 * Trashes:		t0, t1
 *
 *	pseudo code:
 *	
 ******************************************************************************/

	.globl	invalidate_all_i_cache
	.ent	invalidate_all_i_cache
	.set    noreorder
invalidate_all_i_cache:
        
	move	t6, ra
		
	bal		size_i_cache
	nop
		
	li		a0, K0_BASE

.set push
.set mips3
       	cacheop(a0, v0, v1, Index_Invalidate_I)
.set pop 
		
        jr       t6
        nop
	.set    reorder		
	.end	invalidate_all_i_cache

/******************************************************************************
 * Function: clear_all_d
 * Arguments: 	None
 * Returns:		None
 * Description: Clears(Index_Writeback_Inv_D) D-cache
 * Trashes:		t0, t1
 *
 *	pseudo code:
 *	
 ******************************************************************************/

	.globl	mips_clean_dcache
	.ent	mips_clean_dcache
	.set    noreorder
mips_clean_dcache:

	move	t6, ra
		
	bal	size_d_cache
	nop
		
        li      a0, K0_BASE
.set push
.set mips3
        cacheop(a0, v0, v1, Index_Writeback_Inv_D)
.set pop 
		
        jr      t6
        nop
	.set    reorder
	.end	mips_clean_dcache

/******************************************************************************
 * Function: invalidate_d_cache
 * Arguments: 	a0: start address, a1: size in bytes
 * Returns:		
 * Description: Hit Invalidates lines starting from a0.
 * Trashes:		
 *
 *	pseudo code:
 *	
 ******************************************************************************/
	.globl	invalidate_d_cache
	.ent	invalidate_d_cache
	.set    noreorder
invalidate_d_cache:

	/* if the size is zero just return */
	beqz	a1, 3f
	nop

	move	t4, ra

	move	t6, a0
	move	t5, a1

	bal	size_d_cache
	nop		

#if DEBUG_CACHE_LIB == 1
		/* check for alignment */
	addiu	t0, v1, -1		/* get the line size mask in t0 */
	and	t1, t6, t0		/* and it with the address */
	beqz	t1, 2f
	nop
		
	li	a0, 'U'
	bal	_writeasm
	nop
1:		
	b	1b
	nop
#endif				
		
		
2:		
	move	a0, t6
	move	a1, t5
        
.set push
.set mips3
        cacheop(a0, a1, v1, Hit_Invalidate_D)
.set pop 
        
	move	ra, t4		
3:
	jr      ra
        nop
	.set    reorder 		
	.end	invalidate_d_cache

/******************************************************************************
 * Function: clear_d_cache
 * Arguments: 	a0: start address, a1: size in bytes
 * Returns:		
 * Description: Clears (Hit-Writeback-invalidate) an address range of the primary data cache
 * Trashes:		
 *
 *	pseudo code:
 *	
 ******************************************************************************/
	.globl	clear_d_cache
	.ent	clear_d_cache
	.set    noreorder
clear_d_cache:  

	/* if the size is zero just return */
	beqz	a1, 3f
	nop
       
	move	t4, ra

	move	t6, a0
	move	t5, a1

	bal	size_d_cache
	nop		

#if DEBUG_CACHE_LIB == 1
	/* check for alignment */
	addiu	t0, v1, -1		/* get the line size mask in t0 */
	and	t1, t6, t0		/* and it with the address */
	beqz	t1, 2f
	nop
		
	li	a0, 'U'
	bal	_writeasm
	nop
1:		
	b	1b
	nop
#endif				
2:		
	move	a0, t6
	move	a1, t5
        
.set push
.set mips3
        cacheop(a0, a1, v1, Hit_Writeback_Inv_D)
.set pop 
        
	move	ra, t4		
3:		
	jr      ra
        nop
	.set    reorder 
	.end	clear_d_cache

/******************************************************************************
 * Function: flush_d_cache:Flushes (Hit-Writeback) an address range of the primary data cache
 * Arguments: 	a0: address to flush, a1: number of bytes
 * Returns:		
 * Description: 
 * Trashes:		
 *
 *	pseudo code:
 *	
 ******************************************************************************/
	.globl	flush_d_cache
	.ent	flush_d_cache
flush_d_cache:  
	.set    noreorder

	/* if the size is zero just return */
	beqz	a1, 3f
	nop

	move	t4, ra

	move	t6, a0
	move	t5, a1

	bal	size_d_cache
	nop		

#if DEBUG_CACHE_LIB == 1
	/* check for alignment */
	addiu	t0, v1, -1		/* get the line size mask in t0 */
	and	t1, t6, t0		/* and it with the address */
	beqz	t1, 2f
	nop
		
	li	a0, 'U'
	bal	_writeasm
	nop
1:		
	b	1b
	nop
#endif				
2:				
	move	a0, t6
	move	a1, t5
        
.set push
.set mips3
        cacheop(a0, a1, v1, Hit_Writeback_D)
.set pop 
        
	move	ra, t4
3:		
	jr      ra
        nop
	.set    reorder 		
	.end	flush_d_cache

/******************************************************************************
 * Function: disable_cache()
 * Arguments: 	None
 * Returns:	None
 * Description: 
 * Trashes:	t1, s0
 *
 *	pseudo code:
 *	
 ******************************************************************************/
  
	.global	disable_cache
	.ent	disable_cache
	.set    noreorder
disable_cache:

        move    s0, ra

        mfc0    t1, CP0_CONFIG 
	nop
	nop
		
        and     t1, t1, ~CP0_CONFIG_K0_MASK
        or      t1, t1, K0_UNCACHED
        mtc0    t1, CP0_CONFIG
	nop
	nop		
         
        jr       s0
        nop
	.set    reorder
	.end disable_cache

.word   0xf0f1f2f4      /* signature */

