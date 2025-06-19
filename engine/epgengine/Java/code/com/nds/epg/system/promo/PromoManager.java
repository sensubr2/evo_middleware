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
 *  File Name           :  PromoManager.java
 *  Author              :  Mohan T
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.system.promo;

import java.net.URL;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.appbase.InvalidLocatorException;
//[FEATURE_PROMO_EX_SUPPORT_START]//
import com.nds.core.epg.system.promo.PromoManagerImpl;

//[FEATURE_PROMO_EX_SUPPORT_END]//

/**
 * <code>PromoManager</code> Class to access all Promotional Information. It is
 * a singleton class.
 */
public abstract class PromoManager {

	//[FEATURE_PROMO_EX_SUPPORT_START]//
	/**
	 * Instance of Promo Manager.
	 */
	private static PromoManager _instance = new PromoManagerImpl();

	private static final boolean featureEnabled = true;

	//[FEATURE_PROMO_EX_SUPPORT_END]//

	/**
	 * Method to get a instance of the PromoManager.
	 * 
	 * @return Instance of PromoManager object.
	 */
	public static PromoManager getInstance() {
		//[FEATURE_PROMO_EX_SUPPORT_START]//
		if (featureEnabled) {
			return _instance;
		} else
		//[FEATURE_PROMO_EX_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_PROMO_EX_SUPPORT);
		}
	}

	/**
	 * API to add listener for Promo events. Application shall register a
	 * listener to get callback for any update in the promotional information.
	 * 
	 * @param PromoListener
	 *            {@link com.nds.epg.system.promo.PromoListener}
	 * @throws IllegalArgumentException
	 *             : if listener is null.
	 */

	public abstract void addPromoListener(PromoListener listener)
			throws IllegalArgumentException;

	/**
	 * API to remove listener for Promo events. Application can de-register the
	 * PromoListener.
	 * 
	 * @param PromoListener
	 *            {@link com.nds.epg.system.promo.PromoListener}
	 * @throws IllegalArgumentException
	 *             : If listener is null.
	 */
	public abstract void removePromoListener(PromoListener listener)
			throws IllegalArgumentException;

	/**
	 * Get the URL of interactive portal. The URL is given to the application
	 * only if STB has received this information from the broadcaster.
	 * 
	 * @return URL{@link java.net.URL}
	 * @throws PromoException
	 *             PromoException.URL_NOT_FOUND
	 *             {@link com.nds.epg.system.promo.PromoException} If STB
	 *             doesn't has this URL information.
	 */

	public abstract URL getIPortalURL() throws PromoException;

	/**
	 * Get the promo list which contains information (poster and portal paths)
	 * of all the promos which are displayed in any of the application screen.<br>
	 * Note: The first object in the list will refer to the first promo in the
	 * EPG promo list, second object refers to second promo , third object to
	 * third promo contd. till the last object refers to last promo in EPG promo
	 * list.
	 * 
	 * @param promoListType
	 *            {@link com.nds.epg.system.promo.EPGPromoList#PROMO_LIST_TYPE_HOME_SCREEN}
	 * @return EPGPromoList {@link com.nds.epg.system.promo.EPGPromoList}
	 * @throws PromoException
	 *             :
	 *             {@link com.nds.epg.system.promo.PromoException#LIST_NOT_FOUND}
	 *             If STB doesn't has queried promo list.
	 * 
	 * @throws IllegalArgumentException
	 *             : if promoListType is invalid.i.e. other than
	 *             {@link com.nds.epg.system.promo.EPGPromoList#PROMO_LIST_TYPE_HOME_SCREEN}
	 */

	public abstract EPGPromoList getEPGPromoList(byte promoListType)
			throws IllegalArgumentException, PromoException;

	/**
	 * Get the URL of service specific portal. The URL is given to the
	 * application only if STB has received this information from the
	 * broadcaster for the given service. Note: This API returns null if URL is
	 * not available for the given service
	 * 
	 * @param ServiceLocator
	 *            servLoc
	 * @return URL{@link java.net.URL}
	 * @throws InvalidLocatorException
	 *             {@link com.nds.epg.appbase.InvalidLocatorException} if
	 *             Locator{@link com.nds.core.util.Locator} is NULL or Locator
	 *             Type does not represents valid DVB Service
	 * @throws IllegalArgumentException
	 *             : if Service locator object is null.
	 */

	public abstract URL getServicePromoURL(ServiceLocator servLoc)
			throws InvalidLocatorException, IllegalArgumentException;

}
