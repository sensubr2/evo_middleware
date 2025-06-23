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
 *  File Name           :  MetadataManager.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  Manager class for all kind operation on the Contents	
 *                      :  whether it is requesting the enhanced metadata or  	
 *                      :  providing the interface to add/remove the content	
 *                      :  listener etc.
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.metadata.MetadataManagerImpl;

/**
 * <code>MetadataManager</code> is a singleton manager class to provide single
 * level operations on <code>Metadata</code> like requesting the <strong>Rich
 * Metadata</strong>.
 * 
 * <p>
 * <strong>For example:</strong> <br>
 * If application has already got the content list (may be outcome of global
 * search or genre based content search or recorded content list etc.), and then
 * user select one content and jumps to the extended information screen(to get
 * the detailed information regarding that particular content), then application
 * can follow the following methods to retrieve the extended information for
 * that content: </br>
 * <ol>
 * <li>Create the <code>RequestInfo</code> with the requested content's
 * identifier, region information etc. and <code>ParamBag</code> with the
 * parameters identifier in which application are interested in.</li>
 * <li>Create the {@link MetadataRequest} object by calling
 * {@link #createMetadataRequest(RequestInfo, ParamBag)}</li>
 * <li>Once created the <code>requestObj</code>, application should set
 * <code>MetadataRequestListener</code> by calling
 * {@link MetadataRequest#registerMetadataRequestListener(MetadataRequestListener)}
 * method.</li>
 * <li>Send the metadata query with the above created request object by calling
 * {@link MetadataRequest#send()}</li>
 * <li>Wait for notification from the middleware.</li>
 * <li>Once the response is available, application will be notified via
 * {@link MetadataRequestListener#notifyMetadataResponse(MetadataResponseEvent)}
 * </li>
 * <li>Application shall call {@link MetadataResponseEvent#getRequestStatus()}
 * method to get the response status object i.e. {@link MetadataRequestStatus}.</li>
 * <li>If the status received is {@link MetadataRequestStatus#SUCCESS},
 * application shall call {@link MetadataResponseEvent#getDescriptorList()} to
 * get the {@link MetadataDescriptor} object.</li>
 * <li>Application can use this descriptor object to fetch the metadata which
 * are required to be presented to viewer.
 * 
 * <pre>
 * For example: If application is interested in getting the credit list, they need to call
 * {@link MetadataDescriptor#getProperty(int)}
 * </pre>
 * 
 * </li>
 * <li>If the status received is {@link MetadataRequestStatus#FAILURE} or
 * {@link MetadataRequestStatus#TIMEDOUT}, application can display an error
 * pop-up to the viewer with the error code, error source and error description
 * returned as part of {@link MetadataRequestStatus} object by calling
 * {@link MetadataRequestStatus#getErrorCode()},
 * {@link MetadataRequestStatus#getErrorSource()} and
 * {@link MetadataRequestStatus#getErrorDescription()} respectively.</li>
 * <li>Finally when the request and response are no more required, destroy it by
 * calling {@link MetadataRequest#destroy()} and
 * {@link MetadataDescriptor#destroy()} method respectively.</li>
 * </ol>
 * </p>
 * 
 * <p>
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * MetadataManager mdManager = MetadataManager.getInstance();
 * RequestInfo reqInfo = mdManager.createRequestInfo();
 * 
 * Hashtable reqTable = new Hashtable();
 * reqTable.put(MetadataFilterTypes.LOCATOR, Locator);
 * reqTable.put(MetadataFilterTypes.LANGUAGE, new String(&quot;eng&quot;));
 * 
 * // Add the request data for the request type
 * reqInfo.setRequestData(RequestInfo.CONTENT_DETAIL, reqTable);
 * 
 * // If application is interested in getting only content base properties, credit
 * // list and synopsis, then:
 * int[] paramArr = new int[3];
 * paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
 * paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
 * paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
 * ParamBag paramBag = mdManager.createParamBag(paramArr);
 * 
 * // Create the Metadata request object.
 * MetadataRequest requestObj = mdManager.createMetadataRequest(reqInfo, paramBag);
 * requestObj.registerMetadataRequestListener(this);
 * requestObj.send();
 * 
 * // Application need to cache this requestObj for it to be passed when the
 * // request is no longer in use.
 * 
 * // when the data are available application will be notified with
 * // MetadataDescriptor object.
 * this.notifyMetadataResponse(statusEvent);
 * 
 * if (statusEvent != null) {
 * 	if (statusEvent.getRequestStatus().getStatus() == MetadataRequestStatus.SUCCESS) {
 * 		// As the status is success fetch the credit list from the
 * 		// MetadataDescriptorList object.
 * 		MetadataDescriptorList mdDescriptorList = statusEvent
 * 				.getDescriptorList();
 * 		if (mdDescriptorList != null) {
 * 			MetadataDescriptor mdDescriptor = (MetadataDescriptor) mdDescriptorList
 * 					.elementAt(0);
 * 			if (mdDescriptor != null) {
 * 				MetadataList creditList = ((MetadataList) mdDescriptor
 * 						.getProperty(MetadataPropertyType.PROPERTY_CREDIT_LIST));
 * 			}
 * 		}
 * 	}
 * }
 * 
 * // Now application can display the credit properties like credit name, family
 * // name etc.
 * // For displaying the credit posters application need to fetch the list of media
 * // associated
 * // with each credit. Suppose application is need to display the 1st credit
 * // information:
 * Credit credit = creditList.elementAt(0);
 * MediaList mediaList = credit.getMediaList();
 * 
 * // On getting the media list, each media is having the URL from where the poster
 * // can be fetched
 * // and the type of media which indicate whether this media is a trailer or
 * // poster etc.
 * Media media = (Media) mediaList.next();
 * 
 * String mediaURL = media.getURL();
 * // Based on this URL, application can get the image information using the
 * // CoreFile approach.
 * CoreFile cf = new CoreFile(mediaURL, this, FileListener.FILE_ACQUIRED);
 * 
 * // Once user exits the extended synopsis screen, this particular request needs
 * // to be
 * // destroyed, in order to free up the resources like cached rich metadata etc.
 * requestObj.destroy();
 * 
 * // When viewer exits the screen, application need to clear the response also
 * mdDescriptorList.destroy();
 * 
 * // When application does not need param bag further, it can be destroyed.
 * paramBag.destroy();
 * 
 * </pre>
 * 
 * </p>
 * 
 */
