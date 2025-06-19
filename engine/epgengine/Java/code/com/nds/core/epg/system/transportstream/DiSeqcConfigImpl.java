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
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  DiSeqcConfigImpl.java                  				*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:17:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.DiSeqcConfig;

/**
 * Implementation of the Diseqc class
 */
public class DiSeqcConfigImpl implements DiSeqcConfig {

	/**
	 * Stores the Diseqc Mode
	 */
	private int diSeqcMode = DiSeqcConfig.NO_DISEQC;

	public DiSeqcConfigImpl() {
		diSeqcMode = DiSeqcConfig.NO_DISEQC;
	}

	/**
	 * @see com.nds.epg.system.transportstream.DiSeqcConfig
	 */
	public DiSeqcConfigImpl(int mode) throws InvalidParameterException {
		diSeqcMode = mode;
	}

	/**
	 * @see com.nds.epg.system.transportstream.DiSeqcConfig
	 */
	public int getDiseqcMode() {
		return diSeqcMode;
	}

	/**
	 * @see com.nds.epg.system.transportstream.DiSeqcConfig
	 */
	public void setDisecqMode(int mode) throws InvalidParameterException {
		if (mode < DiSeqcConfig.DISEQC_A || mode > DiSeqcConfig.TONEBURST_B) {
			throw new InvalidParameterException(0, "Invalid Diseqcmode");
		}
		this.diSeqcMode = mode;
	}
}
