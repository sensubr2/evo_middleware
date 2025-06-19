//[FEATURE_APPSTORE_START]//
/*****************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Java Platform
 *  Task/Module Name    :  AppStore - Catalogue Event
 *  File Name           :  AppCatalogEvent.java
 *  Author              :  Harsha Wardhana / Mazahir Andaleeb
 *  Originated          :  Harsha Wardhana / Mazahir Andaleeb
 *
 ******************************************************************************/

package com.nds.core.appstore;

/**
 * <p>
 * <code>AppCatalogEvent</code> This class gives information if page acquisition
 * for catalog was successful or not.
 * </p>
 */

public class AppCatalogEvent {
	private int status;
	private AppCatalog catalog;

	/**
	 * The requested page has not been acquired.
	 */
	public static final int PAGE_ACQUIRED = 0;

	/**
	 * The requested page has not been acquired.
	 */
	public static final int PAGE_NOT_ACQUIRED = 1;

	/**
	 * The current page is first page of catalog
	 */
	public static final int START_OF_CATALOG = 2;

	/**
	 * The current page is last page of catalog
	 */
	public static final int END_OF_CATALOG = 3;

	AppCatalogEvent() {
		/* Default Constructor */
	}

	/**
	 * Method returns the status of page acquisition
	 * 
	 * @return staus code
	 */

	public int getPageStatus() {
		return status;
	}

	/**
	 * Method returns the Catalog object for which the event was triggered.
	 * 
	 * @return object for which listener was invoked
	 */

	public AppCatalog getCatalog() {
		return catalog;
	}

	void setStatus(int status) {
		this.status = status;
	}

	void setCatalog(AppCatalog catalog) {
		this.catalog = catalog;
	}
}

//[FEATURE_APPSTORE_END]//
