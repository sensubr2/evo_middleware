/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS support on  STB 
 *  Task/Module Name    :  com.nds.epg.gprs
 *  File Name           :  GPRSManager.java
 *  Author              :  
 *  Originated          :
 *  Description         :  GPRS Manager Class

 ******************************************************************************/
package com.nds.epg.gprs;

import com.nds.core.epg.gprs.GPRSManagerImpl;

/**
 * <code>GPRSManager</code> is a singleton class to provides the primary
 * information for all GPRS Related Functionalities.<br>
 * It deals with several categories of items: <br>
 * 1.Provide mechanism to Scan {@link GPRSManager#startScan()} all the Base
 * Station which are in Location area.<br>
 * <p>
 * 2.Provide the List of base Station {@link GPRSManager#getBaseSationList()}
 * which contains the information {@link BaseStationInfo} of each Base Station.
 * <br>
 * <p>
 * 3.Provides listener add and remove mechanism <br>
 * {@link #addGPRSStatusListener(GPRSStatusListener)}<br>
 * {@link #removeGPRSStatusListener(GPRSStatusListener)}<br>
 * which can be used by application to receive<br>
 * GPRSScanStatus,GPRSStatus, Station List Commit Status
 * {@link GPRSStatusListener#notifyGPRSStatus(GPRSStatusEvent)}<br>
 * <p>
 * 4.Provide Mechanism to Configure the Remote server Information
 * {@link GPRSManager#setRemoteServerInfo(RemoteServerInfo)}.<br>
 * <p>
 * 5.Provide Mechanism to get the Server Information Stored in NVRAM.
 * {@link GPRSManager#getRemoteServerInfo()}<br>
 * <p>
 * 6.Provide Mechanism to get the GPRS Module Properties {@link GPRSDiagnostics}
 * <p>
 * 7.Provide the Mechanism to get to know whether the StationList is Commited or
 * not. {@link GPRSManager#isCommited()}
 */

public abstract class GPRSManager {

	/*
	 * Private manager instance
	 */
	private static GPRSManager instance = null;

	/**
	 * Method returns Singleton GPRSManager object.
	 * 
	 * @return an Instance of the GPRSManager.
	 */
	public static GPRSManager getInstance() {
		if (instance == null) {
			instance = new GPRSManagerImpl();
		}
		return instance;
	}

	/**
	 * Method to add the GPRS events status listener object
	 * {@link GPRSStatusListener}to get all kind of GPRS related events.<br>
	 * 
	 * The listener methods will be invoked when any of the status event
	 * received.<br>
	 * On Receiving the Scan related status,Commit notification,other GPRS event
	 * from GPRSM <br> {@link GPRSStatusListener#notifyGPRSStatus(GPRSStatusEvent)}
	 * 
	 * @param listener
	 *            {@link GPRSStatusListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If input listener object is null.
	 */
	public abstract void addGPRSStatusListener(GPRSStatusListener listener);

	/**
	 * Method to remove the GPRS status listener.
	 * 
	 * @param listener
	 *            {@link GPRSStatusListener}
	 * @throws IllegalArgumentException
	 *             If input listener object is null.
	 */
	public abstract void removeGPRSStatusListener(GPRSStatusListener listener);

