/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  HDPort.Java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;

import com.nds.epg.system.Port;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * This interface provides the basic functionality of High Definition display
 * port.It allows the application to perform different set/get operations for
 * changing the settings associated with a HD Port.
 */
public interface HDPort extends Port {

	/**
	 * The available display resolutions for the port can be obtained by reading
	 * the EDID blocks.
	 * 
	 * @return HDResInfoList containing objects of HDResInfo.
	 * @throws HDException
	 *             if the EDID blocks cannot be read or the port is invalid
	 */
	public HDResInfoList getSupportedResolutions() throws HDException;

	/**
	 * The function is used to specify user preferred resolutions for an AV
	 * port.The application should set the preferred resolutions by calling
	 * setAsPreferred() for the HDResInfo Object that is contained in the
	 * HDResInfoList.
	 * 
	 * @param HDResInfoList
	 *            The list of preferred resolutions
	 * 
	 * @throws HDException
	 *             when unable to set the preferred resolutions.
	 */
	public void setPreferredResolutions(HDResInfoList resList)
			throws HDException;

	/**
	 * To check whether the port passed as an argument is enabled or not
	 * 
	 * @return boolean indicating if the port is in enabled or not
	 * @throws HDException
	 *             when unable to retreive the port status
	 */
	public boolean isEnabled() throws HDException;

	/**
	 * Enable or disable video output on specified port
	 * 
	 * @param enable -
	 *            true to enable, false disable
	 * @throws HDException
	 *             when enabling/disabling the output port has failed
	 */
	public void enableOutputPort(boolean enable) throws HDException;

	/**
	 * Get the current video output resolution on the HDMI and Analog component
	 * ports
	 * 
	 * @return HDResInfo The active resolution info
	 * @throws HDException
	 *             when unable to get the resolution info
	 */
	public HDResInfo getActiveResolution() throws HDException;

	/**
	 * Forces the output resolution to change to specified mode, even if the
	 * resolution is not registered as a supported output resolution.
	 * 
	 * @param HDResInfo -
	 *            Output resolution to switch to, overriding any declared
	 *            resolution modes that are supported/unsupported.
	 * @throws HDException
	 *             when setting the resolution for the port has failed.
	 */
	public void setActiveResolution(HDResInfo resInfo) throws HDException;

	/**
	 * Retrieves the resolution from NVRAM which was stored before Down
	 * Conversion was applied based on the pBit status.
	 * 
	 * @return int Or'ed value of resolution and refresh rates.
	 * @throws HDException
	 *             When the retrieval from NVRAM fails.
	 */
	public int getPbitDCRes() throws HDException;

	/**
	 * Stores the resolution to NVRAM which will be used to restore when the
	 * Down Conversion is pBit is reverted.
	 * 
	 * @param resolution
	 *            Or'ed value of resolution and refresh rates.
	 * @throws HDException
	 *             When storing to NVRAM fails.
	 */
	public void setPbitDCRes(int resolution) throws HDException;

	/**
	 * If user wants to save the properties which has been to HDPort, they have
	 * to call this API. Otherwise Engine will not remember the last settings of
	 * the port properties after the Box restarted
	 * 
	 * @throws PersistentStoreException
	 *             when storing the data in the NVRAM has failed
	 */
	public void commit() throws PersistentStoreException;

	/**
	 * Gets the diagnostics information describing the current ztate of the port
	 * including video output format and copy protection status
	 * 
	 * @param portType
	 *            port for which the diagnostics info has to be retrieved
	 * 
	 * @throws HDException
	 *             when the diagnostics information cannot be retrieved.
	 */
	public HDDiagnostics getDiagnostics(byte portType) throws HDException;

	/**
	 * @deprecated Use VideoOutputGroup.setTransientAspectRatioDisplayFormat()
	 * and VideoOutputGroup.applyTransientAspectRatioDisplayFormat<br>
	 * Set the Display Format setting, only for the current channel. <br>
	 * Application can set the Dispaly format According to Aspect Ratio. Display
	 * Format settings will be reset with NVARM value on channel change.
	 * 
	 * @param transientDisplayFormat
	 *            The display mode to be chosen for display when there is a
	 *            mismatch in the aspect ratios.
	 * @throws HDException
	 *             when unable to set the display mode
	 */
	public void setTransientDisplayFormat(int transientDisplayFormat) throws HDException;

	/**
	 * @deprecated Use VideoOutputGroup.getCurrentDisplayFormat()<br>
	 * Get the Transient display format value for HD <br>
	 * Display Format settings will be reset with NVARM value on channel change.
	 * 
	 * @see com.nds.epg.system.DisplayModeType Display Mode
	 * 
	 * @return the Transient display Fromat.
	 * @throws HDException
	 *             when unable to Get the display mode
	 */
	public int getTransientDisplayFormat() throws HDException;

	/**
	 * Method to get the Extended Display Identification Data (EDID) information
	 * of the port.
	 *
	 * @return EDID byte array.
	 *
	 * @throws HDException
	 *             when unable to Get the EDID info
	 */
	public byte[] getEDID() throws HDException;
}
