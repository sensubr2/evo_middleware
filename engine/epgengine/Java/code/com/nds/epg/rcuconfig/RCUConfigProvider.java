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
 *  File Name           :  RCUConfigProvider.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigProvider</code> abstracts all the RCU configuration to any
 * devices like TV/AMPlifier functionality.
 * </p>
 *
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 *
 * <pre>
 * Application can get the <code>RCUConfigProvider</code> via
 * {@link RCUConfigManager#getRCUConfigProvider(RCUConfigRequestInfo, RCUConfigListener)}
 *
 * 1. Sample code flow for configuring RCU for TV/AMP device via AUTO mode (connected device).
 *
 * Application can get RCUConfigRequestInfo via
 * {@link RCUConfigManager#createRCUConfigRequestInfo()} and set the
 * below request.
 *
 * RCUConfigManager manager = RCUConfigManager.getInstance();
 * RCUConfigRequestInfo request = manager.createRCUConfigRequestInfo();
 *
 * request.setRemoteType(RCUConfigManager.REMOTE_DEVICE_TYPE_RF4CE);
 * request.setRemoteAddress(RF4CEDevice.getaddress()); // Address of the RF4CE remote
 * request.setDeviceType(RCUConfigManager.DEVICE_TYPE_TV);
 * request.setDeviceEDIDInfo(HDPort.getEDID()); // EDID data of the connected device.
 *
 * RCUConfigProvider provider = manager.getRCUConfigProvider(request, listener);
 *
 * provider.start();
 *
 * listener.doSelectDevice(provider, selectDevInfo); // This will be called from MW when pairing started.
 *
 * // Application needs to get the device and select the device for confirming
 * // pairing.
 *
 * RCUConfigFilter filter = provider.createRCUConfigFilter();
 * filter.setRequestStartOffset(0);
 * filter.setRequestCount(1); // it can be 1 or selectDevInfo.getNumberOfDeviceAvailable();
 * RCUConfigDeviceInfo[] deviceInfo = provider.getDeviceInfo(filter);
 *
 * provider.selectDevice(deviceInfo[0]); // it can be any of the device
 * // available from deviceInfo.
 *
 * // On successful device selected, Application may get
 * listener.doKeyValidation(provider, keyInfo);
 *
 * // Application will have to show the key specified in the keyInfo to user and
 * // ask for pressing on the TV and the status of remote responded/not need to
 * // updated via below API. Update the result in keyInfo object via
 * // {@link RCUConfigKeyValidationInfo#setKeyValidationStatus(int)}
 *
 * provider.validationResult(keyInfo);
 *
 * // On successful pairing, application will get the below callback API.
 * listener.onStatusChanged(provider, status);
 *
 * // If pairing of the TV fails, status.getStatus() is
 * RCUConfigStatus.FAILURE and status.getRestoreStatus() is
 * RCUConfigStatus.RESTORE_STATUS_UNDEF then application must call
 * provider.restore() and wait for the
 * listener.onStatusChanged(provider, status) again.
 *
 * provider.stop(); //must be called to finish the remote configuration.
 *
 * *************************************************************************
 *
 * 2. If pairing fails in AUTO mode (connected device) then application can try below to manually
 * pair the TV/AMPlifier by not passing {@link RCUConfigRequestInfo#setDeviceEDIDInfo(byte[])}
 *
 * RCUConfigRequestInfo request = manager.createRCUConfigRequestInfo();
 *
 * request.setRemoteType(RCUConfigManager.REMOTE_DEVICE_TYPE_RF4CE);
 * request.setRemoteAddress(RF4CEDevice.getaddress()); // Address of the RF4CE remote
 * request.setDeviceType(RCUConfigManager.DEVICE_TYPE_TV);
 *
 * RCUConfigProvider provider = manager.getRCUConfigProvider(request, listener);
 *
 * provider.start();
 *
 * listener.doSelectBrand(provider, selectBrandInfo); // This will be //
 * called from MW when pairing started to select the available brands.
 *
 * // Application needs to prepare the brand list by passing filter and get the
 * count of available and show to user for selecting brands.
 *
 * // Get popular brands RCUConfigFilter filter = provider.createRCUConfigFilter();
 * filter.setBrandListType(RCUConfigManager.BRAND_LIST_TYPE_POPULAR);
 * int popularListCount = provider.prepareBrandInfo(filter);
 * filter.setRequestCount(popularListCount);
 * RCUConfigBrandInfo[] popularBrands = provider.getBrandInfo(filter);
 *
 * // Get other brands
 * filter.setBrandListType(RCUConfigManager.BRAND_LIST_TYPE_OTHER);
 * int otherListCount = provider.prepareBrandInfo(filter);
 * filter.setRequestCount(popularListCount);
 * RCUConfigBrandInfo[] otherBrands = provider.getBrandInfo(filter);
 *
 * // Get filtered brands with start with text. ex: "AB"
 * filter.setBrandListType(RCUConfigManager.BRAND_LIST_TYPE_POPULAR);
 * filter.setFilterString("AB");
 * int popularFilteredCount = provider.prepareBrandInfo(filter);
 * filter.setRequestCount(popularListCount);
 * RCUConfigBrandInfo[] filteredBrands = provider.getBrandInfo(filter);
 *
 * provider.selectBrand(filteredBrands[0]); // it can be any of the device // available from deviceInfo.
 *
 * // On successful device selected, Application may get
 * listener.doKeyValidation(provider, keyInfo);
 *
 * // Application will have to show the key specified in the keyInfo to user and
 * // ask for pressing on the TV and the status of remote responded/not need to
 * // updated via below API. Update the result in keyInfo object via
 * // {@link RCUConfigKeyValidationInfo#setKeyValidationStatus(int)}
 *
 * provider.validationResult(RCUConfigKeyValidationInfo validationInfo);
 *
 * // On successful pairing, application will get the below callback API.
 * listener.onStatusChanged(provider, status);
 *
 * provider.stop(); //must be called to finish the remote configuration.
 * </pre>
 */
public interface RCUConfigProvider {

	/**
	 * Method to start the Remote configuration with the specified device.
	 *
	 * <pre>
	 * Application must call {@link #stop()} to complete the RCU configuration functionality.
	 *
	 * To exit/abort the current configuration, Application must call {@link #restore()}
	 * and if the status {@link RCUConfigManager#RESTORE_INITIATED} then wait for
	 * the {@link RCUConfigListener#onStatusChanged(RCUConfigProvider, RCUConfigStatus)} and
	 * call {@link #stop()} to complete the RCU configuration functionality.
	 * </pre>
	 *
	 * On successful start
	 * {@link RCUConfigListener#doSelectDevice(RCUConfigProvider, RCUConfigSelectDeviceInfo)}
	 * or
	 * {@link RCUConfigListener#doSelectBrand(RCUConfigProvider, RCUConfigSelectBrandInfo)}
	 * will be called.
	 * {@link RCUConfigListener#onStatusChanged(RCUConfigProvider, RCUConfigStatus)}
	 * will be received with {@link RCUConfigStatus#ALREADY_CONFIGURED} if the device is already configured.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to start.Application has to refer
	 *             {@link RCUConfigError} on getting this exception.
	 */
	public void start() throws RCUConfigException;

	/**
	 * Method to stop/cancel the current Remote configuration functionality.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to stop.Application has to refer
	 *             {@link RCUConfigError} on getting this exception.
	 */
	public void stop() throws RCUConfigException;

	/**
	 * Method to restore the Remote on failure case.
	 *
	 * <pre>
	 * This method needs to be called when
	 * {@link RCUConfigListener#onStatusChanged(RCUConfigProvider, RCUConfigStatus)}
	 * received as failed.
	 * </pre>
	 *
	 * @return restoreInitiatedStatus, status of the restore operation.<br>
	 *         Can be any of the below,
	 *         {@link RCUConfigManager#RESTORE_NOT_REQUIRED} or
	 *         {@link RCUConfigManager#RESTORE_INITIATED} <br>
	 *
	 *         <strong> Application must wait for
	 *         {@link RCUConfigListener#onStatusChanged(RCUConfigProvider, RCUConfigStatus)}
	 *         if restoreInitiatedStatus is
	 *         {@link RCUConfigManager#RESTORE_INITIATED} </strong>
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to restore.
	 */
	public int restore() throws RCUConfigException;

	/**
	 * Method to create the <code>RCUConfigFilter</code> object.
	 *
	 * @return <code>RCUConfigFilter</code> object
	 */
	public abstract RCUConfigFilter createRCUConfigFilter();

	/**
	 * Method to get the request info used in the configurator.
	 *
	 * @return {@link RCUConfigRequestInfo} object.
	 */
	public RCUConfigRequestInfo getRequestInfo();

	/**
	 * Method to get the device information.
	 *
	 * @param filter
	 *            Application can pass the offset
	 *            {@link RCUConfigFilter#setRequestStartOffset(int)} and number
	 *            of device required
	 *            {@link RCUConfigFilter#setRequestCount(int)}
	 *
	 * @return array of {@link RCUConfigDeviceInfo}
	 *
	 * @throws IllegalArgumentException
	 *             when filter is null or wrong filter is passed.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to get device
	 *             list.
	 */
	public RCUConfigDeviceInfo[] getDeviceInfo(RCUConfigFilter filter) throws RCUConfigException;

	/**
	 * Method to select the device for pairing/configuration.
	 *
	 * @param device
	 *            device to be selected
	 *
	 * @throws IllegalArgumentException
	 *             when device is null or wrong device object is passed.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to select.
	 */
	public void selectDevice(RCUConfigDeviceInfo device) throws RCUConfigException;

	/**
	 * Method to prepare the brand list.
	 *
	 * @param filter
	 *            Application can pass brandListType
	 *            {@link RCUConfigFilter#setBrandListType(int)} <br>
	 *            and filter string
	 *            {@link RCUConfigFilter#setFilterString(String)}
	 *
	 * @return number of brands available to get.
	 *
	 * @throws IllegalArgumentException
	 *             when filter is null or wrong filter is passed.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to prepare.
	 */
	public int prepareBrandInfo(RCUConfigFilter filter) throws RCUConfigException;

	/**
	 * Method to get the brand information available.
	 *
	 * {@link #prepareBrandInfo(RCUConfigFilter)} must be called earlier.
	 *
	 * @param filter
	 *            Application can pass brandListType
	 *            {@link RCUConfigFilter#setBrandListType(int)}, <br>
	 *            and the offset
	 *            {@link RCUConfigFilter#setRequestStartOffset(int)},<br>
	 *            and number of device required
	 *            {@link RCUConfigFilter#setRequestCount(int)}
	 *
	 * @return array of {@link RCUConfigBrandInfo}
	 *
	 * @throws IllegalArgumentException
	 *             when filter is null or wrong filter is passed.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to get.
	 */
	public RCUConfigBrandInfo[] getBrandInfo(RCUConfigFilter filter) throws RCUConfigException;

	/**
	 * Method to select the brand.
	 *
	 * @param brandListType
	 *            can be any of the following. <br>
	 *            {@link RCUConfigManager#BRAND_LIST_TYPE_POPULAR} or
	 *            {@link RCUConfigManager#BRAND_LIST_TYPE_OTHER}
	 *
	 * @param brandInfo
	 *            brand to be selected.
	 *
	 * @throws IllegalArgumentException
	 *             when brandInfo is null or wrong brandInfo is passed.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed to select.
	 */
	public void selectBrand(int brandListType, RCUConfigBrandInfo brandInfo) throws RCUConfigException;

	/**
	 * Method to specify the device waken up status.
	 *
	 * This method has to be called after getting the
	 * {@link RCUConfigListener#doDeviceWakeup(RCUConfigProvider, RCUConfigWakeupInfo)}
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed.
	 */
	public void confirmWakeup() throws RCUConfigException;

	/**
	 * Method to update the validation result.
	 *
	 * This method has to be called after getting
	 * {@link RCUConfigListener#doKeyValidation(RCUConfigProvider, RCUConfigKeyValidationInfo)}
	 *
	 * @param validationInfo
	 *            validation result must present.
	 *
	 * @throws IllegalArgumentException
	 *             when validationInfo is null or wrong validationInfo is passed
	 *             or
	 *             {@link RCUConfigKeyValidationInfo#getKeyValidationStatus()}
	 *             not present.
	 *
	 * @throws RCUConfigException
	 *             {@link RCUConfigException#NOT_OK} when failed.
	 */
	public void validationResult(RCUConfigKeyValidationInfo validationInfo) throws RCUConfigException;
}
