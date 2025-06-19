//[FEATURE_RICH_METADATA_START]//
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
 *  File Name           :  Offer.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>BaseOffer</code> provides interface to application, where they can
 * access different offer basic properties like offer start date time, expiry
 * date time, offer id etc.
 * 
 * <p>
 * Application can get a list of <code>BaseOffer</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_BASE_OFFER}
 * </p>
 * 
 * <p>
 * <b>NOTE:</b> For getting the extra offer properties application need to pass
 * those property types in {@link ParamBag}.
 * </p>
 * 
 */
public interface BaseOffer {

	/**
	 * Returns the offer id.
	 * 
	 * @return the offerId
	 */
	public long getOfferId();

	/**
	 * Returns the start date and time of the offer in epoch time.
	 * 
	 * @return the startTime, number of milliseconds since Epoch (UTC).
	 */
	public long getStartDateTime();

	/**
	 * Returns the expiry date and time of the offer in epoch time.
	 * 
	 * @return the expiryTime, number of milliseconds since Epoch (UTC).
	 */
	public long getExpiryDateTime();

	/**
	 * Method to get the planner retention details.
	 * 
	 * <p>
	 * This method returns the planner retention in days. Specifies the number
	 * of days to retain the offer within the planner.
	 * </p>
	 * 
	 * @return the plannerRetention
	 */
	public long getPlannerRetention();

	/**
	 * Method returns the description of the offer.
	 * 
	 * @return the offerDescription
	 */
	public String getDescription();
}
//[FEATURE_RICH_METADATA_END]//
