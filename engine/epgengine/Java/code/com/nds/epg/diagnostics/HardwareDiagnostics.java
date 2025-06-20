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
 *  File Name           :  HardwareDiagnostics.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.appbase.InvalidParameterException;
/**
 * The <code>HardwareDiagnostics</code> interface provides methods to get the
 * hardware diagnostics information.
 */
public interface HardwareDiagnostics {
	//[FEATURE_SERIAL_NUMBER_FROM_SERIAL_PARTITION_START]//
	/**
	 * Get the Serial number of STB hardware in ASCII format
	 *
	 * @return serial number of the STB ASCII value in byte[]
	 */
	public byte[] getSerialNumberArray();
	//[FEATURE_SERIAL_NUMBER_FROM_SERIAL_PARTITION_END]//
	/**
	 * Get the Serial number of STB hardware
	 * 
	 * @return serial number of the STB
	 */
	public long getSerialNumber();

	/**
	 * Get the Manufacturer ID of STB hardware
	 * 
	 * @return manufacturer ID of the STB
	 */
	public int getManufacturerID();

	/**
	 * Get the Model of the STB
	 * 
	 * @return an int denoting the Model of the hardware
	 */
	public int getSTBModel();

	/**
	 * Get the Hardware ID
	 * 
	 * @return an int the hardware identification of STB
	 */
	public int getHardwareID();

	/**
	 * @deprecated. This API is deprecated. Please do not use this.
	 *
	 * Get the STB Property data associated with given property
	 * 
	 * @return string associated with property or null string if api fails to get data
	 */
	public String getSTBProperty(byte property)throws InvalidParameterException;

	/**
	 * Get the STB Property data associated with given property
	 * 
	 * @return string associated with property or null string if api fails to get data
	 */
	public String getSTBProperty(int property);

}