public abstract class MetadataManager {

	public static final int DATABASE_DOWNLOAD_STATUS_UNDEF = 0;
	/**
	 * Constant for database loaded
	 */
	public static final int DATABASE_LOADED = 1;
	/**
	 * Constant for ENC database not loaded.
	 */
	public static final int ENC_DATABASE_NOT_LOADED = 2;
	/**
	 * Constant for UXP database not loaded.
	 */
	public static final int UXP_DATABASE_NOT_LOADED = 4;
	/**
	 * @deprecated replaced by {@link #ENC_DATABASE_NOT_LOADED}
	 * 
	 *             Constant for database not loaded.
	 */
	public static final int DATABASE_NOT_LOADED = 2;
	/**
	 * Constant for Content Type Image.
	 */
	public static final int CONTENT_TYPE_IMAGE = 1;

	/**
	 * Constant for Content type Meta data.<br>
	 * 
	 * This constant can be used to specify the content type for using the
	 * method #getDatabaseLoadStatus(int, int)
	 */
	public static final int CONTENT_TYPE_METADATA = 2;

	/**
	 * Constant for property Id's for Content type Meta data.<br>
	 * 
	 * This constant can be used to specify the property type for using the
	 * method #getDatabaseLoadStatus(int, int)
	 */
	public static final int PROPERTY_ID_ASSET_METADATA = 0x10;

	/**
	 * Constant for property Id's for Content type Recommendation data.<br>
	 * 
	 * This constant can be used to specify the database type to be cached 
	 * while using the method 
	 * {@link #requestDatabaseLoad(int, int, MetadataDatabaseRequestListener)}
	 * 
	 * This constant can also be used to specify the property type for using the
	 * method #getDatabaseLoadStatus(int, int) to identify the particular database
	 * load status.
	 * 
	 */
	public static final int PROPERTY_ID_CACHED_RECOMMENDATION = 0x20;

