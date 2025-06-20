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
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  RequestInfo.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import java.util.Hashtable;

/**
 * <code>RequestInfo</code> defines interfaces to set request parameters
 * corresponding to which response is expected.
 * 
 * <p>
 * <strong>For Example: </strong>
 * <p>
 * <strong> If application are interested in getting the detailed information
 * about the content then they need to set the below fields: </strong>
 * 
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * Hashtable reqTable = new Hashtable();
 * reqTable.put(MetadataFilterTypes.CONTENT_ID, Locator);
 * reqTable.put(MetadataFilterTypes.LANGUAGE, new String(&quot;eng&quot;));
 * 
 * // Add the request data for the request type
 * reqInfo.setRequestData(RequestInfo.CONTENT_DETAIL, reqTable);
 * </pre>
 * 
 * </p>
 * <p>
 * <strong> If application are interested in getting the detailed information
 * about the classification then they need to set the below fields: </strong>
 * 
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * Hashtable reqTable = new Hashtable();
 * reqTable.put(MetadataFilterTypes.CLASSIFICATION_KEY, new String(
 * 		&quot;urn:nnds:metro:metadata:viasat:pdlCS&quot;));
 * reqTable.put(MetadataFilterTypes.TYPE_REGION_ID, new String(&quot;bangalore&quot;));
 * reqTable.put(MetadataFilterTypes.TYPE_CATALOGUE_ID, new String(&quot;3&quot;));
 * reqTable.put(MetadataFilterTypes.LANGUAGE, new String(&quot;eng&quot;));
 * 
 * // Add the request data for the request type
 * reqInfo.setRequestData(RequestInfo.CLASSIFICATION_DETAIL, reqTable);
 * </pre>
 * 
 * </p>
 * <p>
 * <strong> If application are interested in getting the classification
 * hierarchy then they need to set the below fields: </strong>
 * 
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * Hashtable reqTable = new Hashtable();
 * reqTable.put(MetadataFilterTypes.CLASSIFICATION_ID, new String(&quot;5&quot;));
 * reqTable.put(MetadataFilterTypes.TYPE_REGION_ID, new String(&quot;bangalore&quot;));
 * reqTable.put(MetadataFilterTypes.TYPE_CATALOGUE_ID, new String(&quot;3&quot;));
 * reqTable.put(MetadataFilterTypes.LANGUAGE, new String(&quot;eng&quot;));
 * reqTable.put(MetadataFilterTypes.TYPE_ADULT_FLAG, new Boolean(false));
 * reqTable.put(MetadataFilterTypes.TYPE_PARENTAL_RATING, new Integer(18));
 * reqTable.put(MetadataFilterTypes.TYPE_EXPAND_LEVELS, new Integer(3));
 * 
 * // Add the request data for the request type
 * reqInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY, reqTable);
 * </pre>
 * 
 * </p>
 * <p>
 * <strong> If application are interested in getting the catalogue id they need
 * to set the below fields: </strong>
 * 
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * Hashtable reqTable = new Hashtable();
 * reqTable.put(MetadataFilterTypes.TYPE_REGION_ID, new String(&quot;bangalore&quot;));
 * 
 * // Use Version if for the same region id multiple catalogues are configured like
 * // one for CMDC while other for OIG. This version should be same as mapped in
 * // Server.
 * reqTable.put(MetadataFilterTypes.VERSION, new String(&quot;0.3&quot;));
 * 
 * // Add the request data for the request type
 * reqInfo.setRequestData(RequestInfo.CATALOGUE_ID, reqTable);
 * </pre>
 * 
 * </p>
 * 
 * <p>
 * <strong> If application are interested in getting the content delivery they
 * need to set the below fields: </strong>
 * 
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * Hashtable reqTable = new Hashtable();
 * reqTable.put(MetadataFilterTypes.CONTENT_ID, new String(&quot;programid://1234&quot;));
 * 
 * // Add the request data for the request type
 * reqInfo.setRequestData(RequestInfo.CONTENT_DELIVERY, reqTable);
 * </pre>
 * 
 * </p>
 *
 * <p>
 * <strong> If application are interested in getting the metadata results in a
 * sorted manner then they need to set the <code>SortCriteria</code></strong><br>
 * Example:
 *
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * MetadataSortCriteria sortCriteria = new MetadataSortCriteria();
 * 
 * //Application is interested in sort type Priority
 * sortCriteria.setType(SortCriteria.SORT_TYPE_PRIORITY);
 * sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
 *
 * // Add the request data for the request type
 * reqInfo.setSortCriteria(sortCriteria);
 * </pre>
 * 
 * </p>
 * </p>
 * 
 * @see MetadataRequest
 * @see MetadataFilterTypes
 * @see MetadataSortCriteria
 */
public interface RequestInfo {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Constant to indicate the request type is of type classification detail.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will be a detail of
	 * classification for the passed classification id i.e. properties like
	 * classification id, description etc are returned.
	 * </p>
	 */
	public static final int CLASSIFICATION_DETAIL = 0;

	/**
	 * Constant to indicate the request type is of type classification list.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will be a list of classification
	 * for the passed parent classification id i.e. hierarchical list of
	 * classification till the leaf node for that particular root classification
	 * is returned.
	 * </p>
	 */
	public static final int CLASSIFICATION_HIERARCHY = 1;

