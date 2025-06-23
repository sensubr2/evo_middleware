/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigKeyValidationInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigKeyValidationInfo</code> interface used to hold the RCU Config
 * key validation information
 * </p>
 */
public interface RCUConfigKeyValidationInfo {

	/**
	 * Key validation success
	 */
	public static final int VALIDATION_STATUS_UNDEF = -1;

	/**
	 * Key validation success
	 */
	public static final int VALIDATION_STATUS_SUCCESS = 0x00;

	/**
	 * Key validation failure
	 */
	public static final int VALIDATION_STATUS_FAILURE = 0x01;

	/**
	 * Total code set needs to be validated.
	 * 
	 * @return codeSet count available for validation.
	 */
	public int getTotalCodeSet();

	/**
	 * Current code set being validated.
	 * 
	 * @return current codeSet index.
	 */
	public int getCurrentCodeSet();

	/**
	 * Method to get the code set name being validated.
	 * 
	 * @return name of the code set.
	 */
	public String getCodeSet();

	/**
	 * Method to get the key to be validated.
	 * 
	 * @return name of the key.
	 */
	public String getKey();

	/**
	 * Method to get the key validation set by Application in this object.
	 * 
	 * @return keyValidationStatus which is any of
	 *         {@link #VALIDATION_STATUS_UNDEF} or
	 *         {@link #VALIDATION_STATUS_SUCCESS} or
	 *         {@link #VALIDATION_STATUS_FAILURE}
	 */
	public int getKeyValidationStatus();

	/**
	 * Method to set the key validation by application observed by user.
	 * 
	 * @param validationStatus
	 *            any of {@link #VALIDATION_STATUS_SUCCESS} or
	 *            {@link #VALIDATION_STATUS_FAILURE}
	 * 
	 * @throws IllegalArgumentException
	 *             when validationStatus other then
	 *             {@link #VALIDATION_STATUS_SUCCESS} or
	 *             {@link #VALIDATION_STATUS_FAILURE}
	 */
	public void setKeyValidationStatus(int validationStatus);
}
