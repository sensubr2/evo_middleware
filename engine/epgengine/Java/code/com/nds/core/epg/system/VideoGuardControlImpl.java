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
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  com.nds.core.epg.system.setup.videoguard
 *  File Name           :  VideoGaurdSettingsManagerImpl.java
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

package com.nds.core.epg.system;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.SpendingLimit;
import com.nds.epg.system.TimeBasedBlockConfig;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.ClientProfile;

public class VideoGuardControlImpl implements VideoGuardControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_SPENDING_LIMIT_MASK = 0x0001;

	private static final int COMMIT_PARENTAL_RATING_MASK = 0x0002;

	private static final int COMMIT_PASSWORD_STATUS_MASK = 0x0004;

	private static final int COMMIT_CUMULATIVE_SPENDING_LIMIT_MASK = 0x0008;

	private static final int COMMIT_TIME_BASED_BLOCK_CONFIG_MASK = 0x0010;

	/**
	 * Spending Limit.
	 *
	 * @see com.nds.epg.system.SpendingLimit for more information.
	 */
	private SpendingLimit[] spendingLmt;
	/*
	 * time based Block config is defined irrespective of FD. Object is created
	 * only if TBB feature is defined.
	 */
	private TimeBasedBlockConfig timeBasedBlockConfig;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * Parental Rating
	 */
	private int parentalRating;

	/**
	 * Status of password
	 */
	private int passwordStatus;

	/**
	 * Constructs an instance of the <code>VideoGuardControl</code> object
	 */
	public VideoGuardControlImpl() {
		commitMask = COMMIT_NONE_MASK;
		parentalRating = JNI.ERROR;
		passwordStatus = JNI.ERROR;
		spendingLmt = new SpendingLimit[SPENDING_LIMIT_CUMULATIVE + 1];
		for (int i = 0; i < spendingLmt.length; i++) {
			spendingLmt[i] = new SpendingLimit();
		}
		//[FEATURE_TIME_BASED_BLOCK_START]//
		timeBasedBlockConfig = new TimeBasedBlockConfigImpl();
		//[FEATURE_TIME_BASED_BLOCK_END]//
	}

	/**
	 * Gets parental rating from verifier
	 *
	 * @return parental rating
	 */
	public int getParentalRating() {
		return parentalRating;
	}

	/**
	 * Gets spending limit for purchasable program from verifier
	 *
	 * @return spending limit for purchasable event
	 * @see com.nds.epg.system.VideoGuardControl#getSpendingLimit()
	 */
	public SpendingLimit getSpendingLimit() {

		return spendingLmt[SPENDING_LIMIT_INDIVIDUAL];
	}

	/**
	 * Gets if PPV password settings is enabled or not
	 *
	 * @return PPV password settings is on(true) or off(false)
	 * @see com.nds.epg.system.VideoGuardControl#getPasswordStatus()
	 */
	public boolean getPasswordStatus() {

		return (passwordStatus > 0) ? true : false;
	}

	/**
	 * Sets parental ratings to verifier
	 *
	 * @return 0 if set OK -1 if failed to set
	 * @throws InvalidParameterException
	 */
	public void setParentalRating(final int parentalRating)
			throws InvalidParameterException {
		final int maxPartentalrating = (ClientProfile.getInstance())
				.getClientMaxParentalRating();
		if (parentalRating < 0 || parentalRating > maxPartentalrating) {
			throw new InvalidParameterException(0, "Invalid Parental Rating ");
		}

		this.parentalRating = parentalRating;
		commitMask |= COMMIT_PARENTAL_RATING_MASK;
	}

	/**
	 * Sets spending limit for purchasable program to verifier. This API takes a
	 * string which can be directly set as spending limit. Some examples of
	 * spending limit strings are $20.25, Rs500.50ps, RMB400.35 A successful
	 * call to "verifyPin(String pin) of CAManager" must have been made prior to
	 * this call!
	 *
	 * @return 0 if set OK -1 if failed to set
	 * @throws UnableToSetParameterException
	 */
	public void setSpendingLimit(final String spendingLimit)
			throws UnableToSetParameterException, InvalidParameterException {
		if (spendingLimit == null) {
			throw new InvalidParameterException(0, "Null Spending Limit Object");
		}
		final int status = natSetSpendingLimitString(spendingLimit);
		if (status < 0) {
			throw new UnableToSetParameterException();
		}
	}

	/**
	 * Gets spending limit for purchasable program from verifier. This API
	 * returns the string representation of spending limit. Some possible
	 * formats are $20.25, Rs500.50ps, RMB400.35
	 *
	 * @return a string representing spending limit for purchasable event
	 */
	public String getSpendingLimitString() {
		return natGetSpendingLimitString();
	}

	/**
	 * Sets PPV password settings to enable(true)/disable(false)
	 *
	 * @return 0 if set OK -1 if failed to set
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 */
	public void setPasswordStatus(final boolean bEnable) {
		if (bEnable) {
			this.passwordStatus = 1;
		} else {
			this.passwordStatus = 0;
		}
		commitMask |= COMMIT_PASSWORD_STATUS_MASK;
	}

	/**
	 * Sets Pin
	 *
	 * @throws UnableToSetParameterException
	 * @throws InvalidParameterException
	 */
	public void setPassword(final byte[] password)
			throws UnableToSetParameterException, InvalidParameterException {

		if (password == null) {
			throw new InvalidParameterException(0, "Password can not be null");
		}
		if (natSetPassword(password) < 0) {
			throw new UnableToSetParameterException();
		}
	}

	/**
	 * Gets spending limit for purchasable program from verifier
	 *
	 * @return spending limit for purchasable event
	 *
	 * @throws InvalidParameterException
	 *
	 * @see com.nds.epg.system.VideoGuardControl#getSpendingLimit(spendingLimitType)
	 */
	public SpendingLimit getSpendingLimit(final byte spendingLimitType)
			throws InvalidParameterException {

		if (spendingLimitType < SPENDING_LIMIT_INDIVIDUAL
				&& spendingLimitType > SPENDING_LIMIT_CUMULATIVE)
		{
			throw new InvalidParameterException(0, "Invalid spendingLimitType");
		}
		return spendingLmt[spendingLimitType];
	}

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
	 * @return 0 if set OK -1 if failed to set
	 *
	 * @throws InvalidParameterException
	 */
	public void setSpendingLimit(final SpendingLimit spendingLimit,
			final byte spendingLimitType) throws InvalidParameterException {

		if ((spendingLimit == null)
				|| (spendingLimitType < SPENDING_LIMIT_INDIVIDUAL && spendingLimitType > SPENDING_LIMIT_CUMULATIVE)) {
			throw new InvalidParameterException(0, "Spending Limit can not be null");
		}

		this.spendingLmt[spendingLimitType] = spendingLimit;
		if (spendingLimitType == SPENDING_LIMIT_INDIVIDUAL) {
			commitMask |= COMMIT_SPENDING_LIMIT_MASK;
		} else if (spendingLimitType == SPENDING_LIMIT_CUMULATIVE) {
			commitMask |= COMMIT_CUMULATIVE_SPENDING_LIMIT_MASK;
		}
	}

	/**
	 * Gets Time Based Master Block Configuration for setting the time based
	 * configuration.
	 */
	public TimeBasedBlockConfig getTimeBasedMasterBlockConfig() {
		//[FEATURE_TIME_BASED_BLOCK_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return timeBasedBlockConfig;
		} else
		//[FEATURE_TIME_BASED_BLOCK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TIME_BASED_BLOCK);
		}
	}

	/**
	 * Sets the Time Based Master Block Configuration. The Time based configuration is
	 * used for blocking the All audio video on a given time duration.
	 */
	public void setTimeBasedMasterBlockConfig(
			final TimeBasedBlockConfig timeBasedBlockConfig) throws InvalidParameterException{
		//[FEATURE_TIME_BASED_BLOCK_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (timeBasedBlockConfig == null) {
				throw new IllegalArgumentException();
			}

			if(timeBasedBlockConfig.getBlockMode() != timeBasedBlockConfig.BLOCK_MODE_MASTER_LOCK)
		    {
				throw new InvalidParameterException(0,"invalid mode");
			}
			this.timeBasedBlockConfig = timeBasedBlockConfig;

			commitMask |= COMMIT_TIME_BASED_BLOCK_CONFIG_MASK;
		} else
		//[FEATURE_TIME_BASED_BLOCK_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_TIME_BASED_BLOCK);
		}
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setVideoGuardControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

	/**
	 * Used to reset the Cumulative spending balance.
	 *
	 * @see com.nds.epg.system.VideoGuardControl#resetCumulativeSpendingBalance()
	 */
	public void resetCumulativeSpendingBalance()
		throws UnableToSetParameterException {

		if (natResetCumulativeSpendingBalance() < 0) {
				throw new UnableToSetParameterException();
		}
	}

	/* Native Functions */

	private static native int natSetPassword(byte[] password);

	private static native String natGetSpendingLimitString();

	private static native int natSetSpendingLimitString(String spendingLimit);

	private static native int natResetCumulativeSpendingBalance();
}
