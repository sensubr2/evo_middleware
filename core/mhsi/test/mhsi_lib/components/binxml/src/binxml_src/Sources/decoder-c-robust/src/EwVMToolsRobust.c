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
#include "EwPrimitives.h"

EwU32 ewget8(EwPBD *pPBD, EwU8 *p) {
	if(pPBD->pStart <= p && p < pPBD->pEnd)
		return  *p;
	else{
		pPBD->iNbPBDErrors++;
		return 0x0;
	}
}

EwU32 ewget16(EwPBD *pPBD, EwU8 *p) {
	EwU32 a1=ewget8(pPBD, p);
	EwU32 a2=ewget8(pPBD, p+1);
	return (a1<<8)+a2;
}

EwU32 ewget32(EwPBD *pPBD, EwU8 *p) {
	EwU32 a1=ewget16(pPBD, p);
	EwU32 a2=ewget16(pPBD, p+2);
	return (a1<<16)+a2;
}

EwU32 get(EwPBD *pPBD, EwU8 *p, EwU32 a) {
	if (a==1) return ewget8(pPBD, p);
	else if (a==2) return ewget16(pPBD, p);
	else return ewget32(pPBD, p);
}

EwU32 nextPC32(EwPBD *pPBD, EwU8 **pc) {
	EwU32 a1=nextPC16(pPBD, pc);
	EwU32 a2=nextPC16(pPBD, pc);
	return (a1<<16)+a2;
}

EwS32 nextPCS8(EwPBD *pPBD, EwS8 **pc) {
	return *(*pc)++;
}

EwS32 nextPCS16(EwPBD *pPBD, EwS8 **pc) {
	EwS32 a1=nextPCS8(pPBD, pc);
	EwS32 a2=0x000000ff&nextPCS8(pPBD, pc);
	return (a1<<8)+a2;
}

EwS32 nextPCS32(EwPBD *pPBD, EwS8 **pc) {
	EwS32 a1=nextPCS16(pPBD, pc);
	EwS32 a2=0x0000ffff&nextPCS16(pPBD, pc);
	return (a1<<16)+a2;
}

EwS32 nextPCS(EwPBD *pPBD, EwS8 **pc, EwU32 a) {
	if (a==1) return nextPCS8(pPBD, pc);
	else if (a==2) return nextPCS16(pPBD, pc);
	else return nextPCS32(pPBD, pc);
}

EwU32 nextPC8(EwPBD *pPBD,EwU8 **pc){
	return (EwU32)ewget8(pPBD, (*pc)++);
}

EwU32 nextPC16(EwPBD *pPBD,EwU8** z){
	EwU32 a1=nextPC8(pPBD, z);
	EwU32 a2=0x000000ff&nextPC8(pPBD, z);
	return (a1<<8)+a2;
}

EwU32 nextPCN(EwPBD *pPBD, EwU8 **pc, EwU32 a, EwU32 step) {
	if(step > 1)
		*pc = (*pc) + (step - 1)*a;
	else
		if(step < 1) 
			return 0;
	if (a==1) return nextPC8(pPBD, pc);
	else if (a==2) return nextPC16(pPBD, pc);
	else return nextPC32(pPBD, pc);
}

