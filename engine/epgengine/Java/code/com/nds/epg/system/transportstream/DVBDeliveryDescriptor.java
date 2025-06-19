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
 *  File Name           :  DVBDeliveryDescriptor.java
 *  Author              :  sushovan sarkar
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   satisha  $$Date:   Apr 27 2007 18:22:38  $
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * DVBDeliveryDescriptor interface helps to retrieve/store the common entry
 * point information used by the application across both satellite and cable
 * delivery descriptors
 * </p>
 * 
 */
public interface DVBDeliveryDescriptor extends DeliveryDescriptor {

	/**
	 * Gets the frequency of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return frequency of the DVBDeliveryDescriptor
	 */
	public long getFrequency();

	/**
	 * Gets the Symbol Rate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return symbol rate of <code>DVBDeliveryDescriptor</code>
	 */
	public long getSymbolRate();

	/**
	 * Gets the Modulation scheme used
	 * 
	 * @return cable modulation scheme defined in
	 *         com.nds.epg.system.transportstream.#ModulationType
	 * @see com.nds.epg.system.transportstream.#ModulationType for modulation
	 *      scheme values
	 */
	public int getModulationType();

	/**
	 * Gets the FEC Inner Rate used for the <code>DVBDeliveryDescriptor</code>
	 * 
	 * @return FECInnerRate of <code>DVBDeliveryDescriptor</code>
	 */
	public int getFECInnerRate();

	/**
	 * Sets the Frequency of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @param Frequency
	 * 
	 * @throws InvalidParameterException
	 * 			Invalid Frequency 
	 */
	public void setFrequency(long frequency) throws InvalidParameterException;

	/**
	 * Sets the symbol rate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @param SymbolRate
	 * 
	 * @throws InvalidParameterException
	 * 			Invalid Symbol Rate
	 */
	public void setSymbolRate(long symbolRate) throws InvalidParameterException;

	/**
	 * Sets the FECInnerRate of <code>DVBDeliveryDescriptor</code>
	 * 
	 * @param FECInnerRate
	 * 
	 * @throws InvalidParameterException
	 * 			Invalid FEC Inner Rate
	 */
	public void setFECInnerRate(int FECInnerRate)
			throws InvalidParameterException;

	/**
	 * sets the Modulation scheme used
	 * 
	 * @param Modulation Type
	 * 
	 * @see com.nds.epg.setup.frontend.ModulationType for modulation scheme
	 *      values
	 * @throws	InvalidParameterException
	 * 				Invalid modulation type
	 */
	public void setModulationType(int modulationType)
			throws InvalidParameterException;

}
