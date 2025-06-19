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
 *  Task/Module Name    :  com.nds.core.deliverydescriptor
 *  File Name           :  IPDeliveryDescriptors.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 *******************************************************************************/

package com.nds.core.deliverydescriptor;


/**
 * <P>
 * <code>IPDeliveryDescriptor</code> helps to control the tunning
 * parameters for an IP box.
 * </P>
 */
public class IPDeliveryDescriptor implements DeliveryDescriptor {
	public static final byte DESCRIPTOR_TYPE_ADDRESS = 0x00;

	public static final byte DESCRIPTOR_TYPE_HOSTNAME = 0x01;

	/**
	 * IP stream of type AV.
	 */
	public static final int IP_STREAM_TYPE_AV = 1;

	/**
	 * IP Stream of type OCT_DATA.
	 */
	public static final int IP_STREAM_TYPE_OCT_DATA = 2;

	/**
	 * IP Stream of type SI_DATA.
	 */
	public static final int IP_SREAM_TYPE_SI_DATA = 3;

	/**
	 * IP Stream of type CA_DATA.
	 */
	public static final int IP_SREAM_TYPE_CA_DATA = 4;

	/**
	 * IP Stream of type ALL.
	 */
	public static final int IP_SREAM_TYPE_ALL = 0xFF;

	private IPDescriptor ipDescriptor;

	private int streamType;

	private byte descriptorType;

	/**
	 * Default Constructor
	 */
	public IPDeliveryDescriptor() {
		this.ipDescriptor = null;
		this.streamType = 0;
		this.descriptorType = 0;
	}

	/**
	 * Constructor
	 * 
	 * @throws DeliveryDescriptorException
	 *             if invalid index passed
	 */
	public IPDeliveryDescriptor(int index) throws DeliveryDescriptorException {
		this.ipDescriptor = null;
		this.streamType = 0;
		this.descriptorType = natGetIPDescriptorType(index);
		switch (this.descriptorType) {
		case DESCRIPTOR_TYPE_ADDRESS:
			this.ipDescriptor = new IPAddressDescriptor();
			break;
		case DESCRIPTOR_TYPE_HOSTNAME:
			this.ipDescriptor = new IPHostNameDescriptor();
			break;
		default:
			throw new DeliveryDescriptorException(
					DeliveryDescriptorException.INVALID_IP_DELIVERY_DESC_TYPE,
					"Invalid IPDelivery Descriptor type");
		}
	}

	public int getStreamType() {
		return this.streamType;
	}

	public void setStreamType(int streamType) {
		this.streamType = streamType;
	}

	public IPDescriptor getIPDescriptor() {
		return this.ipDescriptor;
	}

	/**
	 * sets the IP descriptor
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid descriptor passed
	 */
	public void setIPDescriptor(IPDescriptor ipDescriptor) {
		if (null == ipDescriptor) {
			throw new IllegalArgumentException();
		}
		if (ipDescriptor instanceof IPAddressDescriptor) {
			this.ipDescriptor = new IPAddressDescriptor(ipDescriptor);
			this.descriptorType = DESCRIPTOR_TYPE_ADDRESS;
		} else if (ipDescriptor instanceof IPHostNameDescriptor) {
			this.ipDescriptor = new IPHostNameDescriptor(ipDescriptor);
			this.descriptorType = DESCRIPTOR_TYPE_HOSTNAME;
		} else {
			throw new IllegalArgumentException();
		}
	}

	public byte getDescriptorType() {
		return this.descriptorType;
	}

	private static native byte natGetIPDescriptorType(int index);
}
