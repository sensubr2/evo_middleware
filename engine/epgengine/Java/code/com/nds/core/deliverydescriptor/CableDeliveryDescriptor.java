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
 *  File Name           :  CableDeliveryDescriptor.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 *******************************************************************************/

package com.nds.core.deliverydescriptor;


/**
 * <p>
 * <code>CableDeliveryDescriptor</code> helps to control the tunning
 * parameters for a cable box.
 * </p>
 */
public class CableDeliveryDescriptor extends DVBDeliveryDescriptor {

	/**
	 * FEC outer rate scheme used for this <code>CableDeliveryDescriptor</code>
	 */
	private int FECOuterRate;

	/**
	 * Constructs a <code>CableDeliveryDescriptor</code>
	 */
	public CableDeliveryDescriptor() {
		FECOuterRate = -1;
	}

	/**
	 * Gets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
	 * 
	 * @return FECOuterRate, for possible values
	 * @see <code>com.nds.core.deliverydescriptor.FECRate</code>
	 */
	public int getFECOuterRate() {
		return FECOuterRate;
	}

	/**
	 * Sets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid FEC rate passed
	 * @see <code>com.nds.core.deliverydescriptor.FECRate</code> for possible
	 *      values of FECOuterRate
	 */
	public void setFECOuterRate(int FECOuterRate)
			throws IllegalArgumentException {
		if ((FECOuterRate < FECRate.FEC_OUTER_NOT_DEFINED)
				|| (FECOuterRate > FECRate.FEC_OUTER_RS)) {
			throw new IllegalArgumentException();
		}
		this.FECOuterRate = FECOuterRate;
	}

	/**
	 * sets the Modulation scheme used
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid modulation type passed
	 * @see <code>com.nds.core.deliverydescriptor.ModulationType</code> for
	 *      modulation scheme values
	 */
	public void setModulationType(int modulationType)
			throws IllegalArgumentException {
		if ((modulationType < ModulationType.CABLE_NOT_DEFINED)
				|| (modulationType > ModulationType.CABLE_QAM_256)) {
			throw new IllegalArgumentException();
		}
		this.modulationType = modulationType;
	}
}
