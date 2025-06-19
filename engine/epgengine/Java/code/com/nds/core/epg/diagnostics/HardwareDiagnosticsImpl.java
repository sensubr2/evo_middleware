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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  HardwareDiagnosticsImpl.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.diagnostics.HardwareDiagnostics;
import com.nds.epg.diagnostics.STBProperty;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * The <code>HardwareDiagnostics</code> interface provides methods to get all
 * the hardware diagnostics information.
 */

public final class HardwareDiagnosticsImpl implements HardwareDiagnostics {
	//[FEATURE_SERIAL_NUMBER_FROM_SERIAL_PARTITION_START]//
	/**
	 * Serial number of the STB in ASCII format in byte[]
	 */
	private byte[] serialNumberArray;
	//[FEATURE_SERIAL_NUMBER_FROM_SERIAL_PARTITION_END]//
	/**
	 * Manufacturer ID of the STB
	 */
	private int manufacturerID;

	/**
	 * Model number of the STB
	 */
	private int STBModel;

	/**
	 * Hardware ID of the STB
	 */
	private int hardwareID;

	/**
	 * Serial number of the STB
	 */
	private long serialNumber;

	/**
	 * Native method that gets the <code>HardwareDiagnosticsImpl</code>
	 * related information
	 * 
	 * @param data
	 *            Instance of <code>HardwareDiagnosticsImpl</code> object
	 * @return status code of the execution of the native method
	 */
	private static native int natGetHardwareDiagnostics(
			HardwareDiagnosticsImpl data);

	/**
	 * Constructs an <code>HardwareDiagnosticsImpl</code>
	 */
	public HardwareDiagnosticsImpl() {
		natGetHardwareDiagnostics(this);
	}
	//[FEATURE_SERIAL_NUMBER_FROM_SERIAL_PARTITION_START]//
	/**
	 * Get the Serial number of STB in form of ASCII value in byte[]
	 *
	 * @return Serial number in byte[] format
	 * @see com.nds.epg.diagnostics.HardwareDiagnostics#getSerialNumberArray()
	 */
	public byte[] getSerialNumberArray() {
		return serialNumberArray;
	}
	//[FEATURE_SERIAL_NUMBER_FROM_SERIAL_PARTITION_END]//
	/**
	 * Get the Serial number of STB of the hardware
	 *
	 * @return a long denoting the Serial number
	 * @see com.nds.epg.diagnostics.HardwareDiagnostics#getSerialNumber()
	 */
	public long getSerialNumber() {
		return serialNumber;
	}

	/**
	 * Get the Manufacturer ID of STB ID of the hardware
	 * 
	 * @return an int denoting the Manufacturer
	 * @see com.nds.epg.diagnostics.HardwareDiagnostics#getManufacturerID()
	 */
	public int getManufacturerID() {
		return manufacturerID;
	}

	/**
	 * Get the Model of the STB
	 * 
	 * @return an int denoting the Model of the hardware
	 */
	public int getSTBModel() {
		return STBModel;
	}

	/**
	 * Get the Hardware ID
	 * 
	 * @return an int the hardware identification of STB
	 */
	public int getHardwareID() {
		return hardwareID;
	}

	/**
	 * @deprecated. This API is deprecated. Please do not use this.
	 *
	 * Get the STB Property data associated with given property
	 * 
	 * @return string associated with property or null string if api fails to get data
	 */
	public String getSTBProperty(final byte property)throws InvalidParameterException{
		if ((property < STBProperty.PROPERTY_STB_MANUFACTURER_NAME) || (property >STBProperty.PROPERTY_OPERATOR_SN)){
			throw new InvalidParameterException(0,"Invalid STB property");
		}
		return natGetSTBProperty(property);
	}

	/**	
	 * Get the STB Property data associated with given property
	 * 
	 * @return string associated with property or null string if api fails to get data
	 */
	public String getSTBProperty(final int property){
		return natGetSTBProperty(property);
	}


	private static native String natGetSTBProperty(int property);
	
}