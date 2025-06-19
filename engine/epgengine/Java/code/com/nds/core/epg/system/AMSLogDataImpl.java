/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.core.epg.system                               *
 *  File Name           : AMSLogDataImpl.java                                   *
 *  Author              : Praveen K                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : For AMS, all the required common data of each cases   *
 *                        are kept in this interface and the corresponding      *
 *                        setter is also declared here.                         *
 ********************************************************************************/
//[FEATURE_AMS_START]//
package com.nds.core.epg.system;

import com.nds.epg.system.AMSLogData;

public class AMSLogDataImpl implements AMSLogData {
	/*
	 * Maximum size of the byte array.
	 */
	private static final int MAX_PRIVATE_DATA_SIZE = 16;

	/*
	 * Array of private data required to launch the corresponding EPG screen.
	 */
	private byte[] privateData;

	/*
	 * Data type of the scenario for which EPG is logging.
	 */
	private int dataType;

	/*
	 * Type of Action
	 */
	private int actionId;

	/*
	 * size of the private data byte array.
	 */
	private int arraySize;

	/*
	 * Default contructor
	 */
	protected AMSLogDataImpl() {
		/* Default Constructor */
	}

	/*
	 * Parameterized contructor.
	 */
	protected AMSLogDataImpl(final int dataType) {
		this.dataType = dataType;
		arraySize = 0;
		privateData = new byte[MAX_PRIVATE_DATA_SIZE];
	}

	/*
	 * This method gets the Data type which was set at the time of object
	 * creation.
	 * 
	 * @return dataType Data type set with this Object.
	 */
	public int getDataType() {
		return this.dataType;
	}

	/*
	 * Sets the Action ID. EPG will set this value.
	 */
	public void setActionId(final int actionId) {
		this.actionId = actionId;
	}

	/*
	 * Gets the action id for which this object is created.
	 */
	public int getActionId() {
		return this.actionId;
	}

	/*
	 * This method sets all the secondary data which are all required for
	 * logging with AMSEngine. Based on the size, the data will be converted
	 * into byte array.
	 */
	public void setPrivateData(final int data, final int size) {
		if (size == 0) {
			throw new IllegalArgumentException();
		}

		if ((arraySize + size) >= MAX_PRIVATE_DATA_SIZE) {
			return;
		}

		int i = size - 1;
		for (; i >= 0; i--) {
			privateData[arraySize] = (byte) ((data >> (i * 8)) & 0x000000FF);
			arraySize++;
		}
	}
}
//[FEATURE_AMS_END]//

