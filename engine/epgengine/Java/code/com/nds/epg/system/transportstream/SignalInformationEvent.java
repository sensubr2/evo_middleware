/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name            :  EPGEngine                                        *
 *  Task/Module Name        :  com.nds.epg.system.transportstream               *
 *  File Name               :  SignalInformationEvent.java                      *
 *  Author                  :  Ravichandranr                                    *
 *  Originated              :                                                   *                                                                            
 *  Description             :  Interface that provides Signal information Event *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:       $$Author:        $$Date:       $                           *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * This interface is used to notify the siganl information to Application, when it
 * is monitored. It gives the values of the bit error rate, signal strength,
 * signal quality and carrier noise ratio.
 */
public interface SignalInformationEvent {

	/**
	 * This Method is used to get the BitErrorRate from SignalinformationStatus
	 */
	public int getBitErrorRate();

	/**
	 * This Method is used to get the TunerID from SignalinformationStatus
	 */
	public int getTunerID();

	/**
	 * This Method is used to get the Signal Strength from
	 * SignalinformationStatus
	 */
	public int getsignalStrength();

	/**
	 * This Method is used to get the Signal Quality from
	 * SignalinformationStatus
	 */
	public int getSignalQuality();

	/**
	 * This Method is used to get the Carrier Noise Ratio from
	 * SignalQualityStatus
	 */
	public int getCarrierNoiseRatio();

	/**
	 * This method returns the signal source for which monitoring was triggered.
	 * It returns the same values that was used to start the monitoring using
	 * {@link TransportStreamManager#startSignalInformationMonitoring(int, com.nds.epg.appbase.Locator)}
	 * For example {@link SignalInformationListener#FRONT_END_SATELLITE} |
	 * {@link SignalInformationListener#TUNER_ID_1}
	 */
	public int getSignalSource();
}
