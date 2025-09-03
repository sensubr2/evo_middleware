#include <mips/asm.h>
#include <mips/regdef.h>
#include <mips/r4kc0.h>
#include <mips/prid.h>


#define addr   t0
#define maxaddr t1
#define mask   t2

#define cacheop(kva, n, linesize, op) \
         .set  noreorder;          \
         blez  n, 11f;             \
         addu  maxaddr,kva,n;       \
         subu  mask,linesize,1;    \
         not   mask;               \
         and   addr,kva,mask;      \
         addu  maxaddr,-1;         \
         and   maxaddr,mask;       \
10:      cache op,0(addr);         \
         bne   addr,maxaddr,10b;   \
         addu  addr,linesize;      \
11:      .set  reorder

LEAF(mips_clean_dcache)
         li    a2, 32
         cacheop(a0,a1,a2,Hit_Writeback_Inv_D)
		 nop

         cacheop(a0,a1,a2,Hit_Writeback_Inv_SD)
		 nop
         j     ra
END(mips_clean_dcache)
