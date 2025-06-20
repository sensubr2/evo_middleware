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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  VideoGuardControl.java                  				*
 *  Author              :  Raghu G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  														*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 27 2007 18:18:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;

/**
 * This class <code>VideoGuardControl</code> provides an interface that provides
 * control operations on the conditional access related parameters such as
 * parental rating, spending limit and password status for the application.
 * 
 */
public interface VideoGuardControl {

	public static final byte SPENDING_LIMIT_INDIVIDUAL = 0x0000;

	public static final byte SPENDING_LIMIT_CUMULATIVE = 0x0001;

	/**
	 * Gets parental rating
	 * 
	 * @return parental rating
	 */
	public int getParentalRating();

	/**
	 * Sets parental rating Only the “super user” is permitted to set the
	 * parental ratings for the users. A non “super user” user is not permitted
	 * to set limits, even its own. A successful call to "verifyPin(String pin)
	 * of CAManager" must have been made prior to this call!
	 * 
	 * @param Parental
	 *            Rating
	 * @throws InvalidParameterException
	 */
	public void setParentalRating(int parentalRating)
			throws InvalidParameterException;

	/**
	 * Gets spending limit for purchasable program from verifier
	 * 
	 * @deprecated please use new method
	 *             {@link #getSpendingLimit(byte spendingLimitType)}
	 * @return spending limit for purchasable event
	 */
	public SpendingLimit getSpendingLimit();

	/**
	 * Gets spending limit for purchasable program from verifier
	 * 
	 * @deprecated please use new method
	 *             {@link #getSpendingLimit(byte spendingLimitType)}
	 * 
	 * @return a string representing spending limit for purchasable event
	 */
	public String getSpendingLimitString();

	/**
	 * Sets spending limit for purchasable program to verifier A successful call
	 * to "verifyPin(String pin) of CAManager" must have been made prior to this
	 * call!
	 * 
	 * @param SpendingLimit
	 * 
	 * @deprecated please use new method
	 *             {@link #setSpendingLimit(SpendingLimit spendingLimit,byte spendingLimitType)}
	 * 
	 * @throws InvalidParameterException
	 *             In case of null spending limit oject
	 * @throws UnableToSetParameterException
	 *             if unable to set parameter.
	 */
	public void setSpendingLimit(String spendingLimit)
			throws UnableToSetParameterException, InvalidParameterException;

	/**
	 * Gets if PPV password settings is enabled or not
	 * 
	 * @return PPV password settings is on(true) or off(false)
	 */
	public boolean getPasswordStatus();

	/**
	 * Sets PPV password settings to enable(true)/disable(false) A successful
	 * call to "verifyPin(String pin) of CAManager" must have been made prior to
	 * this call!
	 * 
	 * @param bEnable
	 *            if password status is enabled or not
	 * 
	 * @throws InvalidParameterException
	 *             if invalid paramter option is given
	 */
	public void setPasswordStatus(boolean bEnable);

	/**
	 * Sets user password Only the “super user” is permitted to set the the
	 * passwords of all the users. A non “super user” user is not permitted to
	 * set limits, even its own. A successful call to "verifyPin(String pin) of
	 * CAManager" must have been made prior to this call!
	 * 
	 * @param password
	 * 
	 * @throws InvalidParameterException
	 *             if invalid paramter option is given
	 * @throws UnableToSetParameterException
	 *             if unable to set parameter.
	 */
	public void setPassword(byte[] password)
			throws UnableToSetParameterException, InvalidParameterException;

	/**
	 * Gets spending limit for purchasable program from verifier
	 * 
	 * @param spendingLimitType
	 *            SPENDING_LIMIT_INDIVIDUAL/SPENDING_LIMIT_CUMULATIVE
	 * 
	 * @throws InvalidParameterException
	 *             if invalid spending Limit Type is given
	 * 
	 * @return spending limit object for purchasable event
	 */
	public SpendingLimit getSpendingLimit(byte spendingLimitType)
			throws InvalidParameterException;

	/**
	 * Sets spending limit for purchasable program to verifier Enter mantissa &
	 * exponent part using this fromula, (price) = (mantissa) x 10 to the power
	 * (-exponent) As an example: if price=$1234.56, then mantissa=123456 &
	 * exponent=2 (1234.56=123456 * 10 pow (-2) ) Only the “super user” is
	 * permitted to set the spending limit for the users. A non “super user”
	 * user is not permitted to set limits, even its own. A successful call to
	 * "verifyPin(String pin) of CAManager" must have been made prior to this
	 * call!
	 * 
	 * @param SpendingLimit
	 * 
	 * @param spendingLimitType
	 *            SPENDING_LIMIT_INDIVIDUAL/SPENDING_LIMIT_CUMULATIVE
	 * 
	 * @throws InvalidParameterException
	 *             if invalid SpendingLimit or spending limit type is sent as
	 *             parameter
	 */
	public void setSpendingLimit(SpendingLimit spendingLimit,
			byte spendingLimitType) throws InvalidParameterException;

	/**
	 * Method to fetch Time Based Master Block Configuration from NvRam
	 * 
	 * @return {@link TimeBasedBlockConfig} object
	 * 
	 * @throws FeatureNotSupportedException
	 *             if Feature is not enable for the project
	 * 
	 */
	public TimeBasedBlockConfig getTimeBasedMasterBlockConfig();

	/**
	 * Method to sets the Time Based Master Block Configuration to NvRam. The Time based
	 * configuration is used for blocking the all audio video on a given time
	 * duration.
	 * 
	 * @param {@link TimeBasedBlockConfig} object
	 * 
	 * @throws InvalidParameterException
	 *             if the block mode is not master lock
	 * 
	 * @throws IllegalArgumentException
	 *             if input parameter is null.
	 * 
	 * @throws FeatureNotSupportedException
	 *             if Feature is not enable for the project
	 */
	public void setTimeBasedMasterBlockConfig(
			TimeBasedBlockConfig timebasedBlockConfig)
			throws InvalidParameterException;

/**
	 * Resets the cumulative spending balance. A successful call to
	 * "verifyPin(String pin) of CAManager" must have been made prior to this
	 * call!
	 *
	 * @param None
	 *
	 * @throws UnableToSetParameterException
	 *             If reset of cumulative spending balance with CASM fails.
	 */
	public void resetCumulativeSpendingBalance()
			throws UnableToSetParameterException;

}
