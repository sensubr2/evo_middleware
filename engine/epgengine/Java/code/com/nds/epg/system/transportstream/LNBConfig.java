/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  LNBConfig.java                                  		*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various lnb module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   satisha  $$Date:   Apr 27 2007 18:23:24  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.LNBType;

/**
 * The LNBConfig interface provides methods to control or retrieve the LNB
 * configuration settings
 * 
 */
public interface LNBConfig {

	/**
	 * Polarisation Mode - Voltage
	 */
	public static final int POLARISATION_VOLTAGE_MODE = 0;

	/**
	 * Polarisation Mode - Pulse
	 */
	public static final int POLARISATION_PULSE_MODE = 1;

	/**
	 * Polarisation Mode - Current
	 */
	public static final int POLARISATION_CURRENT_MODE = 2;

	/**
	 * Polarisation Mode - None
	 */
	public static final int NO_POLARISATION_CONTROL = 3;

	/**
	 * Method is used to set the LNB type. The default LNB type is
	 * LNBType.UNKOWN. The Lnb type is mandatory to set in case of north and
	 * south lnb support. NOTE: commit() should be called to persist the data
	 * 
	 * @param lnbType
	 *            – Lnb type installed by the installer.
	 * @see {@link LNBType#UNKNOWN}
	 * @throws IllegalArgumentException
	 *             in case of invalid LNB type is given as input param
	 * 
	 */
	public void setLnbType(int lnbType)
						 throws IllegalArgumentException;
	/**
	 * Method is used to get the LNB type. The default LNB type is
	 * LNBType.UNKOWN. The Lnb type is mandatory to set in case of north and
	 * south lnb support. NOTE: commit() should be called to persist the data
	 * 
	 * @return lnbType – Lnb type installed by the installer. 
	 * @see   {@link LNBType#UNKNOWN}
	 * 
	 */
	 public int getLnbType();
	/**
	 * Method is used to set the Oscillator Frequencies in MHz to the local
	 * cache. Single-band LNB both lower & upper local oscillator frequencies
	 * are same. For dual-band LNB both lower & upper local oscillator
	 * frequencies need to be specified NortH LNB requires three oscillator
	 * frequencies.
	 * 
	 * NOTE: commit() should be called to persist the data
	 * 
	 * @param frequency
	 *            - int Oscillator frequency array in MHz
	 * @throws IllegalArgumentException
	 *             Invalid Frequency
	 */
	 public void setOscillatorFrequency(int [] frequency)
						 throws IllegalArgumentException;
	/**
	 * Get the Oscillator Frequencies in MHz to the local cache. Single-band LNB
	 * both lower & upper local oscillator frequencies are same. For dual-band
	 * LNB both lower & upper local oscillator frequencies need to be specified
	 * NortH LNB requires three oscillator frequencies.
	 * 
	 * NOTE: commit() should be called to persist the data
	 * 
	 * @return int[] - int Oscillator frequency array in MHz
	 */
	 public int[] getOscillatorFrequency();
	/**
	 * Get the LowerOscillatorFrequency in MHz For single-band LNB both lower &
	 * upper local oscillator frequencies are same For dual-band LNB both lower &
	 * upper local oscillator frequencies nees to be specified
	 * 
	 * @return Low-Band frequency
	 */
	public int getLowerOscillatorFrequency();

	/**
	 * Set the LowerOscillatorFrequency in MHz - to the LOCAL cache For
	 * single-band LNB both lower & upper local oscillator frequencies are same
	 * For dual-band LNB both lower & upper local oscillator frequencies nees to
	 * be specified NOTE: You MUST call commit() to persist the data
	 * 
	 * @param lowBand -
	 *            integer value of frequency in MHz
	 * @throws InvalidParameterException
	 * 			Invalid lowerOscillatorFrequency
	 */
	public void setLowerOscillatorFrequency(int lowBand)
			throws InvalidParameterException;

	/**
	 * Get the UpperOscillatorFrequency frequency in MHz For single-band LNB
	 * both lower & upper local oscillator frequencies are same For dual-band
	 * LNB both lower & upper local oscillator frequencies nees to be specified
	 * 
	 * @return High-Band frequency
	 */
	public int getUpperOscillatorFrequency();

	/**
	 * Set the UpperOscillatorFrequency frequency in MHz - to the LOCAL cache
	 * For single-band LNB both lower & upper local oscillator frequencies are
	 * same For dual-band LNB both lower & upper local oscillator frequencies
	 * nees to be specified NOTE: You MUST call commit() to persist the data
	 * 
	 * @param highBand -
	 *            integer value of frequency in MHz
	 *            
	 * @throws InvalidParameterException
	 * 			Invalid UpperOscillatorFrequency
	 */
	public void setUpperOscillatorFrequency(int highBand)
			throws InvalidParameterException;

	/**
	 * Get frequency to enable tone switching For dual-band LNB switch-point
	 * member specifies frequency from which Core determines the frequency to
	 * activate/deactivate the 22KHz tone to switch between two local oscillator
	 * 
	 * @return frequency
	 */
	public int getSwitchPoint();

	/**
	 * Set frequency to enable tone switching - to the LOCAL cache For dual-band
	 * LNB switch-point member specifies frequency from which Core determines
	 * the frequency to activate/deactivate the 22KHz tone to switch between two
	 * local oscillator NOTE: You MUST call commit() to persist the data
	 * 
	 * @param SwitchPoint
	 * 
	 * @throws InvalidParameterException
	 * 			Invalid switchPoint
	 */
	public void setSwitchPoint(int switchPoint)
			throws InvalidParameterException;

	/**
	 * Get the member "invert" specifies whether or not the LNB inverts the
	 * modulation sense in the course of mixing the incoming signal with the
	 * local oscillator signal
	 * 
	 * @return true if the invert modulation is enabled , else it returns false
	 */
	public boolean isInvertModulation();

	/**
	 * Set the member "invert" specifies whether or not the LNB inverts the
	 * modulation sense in the course of mixing the incoming signal with the
	 * local oscillator signal - to the LOCAL cache NOTE: You MUST call commit()
	 * to persist the data
	 * 
	 * @param bInvert
	 * 
	 */
	public void setModulationSense(boolean bInvert);

	/**
	 * Get Polarisation-Mode
	 * 
	 * 
	 * @return Polarisation Mode in between 0 - 3
	 * 
	 */
	public int getPolarisationMode();

	/**
	 * Set Polarisation-Mode - to the LOCAL cache NOTE: You MUST call commit()
	 * to persist the data
	 * 
	 * @param polarisation_mode -
	 *            one of
	 *            POLARISATION_VOLTAGE_MODE,POLARISATION_PULSE_MODE,POLARISATION_CURRENT_MODE
	 *            or NO_POLARISATION_CONTROL
	 * @throws InvalidParameterException
	 * 			Invalid Polarisation Mode
	 */
	public void setPolarisationMode(int polarisationMode)
			throws InvalidParameterException;

}
