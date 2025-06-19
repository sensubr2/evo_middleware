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
 *  Task/Module Name    :  com.nds.core.epg.system.promo                        *
 *  File Name           :  EPGPromoImpl.java                                    *
 *  Author              :  Nitin Soni                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with EPG Promo                     *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */
//[FEATURE_PROMO_EX_SUPPORT_START]//
package com.nds.core.epg.system.promo;

import java.net.MalformedURLException;
import java.net.URL;

import com.nds.epg.system.promo.PromoException;
import com.nds.epg.system.promo.EPGPromo;

/**
 * <p>
 * <code>EPGPromoImpl</code> is the implementation of EPG Promo interface, which
 * should be displayed by EPG on any specific screen. This information includes
 * portal URL and Image Path.
 * </p>
 * 
 */
public class EPGPromoImpl implements EPGPromo {

	private String epgPromoPortalURL;

	private String epgPromoPosterPath;

	private int epgPromoIndex;

	private int epgPromoPosterError;

	private byte epgPromoType;

	private static final int POSTER_IMAGE_AVAILABLE = 0;
	private static final int POSTER_IMAGE_URL_NOT_AVAILABLE = 1;
	private static final int POSTER_IMAGE_NOT_DOWNLOADED = 2;

	protected EPGPromoImpl() {
		epgPromoType = -1;
		epgPromoIndex = -1;
		epgPromoPortalURL = null;
		epgPromoPosterPath = null;
		epgPromoPosterError = -1;
	}

	protected EPGPromoImpl(final byte type, final int index, final String portalURL,
			final String posterPath, final int posterError) {
		epgPromoType = type;
		epgPromoIndex = index;
		epgPromoPortalURL = portalURL;
		epgPromoPosterPath = posterPath;
		epgPromoPosterError = posterError;
	}

	/**
	 * Method is used to get the EPG Promo Type of this promo.
	 * 
	 * @return int promoType{@link com.nds.epg.system.promo.EPGPromoList}
	 */
	public byte getPromoType() {
		return epgPromoType;
	}

	/**
	 * Method is used to get the Index of this EPG Promo.
	 * 
	 * @return int promoIndex
	 */
	public int getPromoIndex() {
		return epgPromoIndex;
	}

	/**
	 * Method is used to get the portal URL of EPG Promo. The URL is given to
	 * the application only if STB has received this information from the
	 * broadcaster.
	 * 
	 * @return URL{@link java.net.URL}
	 * @throws PromoException
	 *             PromoException.URL_NOT_FOUND
	 *             {@link com.nds.epg.system.promo.PromoException} If STB
	 *             doesn't has this URL information.
	 */
	public URL getPromoPortalURL() throws PromoException {
		URL url = null;
		if (epgPromoPortalURL == null) {
			throw new PromoException(PromoException.URL_NOT_FOUND);
		} else {
			try {
				url = new URL(epgPromoPortalURL);
			} catch (MalformedURLException e) {
				e.printStackTrace();
				url = null;
			}
		}

		return url;
	}

	/**
	 * Method is used to get the poster path of EPG Promo. The Path is given to
	 * the application only if STB has received this information from the
	 * broadcaster and image has been downloaded.
	 * 
	 * @return string{@link java.net.URL}
	 * @throws PromoException
	 *             PromoException.POSTER_NOT_FOUND
	 *             {@link com.nds.epg.system.promo.PromoException} If STB
	 *             doesn't has this Poster imformation.
	 *             PromoException.POSTER_NOT_DOWNLOADED
	 *             {@link com.nds.epg.system.promo.PromoException} If Poster yet
	 *             to be downloaded.
	 */
	public String getPromoPosterPath() throws PromoException {

		if (epgPromoPosterError == this.POSTER_IMAGE_URL_NOT_AVAILABLE) {
			throw new PromoException(PromoException.POSTER_NOT_FOUND);
		} else if (epgPromoPosterError == this.POSTER_IMAGE_NOT_DOWNLOADED) {
			throw new PromoException(PromoException.POSTER_NOT_DOWNLOADED);
		}

		return epgPromoPosterPath;
	}

}
//[FEATURE_PROMO_EX_SUPPORT_END]//
