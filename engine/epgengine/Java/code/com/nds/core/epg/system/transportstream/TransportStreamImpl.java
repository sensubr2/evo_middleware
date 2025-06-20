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
 *  File Name           :  TransportStreamImpl.java                     		*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:12:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.IPDeliveryDescriptor;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;
import com.nds.epg.system.transportstream.TerrestrialDeliveryDescriptor;
import com.nds.epg.system.transportstream.Terrestrial2DeliveryDescriptor;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;

/**
 * <p>
 * TransportStreamList interface
 * </p>
 * class for handilg list of TransportStreams (for storing Entrypoint values)
 */
public class TransportStreamImpl implements TransportStream {

	/**
	 * An instance of <code>DVBDeliveryDescriptor</code>, could be either
	 * <code>SatelliteDeliveryDescriptor</code> or
	 * <code>CableDeliveryDescriptor</code>
	 */
	private DeliveryDescriptor deliveryDesc;

	/**
	 * Transport Stream type, could be TS_TYPE_SATELLITE, TS_TYPE_CABLE or
	 * TS_TYPE_TERRESTRIAL
	 */
	private String transportStreamName;

	/**
	 * Transport Stream type, could be TS_TYPE_SATELLITE, TS_TYPE_CABLE or
	 * TS_TYPE_TERRESTRIAL or TS_TYPE_TERRESTRIAL_2
	 */
	private int transportStreamType;

	/**
	 * Stores the actuall index of the transport stream, inside a transport
	 * stream list.
	 */
	private int tsIndex;

	/**
	 * Empty constructor
	 */
	public TransportStreamImpl(int tsIndex) {
		this.transportStreamName = new String();
		this.transportStreamType = JNI.ERROR;
		this.deliveryDesc = null;
		this.tsIndex = tsIndex;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public DVBDeliveryDescriptor getDeliveryDescriptor() {
		DVBDeliveryDescriptor dd = null;
		
		if(this.transportStreamType != (int) TS_TYPE_IP){
			dd = (DVBDeliveryDescriptor) deliveryDesc;
		}
		
		return dd;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public void setDeliveryDescriptor(DVBDeliveryDescriptor deliveryDescriptor)
			throws InvalidParameterException {

		if (deliveryDescriptor == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if ((deliveryDescriptor instanceof SatelliteDeliveryDescriptor) == true) {
			this.transportStreamType = (int)TS_TYPE_SATELLITE;
		}
		if ((deliveryDescriptor instanceof CableDeliveryDescriptor) == true) {
			this.transportStreamType = (int)TS_TYPE_CABLE;
		}

		this.deliveryDesc = deliveryDescriptor;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public String getTransportStreamName() {
		return transportStreamName;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public void setTransportStreamName(String transportStreamName)
			throws InvalidParameterException {

		if (transportStreamName == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		this.transportStreamName = transportStreamName;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public byte getTransportStreamType() {
		return (byte)transportStreamType;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public void setTransportStreamType(byte transportStreamType)
			throws InvalidParameterException {

		if ((transportStreamType < TransportStream.TS_TYPE_SATELLITE)
				|| (transportStreamType > TransportStream.TS_TYPE_TERRESTRIAL)) {
			throw new InvalidParameterException(0,
					"Invalid Transport Stream type");
		}
		this.transportStreamType = (int)transportStreamType;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStream
	 */
	public DeliveryDescriptor getDeliveryDescriptorEx() {
		return deliveryDesc;
	}

	public void setDeliveryDescriptorEx(DeliveryDescriptor deliveryDescriptor)
			throws InvalidParameterException {
		if (deliveryDescriptor == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if ((deliveryDescriptor instanceof SatelliteDeliveryDescriptor) == true) {
			this.transportStreamType = (int) TS_TYPE_SATELLITE;
		}
		if ((deliveryDescriptor instanceof CableDeliveryDescriptor) == true) {
			this.transportStreamType = (int) TS_TYPE_CABLE;
		}
		if ((deliveryDescriptor instanceof IPDeliveryDescriptor) == true) {
			this.transportStreamType = (int) TS_TYPE_IP;
		}
		if ((deliveryDescriptor instanceof TerrestrialDeliveryDescriptor) == true) {
			this.transportStreamType = (int) TS_TYPE_TERRESTRIAL;
		}
		if ((deliveryDescriptor instanceof Terrestrial2DeliveryDescriptor) == true) {
			this.transportStreamType = (int) TS_TYPE_TERRESTRIAL_2;
		}

		this.deliveryDesc = deliveryDescriptor;
	}
}
