/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Switch Over                                          *
 *  Task/Module Name    :  com.nds.epg.stream                                   *
 *  File Name           :  TuneParams.java                                      *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.stream;

/**
 * <code>TuneParams</code> is class to specify the configuration required for
 * tune to specified service.<br>
 * 
 * @see StreamManager#tune(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
 */

public class TuneParams {

	/*
	 * class variable to store offset type.
	 */
	private int offsetType;

	/*
	 * class variable to store offset value.
	 */
	private int offsetValue;


	/*
	 * class variable to store offset value.
	 */
	private int tuneParamMask;

	/*
	 * class variable to store tune param 
	 */
	private boolean forceTune;

	private static final int OFFSET_MASK_NONE = 0x000000;
	private static final int OFFSET_VALUE_MASK = 0x000001;

	public TuneParams() {
		this.forceTune = false;
		this.offsetType = 0;
		this.offsetValue = 0;
		this.tuneParamMask = TuneParams.OFFSET_MASK_NONE;
	}

	/**
	 * Method to set force tune
	 * <p>
	 * If force tune is enable, Then service will be forcefully tuned, even if
	 * current tuned service is same as request  service.<br>
	 * If this property is not set and if previous tuned service is same as 
	 * requested service, tune will be skipped.<br>
	 * </p>
	 */

	public void enableForceTune() {
		this.forceTune = true;
	}

	/**
	 * Method to find the force tune is enable or not.
	 * 
	 * @return forceTune
	 *         true :- service will be forcefully tuned, even if
	 * current tuned service is same as request  service <br>
	 *         false :- Tune will be skipped,if previous tuned service is same as 
	 * requested service             
	 */                                

	public boolean isForceTuneEnabled() {
		return this.forceTune;
	}

	/**
	 * Method to tuning with required position. <br>
	 * Applicable while tuning to an OTT service only.
	 * 
	 * @param offsetType
	 *            offset type - the posible values are
	 *            {@link StreamPositionOrigin#BEGINING} or
	 *            {@link StreamPositionOrigin#CURRENT} or
	 *            {@link StreamPositionOrigin#END} <br>
	 *            @ See #StreamPositionOrigin for info
	 * 
	 * @param offsetValue
	 *            duration in millisecs from the offsetType
	 */
	public void setOffset(final int offsetType, final int offsetValue)
			throws IllegalArgumentException {
		if ((offsetType < StreamPositionOrigin.BEGINING)
				|| (offsetType > StreamPositionOrigin.CURRENT)) {
			throw new IllegalArgumentException();
		}
		this.offsetType = offsetType;
		this.offsetValue = offsetValue;
		this.tuneParamMask |= TuneParams.OFFSET_VALUE_MASK;
	}


	/**
	 * Method to Get the offset type set by the EPG.
	 *
	 * @return offsetType
	 */

	public int getOffestType() {
		return this.offsetType;
	}

	/**
	 * Method to Get the offset value set by the EPG.
	 *
	 * @return offsetValue
	 */

	public int getOffsetValue() {
		return this.offsetValue;
	}

}
