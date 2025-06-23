/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigListener.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigListener</code> interface is used to handle RCU config
 * response that was triggered in response of {@link RCUConfigProvider#start()}
 * </p>
 */
public interface RCUConfigListener {

	/**
	 * Callback method to specify that device is available to select for RCU
	 * configuration/pairing.
	 *
	 * <pre>
	 * On receiving this callback, Application can get the available devices via
	 * {@link RCUConfigProvider#getDeviceInfo(RCUConfigFilter)} and then select
	 * the user selected device via
	 * {@link RCUConfigProvider#selectDevice(RCUConfigDeviceInfo)} for pairing.
	 * </pre>
	 * 
	 * @param provider
	 *            <code> RCUConfigProvider </code> object that the callback
	 *            belongs to.
	 * 
	 * @param selectDevInfo
	 *            Information to select the available device.
	 */
	public void doSelectDevice(RCUConfigProvider provider, RCUConfigSelectDeviceInfo selectDevInfo);

	/**
	 * Callback method to specify that brands are available to select.
	 *
	 * <pre>
	 * On receiving this callback, Application can get the available devices via
	 * {@link RCUConfigProvider#getBrandInfo(RCUConfigFilter)} and the select
	 * the user selected brand via
	 * {@link RCUConfigProvider#selectBrand(int, RCUConfigBrandInfo)} for
	 * pairing.
	 * </pre>
	 * 
	 * @param provider
	 *            <code> RCUConfigProvider </code> object that the callback
	 *            belongs to.
	 * 
	 * @param selectBrandInfo
	 *            Information to select the available brands.
	 */
	public void doSelectBrand(RCUConfigProvider provider, RCUConfigSelectBrandInfo selectBrandInfo);

	/**
	 * Callback method to specify that device needs to be wake up from standby.
	 * 
	 * <pre>
	 * On receiving this callback, Application can get the reason via 
	 * {@link RCUConfigWakeupInfo#getReason()} and key used for wake up
	 * the Remote via {@link RCUConfigWakeupInfo#getKey()}.
	 * 
	 * Once the key is pressed by the user, Application has to call 
	 * {@link RCUConfigProvider#confirmWakeup()} to specify the device waked up status.
	 * </pre>
	 * 
	 * @param provider
	 *            <code> RCUConfigProvider </code> object that the callback
	 *            belongs to.
	 * 
	 * @param wakeupInfo
	 *            Information related to wake up the device such as reason for
	 *            wake up, key to wake up and addition info.
	 */
	public void doDeviceWakeup(RCUConfigProvider provider, RCUConfigWakeupInfo wakeupInfo);

	/**
	 * Callback method to trigger key validation.
	 * 
	 * <pre>
	 * On receiving this callback, Application may show the key to be validated 
	 * on the specific device and update the key validation status to
	 * the current object {@link RCUConfigKeyValidationInfo#setKeyValidationStatus(int)}
	 * and call the method {@link RCUConfigProvider#validationResult(RCUConfigKeyValidationInfo)}
	 * </pre>
	 * 
	 * @param provider
	 *            <code> RCUConfigProvider </code> object that the callback
	 *            belongs to.
	 * 
	 * @param validationInfo
	 *            Information about the key to be validated such code set
	 *            name/available count/current index, key string
	 */
	public void doKeyValidation(RCUConfigProvider provider, RCUConfigKeyValidationInfo validationInfo);

	/**
	 * Callback method to specify the Remote configuration status on the
	 * specified device.
	 * 
	 * <pre>
	 * Application has to check restore status via {@link RCUConfigStatus#getRestoreStatus()}
	 * and if the status is {@link RCUConfigStatus#RESTORE_STATUS_UNDEF}) then 
	 * call {@link RCUConfigProvider#restore()} to bring Remote to the previous mode.
	 * </pre>
	 * 
	 * @param provider
	 *            <code> RCUConfigProvider </code> object that the callback
	 *            belongs to.
	 * 
	 * @param status
	 *            <code>RCUConfigStatus</code> object that carries the status of
	 *            the Remote configuration.
	 */
	public void onStatusChanged(RCUConfigProvider provider, RCUConfigStatus status);
}
