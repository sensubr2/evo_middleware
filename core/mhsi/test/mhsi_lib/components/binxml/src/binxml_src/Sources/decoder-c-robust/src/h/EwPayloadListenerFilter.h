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

/** PayloadListener Filter
 * @file   EwPayloadListenerFilter.h
 *******************************************************************************/
#ifndef EWPAYLOADLISTENERFILTER_H
#define EWPAYLOADLISTENERFILTER_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderPayloadListener.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Functions
 *******************************************************************************/

typedef void* EwFilterHandler;

EwDecoderPayloadListener* getFilterTargetPayloadListener(EwFilterHandler hFilter);
EwInt setFilterTargetPayloadListener(EwFilterHandler hFilter, EwDecoderPayloadListener *pNewPL);
#endif

