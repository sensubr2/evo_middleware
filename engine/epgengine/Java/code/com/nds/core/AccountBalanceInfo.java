//[FEATURE_ACCOUNT_BALANCE_START]//
/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core
 *  File Name           :  AccountBalanceInfo.java
 *  Author              :  Rakesh Pujari
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core;

import com.nds.epg.system.persistentstore.PersistentStoreException;
/**
 * The <code>AccountBalanceInfo</code> class allows an application to retrieve
 * the account balance information.
 */
public class AccountBalanceInfo {

	private int balanceGenerationDate;

	private int previousRechargeDate;

	private int nextRechargeDate;

	/**
	 * Original Account Balance which corresponds to the balanceGenerationDate.
	 */
	private int originalBalance;

	/**
	 * Current Account Balance, is determined using the originalBalance,
	 * dailyBurnRate and the number of days since the recharge was done.
	 */
	private int currentBalance;

	private int dailyBurnRate;

	private int previousRechargeAmount;

	private int monthlyRent;

	/**
	 * Internal constant used to handle the exception when data is unavailable.
	 */
	private static final int DATA_UNAVAILABLE = 1;

	/**
	 * Internal constant used to handle the exception when NVRAM read failed.
	 */
	private static final int NVRAM_GET_FAILED = -1;

	/**
	 * Constant to indicate invalid data. 
	 */
	public static final int INVALID_DATA = -1;


	/**
	 * Default Constructor<br>
	 * <br>
	 * <b>Application needs to make sure that the current time is available
	 * before calling this constructor, since all the members of this class are
	 * populated upon invoking this constructor, the member currentBalance,
	 * which, is calculated using the formula,<br>
	 * CAB = OAB – (No. of days that have passed since the date of account
	 * balance generation)*DailyBurnRate <br>
	 * requires the current time to be available,if current time is not
	 * available, engine will throw an
	 * exception(STBException.DATA_NOT_AVAILABLE).</b>
	 *
	 * @throws STBException.DATA_NOT_AVAILABLE
	 *             - if there is no account balance info available or current
	 *             time is not available.
	 * @throws STBException.NVRAM_GET_FAILED
	 *             - if NVRAM read fails
	 */
	public AccountBalanceInfo() throws STBException {

		final int ret = natGetAccountBalanceInfo(this);
		if (ret == DATA_UNAVAILABLE) {
			throw new STBException(STBException.DATA_NOT_AVAILABLE);
		} else if (ret == NVRAM_GET_FAILED) {
			throw new STBException(STBException.NVRAM_GET_FAILED);
		}
	}

	/**
	 * Method to get the original account balance(OAB).<br>
	 * Original account balance implies, the account<br>
	 * balance as received in the EMM.
	 * 
	 * @return int - Original Account Balance in local currency/Unique token
	 *         value in terms of multiple currency support or<br>
	 *         INVALID_DATA if data not available.
	 */
	public int getOriginalBalance() {
		return this.originalBalance;
	}

	/**
	 * Method to get the current account balance(CAB).<br>
	 * Current account balance is calculated as<br>
	 * CAB = OAB – (No. of days that have passed since the date of account
	 * balance generation)*DailyBurnRate.
	 * 
	 * @return int - Current Account Balance in local currency/Unique token
	 *         value in terms of multiple currency support or<br>
	 *         INVALID_DATA if data not available. <br>
	 * 
	 *         <b>NOTE: If the next recharge date has expired then, Engine will
	 *         return zero as the current account balance.</b>
	 */
	public int getCurrentBalance() {
		return this.currentBalance;
	}

	/**
	 * Method to get the date of account balance generation.
	 * 
	 * @return int - Date of Account Balance Generation in MJD or<br>
	 *         INVALID_DATA if data not available.
	 */
	public int getBalanceGenerationDate() {
		return this.balanceGenerationDate;
	}

