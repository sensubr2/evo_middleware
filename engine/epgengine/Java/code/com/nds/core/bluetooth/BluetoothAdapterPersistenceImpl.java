/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Bluetooth extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.bluetooth
 *  File Name           :  BluetoothAdapterPersistenceImpl.java
 *  Author              :  Ritesh Ghosh
 *  Originated          :
 *  Description         :  Implements BluetoothAdapterPersistence Interface for
 *  						Bluetoth Adapter Persistence
 *
 ******************************************************************************/

//[FEATURE_BLUETOOTH_START]//
package com.nds.core.bluetooth;

public class BluetoothAdapterPersistenceImpl implements BluetoothAdapterPersistence {

	private static final int COMMIT_NONE_MASK = 0x0000;
	private static final int COMMIT_ADDRESS_MASK = 0x0001;
	private static final int COMMIT_FRIENDLY_NAME_MASK = 0x0002;

	/*
	 * mask to commit only the intended field in persistent storage
	 */
	private String address;
	private String friendlyName;
	private int commitMask;

	public BluetoothAdapterPersistenceImpl() {
		commitMask = COMMIT_NONE_MASK;
		address = null;
		friendlyName = null;
	}

	public String getFriendlyName() {
		return this.friendlyName;
	}

	public void setFriendlyName(String name) {
		commitMask |= COMMIT_FRIENDLY_NAME_MASK;
		this.friendlyName = name;
	}

	public String getDeviceAddress() {
		return this.address;
	}

	public void setDeviceAddress(String address) {
		commitMask |= COMMIT_ADDRESS_MASK;
		this.address = address;
	}

	public int getCommitMask() {
		return this.commitMask;
	}

	public void clearCommitMask() {
		this.commitMask = COMMIT_NONE_MASK;
	}
}
//[FEATURE_BLUETOOTH_END]//
