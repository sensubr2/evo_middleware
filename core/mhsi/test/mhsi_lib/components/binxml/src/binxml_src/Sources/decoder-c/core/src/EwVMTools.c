/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



#include "EwVMTools.h"
#include "EwDecoder.h"
/*@@GP These slow functions should be converted into macro ?! */

/* Reads a big endian 8 bits word from the address p */
EwU32 get8(EwU8 *p) {
	return *p;
}

/* Reads a big endian 16 bits word from the address p */
EwU32 get16(EwU8 *p) {
	EwU32 a1=get8(p);
	EwU32 a2=get8(p+1);
	return (a1<<8)+a2;
}

/* Reads a big endian 32 bits word from the address p */
EwU32 get32(EwU8 *p) {
	EwU32 a1=get16(p);
	EwU32 a2=get16(p+2);
	return (a1<<16)+a2;
}

/* Reads a big endian a bits word from the address p */
/* a should be 1, 2 or 4 (bytes) */
EwU32 get(EwU8 *p, EwU32 a) {
	if (a==1) return get8(p);
	else if (a==2) return get16(p);
	else return get32(p);
}

/* Reads the next 32 bits big endian word from current PC and increments PC */
EwU32 nextPC32(EwU8 **pc) {
	EwU32 a1=nextPC16(pc);
	EwU32 a2=nextPC16(pc);
	return (a1<<16)+a2;
}


/* Same functions, but SIGNED */

/* Reads the next 8 bits big endian word from current PC and increments PC */
/**/
EwS32 nextPCS8(EwS8 **pc) {
	/*--- this conversion EwS8->EwS32 must save the sign! */
	return *(*pc)++;
}
/**/

/* Reads the next 16 bits big endian word from current PC and increments PC */
/**/
EwS32 nextPCS16(EwS8 **pc) {
	EwS32 a1=nextPCS8(pc);
	EwS32 a2=0x000000ff&nextPCS8(pc);
	return (a1<<8)+a2;
}
/**/

/* Reads the next 32 bits big endian word from current PC and increments PC */
EwS32 nextPCS32(EwS8 **pc) {
	EwS32 a1=nextPCS16(pc);
	EwS32 a2=0x0000ffff&nextPCS16(pc);
	return (a1<<16)+a2;
}

/* Reads the next "a" bits big endian word from current PC and increments PC */
/* a should be 1, 2 or 4 (bytes) */
/**/
EwS32 nextPCS(EwS8 **pc, EwU32 a) {
	if (a==1) return nextPCS8(pc);
	else if (a==2) return nextPCS16(pc);
	else return nextPCS32(pc);
}