	/**
	 * Method to get the Daily Burn Rate.
	 * 
	 * @return Daily Burn Rate in local currency/Unique token value in terms of
	 *         multiple currency support or<br>
	 *         INVALID_DATA if data not available.
	 */
	public int getDailyBurnRate() {
		return this.dailyBurnRate;
	}

	/**
	 * Method to get the Previous Recharge Date.
	 * 
	 * @return int - Previous Recharge Date in MJD or<br>
	 *         INVALID_DATA if data not available
	 */
	public int getPreviousRechargeDate() {
		return this.previousRechargeDate;
	}

	/**
	 * Method to get the Previous Recharge Amount.
	 * 
	 * @return int - Previous Recharge Amount in local currency/Unique token
	 *         value in terms of multiple currency support or<br>
	 *         INVALID_DATA if data not available.
	 */
	public int getPreviousRechargeAmount() {
		return this.previousRechargeAmount;
	}

	/**
	 * Method to get the monthly rent.
	 * 
	 * @return int - Monthly Rent in local currency/Unique token value in terms
	 *         of multiple currency support or<br>
	 *         INVALID_DATA if data not available.
	 */
	public int getMonthlyRent() {
		return this.monthlyRent;
	}

	/**
	 * Method to get the Next Recharge Date.
	 * 
	 * @return int - Next Recharge Date in MJD or<br>
	 *         INVALID_DATA if data not available.
	 */
	public int getNextRechargeDate() {
		return this.nextRechargeDate;
	}

	/**
	 * Method is used to reterive the account balance info data from
	 * persistentstorage. Currently account balance has 2 byte header
	 * information. Each bit in header carries a specific information. To
	 * reterive the data for specific field EPG needs to provide the byte number
	 * and bit number.
	 * 
	 * @param byteNum
	 *            Byte number for which the information needs to be retrieved
	 * @param bitNum
	 *            Bit number of the byte for which the information needs to be
	 *            retrieved
	 * @throws STBException.ILLEGAL_ARGUMENT
	 *             Bit number not in range(bitNum >7 or bitNum <0) Byte number
	 *             not in range (byteNum >2 or byteNum <0)
	 * @throws STBException.NVRAM_GET_FAILED
	 *             Nvram get fails
	 */

	public byte[] getData(final int byteNum, final int bitNum)
			throws STBException {
		if ((byteNum < 0 || byteNum > 1) && (bitNum < 0 || bitNum > 7)) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}
		final byte[] data = natGetAccountBalanceData(byteNum, bitNum);

		if (data == null || data.length == 0) {
			throw new STBException(STBException.NVRAM_GET_FAILED);
		}
		return data;
	}

	/**
	 * Method is used to get the package Name for the given package ID obtained
	 * by account balance EMM. Package Name is obtained by parsing a predefined
	 * file which is acquired via PAIT.xml. File should be persisted using the
	 * application storage module before requesting for the package name.
	 * 
	 * @param packageID
	 *            Package ID for which package name is required
	 * @throws STBException.ILLEGAL_ARGUMENT. if packageID < 0
	 * @throws STBException.DATA_NOT_AVAILABLE
	 *             if the corresponding package name for the packageID is not
	 *             found.
	 * @return String - Package name of the given package ID
	 */
	public String getPackageName(String filePath, final int packageID)
			throws STBException {
		if (packageID < 0)
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		String packageName = natGetPackageName(filePath, packageID);
		if (packageName == null || packageName.length() == 0)
			throw new STBException(STBException.DATA_NOT_AVAILABLE);
		return packageName;
	}

	/* Native Functions */
	private static native int natGetAccountBalanceInfo(
			AccountBalanceInfo accountBalanceInfo);

	private native static byte[] natGetAccountBalanceData(int byteNum,
			int bitNum);

	private native static String natGetPackageName(String filePath,
			int packageID);
}
//[FEATURE_ACCOUNT_BALANCE_END]//