	/**
	 * Constant to indicate the request type is of type content detail.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will describe the content
	 * detailed i.e. properties like awards info, critics review, credits etc.
	 * </p>
	 */
	public static final int CONTENT_DETAIL = 2;

	/**
	 * Constant to indicate the request type is of type content delivery.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will be a list of content
	 * delivery for the passed content id / instance id i.e. properties like
	 * uri, delivery type etc are returned.
	 * </p>
	 */
	public static final int CONTENT_DELIVERY = 3;

	/**
	 * Constant to indicate the request type is for getting a particular offer
	 * property corresponding to that content.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will provide the offer property
	 * pertaining to the passed content identifier and offer identifier i.e.
	 * properties which include price, FECM payload etc.
	 * </p>
	 */
	public static final int CONTENT_OFFER_PROPERTY = 4;

	/**
	 * Constant to indicate the request type is of type content offer list.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will provide the list of offers
	 * pertaining to the passed content identifier i.e. list of offer properties
	 * which include price, FECM payload etc.
	 * </p>
	 */
	public static final int CONTENT_OFFER_LIST = 5;

	/**
	 * Constant to indicate the request type is of type catalogue id retrieval.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only catalogue id to which the user is subscribed
	 * to.
	 * </p>
	 */
	public static final int CATALOGUE_ID = 6;
	
	/**
	 * Constant to indicate the request type is of Image content Query.
	 * 
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only Image Content that will provides the list of
	 * Image data requested by Application(Canvas).
	 * </p>
	 */
	public static final int IMAGE_CONTENT_QUERY = 7;

	/**
	 * Constant to indicate the request type is for getting classification ID
	 * from classification key
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get metada that will provide list of classification ID[s]
	 * pertaining to the passed classificastion key[s].
	 * </p>
	 */
	public static final int CLASSIFICATION_ID_LOOKUP = 10;

	/**
	 * Constant to indicate the request type is of type classification search.
	 *
	 * <p>
	 * When application set this as request type through
	 * {@link RequestInfo#setRequestData(int, java.util.Hashtable)} method,
	 * application will get only metadata that will be a list of classification
	 * for the passed classification search string i.e. hierarchical list of
	 * classifications for which matches with
	 * classification search string is returned.
	 * </p>
	 */
	public static final int CLASSIFICATION_SEARCH = 11;

	/**
	 * Method to set the request data and request type for which metadata needs
	 * to be requested for.
	 * 
	 * <p>
	 * Application will provide the hash table along with the request type. This
	 * hash table will be a set of <code><MetadataFilterType, Object></code>
	 * where {@link MetadataFilterType} provides the filter constants and
	 * {@link Object} provides the corresponding data.
	 * </p>
	 * 
	 * @param requestType
	 *            Request type that could be {@link #CLASSIFICATION_DETAIL} or
	 *            {@link #CLASSIFICATION_HIERARCHY} or {@link #CONTENT_DELIVERY}
	 *            or {@link #CONTENT_DETAIL} or {@link #CONTENT_OFFER_LIST} or
	 *            {@link #CONTENT_OFFER_PROPERTY} or {@link #CATALOGUE_ID}
	 * @param reqDataTable
	 *            Request data table corresponding to the type passed i.e.
	 *            {@link Hashtable}
	 * @throws IllegalArgumentException
	 *             If input parameter is other than
	 *             {@link #CLASSIFICATION_DETAIL} or
	 *             {@link #CLASSIFICATION_HIERARCHY} or
	 *             {@link #CONTENT_DELIVERY} or {@link #CONTENT_DETAIL} or
	 *             {@link #CONTENT_OFFER_LIST} or
	 *             {@link #CONTENT_OFFER_PROPERTY} or {@link #CATALOGUE_ID} or
	 *             if the data table passed is null
	 */
	public void setRequestData(int requestType, Hashtable reqDataTable)
			throws IllegalArgumentException;

	/**
	 * Method to set the sort criteria for getting the metadata list in the
	 * specified sorting order and type.
	 *
	 * @param sortCriteria
	 *            {@link MetadataSortCriteria}
	 * @throws IllegalArgumentException
	 *             If input object is NULL
	 */
	public void setSortCriteria(MetadataSortCriteria sortCriteria)
			throws IllegalArgumentException;
	
	/**
	 * Method to get the request type set in this object by a previous call to
	 * {@link #setRequestData(int, Hashtable)} method..
	 * 
	 * @return the requestType, could be anyone of
	 *         {@link #CLASSIFICATION_DETAIL} or
	 *         {@link #CLASSIFICATION_HIERARCHY} or {@link #CONTENT_DELIVERY} or
	 *         {@link #CONTENT_DETAIL} or {@link #CONTENT_OFFER_LIST} or
	 *         {@link #CONTENT_OFFER_PROPERTY} or {@link #CATALOGUE_ID}
	 */
	public int getRequestType();

	/**
	 * Method to get the request data set in this object by a previous call to
	 * {@link #setRequestData(int, Hashtable)} method.
	 * 
	 * @return the reqDataTable, {@link Hashtable}
	 */
	public Hashtable getRequestData();

	/**
	 * Method to get the Metadata Sort criteria which was set previously using
	 * {@link #setSortCriteria(SortCriteria)}.
	 *
	 * @return the {@link MetadataSortCriteria}
	 */
	public MetadataSortCriteria getSortCriteria();
}
