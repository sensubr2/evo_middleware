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
 *  File Name           :  ContentDelivery.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.Locator;

/**
 * <code>ContentDelivery</code> provides interface to application for getting
 * the delivery related information for the content.
 * 
 * <p>
 * Application can get a list of <code>ContentDelivery</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_CONTENT_INSTANCE_DELIVERY}
 * </p>
 */
public interface ContentDelivery {

	/**
	 * Constant to indicate that the Delivery Type is Not Defined.
	 */
	public static final int DELIVERY_TYPE_UNDEF = 0;

	/**
	 * Constant to indicate that the selected content can be delivered using DVB
	 * mechanism.
	 */
	public static final int DELIVERY_TYPE_DVB = 1;

	/**
	 * Constant to indicate that the selected content can be delivered using ABR
	 * i.e. Adaptive BitRate mechanism.
	 */
	public static final int DELIVERY_TYPE_ABR = 2;

	/**
	 * Constant to indicate that the selected content can be delivered using PDL
	 * mechanism.
	 */
	public static final int DELIVERY_TYPE_PDL = 3;

	/**
	 * Constant to indicate that the selected content can be delivered using
	 * RTSP mechanism.
	 */
	public static final int DELIVERY_TYPE_VOD_RTSP = 4;

	/**
	 * Constant to indicate that the selected content can be delivered using
	 * Home Network mechanism.
	 */
	public static final int DELIVERY_TYPE_HOME_NETWORK = 5;

	/**
	 * Constant to indicate that the selected content can be delivered using HSS
	 * ABR i.e. HTTP Smooth Streaming Adaptive BitRate mechanism.
	 */
	public static final int DELIVERY_TYPE_SMOOTH_ABR = 6;

	/**
	 * Constant to indicate that the selected content can be delivered using HLS
	 * ABR i.e. HTTP Live Streaming Adaptive BitRate mechanism.
	 */
	public static final int DELIVERY_TYPE_HLS_ABR = 7;

	/**
	 * Method to get the uri of delivery for this content.
	 * 
	 * @return the uri.
	 */
	public String getUri();

	/**
	 * Method returns the id for the content file associated with this license.
	 * 
	 * @return the physicalContentId
	 */
	public String getPysicalContentId();

	/**
	 * Method to get the Uri for the keyfile associated with content / licence.
	 * 
	 * @return the keyFileUrl.
	 */
	public String getKeyFileURL();

	/**
	 * Method to get the delivery type which is defined by the URI.
	 * 
	 * <p>
	 * Few known delivery types are:
	 * <ol>
	 * <li> {@link #DELIVERY_TYPE_DVB}</li>
	 * <li> {@link #DELIVERY_TYPE_ABR}</li>
	 * <li> {@link #DELIVERY_TYPE_PDL}</li>
	 * <li> {@link #DELIVERY_TYPE_VOD_RTSP}</li>
	 * <li> {@link #DELIVERY_TYPE_HOME_NETWORK}</li>
	 * <li> {@link #DELIVERY_TYPE_SMOOTH_ABR}</li>
	 * <li> {@link #DELIVERY_TYPE_HLS_ABR}
	 * </ol>
	 * </p>
	 * 
	 * @return the deliveryType
	 */
	public int getDeliveryType();
	
	/**
	 * Method to get the file size of the content in bytes..
	 * <p>
	 * The file size returned is, the file size of the content mainly the PDL
	 * content.
	 * </p>
	 * 
	 * @return the FileSize.
	 */
	public long getFileSize();

	/**
	 * Method to get the locator, for identifying the content.
	 * 
	 * @return the Locator.
	 */
	public Locator getLocator();
}
//[FEATURE_RICH_METADATA_END]//
