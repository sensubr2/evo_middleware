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
 *  File Name           :  FECM.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>FECM</code> provides interface for application to access the offer
 * payload.
 * 
 * <p>
 * Application can get <code>FECM</code> object through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_OFFER_FECM} or
 * {@link MetadataPropertyType#PROPERTY_PURCHASE_PACKETS}
 * </p>
 */
public interface FECM {

	/**
	 * Method returns the FECM payload.
	 * 
	 * @return the fecmPayload
	 */
	byte[] getPayload();
}
//[FEATURE_RICH_METADATA_END]//
