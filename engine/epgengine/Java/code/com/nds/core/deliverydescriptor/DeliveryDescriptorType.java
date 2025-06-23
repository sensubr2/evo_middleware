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
 *  Project Name        :  EpgEngine                                            *
 *  Task/Module Name    :  com.nds.DeliveryDescriptor.DeliveryDescriptorType	*
 *  File Name           :  DeliveryDescriptorType    	                        *
 *  Author              :  Ajith J                              				*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to expose delivery descriptor type 		*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.deliverydescriptor;

/**
 * DeliveryDescriptorType interface is to holds the delivery descriptor type
 * constants
 */
public interface DeliveryDescriptorType {

	/**
	 * Satellite delivery descriptor type
	 */
	public static final byte TYPE_SATELLITE = 0;

	/**
	 * Cable delivery descriptor type
	 */
	public static final byte TYPE_CABLE = 1;

	/**
	 * Terrestrial delivery descriptor type
	 */
	public static final byte TYPE_TERRESTRIAL = 2;

	/**
	 * IP delivery descriptor type
	 */
	public static final byte TYPE_IP = 3;

}