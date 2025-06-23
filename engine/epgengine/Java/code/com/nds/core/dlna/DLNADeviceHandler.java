/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  DLNADeviceHandler.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   VijayP  $$Date:   $
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import java.util.Vector;

/**
 * <br>
 * The <code> DLNADeviceHandler </code> is a class that handles device discovery
 * and device listing functionalities for the given . <br>
 * <p>
 * <br>
 * 1. Application can start / stop device discovery operations using
 * {@link #startDeviceDiscovery()} / {@link #stopDeviceDiscovery()} <br>
 * 2. Device discovery status would be notified to Application through
 * <code>DeviceDiscoveryStatusListener</code>. <br>
 * 3. <code>DLNADeviceList</code> can be fetched by application using
 * {@link #getDeviceList()} on successful device discovery where atleast one
 * device is found. DLNADeviceList is list of DLNADevice objects. DLNADevice
 * object contains DLNADeviceInfo and information of services supported by that
 * device. <br>
 * 4. Any changes in DLNADeviceList, {a new device is added / removed / updated}
 * will be updated to application through <code>DLNADeviceUpdateListener</code>.
 * <br>
 * 5. Application can set filters for device discovery using
 * {@link #setDeviceDiscoveryFilter(int deviceFilter)}. Currently MediaShare &
 * MRDVR server types are supported. The filters can be retrieved using
 * {@link #getDeviceDiscoveryFilter()}.
 * 
 */
public class DLNADeviceHandler {

	/**
	 * @deprecated replaced by
	 *             {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMS}
	 * 
	 *             Indicates the that only DMS type DLNA devices shall be
	 *             searched in Device discovery.
	 */
	public static final int DISCOVERY_DEVICE_TYPE_DMS = 1;

	/**
	 * @deprecated replaced by
	 *             {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMR}
	 * 
	 *             Indicates the that only DMR type DLNA devices shall be
	 *             searched in Device discovery.
	 */
	public static final int DISCOVERY_DEVICE_TYPE_DMR = 2;

	/**
	 * @deprecated replaced by
	 *             {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_ALL}
	 * 
	 *             Indicates the that all types of DLNA devices shall be
	 *             searched in Device discovery.
	 */
	public static final int DISCOVERY_DEVICE_TYPE_ALL = 3;

	/**
	 * @deprecated replaced by
	 *             {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MEDIASHARE}
	 * 
	 *             Constant defined to start discovery of MediaShare servers.
	 *             This constant is mapped to a MediaShare Server string defined
	 *             in client configuration.
	 */
	public static final int DISCOVERY_DEVICE_FILTER_MEDIASHARE = 0x0001;

	/**
	 * @deprecated replaced by
	 *             {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MRDVR}
	 * 
	 *             Constant defined to start discovery of MRDVR servers. This
	 *             constant is mapped to a Multi Room DVR Server string defined
	 *             in client configuration.
	 */
	public static final int DISCOVERY_DEVICE_FILTER_MRDVR = 0x0002;

	/**
	 * @deprecated replaced by
	 *             {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MAX_VALUE}
	 *             
	 *             Maximum value of filter mask that can be set by EPG. This
	 *             value may change accordingly, depending on the number of
	 *             server types.
	 * 
	 */
	private static final int DISCOVERY_DEVICE_FILTER_MAX_VALUE = 0x0003;
	
	/*
	 * Handler for device update events.
	 */
	private DeviceUpdateHandler deviceUpdateHandler = null;

	/*
	 * Handler for device discovery status events.
	 */
	private DeviceDiscoveryStatusHandler deviceDiscoveryStatusHandler = null;

	/*
	 * Type of the DLNA devices, which this handler would discover and support.
	 */
	private int discoverDeviceType;

	/*
	 * Type of the DLNA devices, which this handler would discover and support.
	 */
	private int discoverySessionHandle;

	/*
	 * Type of servers that this handler would discover.
	 */
	private int deviceDiscoveryFilter;
	
	/*
	 * Default constructor of the DLNADeviceHandler class.
	 */
	private DLNADeviceHandler() {

	}

	protected DLNADeviceHandler(
			final DLNADeviceDiscoveryFilter dlnaDeviceDiscoveryFilter) {
		this.discoverDeviceType = dlnaDeviceDiscoveryFilter.getDeviceType();
		this.discoverySessionHandle = DLNAConstants.INVALID_HANDLE;
		this.deviceDiscoveryFilter = dlnaDeviceDiscoveryFilter.getFilterType();
		this.deviceUpdateHandler = new DeviceUpdateHandler();
		this.deviceDiscoveryStatusHandler = new DeviceDiscoveryStatusHandler();
	}

	/**
	 * constructor of the DLNADeviceHandler class.
	 */
	protected DLNADeviceHandler(int deviceType) {
		this.discoverDeviceType = deviceType;
		this.discoverySessionHandle = DLNAConstants.INVALID_HANDLE;
		this.deviceDiscoveryFilter = 0;
		this.deviceUpdateHandler = new DeviceUpdateHandler();
		this.deviceDiscoveryStatusHandler = new DeviceDiscoveryStatusHandler();
	}

