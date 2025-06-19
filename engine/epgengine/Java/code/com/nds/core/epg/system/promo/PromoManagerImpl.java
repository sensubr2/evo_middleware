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
 *  Task/Module Name    :  com.nds.core.epg.system.promo
 *  File Name           :  PromoManagerImpl
 *  Author              :  Mohan T
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_PROMO_EX_SUPPORT_START]//
package com.nds.core.epg.system.promo;

import java.net.MalformedURLException;
import java.net.URL;
import java.util.Vector;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.promo.EPGPromoList;
import com.nds.epg.system.promo.PromoException;
import com.nds.epg.system.promo.PromoListener;
import com.nds.epg.system.promo.PromoManager;



public class PromoManagerImpl extends PromoManager {

	private PromoChangeHandler PromoChangeHandler = null;

	/*
	 * Inner Class to handle Promo update notification.
	 */
	private class PromoChangeHandler {
		private Vector promoListenerList = null;

		/*
		 * Call back method for the native layer
		 */
		public void notifyChange(final int event, final int poster_index, final byte list_type) {
			final PromoEventImpl promoEvent = new PromoEventImpl(event, poster_index, list_type);
			for (int i = 0; i < promoListenerList.size(); i++) {
				((PromoListener) promoListenerList.elementAt(i))
				.promoChanged(promoEvent);
			}
		}

		/* constructor */
		public PromoChangeHandler() {
			promoListenerList = new Vector(0, 5);
		}

		public void addPromoListener(final PromoListener listener)
		throws IllegalArgumentException {
			if (listener == null) {
				throw new IllegalArgumentException();
			}
			if (promoListenerList.size() == 0) {
				natSetPromoListenerCallback(PromoChangeHandler);
			}
			if (!promoListenerList.contains(listener)) {
				promoListenerList.addElement(listener);
			}
		}

		public void removePromoListener(final PromoListener listener)
		throws IllegalArgumentException {
			if (listener == null) {
				throw new IllegalArgumentException();
			}
			if (promoListenerList.size() > 0) {
				promoListenerList.removeElement(listener);
				if (promoListenerList.size() == 0) {
					natSetPromoListenerCallback(null);
				}
			}
		}
	}

	public void addPromoListener(final PromoListener listener) {
		if (PromoChangeHandler == null) {
			PromoChangeHandler = new PromoChangeHandler();
		}
		PromoChangeHandler.addPromoListener(listener);
	}

	public void removePromoListener(final PromoListener listener) {
		if (PromoChangeHandler != null) {
			PromoChangeHandler.removePromoListener(listener);
		}
	}

	public URL getIPortalURL() throws PromoException {
		final String str = natGetIPortalURL();
		URL url = null;

		if (str == null) {
			throw new PromoException(PromoException.URL_NOT_FOUND);
		} else {
			try {
				url = new URL(str);
			} catch (MalformedURLException e) {
				e.printStackTrace();
				url = null;
			}
		}
		return url;
	}

	public EPGPromoList getEPGPromoList(final byte listType) throws PromoException {

		EPGPromoListImpl epgPromoList = null;
		int listSize = 0;

		if (listType != EPGPromoList.PROMO_LIST_TYPE_HOME_SCREEN) {
			throw new IllegalArgumentException();
		}

		listSize = natGetEPGPromoListSize(listType);

		if (listSize <= 0) {
			throw new PromoException(PromoException.LIST_NOT_FOUND);
		}

		epgPromoList = new EPGPromoListImpl(listType, listSize);

		return (EPGPromoList)epgPromoList;
	}

	public URL getServicePromoURL(final ServiceLocator servLoc) throws
	InvalidLocatorException, IllegalArgumentException {
		URL url = null;

		if (servLoc == null) {
			throw new IllegalArgumentException();
		}
		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl(servLoc);
		final String str = natGetServicePromoURL(svcLoc);

		if (str == null) {
			return url;
		} else {
			try {
				url = new URL(str);
			} catch (MalformedURLException e) {
				e.printStackTrace();
				url = null;
			}
		}
		return url;
	}

	/* Native functions */
	private static native String natGetIPortalURL();

	private static native void natSetPromoListenerCallback(
			PromoChangeHandler obj);

	private static native int natGetEPGPromoListSize(byte listType);

	private static native String natGetServicePromoURL(
			DVBServiceLocatorImpl locator);

}
//[FEATURE_PROMO_EX_SUPPORT_END]//

