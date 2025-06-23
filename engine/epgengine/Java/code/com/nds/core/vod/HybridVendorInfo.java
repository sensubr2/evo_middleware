/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.vod
 *  File Name           :  HybridVendorInfo.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 *******************************************************************************/

package com.nds.core.vod;

import com.nds.core.deliverydescriptor.CableDeliveryDescriptor;
import com.nds.core.deliverydescriptor.DeliveryDescriptor;
import com.nds.core.deliverydescriptor.IPDeliveryDescriptor;
import com.nds.core.deliverydescriptor.DeliveryDescriptorType;

/**
 * This class need to be extended by VOD vendor classes which supports both
 * Cable and IP.
 */
public abstract class HybridVendorInfo implements VendorInfo {
	protected DeliveryDescriptor deliveryDescriptor = null;
	private Object descriptorType = null;

	/**
	 * Constructor
	 */
	protected HybridVendorInfo() {
		this.deliveryDescriptor = null;
		this.descriptorType = null;
	}

	/**
	 * Method to set the delivery descriptor parameters for both IP and Cable
	 * VOD.
	 *
	 * @param param
	 *            Valid IP/Cable DeliveryDescriptor.
	 *
	 * @throws IllegalArgumentException
	 *             If Null object is passed or if parameter is not instance of
	 *             CableDeliveryDescriptor or IPDeliveryDescriptor.
	 */
	public void setDeliveryDescriptor(DeliveryDescriptor param)
			throws IllegalArgumentException {
		if (param == null) {
			throw new IllegalArgumentException();
		} else {
			if (param instanceof CableDeliveryDescriptor) {
				this.deliveryDescriptor = (CableDeliveryDescriptor) param;
				this.descriptorType = new Integer(
						DeliveryDescriptorType.TYPE_CABLE);
			} else if (param instanceof IPDeliveryDescriptor) {
				this.deliveryDescriptor = (IPDeliveryDescriptor) param;
				this.descriptorType = new Integer(
						DeliveryDescriptorType.TYPE_IP);
			} else {
				throw new IllegalArgumentException();
			}
		}
	}
}
