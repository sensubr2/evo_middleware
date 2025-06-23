/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.VendorInfo class
 *  File Name           :  VendorInfo.java
 *  Author              :  SHIV KEDIA 
 *  Originated          :  
 *
 *
 ******************************************************************************/

package com.nds.core.vod;

import com.nds.core.deliverydescriptor.DeliveryDescriptor;

/**
 * This class is used to hold the VOD vendor specific information.
 */

public interface VendorInfo {

	/**
	 * Below method will be used to get the type of vendor info object.
	 * 
	 * @return : {@link SessionParameters#VENDOR_TYPE_CABLE_HARMONIC_EVENTIS}or
	 *         {@link SessionParameters#VENDOR_TYPE_CABLE_TANDBERG_CISCO}or
	 *         {@link SessionParameters#VENDOR_TYPE_CISCO_TRAXIS}or
	 *         {@link SessionParameters#VENDOR_TYPE_IP_TANDBERG_CISCO} or
	 *         {@link SessionParameters#VENDOR_TYPE_XTEND}or
	 *         {@link SessionParameters#VENDOR_TYPE_BITBAND}
	 *         {@link SessionParameters#VENDOR_TYPE_SEACHANGE}
	 */
	public int getType();

	/**
	 * Method to set the delivery descriptor parameters for both IP and Cable
	 * VOD.
	 * 
	 * @param param
	 *            Valid IP/Cable delivery descriptor.
	 * 
	 * @throws IllegalArgumentException
	 *             If Null object is passed
	 */
	public void setDeliveryDescriptor(DeliveryDescriptor param);

}
