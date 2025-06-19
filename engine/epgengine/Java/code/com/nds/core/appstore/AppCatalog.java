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
 *  Task/Module Name    :  AppStore - Catalogue
 *  File Name           :  AppCatalog.java
 *  Author              :  Harsha Wardhana / Mazahir Andaleeb
 *  Originated          :  Harsha Wardhana / Mazahir Andaleeb
 *
 ******************************************************************************/

package com.nds.core.appstore;

import java.util.Vector;

import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>Catalog</code> This class allows access to AppStore. The contents of
 * AppStore can be accessed using this class.
 * </p>
 * 
 */

public final class AppCatalog {
	private int nativeHandle = 0;
	private CatalogEventHandler eventHandler = null;

	private static final short HTTPDATASOURCE_NOT_SUPPORTED = 2;

	private class CatalogEventHandler {
		private Vector listeners = new Vector();

		public void pageEventHandler(int event, AppCatalog catalog) {
			final AppCatalogEvent eventObj = new AppCatalogEvent();
			AppCatalogListener listener;
			eventObj.setCatalog(catalog);
			eventObj.setStatus(event);

			for (int i = 0; i < listeners.size(); i++) {
				listener = (AppCatalogListener) listeners.elementAt(i);
				if (listener != null) {
					listener.catalogEventRecieved(eventObj);
				}
			}
		}

		public CatalogEventHandler() {
			/* Default Constructor */
		}

		private boolean isAlreadyRegistered(AppCatalogListener appListener) {
			boolean alreadyRegisterd = false;
			AppCatalogListener listener = null;

			for (int i = 0; i < listeners.size(); i++) {
				listener = (AppCatalogListener) (listeners.elementAt(i));

				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		public void addApplicationListener(AppCatalogListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (listeners.size() == 0) {
					natSetListener(nativeHandle, eventHandler);
				}
				listeners.addElement(listener);
			}
		}

		public void removeApplicationListener(AppCatalogListener listener) {
			if (listeners.size() > 0) {
				listeners.removeElement(listener);
				if (listeners.size() == 0) {
					natSetListener(nativeHandle, null);
				}
			}
		}
	}

	private native int natCreateCatalog(int maxSources);

	private native void natDestroyCatalog(int nativeHandle);

	private native void natSetListener(int nativeHandle,
			CatalogEventHandler listener);

	private native short natCatalogAddSource(int nativeHandle, String URI);

	private native int natCatalogOpen(int nativeHandle);

	private native void natSetCatalogPageSize(int nativeHandle, int pageSize);

	private native int natGetCatalogPageSize(int nativeHandle);

	private native void natGetPageData(int nativeHandle, int[] nativaAppInfos);

	private native void natAcquireNextPage(int nativeHandle);

	private native void natAcquirePrevPage(int nativeHandle);

	private native void natSetAppCatalogFilter(int nativeHandle,
			AppCatalogFilter filter);

	private native void natAppCatalogFinalizer();

	/* finalize will be invoked automatically on standard Vm */
	protected void finalize() throws Throwable {
		natAppCatalogFinalizer();
	}

	/**
	 * Constructor to create a new catalog. source is an string which can point
	 * to a DVB URL, a HTTP URL or or a web service, any of which that can
	 * constitute a application store. In order to create catalog from DSMCC
	 * object, the URI must be specified as DVB_URL/name_of_file.The
	 * searchFilterSet and sortFilterSet are set to a default values of
	 * SEARCHBY_ALL and SORTBY_DEFAULT respectively. Ex:-
	 * dvb://20.30.40/index.htm specifies file index.htm that is carouseled in
	 * dvb service dvb://20.30.40 A copy of transient catalog created from pait
	 * available on dvb url will be saved onto flash as PAIT/pait.xml. To create
	 * catalog from last used copy of transient catalog the uri should be
	 * "file:/STB_FFS/PAIT/pait.xml". Assuming last saved copy of transient
	 * catalog will be closest to headend configuration, will help in cases
	 * where PAIT is not acquired for some reason or transient catalog creation
	 * failed. To get catalog for all downloaded applications, the source to
	 * catalog should be "file:///" string.
	 * 
	 * @param source
	 *            Source for AppStore
	 *
	 * @throws FeatureNotSupportedException with id FEATURE_APPSTORE_HTTPDOWNLOAD
	 *              when a catalog request is made from a HTTP source and it is not supported
	 */

	public AppCatalog(String source) {

		short rc = 0;
		
		this.nativeHandle = natCreateCatalog(1);
		this.eventHandler = new CatalogEventHandler();
		rc = natCatalogAddSource(this.nativeHandle, source);

		if(rc == HTTPDATASOURCE_NOT_SUPPORTED)
		{
			natDestroyCatalog(this.nativeHandle);
			this.nativeHandle = 0;
		
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE_HTTPDOWNLOAD);
		}
	}

