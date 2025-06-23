package com.nds.core.rf4ce;


/**
 * <p>
 * <code>RF4CEDeviceStatusListener</code> Interface to provide method to notify
 * Application about RF4CE Device Status Events. 
 * </p>
 * 
 * @see RF4CEDeviceManager#addRF4CEDeviceStatusListener(RF4CEDeviceStatusListener).
 * @see RF4CEDeviceManager#removeRF4CEDeviceStatusListener(RF4CEDeviceStatusListener).
 */
public interface RF4CEDeviceStatusListener {
	
	/**
	 * Method to notify the RF4CE device status event.
	 * <code>RF4CEDeviceEvent</code> internally has methods to get the object for the
	 * event received from RF4CE Device
	 * 
	 * @param event
	 *            {@link RF4CEDeviceStatusEvent}
	 */
	public void handleDeviceStatus(RF4CEDeviceStatusEvent event);

}
