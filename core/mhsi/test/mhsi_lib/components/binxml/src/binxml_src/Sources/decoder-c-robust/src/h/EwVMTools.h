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



/** Virtual Machine Tools
 * @file   EwVMTools.h
 *******************************************************************************/
#ifndef EWVMTOOLS_H
#define EWVMTOOLS_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwPBD.h"
/*******************************************************************************
 *******************************************************************************/
#ifdef __ROBUSTNESS__

EwU32 ewget8(EwPBD *pPBD, EwU8 *p);

EwU32 ewget16(EwPBD *pPBD, EwU8 *p);

EwU32 ewget32(EwPBD *pPBD, EwU8 *p);

EwU32 get(EwPBD *pPBD, EwU8 *p,EwU32 a);
EwU32 nextPC32(EwPBD *pPBD, EwU8** pc);


EwS32 nextPCS8(EwPBD *pPBD, EwS8** pc);

EwS32 nextPCS16(EwPBD *pPBD, EwS8** pc);
EwS32 nextPCS32(EwPBD *pPBD, EwS8** pc);
EwS32 nextPCS(EwPBD *pPBD, EwS8** pc, EwU32 a);
EwU32 nextPC8(EwPBD *pPBD,EwU8 **pc);
EwU32 nextPC16(EwPBD *pPBD,EwU8** z);
#define nextPC(pPBD, z, a) (EwU32)((a)==1?nextPC8(pPBD, z):((a)==2?nextPC16(pPBD, z):nextPC32(pPBD, z)))
EwU32 nextPCN(EwPBD *pPBD, EwU8 **pc, EwU32 a, EwU32 step);


#else

EwU32 get8_fct(EwU8 *p);
EwU32 get16_fct(EwU8 *p);
EwU32 get32_fct(EwU8 *p);
EwU32 get_fct(EwU8 *p,EwU32 a);
EwU32 nextPC32_fct(EwU8** pc);
EwS32 nextPCS8_fct(EwS8** pc);
EwS32 nextPCS16_fct(EwS8** pc);
EwS32 nextPCS32_fct(EwS8** pc);
EwS32 nextPCS_fct(EwS8** pc, EwU32 a);

#define ewget8(fake, p) get8_fct(p)
#define ewget16(fake, p) get16_fct(p)
#define ewget32(fake, p) get32_fct(p)
#define get(fake, p, a) get_fct(p, a)
#define nextPC32(fake, pc) nextPC32_fct(pc)
#define nextPCS8(fake, pc) nextPCS8_fct(pc)
#define nextPCS16(fake, pc) nextPCS16_fct(pc)
#define nextPCS32(fake, pc) nextPCS32_fct(pc)
#define nextPCS(fake, pc, a) nextPCS_fct(pc, a)


#define nextPC8(fake, z) (EwU32)(*(*z)++)

#define nextPC16(fake, z) (EwU32)(((*z)++),(((*((*z) - 1))<<8)+*((*z)++)))
#define nextPC(fake, z,a) (EwU32)((a)==1?nextPC8(fake, z):((a)==2?nextPC16(fake, z):nextPC32(fake, z)))
EwU32 nextPCN(EwPBD *pPBD, EwU8 **pc, EwU32 a, EwU32 step);

#endif

#endif
