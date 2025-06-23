/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :
 *  File Name           :  BrowseRequestParams.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>BrowseRequestParams</code> is an interface represents the Browse
 * Request Parameters.
 * </p>
 *
 * <p>
 * <code>BrowseRequestParams</code> interface is used by EPG to set the
 * objects which are required to query for browsing HND objects. Methods
 * provided are to set <code> HNDObject</code>,<code> set DLNADevice </code>,
 * set total count,set starting index, and to set sort criteria <code>.
 * </p>
 *
 * <p>
 * BrowseRequestParams object would be used as parameter
 * to {@link DLNADeviceBrowser#browseRequest(BrowseRequestParams, BrowseResponseListener)}
 * </p>
 */

public class BrowseRequestParams {

	/* Browse for direct children. */
	public static final int BROWSE_DIRETCHILDREN = 0;

	/* Browse for metadata information. */
	public static final int BROWSE_METADATA = 1;

	private HNDObjectLocator hndObjectLoc = null;

	private DLNADeviceBrowseFilter filter;

	private int startIndex = 0;

	private int count = 0;

	private int browseType = BROWSE_DIRETCHILDREN;

	public BrowseRequestParams() {
		this.hndObjectLoc = null;
		this.filter = null;
		this.startIndex = 0;
		this.count = 0;
		this.browseType = BROWSE_DIRETCHILDREN;
	}

	/**
	 * Method that is used to set {@link HNDObjectLocator}. HNDObjectLocator
	 * can be fetched from an HNDObject using {@link HNDObject#getLocator()}.
	 * Loactor of the root object of a device can be fetched using
	 * {@link DLNADeviceBrowser#getRootHNDObjectLocator()}.
	 *
	 * @param hndObj
	 *            it indicates the hnd object which is requested to be browsed.
	 */
	public void setHNDObjectLoc(HNDObjectLocator hndObj) {
		if (hndObj == null) {
			throw new IllegalArgumentException();
		}
		this.hndObjectLoc = hndObj;
	}

	/**
	 * Method that sets the starting index from where browsing of HNDObjects
	 * should start.
	 *
	 * Note: if browse type is BROWSE_METADATA EPG should not call this API.
	 *
	 * @param startIndex
	 *            that indicates the start index.
	 */
	public void setStartIndex(int startIndex) {
		if (startIndex < 0) {
			throw new IllegalArgumentException();
		}
		if (browseType != BROWSE_METADATA) {
			this.startIndex = startIndex;
		}
	}

	/**
	 * Method that is used to set the number of HNDObjects requested to browse.
	 *
	 * Note: if browse type is BROWSE_METADATA EPG should not call this API.
	 *
	 * @param count
	 *            indicates the HNDObject count.
	 */
	public void setCount(int count) {
		if (count <= 0) {
			throw new IllegalArgumentException();
		}
		if (browseType != BROWSE_METADATA) {
			this.count = count;
		}
	}

	/**
	 * Method that is used to set browse request type. Browsing can be done for
	 * metadata information or for direct children.
	 *
	 * @param browseType - Specifies the type of browsing that need to be done.
	 *
	 * @throws java.lang.IllegalArgumentException - If browseType is not of type
	 * BROWSE_DIRETCHILDREN or BROWSE_METADATA
	 */
	public void setBrowseType(int browseType) throws IllegalArgumentException {
		if ((browseType != BROWSE_DIRETCHILDREN) && (browseType != BROWSE_METADATA)) {
			throw new IllegalArgumentException();
		}

		if (browseType == BROWSE_METADATA) {
			this.count = 1;
			this.startIndex = 0;
		}
		this.browseType = browseType;
	}

	/**
	 * Method to set filter for browsing dlna devices for particular object types.
	 * If set, the browse response will be based on the filters.
	 * <br> For e.g., set filter to browse for video objects.
	 *
	 * @param filter
	 * 				{@link DLNADeviceBrowseFilter}
	 */
	public void setFilter(DLNADeviceBrowseFilter filter) throws IllegalArgumentException {
		if (null == filter){
			throw new IllegalArgumentException();
		}
		this.filter = filter;
	}

	/**
	 * Method that is used to get HNDObjectLoc requested for Browsing.
	 *
	 * @return HNDObjectLocator it indicates the hnd object which is requested
	 *         to be browsed.
	 */
	public HNDObjectLocator getHNDObjectLoc() {
		return this.hndObjectLoc;
	}

	/**
	 * Method to get the starting index from where browsing of HNDObjects is
	 * requested to start.
	 *
	 * @return int that indicates the start index.
	 */
	public int getStartIndex() {
		return this.startIndex;
	}

	/**
	 * Method that is used to get the number of HNDObjects requested to browse.
	 *
	 * @return int indicates the HNDObject count.
	 */
	public int getCount() {
		return this.count;
	}

	/**
	 * Method that is used to get browse request type.
	 *
	 * @return browse type- BROWSE_DIRETCHILDREN or BROWSE_METADATA
	 */
	public int getBrowseType() {
		return this.browseType;
	}

	/**
	 * Method to get filter for Browse response. Returns the filter set
	 * by application to filter the browse response.
	 * @see BrowseRequestParams#setFilter
	 *
	 * @return filter
	 * 				{@link DLNADeviceBrowseFilter}
	 */
	public DLNADeviceBrowseFilter getFilter() {
		return this.filter;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//