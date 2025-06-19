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
 *  File Name           :  IPVendorInfo.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 *
 *******************************************************************************/

package com.nds.core.vod;

import com.nds.core.deliverydescriptor.DeliveryDescriptor;
import com.nds.core.deliverydescriptor.IPDeliveryDescriptor;

/**
 * This class need to be extended by all the IP VOD vendor classes.
 */
public abstract class IPVendorInfo implements VendorInfo {

	private IPDeliveryDescriptor ipParam = null;

	/**
	 * Constructor
	 */
	protected IPVendorInfo() {
		this.ipParam = null;
	}

	/**
	 * Method to set the delivery descriptor parameters for IP VOD
	 *
	 * @param param
	 *            Valid IPDeliveryDescriptor.
	 *
	 * @throws IllegalArgumentException
	 *             If Null object is passed or if parameter is not instance of
	 *             IPDeliveryDescriptor.
	 */
	public void setDeliveryDescriptor(DeliveryDescriptor param)
			throws IllegalArgumentException {
		if (((param != null) && !(param instanceof IPDeliveryDescriptor))
				|| (param == null)) {
			throw new IllegalArgumentException();
		}else{
			this.ipParam = (IPDeliveryDescriptor) param;
		}
	}
}
