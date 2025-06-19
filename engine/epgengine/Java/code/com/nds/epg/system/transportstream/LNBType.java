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
 *  Task/Module Name    :  com.nds.core.epg.system.persistentstore				*
 *  File Name           :  LNBType.java        									*
 *  Author              :  Aniruddh	Yarazarvi                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with persistence module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   Aniruddh	Yarazarvi  $$Date: april 05 2014 $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * <code>LNBType</code> defines different types of
 * <code>LNB</code>.
 * 
 */
public interface LNBType {
	/**
	 * Legacy project does not support the lnb type information in NVRAM. 
	 * So all those project middleware return the LNB type as UNKNOWN
	 */
	public static final int UNKNOWN  = 0;
	/**
	 * In Universal LNB the necessary local oscillator is activated by send the
	 * LNB a burst of 22 KHz signals, from the satellite receiver.The absence of
	 * the tone burst, activates the 9.75 GHz local oscillator. The Universal
	 * LNB operates for DC voltages fed to it in the range of 12.5 Volts upto 24
	 * Volts DC. 12.5 V DC to 14.5 V DC is used to receive vertical
	 * polarization. 15 V DC to 24 V DC is used to receive horizontal
	 * polarization.
	 */
	public static final int UNIVERSAL = 1;
	 /**
	  * In North LNB the all local oscillator is activated 
	  * by default and  LNB a burst of 22 KHz signals, from the 
	  * satellite receiver is not required to switch oscillator.	
	  * This LNB will contain 3(three) different Local Oscillator, 		  * 2(two) of them for the Horizontal Polarization and 1(one) 		      * for the Vertical Polarization.The Horizontal Polarization 		      * will have the following configuration:
	  *	Switch Frequency – 11.800 Ghz
	  *	LO1 ( Ku < 11.800Ghz) = 12.955 Ghz
	  *	LO2 ( Ku > 11.800Ghz) = 13.150 Ghz
	  * The Vertical Polarization will have the following 		  		      * configuration:
	  * Switch Frequency – N.A
	  *	LO = 13.530 Ghz
	  * There is no need of LNB polarization control for this LNB
	  */
	public static final int NORTH = 2;
	 /**
	  * South LNB will contain 2(two) Local Oscillator, 1(one) of 
	  * them for the Horizontal Polarization and 1(one) for the 		  	  * Vertical Polarization.
	  * The Horizontal Polarization will have the following 		  
	  * configuration:
	  * Switch Frequency – N.A
	  * LO  = 13.150 Ghz
	  * The Vertical Polarization will have the following 		  		      * configuration:
	  * Switch Frequency – N.A
	  * LO = 13.530 Ghz
	  * LNB a burst of 22 KHz signals, from the 
	  * satellite receiver is not required to switch oscillator.     
	  * There is no need of LNB polarization control for this LNB
	  */
	public static final int SOUTH = 3;
	 /**
	  * VH Lnb contains only 1 oscillator of 13.147Ghz frequency. 		      * Band control is not required. The LNB operates 
	  * for DC voltages fed to it in the range of 12.5 Volts upto 24 
	  * Volts DC. 13 V DC is used to receive 		  
	  * vertical polarization. 18 V DC is used to receive 
	  * horizontal polarization.
	  */
	public static final int VH = 4;

	/**
	  * C_BAND Lnb contains only 1 oscillator of 13.147Ghz frequency.			  * Band control is not required. The LNB operates 
	  * for DC voltages fed to it in the range of 12.5 Volts upto 24 
	  * Volts DC. 13 V DC is used to receive		  
	  * vertical polarization. 18 V DC is used to receive 
	  * horizontal polarization.
	  */

	public static final int C_BAND = 5;
	
	/**
	 * For Digital LNB North STB MUST feed 18V voltage to LNB;
	 * Switch Frequency – N.A
	 */
	public static final int D_NORTH = 6;
	
	/**
	 * For Digital LNB South STB MUST feed 18V voltage to LNB;
	 * Switch Frequency – N.A
	 */
	public static final int D_SOUTH = 7;
	
	}

