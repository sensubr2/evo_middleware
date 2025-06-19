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
 *  File Name           :  CableVendorInfo.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 *
 *******************************************************************************/

package com.nds.core.vod;

import com.nds.core.deliverydescriptor.CableDeliveryDescriptor;
import com.nds.core.deliverydescriptor.DeliveryDescriptor;

/**
 * This class need to be extended by all the Cable VOD vendor classes.
 */
public abstract class CableVendorInfo implements VendorInfo {

	private CableDeliveryDescriptor cableParam = null;

	/**
	 * Constructor
	 */
	protected CableVendorInfo() {
		this.cableParam = null;
	}

	/**
	 * Method to set the delivery descriptor for Cable VOD
	 * 
	 * @param param
	 *            Valid CableDeliveryDescriptor.
	 * 
	 * @throws IllegalArgumentException
	 *             If Null object is passed or if parameter is not instance of
	 *             CableDeliveryDescriptor.
	 */
	public void setDeliveryDescriptor(DeliveryDescriptor param)
			throws IllegalArgumentException {
		if (((param != null) && !(param instanceof CableDeliveryDescriptor))
				|| (param == null)) {
			throw new IllegalArgumentException();
		} else {
			this.cableParam = (CableDeliveryDescriptor) param;
		}
	}
}
