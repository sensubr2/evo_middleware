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
 * @file   EwPayloadListenerFilter.c
 *******************************************************************************/

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderInterface.h"
#include "EwDecoderPayloadListener.h"
#include "EwPayloadListenerFilter.h"
#include "EwPayloadListenerFilterImpl.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Functions
 *******************************************************************************/

EwDecoderPayloadListener* getFilterTargetPayloadListener(EwFilterHandler hFilter){
	if(hFilter)
		return ((EwPayloadListenerFilter*)hFilter)->pTargetPayloadListener;
	return EW_NULL;
}

EwInt setFilterTargetPayloadListener(EwFilterHandler hFilter, EwDecoderPayloadListener *pNewPL){
	if(hFilter){
		((EwPayloadListenerFilter*)hFilter)->pTargetPayloadListener = pNewPL;
		return EW_OK;
	}
	return EW_NULL;
}


