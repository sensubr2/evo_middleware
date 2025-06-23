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
 *  Project Name        :  EPGEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  ActiveTransportStreamInfoImpl.java                     		*
 *  Author              :  Rajesh Jain                                       	*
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

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.transportstream.ActiveTransportStreamInfo;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.IPAddressDescriptor;
import com.nds.epg.system.transportstream.IPHostNameDescriptor;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;

/**
 * Active TransportStream tells which Transport stream is active.
 */

public class ActiveTransportStreamInfoImpl implements ActiveTransportStreamInfo {

	private Integer activeTPID = new Integer(0);

	private Integer originalNetorkID = new Integer(0);

	private Integer tsType = new Integer(-1);

	public ActiveTransportStreamInfoImpl() {
		natGetActiveTransportStreamInfo(this.originalNetorkID, this.activeTPID,
				this.tsType);
	}

	/**
	 * Gives the Active Transport stream delivery descriptor.
	 * 
	 * @return object DeliveryDescriptor.
	 */
	public DeliveryDescriptor getActiveDeliveryDescriptor()
			throws TransportStreamException {

		DeliveryDescriptor activeDescriptor;
		int retValue = JNI.ERROR;

		switch (this.tsType.intValue()) {
		case TransportStream.TS_TYPE_SATELLITE:
			activeDescriptor = new SatelliteDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_CABLE:
			activeDescriptor = new CableDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_IP: {
			IPDeliveryDescriptorImpl delDescIP = null;
			final Integer descType = new Integer(0);
			final Integer addProtocol = new Integer(0);
			
			activeDescriptor = new IPDeliveryDescriptorImpl();
			retValue = natGetIPDescriptorInfo(addProtocol, descType);
			if (retValue != JNI.OK) {
				throw new TransportStreamException(0,
						"Unable to get delivery descriptor");
			}
			delDescIP = (IPDeliveryDescriptorImpl) activeDescriptor;
			if (descType.intValue() == IPDeliveryDescriptorImpl.DESCRIPTOR_TYPE_ADDRESS) {
				delDescIP.setIPDescriptor(new IPAddressDescriptor(addProtocol.intValue()));
			} else if (descType.intValue() == IPDeliveryDescriptorImpl.DESCRIPTOR_TYPE_HOSTNAME) {
				delDescIP.setIPDescriptor(new IPHostNameDescriptor());
			}
			activeDescriptor = delDescIP;
		}
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL:
			activeDescriptor = new TerrestrialDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL_2:
			activeDescriptor = new Terrestrial2DeliveryDescriptorImpl();
			break;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
        case TransportStream.TS_TYPE_ATSC_TERRESTRIAL:
            activeDescriptor = new ATSCTerrestrialDeliveryDescriptorImpl();
            break;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//

		default:
			throw new TransportStreamException(0, "Invalid transportStreamType");
		}
		retValue = natGetActiveDeliveryDescriptor(this.tsType.intValue(),
				activeDescriptor);

		if (retValue == TransportStreamException.NO_DELIVERY_DESC_FOR_REGION) {
			throw new TransportStreamException(
					TransportStreamException.NO_DELIVERY_DESC_FOR_REGION);
		} else if (retValue != JNI.OK) {
			throw new TransportStreamException(0,
					"Unable to get delivery descriptor");
		}
		return activeDescriptor;
	}

	/**
	 * It tells the JEPG about whether home transponder is running or not.
	 * 
	 * @return boolean value.
	 * @true for Home TS running
	 * @false for if other TS is running.
	 */
	public boolean IsHomeTransponderActive() throws TransportStreamException {
		boolean homeTSRunning = true;
		homeTSRunning = natIsHomeTransponderActive();
		return homeTSRunning;

	}

	/**
	 * This Api gives the Active Transport stream ID.
	 * 
	 * @return the Id of active TS.
	 */
	public int getActiveTransponderId() throws TransportStreamException {
		if (activeTPID.intValue() < 0) {
			throw new TransportStreamException(0,
					"Transponder ID not available");
		}
		return activeTPID.intValue();
	}

	/**
	 * This Api gives the Active Network ID.
	 * 
	 * @return Network ID.
	 */
	public int getActiveOriginalNetworkId() throws TransportStreamException {
		if (originalNetorkID.intValue() < 0) {
			throw new TransportStreamException(0,
					"Transponder ID not available");
		}
		return originalNetorkID.intValue();

	}

	/**
	 * Returns type of Transport Stream.
	 * 
	 * @return byte TS_TYPE_SATELLITE or TS_TYPE_CABLE or TS_TYPE_TERRESTRIAL
	                or TS_TYPE_TERRESTRIAL_2
	 *
	 * @throws TransportStreamException
	 *             If transport stream is not available or unable to get
	 *             transport stream info
	 */
	public byte getActiveTransportStreamType() throws TransportStreamException {
		if (((tsType.intValue() < TransportStream.TS_TYPE_SATELLITE)
				|| (tsType.intValue() > TransportStream.TS_TYPE_TERRESTRIAL_2))
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
                && (tsType.intValue() != TransportStream.TS_TYPE_ATSC_TERRESTRIAL)
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
                )
				{
			throw new TransportStreamException(0,
					"Transport stream not available");
		}
		return (byte) tsType.intValue();
	}

	private static native int natGetActiveDeliveryDescriptor(int type,
			DeliveryDescriptor activeDescriptor);

	private static native int natGetActiveTransportStreamInfo(
			Integer networkID, Integer transponderID, Integer tsType);

	private static native boolean natIsHomeTransponderActive();

	private static native int natGetIPDescriptorInfo(Integer addType,
			Integer descType);
}