	/**
	 * Method to initiate the Scan ,for Scannning the Base Station .<br>
	 * GPRSM Module of Core will Start Scanning of Base Station by Invoking the
	 * Attention Command to GPRSM add on Device On the Completion of Scan,
	 * application will be notified with the status of scan via
	 * {@link GPRSStatusListener#notifyGPRSStatus(GPRSStatusEvent)} Method with
	 * one of the possible scan status:<br>
	 * {@link GPRSStatusEvent#GPRS_STATUS_SCAN_SUCCESS} or
	 * {@link GPRSStatusEvent#GPRS_STATUS_SCAN_FAILED}<br>
	 * 
	 * <strong>Note:</strong><br>
	 * Application should add the GPRSStatusListener before calling Start Scan
	 * method invocation.
	 * 
	 * @throws GPRSException
	 *             {@link GPRSException#SCAN_REQUEST_FAILED_DEVICE_INACTIVE}-
	 *             Start scan request fails if the GPRS Device is Inactive.<br>
	 *             {@link GPRSException#SCAN_REQUEST_FAILED_DEVICE_STATE_UNKNOWN}
	 *             - If this exception is thrown Application can call
	 *             {@link GPRSDiagnostics#getGPRSModuleStatus()} to get
	 *             appropriate status.<br> {@link GPRSException#OPERATION_FAILED}-
	 *             If the call to the lower layer fails
	 * 
	 */
	public abstract void startScan() throws GPRSException;

	/**
	 * API to get the <code>BaseStationList</code> of the latest Base Station
	 * scan. <code>BaseStationList</code> is the list of
	 * <code> BaseStationInfo</code> objects.Each {@link BaseStationInfo}
	 * denotes an Base Station along with its properties. Whenever application
	 * receives {@link GPRSStatusEvent#GPRS_STATUS_SCAN_SUCCESS} event than
	 * below method can be called to get the list of Base Station Information
	 * which were discovered during scan.<br>
	 * 
	 * Application can get Base Station information by calling
	 * <code>BaseStationInfo</code> methods:<br>
	 * {@link BaseStationInfo#getLocationAreaCode()} <br>
	 * {@link BaseStationInfo#getMobileCountryCode()}<br>
	 * {@link BaseStationInfo#getMobileNWCode()}<br>
	 * {@link BaseStationInfo#getCellIdentity()}<br>
	 * {@link BaseStationInfo#getIdentityCode()}<br>
	 * {@link BaseStationInfo#getSignalStrength}
	 * 
	 * @return {@link BaseStationList} object.
	 * 
	 * @throws GPRSException
	 *             {@link GPRSException#OPERATION_FAILED} - If getBaseSationList
	 *             request fails.<br> {@link GPRSException#MEMORY_UNAVAILABLE} - If
	 *             the memory is unavailable for the list creation.
	 */
	public abstract BaseStationList getBaseSationList() throws GPRSException;

	/**
	 * Method to get the GPRS Diagnostics Object. Application can get the
	 * Diagnostics Information by calling <code> GPRSDiagnostics</code> methods:<br>
	 * {@link GPRSDiagnostics#getGPRSSWVersion()}<br>
	 * {@link GPRSDiagnostics#getIMEINumber()}<br>
	 * {@link GPRSDiagnostics#getGPRSModuleStatus()}
	 * 
	 * @return {@link GPRSDiagnostics } object
	 * @throws GPRSException
	 *             {@link GPRSException#OPERATION_FAILED} - If the call fails to
	 *             get the Diagnostics Info
	 */
	public abstract GPRSDiagnostics getGPRSDiagnostics() throws GPRSException;

	/**
	 * Method to set the Remote Server Info.<br>
	 * <code>RemoteServerInfo</code> is used to set the IP related parameters
	 * like IP Address,Port No or Host name,port no.
	 * 
	 * @param rsInfo
	 *            {@link RemoteServerInfo}
	 * @throws GPRSException
	 *             {@link GPRSException#OPERATION_FAILED}- If Call fails to
	 *             store the Server Info in NVRAM or fails to set the
	 *             ServerInformation with Core
	 */
	public abstract void setRemoteServerInfo(RemoteServerInfo rsInfo)
			throws GPRSException;

	/**
	 * Method to get the Remote Server Info Object.<br>
	 * 
	 * @return {@link RemoteServerInfo}
	 * @throws GPRSException
	 *             {@link GPRSException#OPERATION_FAILED} - If Call fails to
	 *             retrieve the Server Info from NVRAM
	 */
	public abstract RemoteServerInfo getRemoteServerInfo() throws GPRSException;
}