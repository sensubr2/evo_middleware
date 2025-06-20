/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.si.metadata
 *  File Name           :  SIMetadataProvider.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

import java.util.Hashtable;
import com.nds.epg.appbase.Locator;

/**
 * <code>SIMetadataProvider</code> provides interface to application for
 * creating SI Meta data request and constants for SI meta data property,filter
 * and request type.
 * 
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * 
 * // Creation of SIMetadataProvider Object
 * provider = SIManager.getInstance().getSIMetadataProvider();
 * 
 * //Creation of property array
 * int[] property = new int[1];
 * int startTime;
 * int duration;
 * property[0] = SIMetadataProvider.SI_METADATA_PROPERTY_LONG_SYNOPSIS;
 * 
 * //Creation of request filter
 * Hashtable reqFilter = new Hashtable();
 * reqFilter.put(new Integer(SIMetadataProvider.SI_METADATA_FILTER_LOCATOR),
 * 		evtLocator);
 * 
 * reqFilter.put(new Integer(SIMetadataProvider.SI_METADATA_FILTER_START_TIME),
 * 		new Integer(startTime));
 * 
 * reqFilter.put(new Integer(SIMetadataProvider.SI_METADATA_FILTER_DURATION),
 * 		new Integer(duration));
 * 
 * //Creation of SIMetadataRequest
 * SIMetadataRequest request = provider.createSIMetadataRequest(
 * 		SIMetadataProvider.SI_METADATA_REQUEST_TYPE_EVENT, reqFilter, property);
 * request.registerSIMetadataRequestListener(this);
 * 
 * //On receiving the response.
 * public void notifySIMetadataResponse(SIMetadataResponseEvent responseEvent) {
 * 		if (responseEvent.getRequestStatus() == SIMetadataResponseEvent.SUCCESS) {
 * 			SIMetadataList list = responseEvent.getSIMetadataList();
 * 			SIMetadata data = null;
 * 			for (int i = 0; i < list.size(); i++) {
 * 				data = (SIMetadata) list.get(i);
 * 				if (data.getPropertyType() == SIMetadataProvider.SI_METADATA_PROPERTY_LONG_SYNOPSIS) {
 * 					DVBString synopsis = (DVBString) data.getProperty();
 * 				}
 * 			}
 * 		}
 * 	}
 * 
 * </pre>
 * 
 * @see SIMetadataRequest
 * 
 */
public interface SIMetadataProvider {
	/**
	 * Constant to indicate the request type is for Event.
	 */
	public static final int SI_METADATA_REQUEST_TYPE_EVENT = 1;

	/**
	 * Property identifier constant for getting the Event extended synopsis.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link DVBString} object.
	 * </p>
	 */
	public static final int SI_METADATA_PROPERTY_LONG_SYNOPSIS = 1;

	/**
	 * Constant to indicate that the filter type Locator. Application can set
	 * Service locator or event locator based on Request type
	 * {@link SIMetadataProvider#SI_METADATA_REQUEST_TYPE_EVENT}
	 * <p>
	 * When application is setting this as the filter type in hash table, they
	 * need to pass {@link Locator} object as the corresponding value for it.
	 * </p>
	 */
	public static final int SI_METADATA_FILTER_LOCATOR = 1;

	/**
	 * Constant to indicate that the filter type start time. Application needs
	 * to set locator filter
	 * {@link SIMetadataProvider#SI_METADATA_FILTER_LOCATOR}, duration filter
	 * {@link SIMetadataProvider#SI_METADATA_FILTER_DURATION} along with this
	 * based on Request type
	 * {@link SIMetadataProvider#SI_METADATA_REQUEST_TYPE_EVENT}
	 * <p>
	 * When application is setting this as the filter type in hash table, they
	 * need to pass {@link Integer} object as the corresponding value for it.
	 * </p>
	 */
	public static final int SI_METADATA_FILTER_START_TIME = 2;

	/**
	 * Constant to indicate that the filter type duration. Application needs to
	 * set locator filter {@link SIMetadataProvider#SI_METADATA_FILTER_LOCATOR},
	 * start time filter
	 * {@link SIMetadataProvider#SI_METADATA_FILTER_START_TIME} along with this
	 * based on Request type
	 * {@link SIMetadataProvider#SI_METADATA_REQUEST_TYPE_EVENT}
	 * <p>
	 * When application is setting this as the filter type in hash table, they
	 * need to pass {@link Integer} object as the corresponding value for it.
	 * </p>
	 */
	public static final int SI_METADATA_FILTER_DURATION = 3;

	/**
	 * Method to create the <code>SIMetadataRequest</code> object.
	 * 
	 * <p>
	 * <code>SIMetadataRequest</code> object can be used to set information that
	 * is associated with request object like
	 * <code>SIMetadataRequestListener</code> and Application can get property,
	 * filter and request type passed by Application while creating request.
	 * </p>
	 * 
	 * @param reqType
	 *            {@link SIMetadataProvider#SI_METADATA_REQUEST_TYPE_EVENT}
	 * @param reqFilter
	 *            {@link Hashtable} which contains filters
	 *            {@link SIMetadataProvider#SI_METADATA_FILTER_LOCATOR}
	 *            {@link SIMetadataProvider#SI_METADATA_FILTER_START_TIME}
	 *            {@link SIMetadataProvider#SI_METADATA_FILTER_DURATION}
	 * @param property
	 *            {@link SIMetadataProvider#SI_METADATA_PROPERTY_LONG_SYNOPSIS}
	 * @return {@link SIMetadataRequest}, Unique content request object.
	 * 
	 * @throws IllegalArgumentException
	 *             If input parameters are wrong or input parameter is null.
	 */
	public abstract SIMetadataRequest createSIMetadataRequest(int reqType,
			Hashtable reqFilter, int[] property);
}
