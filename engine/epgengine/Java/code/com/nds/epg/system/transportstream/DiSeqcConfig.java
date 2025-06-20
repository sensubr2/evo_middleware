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
 *  File Name           :  DiseqcConfig.java                                  	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Diseqc module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 18:21:52  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * DiseqcConfig represents the Diseqc Configuration currently Diseqc Mode
 */
public interface DiSeqcConfig {

	/**
	 * mode of the Diseqc is A input.
	 */
	public static final int DISEQC_A = 0;

	/**
	 * mode of the Diseqc is B input.
	 */
	public static final int DISEQC_B = 1;

	/**
	 * mode of the Diseqc is C input.
	 */
	public static final int DISEQC_C = 2;

	/**
	 * mode of the Diseqc is D input.
	 */
	public static final int DISEQC_D = 3;

	/**
	 * mode of the Diseqc is not connected.
	 */
	public static final int NO_DISEQC = 4;

	/**
	 * mode of the Diseqc is TONEBURST with A input.
	 */
	public static final int TONEBURST_A = 5;

	/**
	 * mode of the Diseqc is TONEBURST with B input.
	 */
	public static final int TONEBURST_B = 6;

	/**
	 * Method to return the mode of the operting Diseqc.
	 * 
	 * @return DiseqcMOde in between 0-6
	 */
	public int getDiseqcMode();

	/**
	 * Method to set the opering mode of the Diseqc.
	 * 
	 * @param mode
	 *            in between DISEQC_A(0) - TONEBURST_B(6)
	 * @throws InvalidParameterException
	 *             if mode is invalid Diseqcmode.
	 * 
	 */
	public void setDisecqMode(int mode) throws InvalidParameterException;
}
