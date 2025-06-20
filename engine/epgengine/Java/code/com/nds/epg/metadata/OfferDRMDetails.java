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
 *  File Name           :  OfferDRMDetails.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>OfferDRMDetails</code> provides interface for application to access the
 * various DRM properties of an offer like is offer free, or subscription or
 * price associated with the offer if it a paid content etc.
 * 
 * <p>
 * Application can get <code>OfferDRMDetails</code> object through a previous
 * query to {@link MetadataDescriptor#getProperty(int)} corresponding to
 * property type {@link MetadataPropertyType#PROPERTY_OFFER_DRM_FLAGS}
 * </p>
 */
public interface OfferDRMDetails {

	/**
	 * Method to get the DRM detail for this offer.
	 * 
	 * @return the drmDetail object i.e. {@link OfferDRMDetails}
	 */
	public DRMDetails getDRMDetails();

	/**
	 * Method to indicate whether the offer has FECM or not.
	 * 
	 * @return true/false
	 */
	public boolean hasFECM();
	
	/**
	 * Method to let application identify whether current offer 
	 * is associated with any bundle offer or not.
	 * @return true/false
	 */
	public boolean isBundle();
}
//[FEATURE_RICH_METADATA_END]//
