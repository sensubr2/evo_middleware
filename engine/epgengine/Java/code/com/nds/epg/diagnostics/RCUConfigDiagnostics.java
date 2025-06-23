//[FEATURE_REMOTE_QUICKSET_START]//
package com.nds.epg.diagnostics;

import com.nds.epg.rcuconfig.RCUConfigException;
import com.nds.epg.rcuconfig.RCUProperties;

public interface RCUConfigDiagnostics {
	/**
	 * Method to get the vendor informations s mentioned in the below order,
	 * UAPI LIB VER:
	 * QSET LIB VER:
	 * QSET DB VER:
	 * QSET DB Mode: Online/Local
	 * QSET Region: EU**
	 * 
	 * All these data are separated by the separator ",".
	 * 
	 * @return String object of the above data.
	 * 
	 * @throws RCUConfigException
	 *             {@link DiagnosticsException#NOT_OK} when failed to restore.
	 */
	public String getVendorInfo() throws DiagnosticsException;
	
	/**
	 * Method to get the RCU data, application has to call {@link RCUConfigManager#triggerRCUProperties()} and wait for 2 secs  minimum before invoking this method.
	 * After the trigger interface they have to wait for 2 secs and invoke this method.
	 * 
	 * @param remoteType - Type of the remote {@link RCUConfigManager#REMOTE_DEVICE_TYPE_RF4CE}
	 * @param address - Remote device address.
	 * 
	 * @return RCUProperties {@link RCUProperties}
	 * 
	 * @throws RCUConfigException
	 *             {@link DiagnosticsException#NOT_OK} when failed to restore.
	 */
	public RCUProperties getRCUProperties(int remoteType, byte[] address) throws DiagnosticsException;
}
//[FEATURE_REMOTE_QUICKSET_END]//
