/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  ContentQuery.java
 *  Author              :  Sairam
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 *
 * <code>ContentQuery</code> class provides the available filter types to set
 * the query.<br>
 *
 * @see {@link DeviceContentManager#getDeviceContentList()}
 */

public class ContentQuery {

	private String path;
	private int fileType;
	private int sortType;
	private int sortOrder;

	private ContentQuery() {
		this.path = null;
		this.fileType = 0;
		this.sortType = 0;
		this.sortOrder = 0;
	}

	/**
	 * Method returns the instance of Content Query Filter with default value.
	 *
	 * @return ContentQuery Object
	 */
	static public ContentQuery getContentQuery() {
		return (new ContentQuery());
	}

	/**
	 * Method sets the content filter type.
	 *
	 * @param type
	 *            takes the values of
	 *            com.nds.core.pluggable.device.content.ContentFilter
	 */
	public void setFileType(int type) {
		fileType = type;
	}

	/**
	 * Method sets the content sort type.
	 *
	 * @param type
	 *            takes the values of
	 *            com.nds.core.pluggable.device.content.ContentSort
	 */
	public void setSortType(int type) {
		sortType = type;
	}

	/**
	 * Method sets the content sort order.
	 *
	 * @param type
	 *            takes the values of
	 *            com.nds.core.pluggable.device.content.ContentSort
	 */
	public void setSortOrder(int order) {
	}

	/**
	 * Method sets the path from where the contents to be retrieved.
	 *
	 * @param type
	 *            takes the current directory path
	 */
	public void setPath(String path) {
		this.path = path;
	}

	/**
	 * Method to get the content filter set in the Query.
	 *
	 * @return content type. This will be one among the
	 *         {@link com.nds.core.pluggable.device.content.ContentFilter}
	 */
	public int getFileType() {
		return this.fileType;
	}

	/**
	 * Method to get the content sort type set in the Query.
	 *
	 * @return content type. This will be one among the
	 *         {@link com.nds.core.pluggable.device.content.ContentSort}
	 */
	public int getSortType() {
		return this.sortType;
	}

	/**
	 * Method to get the content sort order set in the Query.
	 *
	 * @return content type. This will be one among the
	 *         {@link com.nds.core.pluggable.device.content.ContentType}
	 */
	public int getSortOrder() {
		return this.sortOrder;
	}

	/**
	 * Method to get the content path set in the Query.
	 *
	 * @return path
	 *
	 */
	public String getPath() {
		return this.path;
	}

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//
