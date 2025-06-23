package com.nds.core.rf4ce;

/**
 * <p>
 * <code>RF4CEDeviceStatusEvent</code> Provides Interface to get the 
 * Device data - Profile Id and Unique Address
 * Device Event Info - Device event and the device data specific for the event.
 * 
 * </p>
 */

public interface RF4CEDeviceStatusEvent {
	
	/**
	 * Gives  Device data - Profile Id and Unique Address
	 * 
	 * @return RF4CEDevice data - Profile Id and IEEE address
	 * @see com.nds.core.rf4ce.RF4CEDeviceStatusEvent
	 */
	public RF4CEDevice getRF4CEDevice();
	
	/**
	 * Status Event: Pairing required notification to the Application
	 */
	public static final int RF4CE_DEVICE_STATUS_EVENT_INITIATE_PAIRING = 0;
	/**
	 * Status event: Pairing required notification to the Application
	 */
	public static final int RF4CE_DEVICE_STATUS_EVENT_PAIRING_REQUIRED = 1;
	
	/**
	 * Status Event: Pairing status notification to the Application
	 */
	public static final int RF4CE_DEVICE_STATUS_EVENT_TYPE_PAIRING_STATUS = 2;
	
	/**
	 * Status Event: Battery status notification to the Application
	 */
	public static final int RF4CE_DEVICE_STATUS_EVENT_BATTERY_STATUS  = 3;

	/**
	 * Status Event: Unpairing status notification to the Application
	 */
	public static final int RF4CE_DEVICE_STATUS_EVENT_TYPE_UNPAIRING_STATUS = 4;

	/**
	 * Status Event: Reset status notification to the Application
	 */
	public static final int RF4CE_CONTROL_STATUS_EVENT_TYPE_RESET_STATUS = 5;
	
	/**
	 * Gives RF4CE device status 
	 * 
	 * @return int Status
	 */
	public int getStatus();
	
	/**
	 * Device Paring Status: Pairing is successful
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_SUCCESS = 0;
	/**
	 * Device Paring Status : Pairing Process failed due to time out
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_TIMEOUT = 1;
	
	/**
	 * Device Paring Status: Pairing Process failed due to Invalid Pairing Key
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_FAILED = 2;
	
	/**
	 * Device Paring Status: Pairing Process failed to collision
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_COLLISION = 3;
	/**
	 * Device Paring Status : Pairing Process has aborted
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_ABORT = 4;
	
	/**
	 * Device Paring Status: Pairing Process has aborted
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_FULL_ABORT = 5;
	
	/**
	 * Device Paring Status: Pairing Process is pending
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_PENDING = 6;

	/**
	 * Device Paring Status: Pairing Process is duplicate device found
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_DUPLICATE_DEVICE_FOUND = 7;

	/**
	 * Device Paring Status: Pairing Process is multiple device found
	 */
	public static final int RF4CE_DEVICE_STATUS_PAIRING_MULTIPLE_DEVICE_FOUND = 8;

	/**
	 * Device Un-paring Status: Un-pairing is successful
	 */
	public static final int RF4CE_DEVICE_STATUS_UNPAIRING_SUCCESS = 0;

	/**
	 * Control Device Reset Status: Reset successful
	 */
	public static final int RF4CE_CONTROL_STATUS_RESET_SUCCESS = 0;

	/**
	 * Control Device Reset Status: Reset failed
	 */
	public static final int RF4CE_CONTROL_STATUS_RESET_FAILED = 1;

	
	/**
	 * Method to get the object corresponding to the latest RF4CEDevics Status 
	 * 
	 * @param None
	 * 
	 * @return Object - RF4CE Device status payload <br>
	 * 			Possible Values are: <br>
	 *                      <p>
	 * 			String -  Pairing Keys if deviceStatus is RF4CE_DEVICE_STATUS_EVENT_PAIRING_REQUIRED.<br>
	 * 			</p>
	 * 			<p>
	 * 			integer - Pairing Status if deviceStatus is RF4CE_DEVICE_STATUS_EVENT_TYPE_PAIRING_STATUS <br>
	 * 			 			or RF4CE_DEVICE_STATUS_EVENT_TYPE_UNPAIRING_STATUS
	 * 			</p>
	 * 			<p>
	 *                       integer - Battery Status if deviceStatus is RF4CE_DEVICE_STATUS_EVENT_BATTERY_STATUS <br>
	 *                      </p>
	 */
	public Object getData();	
	
}
