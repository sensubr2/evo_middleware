
/* here is a example to do TLB mapping from Virtual to Physical Address */
#define OFFSET_16MBYTES       0x1000000
#define OFFSET_32MBYTES       0x2000000

#define TLBLO_OFFSET_32MBYTES (0x2000000>>(4+2))

   /*********************************************************************
    * Initialize all TLB entries
    *********************************************************************/
	/* Set page size to 16M */	
	mtc0 	zero,C0_PGMASK	
	nop

	/* set all entries to zero. */
	li		t0,0xc0000000
	li		v0,0
	li		v1,32
	li		t4,0
zero_tlb_loop:
	mtc0	t0,C0_TLBHI
	nop
	mtc0	zero,C0_TLBLO0
	nop
	mtc0	zero,C0_TLBLO1
	nop
	mtc0	t4,C0_INX
	nop
	nop
	tlbwi
	nop
	nop
	addi	t0,t0,0x2000
	addi	t4,t4,1
	addi	v0,v0,1
	bne		v0,v1,zero_tlb_loop
	nop


   /*********************************************************************
    * Program TLB entries
    *********************************************************************/	
	li   	t0,0x01ffe000	
	mtc0 	t0,C0_PGMASK	
	nop

	/* setup Entry HI for VPN2. */
    /* 31:13 of Virt addr.      */
	li		t1,(PCI_MEM_WIN_BASE&0xffffe000)
	mtc0 	t1,C0_TLBHI
	nop

	/* set up Entry_LO0 and Entry_LO1 for PFN's. */
	/* noncache, Valid, global, writable.        */
	li		t2,(((CPU2PCI_CPU_PHYS_MEM_WIN_BASE>>(4+2))&0x3fffffc0)|0x17)
	//li		t3,((((CPU2PCI_CPU_PHYS_MEM_WIN_BASE+OFFSET_16MBYTES)>>(4+2))&0x3fffffc0)|0x17)
	mtc0	t2,C0_TLBLO0
	nop

    /* noncache, Valid, global, writable. */
	li		t3,((((CPU2PCI_CPU_PHYS_MEM_WIN_BASE+OFFSET_16MBYTES)>>(4+2))&0x3fffffc0)|0x17)
	mtc0	t3,C0_TLBLO1
	nop

	/* Set up the index register */	
	li   	t4, 0x0	
	mtc0 	t4, C0_INX	
	nop	
	nop	
	tlbwi	

    li      v0,0
    li      v1,16
    
init_tlb_loop:
    li		t6,OFFSET_32MBYTES
    add     t1,t1,t6
    
    li      t6,TLBLO_OFFSET_32MBYTES
    add     t2,t2,t6
    add     t3,t3,t6
    
    li	    t6,1
    add     t4,t4,t6
    
	mtc0 	t1,C0_TLBHI
	nop
	mtc0	t2,C0_TLBLO0
	nop
	mtc0	t3,C0_TLBLO1
	nop
	mtc0 	t4,C0_INX	
	nop
	nop
	
	tlbwi
	nop
	nop

    addi    v0,v0,1
    bne     v0,v1,init_tlb_loop
    nop

init_tlb_loop_end:
