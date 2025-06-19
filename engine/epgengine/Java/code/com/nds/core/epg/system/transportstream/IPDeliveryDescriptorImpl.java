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
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  IPDeliveryDescriptorImpl.java                     	*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP Delivery descriptor		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.IPAddressDescriptor;
import com.nds.epg.system.transportstream.IPDeliveryDescriptor;
import com.nds.epg.system.transportstream.IPDescriptor;
import com.nds.epg.system.transportstream.IPHostNameDescriptor;

public class IPDeliveryDescriptorImpl implements IPDeliveryDescriptor {
	public static final byte DESCRIPTOR_TYPE_ADDRESS = 0x00;

	public static final byte DESCRIPTOR_TYPE_HOSTNAME = 0x01;

	private IPDescriptor ipDescriptor;

	private int streamType;

	private byte descriptorType;

	public IPDeliveryDescriptorImpl() {
		this.ipDescriptor = null;
		this.streamType = 0;
		this.descriptorType = 0;
	}

	public IPDeliveryDescriptorImpl(int index) throws PersistentStoreException {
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
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_INVALID_DATA,
					"Invalid IPDelivery Descriptor read");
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

	public void setIPDescriptor(IPDescriptor ipDescriptor){
		if (null == ipDescriptor) {
			throw new IllegalArgumentException("null IPDescriptor passed");
		}
		if (ipDescriptor instanceof IPAddressDescriptor) {
			this.ipDescriptor = new IPAddressDescriptor(ipDescriptor);
			this.descriptorType = DESCRIPTOR_TYPE_ADDRESS;
		} else if (ipDescriptor instanceof IPHostNameDescriptor) {
			this.ipDescriptor = new IPHostNameDescriptor(ipDescriptor);
			this.descriptorType = DESCRIPTOR_TYPE_HOSTNAME;
		} else {
			throw new IllegalArgumentException("Invalid IPDescriptor passed");
		}
	}
	
	public byte getDescriptorType(){
		return this.descriptorType;
	}
	
	private static native byte natGetIPDescriptorType(int index);
}
