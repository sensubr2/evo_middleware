package com.nds.core.rf4ce;

import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>RF4CEDeviceManager</code> is a Singleton class that is the central point for
 * controlling the RF4CE device Package.
 * </p>
 *
 * <p>
 * <code>RF4CEDeviceManager</code> will provide the functionalities <br>
 * 1. Listening for the Pairing information for the RF4CE devices <br>
 * 2. RF4CE Device info <br>
 * </p>
 *
 */

public abstract class RF4CEDeviceManager {

	private static RF4CEDeviceManager _Instance = null;
	
	/**
	 * Method to get the RF4CEDeviceManager instance.
	 * 
	 * @return Object of RF4CEDeviceManager class.
	 */
	public static RF4CEDeviceManager getInstance() {
		if(_Instance == null) {
				_Instance = new RF4CEDeviceManagerImpl();
			}
		return _Instance;
	}
	
	/**
	 * Method to add listener to receive RF4CE Device Status related events. 
	 * 
	 * @param listener
	 * @see com.nds.core.rf4ce.RF4CEDeviceStatusListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public abstract void addRF4CEDeviceStatusListener(RF4CEDeviceStatusListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to remove listener
	 * 
	 * @param listener
	 * @see com.nds.core.rf4ce.RF4CEDeviceStatusListener
	 * 
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public abstract void removeRF4CEDeviceStatusListener(
			RF4CEDeviceStatusListener listener) throws IllegalArgumentException;

	/**
	 * Method to initiate the scanning of RF4CE device
	 * 
	 * @param profileType - Type of profile for RF4CE device to scan for
	 * 
	 * @param scanTimeout - Timeout value in seconds for the scan
	 * 
	 * @exception RF4CEDeviceException
	 * 				If device scan fails
	 * 
	 * @see com.nds.core.rf4ce.RF4CEDeviceProfileType
	 * 
	 */
	public abstract void startScan(int profileType, int scanTimeout)
		throws RF4CEDeviceException;
	
	/**
	 * This API is used to notify the lower layers from the EPG Application 
	 * about the outcome of the Pairing KeyCode Validation Process. 
	 * 
	 * @param profileType - Type of profile for RF4CE device to set status
	 * 
	 * @param pairingStatus  - Pairing Status after Pin Validation
	 * 
	 * @exception RF4CEDeviceException
	 * 				If setting of Pairing Status Fails
	 * 
	 * @see com.nds.core.rf4ce.RF4CEDeviceProfileType
	 * 
	 * @see com.nds.core.rf4ce.RF4CEDeviceStatusEvent
	 */
	
	public abstract void setPairingStatus (int profileType, int pairingStatus)
		throws RF4CEDeviceException;

	/**
	* Method to get the battery level of the RF4CE device
	* @return battery level of the current RF4CE device
	* 
	* @exception RF4CEDeviceException
	* If device battery information is unavailable
	* 
	*/
	public abstract int getBatteryLevel(int profileType)
		throws RF4CEDeviceException;

	/**
	* Method to get the RF4CE Paired device list
	*
	* @return Paired RF4CE device list
	*
	* @exception RF4CEDeviceException
	* If no paired device available
	*
	*/
	public abstract RF4CEDevice[] getPairedDeviceList()
		throws RF4CEDeviceException;

	/**
	* Method to unpair the paired RF4CE device
	*
	* @throws IllegalArgumentException
	* If the device passed is null
	*
	* @throws RF4CEDeviceException
	* If device not present
	*
	*/
	public abstract void unPairDevice(RF4CEDevice device)
			throws RF4CEDeviceException;

	/**
	 * Method to get Diagnostics of RF4CE Control Unit in STB.
	 *
	 * @throws RF4CEDeviceException
	 *             If device not present
	 *
	 */
	public abstract RF4CEDiagnostics getDiagnostics()
			throws RF4CEDeviceException;

	/**
	 * Method to refresh RF4CE Network of STB. It would bring down and bring up
	 * the PAN of STB, and Pairing Tables will be maintained in tact.
	 * 
	 * @throws RF4CEDeviceException
	 *             When operation is failed.
	 */
	public abstract void refreshNetwork() throws RF4CEDeviceException;

	/**
	 * Method to reset RF4CE Network of STB. It would bring down and bring up
	 * the PAN of STB, and all Pairing Tables would be flushed.
	 * 
	 * @throws RF4CEDeviceException
	 *             When operation is failed.
	 */
	public abstract void reset() throws RF4CEDeviceException;
}
