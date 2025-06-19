/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  NetworkInfoList.java    	                         	*
 *  Author              :  Ramaraj Bijur                              			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various other transport module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   satisha  $$Date:   Apr 27 2007 18:26:08  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * TransportStream interface is used for handling the stored Entrypoint values
 */
public interface TransportStream {

	/**
	 * Satellite Transport Stream type
	 */
	public static final byte TS_TYPE_SATELLITE = 0;

	/**
	 * Cable Transport Stream type
	 */
	public static final byte TS_TYPE_CABLE = 1;

	/**
	 * Terrestrial Transport Stream type
	 */
	public static final byte TS_TYPE_TERRESTRIAL = 2;

	/**
	 * Terrestrial 2 Transport Stream type
	 */
	public static final byte TS_TYPE_TERRESTRIAL_2 = 7;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
	/**
	 * ATSC Terrestrial Transport Stream type
	 */
	public static final byte TS_TYPE_ATSC_TERRESTRIAL = 9;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//

	/**
	 * IP Transport Stream type
	 */
	public static final byte TS_TYPE_IP = 5;

	/**
	 * @deprecated replaced by {@link #getDeliveryDescriptorEx()}
	 * 
	 *             <p>
	 *             Read appropriate (currently highlighted item's
	 *             DVBDeliveryDescriptor) value from local cache and returns
	 *             object of sub-class of DVBDeliveryDescriptorsinterface,
	 *             sub-class type depends on transponder type e.g. satellite or
	 *             cable, this type will be defined in infrastructure in a macro
	 *             (#define)
	 *             </p>
	 * 
	 * 
	 * @return object of sub-class of DVBDeliveryDescriptor interface
	 */
	public DVBDeliveryDescriptor getDeliveryDescriptor();

	/**
	 * @deprecated replaced by
	 *             {@link #setDeliveryDescriptorEx(DeliveryDescriptor)}
	 * 
	 *             <p>
	 *             Takes an object of sub-class of DVBDeliveryDescriptor and set
	 *             it to appropriate (currently highlighted item's
	 *             DVBDeliveryDescriptor ) location in local cache. Here class
	 *             structure will be treated as one of the Delivery-Descriptor's
	 *             structure depending on #define transpoder type in
	 *             Core/infrastructure. NOTE: here currenly highlighted item
	 *             must be editable, otherwise it will throw exception. Stored
	 *             in Local Cache. Commit needs to be called to save it
	 *             permanently in the NVRAM.
	 *             </p>
	 * 
	 * @param delivery
	 *            descriptor
	 * @throws InvalidParameterException
	 *             Invalid Delivery Descriptor
	 */

	public void setDeliveryDescriptor(DVBDeliveryDescriptor deliveryDescriptor)
			throws InvalidParameterException;

	/**
	 * Read appropriate (currently highlighted item's DVBDeliveryDescriptor)
	 * value from local cache and returns object of sub-class of
	 * DVBDeliveryDescriptor interface , sub-class type depends on transponder
	 * type e.g. satellite or cable, this type will be defined in infrastructure
	 * in a macro (#define)
	 * 
	 * @return object of sub-class of DVBDeliveryDescriptor interface
	 */
	public DeliveryDescriptor getDeliveryDescriptorEx();

	/**
	 * Takes an object of sub-class of DeliveryDescriptor and set it to
	 * appropriate (currently highlighted item's DVBDeliveryDescriptor )
	 * location in local cache. Here class structure will be treated as one of
	 * the Delivery-Descriptor's structure depending on #define transpoder type
	 * in Core/infrastructure. NOTE: here currenly highlighted item must be
	 * editable, otherwise it will throw exception. Stored in Local Cache.
	 * Commit needs to be called to save it permanently in the NVRAM.
	 * 
	 * @param DeliveryDescriptor
	 * 
	 * @throws InvalidParameterException
	 *             Invalid Delivery Descriptor
	 */
	public void setDeliveryDescriptorEx(DeliveryDescriptor deliveryDescriptor)
			throws InvalidParameterException;

	/**
	 * Returns type of Transport Stream.
	 * 
	 * @return byte TS_TYPE_SATELLITE or TS_TYPE_CABLE or TS_TYPE_TERRESTRIAL or
	 *         TS_TYPE_TERRESTRIAL_2
	 */
	public byte getTransportStreamType();

	/**
	 * Sets the type of Transport Stream. Stored in Local Cache. Commit needs to
	 * be called to save it permanently in the NVRAM.
	 * 
	 * @param tsType
	 *            TS_TYPE_SATELLITE or TS_TYPE_CABLE or TS_TYPE_TERRESTRIAL or
	 *            TS_TYPE_TERRESTRIAL_2
	 * 
	 * @throws InvalidParameterException
	 *             Invalid transport stream type
	 */

	public void setTransportStreamType(byte transportStreamType)
			throws InvalidParameterException;

	/**
	 * Returns the name of the Transport Stream
	 * 
	 * @return String as the name of the Transport Stream
	 */
	public String getTransportStreamName();

	/**
	 * Sets the name of the Transport Stream. Stored in Local Cache. Commit
	 * needs to be called to save it permanently in the NVRAM.
	 * 
	 * @param TransportStreamName
	 *            Transport stream name String
	 * @throws InvalidParameterException
	 *             Invalid transport stream name
	 */
	public void setTransportStreamName(String transportStreamName)
			throws InvalidParameterException;

}