	/*
	 * The <code>DeviceUpdateHandler</code> is a private internal class to
	 * handle the Device Update events.
	 */
	private class DeviceUpdateHandler {

		/**
		 * Vector for device update listeners registered by Application.
		 */
		private Vector deviceUpdateListenerList = null;

		public void event(int deviceID, int status) {
			DLNADevice device = null;
			try {
				if (deviceUpdateListenerList != null
						&& deviceUpdateListenerList.size() > 0) {
					device = new DLNADevice(deviceID);
					final DLNADeviceUpdateEvent deviceUpdateEvent = new DLNADeviceUpdateEvent(
							status, device);
                
					final DLNADeviceUpdateListener deviceUpdateListenerArray[] = new DLNADeviceUpdateListener[deviceUpdateListenerList
							.size()];
					deviceUpdateListenerList
							.copyInto(deviceUpdateListenerArray);

					for (int i = 0; i < deviceUpdateListenerArray.length; i++) {
						final DLNADeviceUpdateListener listener = (DLNADeviceUpdateListener) deviceUpdateListenerArray[i];

						listener.deviceUpdateReceived(deviceUpdateEvent);
					}
				}
			} catch (DLNAException e) {
				e.printStackTrace();
			}
		}

		/**
		 * Default constructor.
		 */
		protected DeviceUpdateHandler() {
			deviceUpdateListenerList = new Vector(0, 5);
		}

		public void addDLNADeviceUpdateListener(
				DLNADeviceUpdateListener updatelistener) {
			if (!deviceUpdateListenerList.contains(updatelistener)) {
				deviceUpdateListenerList.addElement(updatelistener);
			}
		}

		public void removeDLNADeviceUpdateListener(
				DLNADeviceUpdateListener updateListener) {
			if (deviceUpdateListenerList.contains(updateListener)) {
				deviceUpdateListenerList.removeElement(updateListener);
			}
		}
	}

	/**
	 * The <code>DeviceDiscoveryStatusHandler </code> is a private internal
	 * class to handle the Device discovery status events.
	 */
	private class DeviceDiscoveryStatusHandler {

		/**
		 * Vector for device discovery status listeners registered by
		 * Application.
		 */
		private Vector deviceDiscoveryStatusListenerList = null;

