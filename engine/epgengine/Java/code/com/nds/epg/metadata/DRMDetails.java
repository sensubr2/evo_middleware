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
 *  File Name           :  DRMDetails.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>DRMDetails</code> provides interface for application to access the
 * common DRM attributes of a content/offer, i.e. whether content/offer is free,
 * or subscribed or to get price of the content/offer if it a paid content/offer
 * etc.
 * 
 * <p>
 * Application can get corresponding <code>DRMDetails</code> object based on a
 * previous query to {@link ContentDRMDetails#getDRMDetails()} or
 * {@link OfferDRMDetails#getDRMDetails()} calls.
 * </p>
 */
public interface DRMDetails {

	/**
	 * Method to indicate whether the content is IPPV content or not.
	 * 
	 * @return true/false
	 */
	public boolean isIPPV();

	/**
	 * Method to indicate whether the content is an OPPV content or not.
	 * 
	 * @return true/false
	 */
	public boolean isOPPV();

	/**
	 * Method to indicate whether the content is Subscription content or not.
	 * 
	 * @return true/false
	 */
	public boolean isSubscription();

	/**
	 * Method to indicate whether the content is free or not.
	 * 
	 * @return true/false
	 */
	public boolean isFree();

	/**
	 * Method to get the price of the content if it is a paid content.
	 * 
	 * <p>
	 * Price string returned will have maximum two decimal places.
	 * </p>
	 * 
	 * @return the price
	 */
	public String getPrice();

	/**
	 * Method to get the currency symbol for the content.
	 * 
	 * <p>
	 * This field is used to display the currency format to the user.
	 * </p>
	 * 
	 * @return the currencySymbol
	 */
	public String getCurrencySymbol();

	/**
	 * Method to indicate whether impulse subscription upgrade is available or
	 * not for this content.
	 * 
	 * @return true/false
	 */
	public boolean isISU();
	
	/**
	 * Method to get the rental duration for this content/offer.
	 * 
	 * @return the rentalDuration, time calculated in number of seconds since
	 *         EPOCH i.e. since 1st Jan 1970
	 */
	public long getRentalDuration();
}
//[FEATURE_RICH_METADATA_END]//
