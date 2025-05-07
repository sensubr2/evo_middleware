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
/*******************************************************************************
 *******************************************************************************/
EwU32 get8(EwU8 *p);
EwU32 get16(EwU8 *p);
EwU32 get32(EwU8 *p);
EwU32 get(EwU8 *p,EwU32 a);
EwU32 nextPC32(EwU8** pc);

EwS32 nextPCS8(EwS8** pc);
EwS32 nextPCS16(EwS8** pc);
EwS32 nextPCS32(EwS8** pc);

EwS32 nextPCS(EwS8** pc, EwU32 a);

#define nextPC8(z) (EwU32)(*(*z)++)

#define nextPC16(z) (EwU32)(((*z)++),(((*((*z) - 1))<<8)+*((*z)++)))/** final version, compatible with Zaurus */
#define nextPC(z,a) (EwU32)((a)==1?nextPC8(z):((a)==2?nextPC16(z):nextPC32(z)))
#endif
