/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :   EPG Engine
 *  Task/Module Name    :   com.nds.core
 *  File Name           :   TransportStreamUtil.java
 *  Author              :   Rajendrak
 *  Originated          :
 *  Description         :   Interface to deal with TransportStream Utilities
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   0.1  $$Author:   rajendrak  $$Date:   Jul 04 2012  18:26:08  $
 *
 ******************************************************************************/

package com.nds.core;

import com.nds.core.deliverydescriptor.DeliveryDescriptor;
import com.nds.core.deliverydescriptor.DeliveryDescriptorType;
import com.nds.core.deliverydescriptor.SatelliteDeliveryDescriptor;
import com.nds.core.deliverydescriptor.CableDeliveryDescriptor;
import com.nds.core.deliverydescriptor.TerrestrialDeliveryDescriptor;
import com.nds.core.deliverydescriptor.IPDeliveryDescriptor;

/**
 * TransportStreamUtil interface is used for handling TS informations
 */
public class TransportStreamUtil {

	/**
	 * Table Type - NIT
	 */
	public static final int NIT_TABLE_ID = 0x0040;

	/**
	 * Table Type - SDT
	 */
	public static final int SDT_TABLE_ID = 0x0042;

	/**
	 * Table Type - BAT
	 */
	public static final int BAT_TABLE_ID = 0x004A;

	/**
	 * Stream Type - Live
	 */
	public static final int STREAM_TYPE_LIVE = 0x0001;

	/**
	 * Stream Type - Playback
	 */
	public static final int STREAM_TYPE_PLAYBACK = 0x0004;

	private static final String DVB_SCHEMA = "dvb://";

	private boolean isDVBSchema(final String url) {
		boolean flag = false;
		if (url != null) {
			if ((url.length() > DVB_SCHEMA.length())
					&& (url.substring(0, DVB_SCHEMA.length())
							.equals(DVB_SCHEMA))) {
				flag = true;
			}
		}
		return flag;
	}

	private int getDescriptorType(final DeliveryDescriptor deliveryDescriptor)
			throws STBException {

		int descriptorType = DeliveryDescriptorType.TYPE_CABLE;

		if (deliveryDescriptor instanceof SatelliteDeliveryDescriptor) {
			descriptorType = DeliveryDescriptorType.TYPE_SATELLITE;
		} else if (deliveryDescriptor instanceof CableDeliveryDescriptor) {
			descriptorType = DeliveryDescriptorType.TYPE_CABLE;
		} else if (deliveryDescriptor instanceof TerrestrialDeliveryDescriptor) {
			descriptorType = DeliveryDescriptorType.TYPE_TERRESTRIAL;
		} else if (deliveryDescriptor instanceof IPDeliveryDescriptor) {
			descriptorType = DeliveryDescriptorType.TYPE_IP;
		} else {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}

		return descriptorType;
	}

	/**
	 * This interface is used to get the descriptor information from specified
	 * Table Type. Currently used to get SO, Region code and Logical Screen descriptor.
	 *
	 * @param descriptorTag
	 *            - The value is define by broadcaster.
	 *
	 * @param tableType
	 *            Input the table type for which information is required.
	 *            {@link com.nds.core.TransportStreamUtil#NIT_TABLE_ID} or
	 *            {@link com.nds.core.TransportStreamUtil#SDT_TABLE_ID} or
	 *            {@link com.nds.core.TransportStreamUtil#BAT_TABLE_ID}
	 *
	 * @return descriptor information in byte array
	 *
	 * @throws STBException
	 *             throws ILLEGAL_ARGUMENT, If table type is invalid. throws
	 *             DATA_NOT_AVAILABLE, If data is not able to retrive.
	 *
	 */
	public byte[] getDescriptorInfo(final int tableType, final int descriptorTag)
			throws STBException {

		byte[] descriptorInfo = null;

		if ((tableType == NIT_TABLE_ID) ||
			(tableType == SDT_TABLE_ID) ||
			(tableType == BAT_TABLE_ID)) {
			descriptorInfo = natGetDescriptorInfo(tableType, descriptorTag);
			if (descriptorInfo == null) {
				throw new STBException(STBException.DATA_NOT_AVAILABLE);
			}
		} else {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}
		return descriptorInfo;
	}

	/**
	 * Method to set the delivery descriptor parameters for Live or VOD
	 * Playback.
	 *
	 * @param deliveryDescriptor
	 *            Valid DeliveryDescriptor for Satellite/Cable/Terrestrial/IP
	 *
	 * @param url
	 *            DVB format URL. TS_ID, NW_ID and service ID will be
	 *            considered, component tags in the DVB URL will be ignored
	 * @see com.nds.core.ServiceSelection#tuneToDVBService()
	 *
	 * @param streamType
	 *            Input the streamType for which information need to set.
	 *            {@link com.nds.core.TransportStreamUtil#STREAM_TYPE_PLAYBACK}
	 *            or {@link com.nds.core.TransportStreamUtil#STREAM_TYPE_LIVE}
	 *
	 * @throws STBException
	 *             throws ILLEGAL_ARGUMENT, If argument is NULL or passing the
	 *             unspecified streamType or not able to process by given input
	 */
	public void setDeliveryDescriptor(
			final DeliveryDescriptor deliveryDescriptor, final String url,
			final int streamType) throws STBException {

		if ((isDVBSchema(url) == false)
				|| (deliveryDescriptor == null)
				|| ((streamType != STREAM_TYPE_PLAYBACK) && (streamType != STREAM_TYPE_LIVE))) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}

		if (natSetDeliveryParameters(deliveryDescriptor, url.getBytes(),
				streamType, getDescriptorType(deliveryDescriptor)) != 0) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}
	}

	/**
	 * Method to clear the already set delivery descriptor parameters for VOD
	 * Playback.
	 *
	 * @param url
	 *            DVB format URL. TS_ID, NW_ID and service ID will be
	 *            considered, component tags in the DVB URL will be ignored
	 * @see com.nds.core.ServiceSelection#tuneToDVBService()
	 *
	 * @param streamType
	 *            Input the streamType for which information need to get.
	 *            {@link com.nds.core.TransportStreamUtil#STREAM_TYPE_PLAYBACK}
	 *            or {@link com.nds.core.TransportStreamUtil#STREAM_TYPE_LIVE}
	 *
	 * @throws STBException
	 *             throws ILLEGAL_ARGUMENT, If url is NULL or passing the
	 *             unspecified streamType or not able to process by given input
	 */
	public void clearDeliveryDescriptor(final String url, final int streamType)
			throws STBException {

		if ((isDVBSchema(url) == false)
				|| ((streamType != STREAM_TYPE_PLAYBACK) && (streamType != STREAM_TYPE_LIVE))) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}

		if (natClearDeliveryParameters(url.getBytes(), streamType) != 0) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}
	}

	private static native byte[] natGetDescriptorInfo(int tableType,
			int descriptorTag);

	private static native int natSetDeliveryParameters(
			DeliveryDescriptor deliveryDescriptor, byte[] url, int streamType,
			int descriptorType);

	private static native int natClearDeliveryParameters(byte[] url,
			int streamType);
}
