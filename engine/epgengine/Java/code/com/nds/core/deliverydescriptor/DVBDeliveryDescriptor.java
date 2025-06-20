/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.deliverydescriptor
 *  File Name           :  DVBDeliveryDescriptors.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 *******************************************************************************/

package com.nds.core.deliverydescriptor;


/**
 * <p>
 * DVBDeliveryDescriptor helps to retrieve/store the common tunning
 * parameters used for both satellite and cable delivery descriptors
 * </p>
 * 
 */
public class DVBDeliveryDescriptor implements DeliveryDescriptor {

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
	 * @see com.nds.core.deliverydescriptor.#ModulationType for the possible
	 *      values
	 */
	protected int modulationType;

	/**
	 * FEC Inner Rate used for <code>DVBDeliveryDescriptor</code>
	 * 
	 * @see com.nds.core.deliverydescriptor.#FECRate
	 */
	protected int FECInnerRate;

	/**
	 * Constructor
	 */
	public DVBDeliveryDescriptor() {
		frequency = -1;
		symbolRate = -1;
		FECInnerRate = -1;
		modulationType = -1;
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
	 * Sets the Frequency of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @thrown IllegalArgumentException if frequency is less than zero
	 */
	public void setFrequency(long frequency) throws IllegalArgumentException {
		if (frequency < 0) {
			throw new IllegalArgumentException();
		}
		this.frequency = frequency;
	}

	/**
	 * Gets the Symbol Rate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return symbol rate of <code>DVBDeliveryDescriptor</code>
	 */
	public long getSymbolRate() {
		return symbolRate;
	}

	/**
	 * Sets the symbol rate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @thrown IllegalArgumentException if symbol rate is less than zero
	 */
	public void setSymbolRate(long symbolRate) throws IllegalArgumentException {
		if (symbolRate < 0) {
			throw new IllegalArgumentException();
		}
		this.symbolRate = symbolRate;
	}

	/**
	 * Gets the Modulation scheme used
	 * 
	 * @return cable modulation scheme defined in
	 *         com.nds.core.deliverydescriptor.#ModulationType
	 * @see com.nds.core.deliverydescriptor.#ModulationType for modulation
	 *      scheme values
	 */
	public int getModulationType() {
		return modulationType;
	}

	/**
	 * sets the Modulation scheme used
	 * 
	 * @return void
	 * @see <code>com.nds.core.deliverydescriptor.ModulationType</code> for
	 *      possible values of modulation type
	 */
	public void setModulationType(int modulationType) {
		this.modulationType = modulationType;
	}

	/**
	 * Gets the FEC Inner Rate used for the <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return FECInnerRate of <code>DVBDeliveryDescriptor</code>
	 */
	public int getFECInnerRate() {
		return FECInnerRate;
	}

	/**
	 * Sets the FECInnerRate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @thrown IllegalArgumentException if invalid rate passed
	 * @see <code>com.nds.core.deliverydescriptor.FECRate</code> for possible
	 *      values of FECOuterRate
	 */
	public void setFECInnerRate(int FECInnerRate)
			throws IllegalArgumentException {
		if ((FECInnerRate != FECRate.FEC_INNER_AUTO)
				&& ((FECInnerRate < FECRate.FEC_INNER_NOT_DEFINED) || (FECInnerRate > FECRate.FEC_INNER_NO_CONV_CODING))) {
			throw new IllegalArgumentException();
		}

		this.FECInnerRate = FECInnerRate;
	}
}