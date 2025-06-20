//[FEATURE_WISHLIST_START]//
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
 *  Project Name        :  NDS Core EPG Engine Implementation
 *  Task/Module Name    :  com.nds.core.epg.user
 *  File Name           :  WishListItemImpl.java
 *  Author              :  SuniKumar R
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.user;

import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.user.WishListItem;

public class WishListItemImpl implements WishListItem {

	private Locator locator;

	private WishListItemImpl() {
			this.locator = null;
		}

	/*
	 * Application has to call this method whenever <code> WishListItem </code>
	 * object has to be created from <code>Locator</code>
	 */
	public WishListItemImpl(final Locator locator) {
		this.locator = locator;
	}

	public WishListItemImpl(final int locType) {
		if ((locType == Locator.LOCATOR_TYPE_DVB_EVENT) ||
				(locType == Locator.LOCATOR_TYPE_DVB_REF_EVENT)) {
			this.locator = new DVBEventLocatorImpl();
		} else if (locType == Locator.LOCATOR_TYPE_IP_EVENT) {
			this.locator = new IPEventLocatorImpl();
		} else if (locType == Locator.LOCATOR_TYPE_GROUP_CONTENT) {
			this.locator = new LocatorImpl();
		} else if (locType == Locator.LOCATOR_TYPE_XTV_EVENT) {
			this.locator = new XTVEventLocatorImpl();
		} else {
			throw new IllegalArgumentException();
		}
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.user.WishListItem#getLocator()
	 */
	public Locator getLocator() {
		return this.locator;
	}
}
//[FEATURE_WISHLIST_END]//
