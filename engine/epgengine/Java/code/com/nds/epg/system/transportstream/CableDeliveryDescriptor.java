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
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  CableDeliveryDescriptor.java
 *  Author              :  sushovan sarkar
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   satisha  $$Date:   Apr 27 2007 18:21:02  $
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * <code>CableDeliveryDescriptor</code> provides an interface to control the
 * entry point information for a cable box.
 * </p>
 * <p>
 * The FECOuterRate interface provides the possible values of FEC Outer Rate
 * values.
 * </p>
 * 
 */

public interface CableDeliveryDescriptor extends DVBDeliveryDescriptor {

	/**
	 * Gets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
	 * 
	 * @return FECOuterRate, for possible values
	 * @see <code>com.nds.epg.setup.FECRate</code>
	 */
	public int getFECOuterRate();

	/**
	 * Sets the FEC Outer Rate used for <code>CableDeliveryDescriptor</code>
	 * 
	 * @param FECOuterRate
	 * 
	 * @return status code of the operation
	 * @see <code>com.nds.epg.setup.FECRate</code> for possible values of
	 *      FECOuterRate
	 * 
	 * @throws InvalidParameterException
	 */
	public void setFECOuterRate(int FECOuterRate)
			throws InvalidParameterException;

}
