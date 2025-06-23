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
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  SpendingLimit.java
 *  Author              :  sushovan sarkar
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   satisha  $$Date:   Apr 27 2007 18:10:32  $
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * Class to store Spending Limit Object of this class will be used for get/set
 * function of SpendingLimit Calculate price using this fromula, (price) =
 * (mantissa) x 10 to the power (-exponent) As an example: if mantissa=123456 &
 * exponent=2, then price=1234.56(1234.56=123456 * 10 pow (-2) )
 */
public final class SpendingLimit {
	/**
	 * For storing mantissa
	 */
	private int mantissa;

	/**
	 * For storing exponent
	 */
	private int exponent;

	/**
	 * For storing SpendingLimit
	 */
	private String SpendingLimit;
	
	/**
	 * Constructs an object of Spending Limit
	 */
	public SpendingLimit() {
		/* Default constructor */
	}

	/**
	 * Constructs a new SpendingLimit object with the given parameters
	 * 
	 * @param mantissa
	 * @param exponent
	 */
	public SpendingLimit(int mantissa, int exponent) {
		this.mantissa = mantissa;
		this.exponent = exponent;
	}

	/**
	 * Constructs a new SpendingLimit object with the given parameters
	 * 
	 * @param mantissa
	 * @param exponent
 	 * @param SpendingLimit
	 */
	public SpendingLimit(int mantissa, int exponent, String SpendingLimit) {
		this.mantissa = mantissa;
		this.exponent = exponent;
		this.SpendingLimit = SpendingLimit;
	}
	
	/**
	 * Gets the spending limit string
	 * 
	 * @return Spending limit string
	 */
	public String getSpendingLimit() {
		return this.SpendingLimit;
	}
	
	/**
	 * Gets the mantissa part of the spending limit
	 * 
	 * @return Mantissa more than 0
	 */
	public int getMantissa() {
		return mantissa;
	}

	/**
	 * Sets the mantissa part of the spending limit
	 * 
	 * @param mantissa
	 * @throws InvalidParameterException
	 *             Mantissa less than 0
	 */
	public void setMantissa(int mantissa) throws InvalidParameterException {
		if (mantissa < 0) {
			throw new InvalidParameterException(0,
					"Mantissa can not be negative");
		}
		this.mantissa = mantissa;
	}

	/**
	 * Gets the exponent part of the spending limit
	 * 
	 * @return Exponent
	 */
	public int getExponent() {
		return exponent;
	}

	/**
	 * Sets the exponent part of the spending limit
	 * 
	 * @param exponent
	 * @throws InvalidParameterException
	 *             Exponent can not be negative
	 */
	public void setExponent(int exponent) throws InvalidParameterException {
		if (exponent < 0) {
			throw new InvalidParameterException(0,
					"Exponent can not be negative");
		}
		this.exponent = exponent;
	}

}
