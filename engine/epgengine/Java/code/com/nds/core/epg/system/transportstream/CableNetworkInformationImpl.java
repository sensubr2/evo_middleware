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
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream		*
 *  File Name           :  CableNetworkInformationImpl.java        		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with cable network module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 * 																				*
 * 																				*
 * 																				*
 * 																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.FECRate;
import com.nds.epg.appbase.InvalidParameterException;

public class CableNetworkInformationImpl extends NetworkInformationImpl
		implements CableNetworkInformation {
	private long[] symRate;

	private long[] modulation;

	private long startFreq;

	private long endFreq;

	private long stepFreq;

	private int FECInnerRate;

	private int FECOuterRate;

	public CableNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_CABLE);
		this.symRate = null;
		this.modulation = null;
		this.startFreq = 0;
		this.endFreq = 0;
		this.stepFreq = 0;
		this.FECInnerRate = 0;
		this.FECOuterRate = 0;
	}

	public void setSymbolRate(long[] symRate) throws InvalidParameterException {
		if (symRate == null || symRate.length <= 0)
			throw new InvalidParameterException(0, "Illegal Symbol Rate");

		this.symRate = new long[symRate.length];
		System.arraycopy(symRate, 0, this.symRate, 0, symRate.length);
	}

	public long[] getSymbolRate() {
		return this.symRate;
	}

	public void setModulation(long[] modulation) throws InvalidParameterException{
		if (modulation == null || modulation.length <= 0)
			throw new InvalidParameterException(0, "Illegal modulation Rate");

		this.modulation = new long[modulation.length];
		System.arraycopy(modulation, 0, this.modulation, 0, modulation.length);
	}

	public long[] getModulation() {
		return this.modulation;
	}

	public void setStartFrequency(long startFreq) throws InvalidParameterException {
	if (startFreq <= 0)
			    
			throw new InvalidParameterException(0, "Invalid startFreq");
			
		this.startFreq = startFreq;
	}

	public long getStartFrequency() {
		return this.startFreq;
	}

	public void setEndFrequency(long endFreq) throws InvalidParameterException {
		if (endFreq <= 0)
			
			throw new InvalidParameterException(0, "Invalid endFreq");
			
		this.endFreq = endFreq;
	}

	public long getEndFrequency() {
		return this.endFreq;
	}

	public void setStepFrequency(long stepFreq) throws InvalidParameterException {
		if (stepFreq <= 0)
			throw new InvalidParameterException(0, "Invalid stepFreq");
		this.stepFreq = stepFreq;
	}

	public long getStepFrequency() {
		return this.stepFreq;
	}

	public void setFECOuterRate(int FECOuterRate) throws InvalidParameterException {
		if ((FECOuterRate < FECRate.FEC_OUTER_NOT_DEFINED)
				|| (FECOuterRate > FECRate.FEC_OUTER_RS))
			throw new InvalidParameterException(0, "Invalid FECOuterRate");
		this.FECOuterRate = FECOuterRate;
	}

	public int getFECOuterRate() {
		return this.FECOuterRate;
	}

	public void setFECInnerRate(int FECInnerRate) throws InvalidParameterException {
		if ((FECInnerRate < FECRate.FEC_INNER_NOT_DEFINED)
				|| ((FECInnerRate > FECRate.FEC_INNER_NO_CONV_CODING)
				&& (FECInnerRate != FECRate.FEC_INNER_AUTO)))
			throw new InvalidParameterException(0, "Invalid FECInnerRate");
		this.FECInnerRate = FECInnerRate;
	}

	public int getFECInnerRate() {
		return this.FECInnerRate;
	}
}
