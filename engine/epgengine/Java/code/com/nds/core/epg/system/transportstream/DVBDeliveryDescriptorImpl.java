/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMENgine
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream
 *  File Name           :  DVBDeliveryDescriptorImpl.java
 *  Author              :  raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.FECRate;

/**
 * DVBDeliveryDescriptorImpl class implementation of the DVBDeliveryDescriptor
 * interface
 * 
 */
public class DVBDeliveryDescriptorImpl implements DVBDeliveryDescriptor {

	/**
	 * frequency used by the <code>DVBDeliveryDescriptor</code>
	 */
	protected long frequency;

	/**
	 * symbol rate for the <code>DVBDeliveryDescriptor</code>
	 */
	protected long symbolRate;

	/**
	 * Cable or Satellite Modulation scheme used
	 * 
	 * @see com.nds.epg.system.TransportStream.#ModulationType for the possible
	 *      values
	 */
	protected int modulationType;

	/**
	 * FEC Inner Rate used for <code>DVBDeliveryDescriptor</code>
	 * 
	 * @see com.nds.epg.system.TransportStream.#FECRate
	 */
	protected int FECInnerRate;

	/**
	 * Constructor
	 */
	public DVBDeliveryDescriptorImpl() {
		frequency = JNI.ERROR;
		symbolRate = JNI.ERROR;
		FECInnerRate = JNI.ERROR;
		modulationType = JNI.ERROR;
	}

	/**
	 * Gets the frequency of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return frequency of the DVBDeliveryDescriptor

	 */
	public long getFrequency() {
		return frequency;
	}

	/**
	 * Gets the Symbol Rate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return symbol rate of <code>DVBDeliveryDescriptor</code>
	 */
	public long getSymbolRate(){
		return symbolRate;
	}

	/**
	 * Gets the Modulation scheme used
	 * 
	 * @return cable modulation scheme defined in
	 *         com.nds.epg.system.TransportStream.#ModulationType
	 * @see com.nds.epg.system.TransportStream.#ModulationType for modulation
	 *      scheme values
	 */
	public int getModulationType(){

		return modulationType;
	}

	/**
	 * Gets the FEC Inner Rate used for the <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return FECInnerRate of <code>DVBDeliveryDescriptor</code>
	 */
	public int getFECInnerRate()  {
		return FECInnerRate;
	}

	/**
	 * Sets the Frequency of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return status code of the operation
	 */
	public void setFrequency(long frequency) throws InvalidParameterException {
		if (frequency < 0) {
			throw new InvalidParameterException(0,
					"frequency can not be negative");
		}
		this.frequency = frequency;
	}

	/**
	 * Sets the symbol rate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return status code of the operation
	 */
	public void setSymbolRate(long symbolRate) throws InvalidParameterException {
		if (symbolRate < 0) {
			throw new InvalidParameterException(0, "Invalid symbolRate");
		}
		this.symbolRate = symbolRate;
	}

	/**
	 * Sets the FECInnerRate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return status code of the operation
	 */
	public void setFECInnerRate(int FECInnerRate)
			throws InvalidParameterException {
		if ((FECInnerRate!= FECRate.FEC_INNER_AUTO) && ((FECInnerRate < FECRate.FEC_INNER_NOT_DEFINED)
				|| (FECInnerRate >= FECRate.FEC_INNER_NO_CONV_CODING))) {
			throw new InvalidParameterException(0, "Invalid FEC Inner Rate");
		}

		this.FECInnerRate = FECInnerRate;
	}

	/**
	 * sets the Modulation scheme used
	 * 
	 * @return status code of the operation
	 * @see com.nds.epg.setup.frontend.ModulationType for modulation scheme
	 *      values
	 */
	public void setModulationType(int modulationType)
			throws InvalidParameterException {
		this.modulationType = modulationType;
	}
}