	/**
	 * Constructor to create a new catalog with apps depending on the search
	 * filter applied and sorted depending on the sort type selected.
	 * AppCatalogFilter object is created with the required search filter and
	 * sort type and passed to the constructor to create the AppCatalog object.
	 * source is an string which can point to a DVB URL, a HTTP URL or or a web
	 * service, any of which that can constitute a application store.
	 * 
	 * @param source
	 *            Source for AppStore
	 * @param filter
	 *            this object of class
	 *            {@link com.nds.core.appstore.AppCatalogFilter} shall be set
	 *            with the search type and sort type desired
	 *
	 * @throws FeatureNotSupportedException with id FEATURE_APPSTORE_HTTPDOWNLOAD
	 *              when a catalog request is made from a HTTP source and it is not supported	 
	 * 
	 */
	public AppCatalog(String source, AppCatalogFilter filter) {

		short rc = 0;
		
		this.nativeHandle = natCreateCatalog(1);
		this.eventHandler = new CatalogEventHandler();
		rc = natCatalogAddSource(this.nativeHandle, source);
		if(rc == HTTPDATASOURCE_NOT_SUPPORTED)
		{
			natDestroyCatalog(this.nativeHandle);
			this.nativeHandle = 0;
		
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE_HTTPDOWNLOAD);
		}
		else
		{
			natSetAppCatalogFilter(this.nativeHandle, filter);
		}
	}

	/**
	 * Call to explicitly destroy the AppCatalog object by the application. This
	 * call frees up all native data with respect to this object of AppCatalog.
	 * 
	 */
	public void destroy() {
		natDestroyCatalog(this.nativeHandle);
		this.nativeHandle = 0;
	}

	/**
	 * Method sets the search filter and sort type. This method can be called
	 * anytime after the constructor is called. If called before the open call,
	 * It overrides any filter set in the constructor. If this method is called
	 * after open or after a page request, the pending request and any native
	 * data related to it is flushed and the new filtered data available is
	 * notified asynchronously. In the catalog listener, the application can
	 * call getPageData() method of catalog to retrieve the contents of first
	 * page.
	 * 
	 * @param filter
	 *            filter the apps based on search filter and sort type set in
	 *            the {@link com.nds.core.appstore.AppCatalogFilter} object.
	 */
	public void setAppCatalogFilter(AppCatalogFilter filter) {
		natSetAppCatalogFilter(this.nativeHandle, filter);
	}

	/**
	 * Method sets the PageSize. PageSize is the number of entries that shall be
	 * collected as a single page; defaule PageSize if not explicitly set by
	 * application is 5.
	 * 
	 * @param listener
	 *            application callback function
	 */
	public void setPageSize(int pageSize) {
		natSetCatalogPageSize(this.nativeHandle, pageSize);
	}

	/**
	 * Method installs a listener that will be called when the requested page is
	 * acquired. The listener must be installed before querying the catalog.
	 * 
	 * @param listener
	 *            application callback function
	 */

	public void addCatalogListener(AppCatalogListener listener) {
		this.eventHandler.addApplicationListener(listener);
	}

	/**
	 * Method to clear the listeners.
	 * 
	 * @param listener
	 *            application callback function
	 */
	public void removeCatalogListener(AppCatalogListener listener) {
		this.eventHandler.removeApplicationListener(listener);
	}

	/**
	 * The method opens the catalog asynchronously. This method checks if all
	 * the sources specified for catalog are reachable and acquires the first
	 * page for the catalog. In the catalog listener, the application can call
	 * getPageData() method of catalog to retrieve the contents of first page of
	 * catalog. The current page for catalog will be set to start page of
	 * catalog.
	 */
	public void open() throws AppStoreException {
		if (natCatalogOpen(this.nativeHandle) == -1) {
			throw new AppStoreException(AppStoreException.ERROR_LOCAL_DATA_BASE);
		}
	}

	/**
	 * The method initiates the asynchronous acquisition of next page of data
	 * from the catalog. Once the requested page is acquired it will be set as
	 * current page and invoking getPageData() will return the contents.
	 */
	public void acquireNextPage() {
		natAcquireNextPage(this.nativeHandle);
	}

	/**
	 * The method initiates the asynchronous acquisition of previous page of
	 * data from the catalog. Once the requested page is acquired it will be set
	 * as current page and invoking getPageData() will return the contents.
	 */
	public void acquirePreviousPage() {
		natAcquirePrevPage(this.nativeHandle);
	}

	/**
	 * Method to retrieve the current page data. The method returns null, if it
	 * is called before the page data is acquired. The current page is the
	 * resultant data for the initial catalog open request or for the latest
	 * acquireNextPage(),acquirePreviousPage() request. If the previous page
	 * acquisition request fails, this method returns null.
	 * 
	 * @return ApplicationInfo[] List of Instances of ApplicationInfo class
	 */
	public ApplicationInfo[] getPageData() {
		final int pageSize = natGetCatalogPageSize(this.nativeHandle);
		int[] nativeAppInfo = new int[pageSize];

		for (int i = 0; i < nativeAppInfo.length; i++) {
			nativeAppInfo[i] = 0;
		}

		natGetPageData(this.nativeHandle, nativeAppInfo);

		int length = 0;
		for (int i = 0; i < nativeAppInfo.length; i++) {
			if (nativeAppInfo[i] != 0) {
				length++;
			}
		}
		ApplicationInfo[] appInfos = new ApplicationInfo[length];
		for (int i = 0; i < length; i++) {
			appInfos[i] = new ApplicationInfo(nativeAppInfo[i]);
		}
		return appInfos;
	}
}

//[FEATURE_APPSTORE_END]//

