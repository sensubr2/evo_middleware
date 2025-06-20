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
 *  File Name           :  EPGPromo.java                                        *
 *  Author              :  Nitin Soni                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with EPG Promo List                *
 *                      :                                                       *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.system.promo;

import java.net.URL;

/**
 * <p>
 * <code>EPGPromo</code> is the Interface which provides the promo information
 * which should be displayed by EPG on any specific screen. This information
 * includes portal URL ,Image Path etc.
 * </p>
 *
 */
public interface EPGPromo {

	/**
	 * Method is used to get the EPG Promo list Type for this EPG promo object.
	 *
	 * @return byte promoType.
	 *         {@link com.nds.epg.system.promo.EPGPromoList#PROMO_LIST_TYPE_HOME_SCREEN}
	 *         or
	 *         {@link com.nds.epg.system.promo.EPGPromoList#PROMO_LIST_TYPE_NONE}
	 *         .
	 */
	public byte getPromoType();

	/**
	 * Method is used to get the Index of this EPG Promo (Position of the poster
	 * on Screen).
	 *
	 * @return int promoIndex.
	 */
	public int getPromoIndex();

	/**
	 * Method is used to get the portal URL of EPG Promo. The URL is given to
	 * the application only if STB has received this information from the
	 * broadcaster.
	 *
	 * @return URL{@link java.net.URL}
	 * @throws PromoException
	 *             {@link com.nds.epg.system.promo.PromoException#URL_NOT_FOUND}
	 *             If STB doesn't has this URL information.
	 */
	public URL getPromoPortalURL() throws PromoException;

	/**
	 * Method is used to get the poster path of EPG Promo. The Path is given to
	 * the application only if STB has received this information from the
	 * broadcaster and image has been downloaded.
	 *
	 * @return String : which contains poster path.
	 * @throws PromoException
	 *             {@link com.nds.epg.system.promo.PromoException#POSTER_NOT_FOUND}
	 *             If STB doesn't has this Poster information.
	 *             {@link com.nds.epg.system.promo.PromoException#POSTER_NOT_DOWNLOADED}
	 *             If Poster yet to be downloaded.
	 */
	public String getPromoPosterPath() throws PromoException;

}
