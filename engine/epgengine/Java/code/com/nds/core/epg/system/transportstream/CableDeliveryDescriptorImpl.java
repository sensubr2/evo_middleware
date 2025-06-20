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
 *  File Name           :  CableDeliveryDescriptorImpl.java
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
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.transportstream.FECRate;
import com.nds.epg.system.transportstream.ModulationType;

/**
 * CableDeliveryDescriptorImpl class implementation of the DVBDeliveryDescriptor
 * interface
 * 
 */
public class CableDeliveryDescriptorImpl extends DVBDeliveryDescriptorImpl
		implements CableDeliveryDescriptor {

	/**
	 * FEC outer rate scheme used for this <code>CableDeliveryDescriptor</code>
	 */
	private int FECOuterRate;

	/**
	 * Constructs a <code>CableDeliveryDescriptor</code>
	 */
	public CableDeliveryDescriptorImpl() {
		FECOuterRate = JNI.ERROR;
	}

	/**
	 * Gets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
	 * 
	 * @return FECOuterRate, for possible values
	 * @see <code>com.nds.epg.setup.FECRate</code>
	 */
	public int getFECOuterRate()  {
		return FECOuterRate;
	}

	/**
	 * Sets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
	 * 
	 * @return status code of the operation
	 * @see <code>com.nds.epg.setup.FECRate</code> for possible values of
	 *      FECOuterRate
	 */
	public void setFECOuterRate(int FECOuterRate)
			throws InvalidParameterException {
		if ((FECOuterRate < FECRate.FEC_OUTER_NOT_DEFINED)
				|| (FECOuterRate > FECRate.FEC_OUTER_RS)) {
			throw new InvalidParameterException(0, "Invalid FEC OuterRate");
		}
		this.FECOuterRate = FECOuterRate;
	}
	public void setModulationType(int modulationType)
			throws InvalidParameterException{
	    if ( (modulationType < ModulationType.CABLE_NOT_DEFINED) 
	            || (modulationType > ModulationType.CABLE_QAM_256) ){
	        throw new InvalidParameterException(0, "Invalid Modulation type");
	    }
	    this.modulationType = modulationType;
    }  
}
