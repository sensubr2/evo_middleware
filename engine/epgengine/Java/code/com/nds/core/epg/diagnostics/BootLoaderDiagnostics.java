/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine 
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  BootLoaderDiagnostics.java
 *  Author              :  Ashishg
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
import com.nds.core.epg.system.transportstream.ATSCTerrestrialDeliveryDescriptorImpl;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
import com.nds.core.epg.system.transportstream.CableDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.IPDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.SatelliteDeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.Terrestrial2DeliveryDescriptorImpl;
import com.nds.core.epg.system.transportstream.TerrestrialDeliveryDescriptorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.IPAddressDescriptor;
import com.nds.epg.system.transportstream.IPHostNameDescriptor;
import com.nds.epg.system.transportstream.TransportStream;

/**
 * The <code>BootLoaderDiagnostics</code> provides methods to get the
 * diagnostics information related to the Boot Loader.
 */
public class BootLoaderDiagnostics {

	/**
	 * Source type is NVRAM to get the active delivery descriptor
	 */
	public static final int FDCA_INFO_SRC_TYPE_NVRAM = 0;

	/**
	 * Source type is FLASH to get the active delivery descriptor
	 */
	public static final int FDCA_INFO_SRC_TYPE_FLASH_HEADER = 1;

	/**
	 * Get the Version of Boot Loader.
	 * 
	 * @return int - An version of boot loader.
	 * @throws DiagnosticsException
	 *             when invalid value is retrieved
	 */
	public int getVersion() throws DiagnosticsException {
		final int bootloader_version = natGetBootLoaderVersion();
		if (bootloader_version < 0) {
			throw new DiagnosticsException(0,
					"Unable to get Boot Loader Version");
		} else {
			return bootloader_version;
		}
	}

	/**
	 * Gets the model id of boot loader 2.
	 * 
	 * @return int - model id
	 * 
	 * @throws DiagnosticsException
	 *             when invalid value is retrieved
	 */
	public int getModelID() throws DiagnosticsException {
		final int modelID = natGetModelID();

		if (modelID < 0) {
			throw new DiagnosticsException(0);
		}

		return modelID;
	}

	private DeliveryDescriptor getActiveIpDeliveryDescriptor()
			throws DiagnosticsException {
		IPDeliveryDescriptorImpl delDescIP = null;
		final Integer descType = new Integer(-1);
		final Integer addProtocol = new Integer(-1);

		if (JNI.OK != natGetLoaderIPDescriptorInfo(addProtocol, descType,
				FDCA_INFO_SRC_TYPE_NVRAM)) {
			throw new DiagnosticsException(0);
		}
		delDescIP = new IPDeliveryDescriptorImpl();
		if (descType.intValue() == IPDeliveryDescriptorImpl.DESCRIPTOR_TYPE_ADDRESS) {
			delDescIP.setIPDescriptor(new IPAddressDescriptor(addProtocol
					.intValue()));
		} else if (descType.intValue() == IPDeliveryDescriptorImpl.DESCRIPTOR_TYPE_HOSTNAME) {
			delDescIP.setIPDescriptor(new IPHostNameDescriptor());
		}
		return (DeliveryDescriptor) delDescIP;
	}

	/**
	 * This method will return Delivery descriptor which is used by boot loader
	 * for software download.
	 *
	 * @return {@link DeliveryDescriptor} - delivery descriptor
	 *
	 * @throws DiagnosticsException
	 *             when invalid value is retrieved
	 */
	public DeliveryDescriptor getActiveDeliveryDescriptor()
			throws DiagnosticsException {
		return getActiveDeliveryDescriptor(FDCA_INFO_SRC_TYPE_NVRAM);
	}

	/**
	 * This method will return Delivery descriptor which is used by boot loader
	 * for software download. The Delivery descriptor will be fetched from NVRAM
	 * FDCA or Flash Header FDCA depending upon the parameter srcType.
	 * 
	 * @param srcType
	 *            - the srcType will tell the location from where to fetch the
	 *            Delivery descriptor. It can be either FDCA_INFO_SRC_TYPE_NVRAM
	 *            or FDCA_INFO_SRC_TYPE_FLASH_HEADER
	 * 
	 * @return {@link DeliveryDescriptor} - delivery descriptor
	 * 
	 * @throws DiagnosticsException
	 *             when invalid value is retrieved
	 * @throws IllegalArgumentException
	 *             when srcType is invalid
	 */
	public DeliveryDescriptor getActiveDeliveryDescriptor(final int srcType)
			throws DiagnosticsException {
		DeliveryDescriptor deliveryDesc;
		final Integer deliveryDescType = new Integer(-1);

		if ((srcType < FDCA_INFO_SRC_TYPE_NVRAM)
				|| (srcType > FDCA_INFO_SRC_TYPE_FLASH_HEADER)) {
			throw new IllegalArgumentException("Invalid source type");
		}

		if (JNI.OK != natGetLoaderDeliveryDescriptorType(deliveryDescType,
				srcType)) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}

		switch (deliveryDescType.intValue()) {
		case TransportStream.TS_TYPE_SATELLITE:
			deliveryDesc = new SatelliteDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_CABLE:
			deliveryDesc = new CableDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_IP:
			deliveryDesc = this.getActiveIpDeliveryDescriptor();
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL:
			deliveryDesc = new TerrestrialDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL_2:
			deliveryDesc = new Terrestrial2DeliveryDescriptorImpl();
			break;

		//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
		case TransportStream.TS_TYPE_ATSC_TERRESTRIAL:
			deliveryDesc = new ATSCTerrestrialDeliveryDescriptorImpl();
			break;
		//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//

		default:
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}

		if (JNI.OK != natGetLoaderDeliveryDescriptor(
				deliveryDescType.intValue(), deliveryDesc, srcType)) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return deliveryDesc;
	}

	private static native int natGetBootLoaderVersion();

	private static native int natGetModelID();

	private static native int natGetLoaderDeliveryDescriptorType(
			Integer deliveryDescType, int srcType);

	private static native int natGetLoaderIPDescriptorInfo(Integer addType,
			Integer descType, int srcType);

	private static native int natGetLoaderDeliveryDescriptor(
			int deliveryDescType, DeliveryDescriptor deliveryDesc, int srcType);
}

