#include <asm/asm.h>
#include <asm/regdef.h>
#include <asm/mipsregs.h>
/***************************************************************************/
/*                                                                         */
/*  MIPSCall                                                               */
/*                                                                         */
/*  This function generates the correct parameter interface for calls from */
/*  QCTools which previously assumed a 68K style stack frame.              */
/*                                                                         */
/***************************************************************************/

	.globl MIPSCall
	.ent MIPSCall
MIPSCall:
	subu $29, 256
	sw   $31,0xfc($29)
	move $25,$4
	move $9,$5
	la   $10,0($29)
	move $11,$0
1:
	lw   $2,($9)
	sw   $2,($10)
	addu $9,4
	addu $10,4
	addu $11,1
	bltu $11,60,1b
	lw   $4,0x00($5)
	lw   $6,0x08($5)
	lw   $7,0x0c($5)
	lw   $5,0x04($5)
	jal  $25
	nop
	lw   $31,0xfc($29)
	j    $31
	addu $29,0x100
.end MIPSCall

