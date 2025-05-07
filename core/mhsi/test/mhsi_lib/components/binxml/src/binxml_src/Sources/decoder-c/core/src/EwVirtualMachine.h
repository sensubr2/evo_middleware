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

/** Virtual Machine
 * @file   EwVirtualMachine.h
 *******************************************************************************/
#ifndef EWVIRTUALMACHINE_H
#define EWVIRTUALMACHINE_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoder.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/
/*******************************************************************************
 * Defines
 *******************************************************************************/
/*******************************************************************************
 *******************************************************************************/
void execute_pc(EwDecoder* pDecoder);
void execute_function_id(EwDecoder* pDecoder, EwU32 function_id);
void execute_type_id(EwDecoder* pDecoder, EwU32 type_id);
void executeOpcode(EwDecoder *pDecoder);
void execute_attr_type_id(EwDecoder* pDecoder, EwU32 type_id);


EwInt	readFUHeader(EwDecoder* pDecoder);
EwChar toForward(EwDecoder* pDecoder);
void root(EwDecoder* pDecoder);
#endif

