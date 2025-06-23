/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.system.promo
 *  File Name           :  PromoEvent.java
 *  Author              :  Mohan T
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.system.promo;

/**
 * <p>
 * <code>PromoEvent</code> Interface provide the information about various
 * events regarding promotional processed in STB.
 * </p>
 */

public interface PromoEvent {
	/**
	 * Mask to check if global promo is updated
	 */
	public final int GLOBAL_PROMO_UPDATED = 0x01;

	/**
	 * Mask to check if EPG promo list is updated
	 */
	public final int EPG_PROMO_LIST_UPDATED = 0x02;

	/**
	 * Mask to check if service specific promo is updated
	 */
	public final int SERVICE_PROMO_UPDATED = 0x04;

	/**
	 * Mask to check if EPG promo poster is acquired
	 */
	public final int EPG_PROMO_POSTER_ACQUIRED = 0x08;

	/**
	 * Get the notification event grouped mask for this update object.
	 * 
	 * @return int -If updated object has any or combination of the following
	 *         masks {@link #GLOBAL_PROMO_UPDATED} /
	 *         {@link #EPG_PROMO_LIST_UPDATED} /
	 *         {@link #EPG_PROMO_POSTER_ACQUIRED} /
	 *         {@link #SERVICE_PROMO_UPDATED}
	 */
	public int getEvent();

	/**
	 * Get the EPG list index for which poster image is acquired Note: This API
	 * will return a valid index only if this updated object has only
	 * EPG_PROMO_POSTER_ACQUIRED event mask set
	 * 
	 * @return int - index of EPG promo list
	 * 
	 */
	public int getPromoIndex();

	/**
	 * Get the list type if this updated object has any of the following event
	 * masks EPG_PROMO_LIST_UPDATED/EPG_PROMO_POSTER_ACQUIRED is/are set .
	 * 
	 * @return byte - {@link EPGPromoList#PROMO_LIST_TYPE_HOME_SCREEN}
	 * 
	 */

	public byte getEPGPromoListType();
}