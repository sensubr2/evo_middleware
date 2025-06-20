/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.util
 *  File Name           :  PageConfig.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.core.util;

/**
 * <p>
 * <code>PageConfig</code> provides paging flexibility to application. Using
 * this configuration application can provide the page size and the page start
 * index. While querying the list objects, this page start index and page size
 * are used to fetch the data from the native.
 * </p>
 * 
 * <p>
 * This configuration shall be used for only those lists which are synchronous
 * in requesting. For asynchronous list this configuration shall not be used.
 * </p>
 * 
 * <p>
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * // For MetadataList application can get the results in pages.
 * // Application has send a metadata request and got the response also. Hence
 * // application have the MetadataDescriptor object available with them.
 * 
 * // Suppose at the time of request application have set the property types as
 * // CreditList and CriticsReviewList, then
 * PageConfig pageConfig = new PageConfig();
 * pageConfig.setSize(5); // Indicates the page size.
 * pageConfig.setStartIndex(0); // fetch the results from 0th index.
 * 
 * // Now pass that pageConfig to the below API.
 * MetadataList mdList = mdDescriptor.getPropertyList(
 * 		MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST, pageConfig);
 * 
 * // This will result in the creation of the MetadataList of CriticsReview objects
 * // starting from index 0 till the page size i.e. index 4
 * </pre>
 * 
 * </p>
 * 
 */
public class PageConfig {

	/**
	 * Constant to indicate when set will fetch all records irrespective of the
	 * start index provided.
	 */
	public static final byte ALL_RECORD = 0;

	private int pageSize;
	private int pageStartIndex;

	/**
	 * Default constructor.
	 */
	public PageConfig() {
		pageSize = PageConfig.ALL_RECORD;
		pageStartIndex = 0;
	}

	/**
	 * Method to provide the page size.
	 * 
	 * @param pageSize
	 *            Page size {@link #ALL_RECORD} - get all the data as it n - num
	 *            of record starting from startIndex
	 * @throws IllegalArgumentException
	 *             If passed size is < 0
	 */
	public void setSize(int pageSize) throws IllegalArgumentException {
		if (pageSize < 0) {
			throw new IllegalArgumentException();
		}
		this.pageSize = pageSize;
	}

	/**
	 * Method return the page size set in this configuration object.
	 * 
	 * @return the pageSize
	 */
	public int getSize() {
		return this.pageSize;
	}

	/**
	 * Method to set the start index from where the list will be fetched.
	 * 
	 * @param startIndex
	 *            index from where the objects will be fetched.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed index is < 0
	 */
	public void setStartIndex(int startIndex) throws IllegalArgumentException {
		if (startIndex < 0) {
			throw new IllegalArgumentException();
		}
		this.pageStartIndex = startIndex;
	}

	/**
	 * Method return the start index set in this configuration object.
	 * 
	 * @return the startIndex
	 */
	public int getStartIndex() {
		return this.pageStartIndex;
	}
}
