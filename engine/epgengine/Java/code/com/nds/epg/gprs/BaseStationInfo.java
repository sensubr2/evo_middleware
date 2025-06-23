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
 *  File Name           :  BaseStationInfo.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Contains interface for Base Station Information
 ******************************************************************************/
package com.nds.epg.gprs;

/**
 * Interface <code>BaseStationInfo</code> provides detailed information of each
 * base station like<br>
 * Mobile Country Code,Mobile Network Code,Location Area Code,Cell Identity
 * ,Base Station Identity Code<br>
 * and Signal Strength of Each Base Station
 * 
 */
public interface BaseStationInfo {

	/**
	 * Method to get Mobile Country code.<br>
	 * Mobile country codes are used in wireless networks to identify the
	 * country, Mobile subscriber belongs to.<br>
	 * 
	 * Note: The MCC field has a length of 10 bits giving a decimal range of 0
	 * to 1023
	 * 
	 * @return mobileCountryCode
	 */
	public int getMobileCountryCode();

	/**
	 * Method to get Mobile Network code.<br>
	 * Mobile Network Code is used to uniquely identify the Mobile Operator
	 * using the GSM,CDMA Technology <br>
	 * MNC and MCC combine together to form IMSI(Subscriber Identity)
	 * 
	 * One Mobile Country Code has Several Mobile Network Code Ranging from 0 to
	 * 999.
	 * 
	 * @return mobileNetworkCode
	 */
	public int getMobileNWCode();

	/**
	 * Method to get Location area Code<br>
	 * Each location area is given an unique number within the network, the
	 * Location Area Code (LAC).
	 * 
	 * @return locationAreaCode
	 */
	public int getLocationAreaCode();

	/**
	 * Method to get Cell Identity.<br>
	 * CellID is the unique number of a GSM cell for a given operator
	 * 
	 * @return cellId
	 */
	public int getCellIdentity();

	/**
	 * Method to get Base Station Identity Code.<br>
	 * The Base Station Identity Code (BSIC), is a code used in GSM to uniquely
	 * identify a base station.
	 * 
	 * @return baseStationId
	 */
	public int getIdentityCode();

	/**
	 * Method to get Signal Strength of the Individual Base Station.Application
	 * will receive the Signal Strength in the range of 1-64 which needs to be
	 * converted to Percentage.
	 * 
	 * @return signalStrength
	 */
	public int getSignalStrength();
}