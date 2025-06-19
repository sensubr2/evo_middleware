/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  NDS Core EPG Engine                                  *
 *  Task/Module Name    :  com.nds.epg.system.promo                             *
 *  File Name           :  EPGPromoList.java                                    *
 *  Author              :  Nitin Soni                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with EPG Promo List                *
 *                      :                                                       *
 ****************************************************************************** */

package com.nds.epg.system.promo;

import com.nds.core.util.List;

/**
 * <p>
 * <code>EPGPromoList</code> is the basic list interface to get list of EPG
 * Screen Promos.
 * </p>
 * 
 */
public interface EPGPromoList extends List {
	/**
	 * Constant for promo list type none.
	 */
	public static final byte PROMO_LIST_TYPE_NONE = 0x00;

	/**
	 * Constant for promo list type HOME SCREEN.
	 */
	public static final byte PROMO_LIST_TYPE_HOME_SCREEN = 0x01;
}