	/**
	 * Constant for property Id's for Content type Promo Recommendation data.<br>
	 *
	 * This constant can be used to specify the database type to be cached
	 * while using the method
	 * {@link #requestDatabaseLoad(int, int, MetadataDatabaseRequestListener)}
	 *
	 * This constant can also be used to specify the property type for using the
	 * method #getDatabaseLoadStatus(int, int) to identify the particular database
	 * load status.
	 *
	 */
	public static final int PROPERTY_ID_CACHED_PROMO_RECOMMENDATION = 0x40;
	
	/**
	 * Constant for disk space available.
	 */
	public static final int SPACE_AVAILABLE = 1;
	
	/**
	 * Constant for disk space not available.
	 */
	public static final int SPACE_NOT_AVAILABLE = 2;
	
	/*
	 * Holds the MetadataManager instance.
	 */
	private static MetadataManager instance;

	/**
	 * <code>MetadataManager</code> class is a singleton, so do not allow access
	 * to constructor but do offer a <code>getInstance()</code> method.
	 * 
	 * <p>
	 * <code>MetadataManager</code> is a singleton class which manage all
	 * operation on content.
	 * </p>
	 * 
	 * @return the instance of <code>MetadataManager</code>.
	 */
	public static MetadataManager getInstance() {
//[FEATURE_METADATA_IMAGE_CACHING_START] || [FEATURE_RICH_METADATA_START]//
		if(FeatureNotSupportedException.featureEnabled) {
		if (instance == null) {
			instance = new MetadataManagerImpl();
		}

		return instance;
		} else
//[FEATURE_METADATA_IMAGE_CACHING_END] || [FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/**
	 * Method to get the <code>RequestInfo</code> object.
	 * 
	 * @return {@link RequestInfo}
	 */
	public abstract RequestInfo createRequestInfo();

	/**
	 * Method to create the <code>ParamBag</code> with integer parameters
	 * array passed by application.
	 * 
	 * @param params
	 *            Integer array constituting the parameter list.
	 * @throws IllegalArgumentException
	 *             If the passed array is null or if the parameters passed is
	 *             other than defined values in {@link MetadataPropertyType}
	 * @throws MetadataException
	 *             If creation of param bag fails.
	 * @see MetadataPropertyType
	 */
	public abstract ParamBag createParamBag(int[] params)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to create the <code>ParamBag</code> with integer parameters
	 * array passed by application defined in {@link MetadataPropertyType} along
	 * with new properties added in the schema not present in
	 * {@link MetadataPropertyType}.
	 * 
	 * @param intParams
	 *            Integer array constituting the parameter list.
	 * @param strParams
	 *            String array for the newly added properties in the schema.
	 *            These string should follow <b><i>BASE_OBJECT_NAME:PROPERTY_NAME</i></b>
	 * @throws IllegalArgumentException
	 *             If the passed array is null or if the parameters passed is
	 *             other than defined values in {@link MetadataPropertyType}
	 * @throws MetadataException
	 *             If creation of param bag fails.
	 * @see MetadataPropertyType
	 */
	public abstract ParamBag createParamBag(int[] intParams, String[] strParams)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to create the <code>ParamBag</code> with string parameters array
	 * passed by application added in the schema not present in
	 * {@link MetadataPropertyType}.
	 * 
	 * @param strParams
	 *            String array for the newly added properties in the schema.
	 *            These string should follow <b><i>BASE_OBJECT_NAME:PROPERTY_NAME</i></b>
	 * @throws IllegalArgumentException
	 *             If the passed array is null or if the parameters passed is
	 *             other than defined values in {@link MetadataPropertyType}
	 * @throws MetadataException
	 *             If creation of param bag fails.
	 * @see MetadataPropertyType
	 */
	public abstract ParamBag createParamBag(String[] strParams)
			throws IllegalArgumentException, MetadataException;
	
	/**
	 * Method to create the <code>MetadataRequest</code> object.
	 * 
	 * <p>
	 * <code>MetadataRequest</code> object can be used to set information that
	 * is associated with request object like <code>RequestInfo</code>,
	 * <code>ParamBag</code> and <code>MetadataRequestListener</code>. <br>
	 * Application can make use of the same <code>MetadataRequest</code> object
	 * just by changing either of the above request parameters.
	 * </p>
	 * 
	 * @param reqInfo
	 *            {@link RequestInfo}
	 * @param reqParamBag
	 *            {@link ParamBag}
	 * @return {@link MetadataRequest}, Unique content request object.
	 * 
	 * @throws IllegalArgumentException
	 *             If input parameters are null.
	 * @throws MetadataException
	 *             If any error occurred while create the content request.
	 */
	public abstract MetadataRequest createMetadataRequest(RequestInfo reqInfo,
			ParamBag reqParamBag) throws IllegalArgumentException,
			MetadataException;

	/**
	 * Method to get database load status.
	 * 
	 * @param contentType
	 *            {@link MetadataManager#CONTENT_TYPE_IMAGE}
	 *            {@link MetadataManager#CONTENT_TYPE_METADATA}	 
	 * 
	 * @param propertyID
	 *            {@link ImagePropertyID#CHANNEL_LOGO}
	 *            {@link ImagePropertyID#CREDITS_LOGO}
	 *            {@link ImagePropertyID#POSTER}
	 *            {@link ImagePropertyID#THUMBNAIL}
	 *            {@link MetadataManager#PROPERTY_ID_ASSET_METADATA}	 
	 * 
	 * @throws MetadataException
	 *             If any error occurred while checking cache database status.
	 * 
	 * @throws IllegalArgumentException
	 *             if contentType or propertyID is not correct.
	 * 
	 * @throws FeatureNotSupportedException
	 *             if method is called for FEATURE_RICH_METADATA.
	 * 
	 * @return data base load status. {@link MetadataManager#DATABASE_LOADED} or
	 *         {@link MetadataManager#DATABASE_NOT_LOADED}
	 */
	public abstract int getDatabaseLoadStatus(int contentType, int propertyID)
			throws IllegalArgumentException, MetadataException,
			FeatureNotSupportedException;

	/**
	 * Method to request for database load. This request triggers the on demand
	 * fetch of database & its configuration files. The request database load is
	 * asynchronous so the load status is notified via listener.
	 * <p>
	 * MW accepts the request if the database state is not downloaded or in
	 * progress triggred for background caching.<br>
	 * </p>
	 * <p>
	 * <strong>NOTE:</strong> Before using this method application can check for
	 * the possible pre conditions to be met like Ethernet status, VoD
	 * CatalougeId Availablity and so on.<br>
	 * </p>
	 * 
	 * @param contentType
	 *            {@link MetadataManager#CONTENT_TYPE_METADATA}
	 * 
	 * @param propertyID
	 *            {@link MetadataManager#PROPERTY_ID_ASSET_METADATA}
	 *            {@link MetadataManager#PROPERTY_ID_CACHED_RECOMMENDATION}
	 * 
	 * @param listener
	 *            listener for status notification for the request.
	 * 
	 * @throws MetadataException
	 *             If database is already in downloaded state.
	 * 
	 * @throws IllegalArgumentException
	 *             if contentType or propertyID or listener is not correct.
	 * 
	 * @throws FeatureNotSupportedException
	 *             if method is called without enabling FEATURE_VOD_PHASE3.
	 * 
	 */
	public abstract void requestDatabaseLoad(int contentType, int propertyID,
			MetadataDatabaseRequestListener listener) throws MetadataException;

	/**
	 * Method to cancel database load request. This method avoids further status
	 * response notifications.
	 * 
	 * <b>NOTE:</b> Application has to call this method to deregister the
	 * database request listener, which was registered using
	 * {@link #requestDatabaseLoad(int, int, MetadataDatabaseRequestListener)},
	 * to avoid further database status notification reaching them.
	 * 
	 * @param listener
	 *            listener for status notification for the request
	 * 
	 * @throws MetadataException
	 *             If any error occurred while cancel the request or no request
	 *             is made.
	 * 
	 * @throws IllegalArgumentException
	 *             if parameter is wrong.
	 * 
	 * @throws FeatureNotSupportedException
	 *             if method is called without enabling FEATURE_VOD_PHASE3.
	 * 
	 */
	public abstract void cancelDatabaseLoadRequest(
			MetadataDatabaseRequestListener listener) throws MetadataException;
	
	/**
	 * Method to know the availability of disk space for caching.
	 * 
	 * <p>
	 * To achieve higher performance, STB shall cache thumbnails for all titles
	 * in STB on HDD in PVR boxes and USB flash in Zapper boxes. STB shall
	 * reserve some amount of space in the disk for Caching of thumbnails. To
	 * check to quota availability in the disk for caching,application shall use
	 * this method to know the availability. If disk space not available then
	 * EPG shall ask for user to format the disk to avail caching feature.
	 * </p>
	 * 
	 * @param contentType
	 *            {@link MetadataManager#CONTENT_TYPE_IMAGE}
	 * 
	 * @param propertyID
	 *            {@link ImagePropertyID#CHANNEL_LOGO}
	 *            {@link ImagePropertyID#CREDITS_LOGO}
	 *            {@link ImagePropertyID#POSTER}
	 *            {@link ImagePropertyID#THUMBNAIL}
	 * 
	 * @throws MetadataException
	 *             If any error occurred while getting space availability.
	 * 
	 * @throws IllegalArgumentException
	 *             if contentType or propertyID is not correct.
	 *             
	 * @throws FeatureNotSupportedException
	 *             if method is called for FEATURE_RICH_METADATA
	 * 
	 * @return space availability status.
	 *         {@link MetadataManager#SPACE_AVAILABLE} or
	 *         {@link MetadataManager#SPACE_NOT_AVAILABLE}
	 */
	public abstract int getSpaceAvailabilityForCaching(int contentType,
			int propertyID) throws IllegalArgumentException, MetadataException;

	/**
	 * Method to get the property data synchronously for the given content from
	 * the cached database.
	 * 
	 * <p>
	 * <B>For Example1: </B> If a particular DVB content(with locator
	 * identification as dvb://1234.1234.111.123) is booked for recording in
	 * Server 1 (alias name "Living Room") and booked for reminder in Server 2
	 * (alias name "Kids Room"), then when requesting the booking status and
	 * record status from another STB present in the same home network, 2
	 * entries will be returned to Application as indicated below:
	 * 
	 * <pre>
	 * Locator evtLocator = new DVBEventLocatorImpl(123, 1234, 1234, 111);
	 * 
	 * int propertyArr[] = new int[2];
	 * propertyArr[0] = MetadataPropertyType.PROPERTY_BOOKING_TYPE;
	 * propertyArr[1] = MetadataPropertyType.PROPERTY_RECORD_STATUS;
	 * 
	 * RequestInfo reqInfo = MetadataManager.getInstance().createRequestInfo();
	 * 
	 * Hashtable reqTable = new Hashtable();
	 * reqTable.put(new Integer(MetadataFilterType.LOCATOR), evtLocator);
	 * 
	 * reqInfo.setRequestData(RequestInfo.CONTENT_DETAIL, reqTable);
	 * 
	 * MetadataDescriptorList descList = MetadataManager.getInstance()
	 * 		.getDescriptorList(reqInfo, propertyArr);
	 * 
	 * Integer bookingType[] = new Integer[descList.size()];
	 * Integer recordStatus[] = new Integer[descList.size()];
	 * int indx = 0;
	 * 
	 * // iterate through the list and extract the data.
	 * while (descList.hasNext()) {
	 * 	// Get the node which contains data at that index
	 * 	MetadataDescriptor mdDesc = descList.next();
	 * 
	 * 	// Extract the properties interested in.
	 * 	Hashtable propertyHash = mdDesc.getProperties(propertyArr);
	 * 
	 * 	bookingType[indx] = (Integer) propertyHash.get(new Integer(
	 * 			MetadataPropertyType.PROPERTY_BOOKING_TYPE));
	 * 	recordStatus[indx] = (Integer) propertyHash.get(new Integer(
	 * 			MetadataPropertyType.PROPERTY_RECORD_STATUS));
	 * 
	 * 	indx++;
	 * }
	 * </pre>
	 * 
	 * </p>
	 * 
	 * 
	 * <p>
	 * <B>For Example2: </B> Application wants to get the Classification
	 * Hierarchy from Local Database then:
	 * 
	 * <pre>
	 * int propertyArr[] = new int[3];
	 * propertyArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
	 * propertyArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;
	 * propertyArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
	 * 
	 * RequestInfo reqInfo = MetadataManager.getInstance().createRequestInfo();
	 * 
	 * Hashtable reqTable = new Hashtable();
	 * reqTable.put(new Integer(MetadataFilterType.LANGUAGE), lang);
	 * reqTable.put(new Integer(MetadataFilterType.TYPE_EXPAND_LEVELS), 255); // All Levels
	 * reqTable.put(new Integer(MetadataFilterType.CLASSIFICATION_ID), id); //only while querying for sub classifications
	 * 
	 * reqInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY, reqTable);
	 * 
	 * MetadataDescriptorList descList = MetadataManager.getInstance()
	 * 		.getDescriptorList(reqInfo, propertyArr);
	 * 
	 * // iterate through the list and extract the classification nodes.
	 * while (descList.hasNext()) {
	 * 	// Get the node which contains data at that index
	 * 	MetadataDescriptor mdDesc = descList.next();
	 * 
	 * 	// Extract the properties interested in.
	 * 	Hashtable propertyHash = mdDesc.getProperties(propertyArr);
	 * 
	 * 	isLeafNode = (Boolean) propertyHash.get(new Integer(
	 * 			MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION));
	 * 	classificationID = (String) propertyHash.get(new Integer(
	 * 			MetadataPropertyType.PROPERTY_CLASSIFICATION_ID));
	 * 	classification = (Classification) propertyHash.get(new Integer(
	 * 			MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION));
	 * }
	 * 
	 * // EPG can get the further sub classification using the
	 * // Classification.getSubClassificationList()
	 * </pre>
	 * 
	 * </p>
	 * 
	 * <p>
	 * <B>For Example3: </B> Application wants to get the content availability
	 * flags from Local Database then:
	 * 
	 * <pre>
	 * int propertyArr[] = new int[1];
	 * propertyArr[0] = MetadataPropertyType.PROPERTY_CONTENT_AVAILABILITY_FLAGS;
	 * 
	 * RequestInfo reqInfo = MetadataManager.getInstance().createRequestInfo();
	 * 
	 * Hashtable reqTable = new Hashtable();
	 * reqTable.put(new Integer(MetadataFilterType.LOCATOR), id); // set VOD content
	 * 															// locator
	 * 
	 * reqInfo.setRequestData(RequestInfo.CONTENT_DETAIL, reqTable);
	 * 
	 * MetadataDescriptorList descList = MetadataManager.getInstance()
	 * 		.getDescriptorList(reqInfo, propertyArr);
	 * 
	 * // Get the node which contains data at that index
	 * MetadataDescriptor mdDesc = descList[0];
	 * 
	 * // Extract the properties interested in.
	 * Hashtable propertyHash = mdDesc.getProperties(propertyArr);
	 * 
	 * Integer availabilityFlags = propertyHash.get(new Integer(
	 * 		MetadataPropertyType.PROPERTY_CONTENT_AVAILABILITY_FLAGS));
	 * </pre>
	 * 
	 * </p>
	 * 
	 * @param reqInfo
	 *            {@link RequestInfo} object carrying the required input data
	 *            like the locator for which the data is requested etc.
	 * 
	 * @param propertyArr
	 *            Array of Properties which application is interested in
	 *            synchronously, defined in {@link MetadataPropertyType}.
	 * 
	 * @return {@link MetadataDescriptorList} of the values.
	 * 
	 * @throws MetadataException
	 *             If error while retrieving the data from the cache manager.
	 * 
	 * @throws IllegalArgumentException
	 *             if input is invalid or null.
	 */
	public abstract MetadataDescriptorList getDescriptorList(
			RequestInfo reqInfo, int[] propertyArr) throws MetadataException;
}