		public void event(int status, int errorId, int operationCode) {
			if (deviceDiscoveryStatusListenerList.size() > 0) {
				final DeviceDiscoveryStatus discoveryStatus = new DeviceDiscoveryStatus(
							status, errorId, operationCode);
				for (int i = 0; i < deviceDiscoveryStatusListenerList.size(); i++) {
					((DeviceDiscoveryStatusListener) deviceDiscoveryStatusListenerList
							.elementAt(i))
							.deviceDiscoveryStatusReceived(discoveryStatus);
				}
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		protected DeviceDiscoveryStatusHandler() {
			deviceDiscoveryStatusListenerList = new Vector(0, 5);

		}

		public void addDeviceDiscoveryStatusListener(
				DeviceDiscoveryStatusListener statusListener) {
			if (!deviceDiscoveryStatusListenerList.contains(statusListener)) {
				deviceDiscoveryStatusListenerList.addElement(statusListener);
			}
		}

		public void removeDeviceDiscoveryStatusListener(
				DeviceDiscoveryStatusListener statusListener) {
			if (deviceDiscoveryStatusListenerList.contains(statusListener)) {
				deviceDiscoveryStatusListenerList.removeElement(statusListener);
			}
		}
	}

	/**
	 * Method to start searching for the devices available on the network.
	 * 
	 * @throws DLNAException DLNA_DOMAIN_ID_UNAVAILABLE when domain ID is unavailable
	 *         or DLNAException DLNA_DEVICE_DISCOVERY_START_FAILED for any other errors
	 *             If the device discovery operation can't be started.
	 */
	public void startDeviceDiscovery() throws DLNAException {
		final int ret = natStartDeviceDiscovery();
		if (ret == DLNAConstants.DOMAIN_ID_UNAVAILABLE) {
			throw new DLNAException(
					DLNAException.DLNA_DOMAIN_ID_UNAVAILABLE);
		} else if(ret != DLNAConstants.OK){
			throw new DLNAException(
					DLNAException.DLNA_DEVICE_DISCOVERY_START_FAILED);
		}
	}

	/**
	 * Method to stop searching for the devices on the network.
	 * 
	 * @throws DLNAException
	 *             If the device discovery operation can't be stopped.
	 */

	public void stopDeviceDiscovery() throws DLNAException {
		if (this.discoverySessionHandle == DLNAConstants.INVALID_HANDLE) {
			throw new DLNAException(DLNAException.DLNA_INVALID_SESSION);
		}
		if (natStopDeviceDiscovery() != DLNAConstants.OK) {
			throw new DLNAException(
					DLNAException.DLNA_DEVICE_DISCOVERY_STOP_FAILED);
		}
		this.discoverySessionHandle = DLNAConstants.INVALID_HANDLE;
	}

	/**
	 * Method that gives the list of DLNA devices.
	 * 
	 * @return DLNADeviceList that indicates the device list. DLNADevice
	 *         contains device specific details like ID, name, etc.
	 * 
	 * @throws DLNAException
	 *             If failed to fetch the Device List.
	 */
	public DLNADeviceList getDeviceList() throws DLNAException {
		if (this.discoverySessionHandle == DLNAConstants.INVALID_HANDLE) {
			throw new DLNAException(DLNAException.DLNA_INVALID_SESSION);
		}
		return new DLNADeviceList(this.discoverySessionHandle);
	}

	/**
	 * This method is used to add listener for device discovery status.
	 * 
	 * @param listener
	 *            that indicates the device discovery status listener.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void addDeviceDiscoveryStatusListener(
			DeviceDiscoveryStatusListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceDiscoveryStatusHandler.addDeviceDiscoveryStatusListener(listener);
	}

	/**
	 * This method is used to remove listener for discovery status.
	 * 
	 * @param listener
	 *            {@link DeviceDiscoveryStatusListener} that indicates the
	 *            device discovery status listener.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void removeDeviceDiscoveryStatusListener(
			DeviceDiscoveryStatusListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceDiscoveryStatusHandler
				.removeDeviceDiscoveryStatusListener(listener);
	}

	/**
	 * This method is used to add listener for device update.
	 * 
	 * @param listener
	 *            that indicates the device update listener.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void addDeviceUpdateListener(DLNADeviceUpdateListener listener)
			throws IllegalArgumentException {

		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceUpdateHandler.addDLNADeviceUpdateListener(listener);
	}

	/**
	 * This method is used to remove listener for device update.
	 * 
	 * @param listener
	 *            that indicates the device update listener.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void removeDeviceUpdateListener(DLNADeviceUpdateListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		deviceUpdateHandler.removeDLNADeviceUpdateListener(listener);
	}

	/**
	 * Gives the type of the DLNA devices that are supported by this Device
	 * Handler. This device handler would discover and handle the DLNA devices
	 * of returned type.
	 * 
	 * @return int Supported DLNA device type. Returned device type can be any
	 *         of {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMS},
	 *         {@link DlnaDeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_DMR},
	 *         {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_TYPE_ALL}
	 */
	public int getSupportedDeviceType() {
		return this.discoverDeviceType;
	}

	/**
	 * Method to retrieve the filters set by EPG.
	 * 
	 * @return deviceDiscoveryfilter which holds the filters set by EPG.
	 *         Possible return values are 0 (default)
	 *         {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MEDIASHARE},
	 *         {@link DLNADeviceDiscoveryFilter#DISCOVERY_DEVICE_FILTER_MRDVR}
	 * 
	 */
	public int getDeviceDiscoveryFilter() {
		return this.deviceDiscoveryFilter;
	}

	/**
	 * @deprecated Replaced by
	 *             {@link DLNAManager#createDLNADeviceHandler(DLNADeviceDiscoveryFilter)}
	 *             , which will take DLNADeviceDiscoveryFilter object as input.
	 *             When the new API is used APP should make sure this API is
	 *             never used.
	 * 
	 *             Method to set the filters to start device discovery.
	 *             <p>
	 *             deviceFilter can be masked to a combination of
	 *             {@link #DISCOVERY_DEVICE_FILTER_MEDIASHARE} &
	 *             {@link #DISCOVERY_DEVICE_FILTER_MRDVR}. These constants are
	 *             mapped to corresponding Device Filter strings in client
	 *             configuration. During discovery, based on the filter mask set
	 *             by the application, Engine will read the values & set the
	 *             filter strings to the Navigator.
	 *             </p>
	 * 
	 * @throws IllegalArgumentException
	 *             If the device filter value is less than
	 *             DISCOVERY_DEVICE_FILTER_MEDIASHARE or greater than the
	 *             maximum filter mask value. <br>
	 * 
	 * @see client.h
	 */
	public void setDeviceDiscoveryFilter(final int deviceFilter)
			throws IllegalArgumentException {
		if ((deviceFilter < DISCOVERY_DEVICE_FILTER_MEDIASHARE)
				|| (deviceFilter > DISCOVERY_DEVICE_FILTER_MAX_VALUE)) {
			throw new IllegalArgumentException();
		}
		deviceDiscoveryFilter = deviceFilter;
	}
	
	/* Native Methods */
	private native int natStartDeviceDiscovery();

	private native int natStopDeviceDiscovery();

}
//[FEATURE_MEDIA_EXTENDER_END]//