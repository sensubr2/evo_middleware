/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.deliverydescriptor
 *  File Name           :  SatelliteDeliveryDescriptor.java
 *  Author              :  Ajith J
 *  Description         :  														*
 *
 *******************************************************************************/
package com.nds.core.deliverydescriptor;


/**
 * <p>
 * <code>SatelliteDeliveryDescriptor</code> helps to control the tunning
 * parameters for a satellite box.
 * </p>
 */
public class SatelliteDeliveryDescriptor extends DVBDeliveryDescriptor {

	/**
	 * Modulation Type is supported up to 5 bits. 5 bits - 2 for roll off
	 * factor, 1 for Modulation system and 2 for modulation type this value is
	 * given by EPG and hence SATELLITE_MAX_MODULATION_TYPE is given as maximum
	 * possibility value
	 */
	private static int SATELLITE_MAX_MODULATION_TYPE = 31;

	private static int MAX_BYTE_VALUE = 255;

	/**
	 * Orbital position used by <code>SatelliteDeliveryDescriptor</code>
	 */
	private int orbitalPosition;

	/**
	 * Flag determining the west east position used by
	 * <code>SatelliteDeliveryDescriptor</code>
	 */
	private int westEastFlag;

	/**
	 * Type of polarisation used by <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @see com.nds.core.deliverydescriptor.PolarisationType for the possible
	 *      values
	 */
	private int polarisationType;

	/**
	 * Constructs a <code>SatelliteDeliveryDescriptor</code>
	 */
	public SatelliteDeliveryDescriptor() {
		orbitalPosition = -1;
		westEastFlag = -1;
		polarisationType = -1;
		modulationType = 0;
	}

	/**
	 * Gets the polarisation type used by the object
	 * <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @return
	 */
	public long getPolarisation() {
		return polarisationType;
	}

	/**
	 * Sets the polarisation type for the object
	 * <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @param polarisationType
	 * @see com.nds.core.deliverydescriptor.#PolarisationType for possible
	 *      values of the polarisationType
	 */
	public void setPolarisation(int polarisationType)
			throws IllegalArgumentException {
		if ((polarisationType < PolarisationType.HORIZONTAL)
				|| (polarisationType > PolarisationType.CIRCULAR_RIGHT)) {
			throw new IllegalArgumentException();
		}
		this.polarisationType = polarisationType;
	}

	/**
	 * Gets the westEast flag used by the
	 * <code>SatelliteDeliveryDescriptor</code> object
	 *
	 * @return westEastFlag
	 */
	public int getWestEastFlag() {

		return westEastFlag;
	}

	/**
	 * Sets the westEast flag for the <code>SatelliteDeliveryDescriptor</code>
	 * object.
	 *
	 * @param westEastFlag
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input westEastFlag is <
	 *             0 or > 255
	 */
	public void setWestEastFlag(int westEastFlag)
			throws IllegalArgumentException {
		// upper range of 255 because its the max positive value a byte can hold
		if ((westEastFlag < 0) || (westEastFlag > MAX_BYTE_VALUE)) {
			throw new IllegalArgumentException();
		}
		this.westEastFlag = westEastFlag;
	}

	/**
	 * Gets the orbital position used by the
	 * <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @return orbitalPosition
	 */
	public int getOrbitalPosition() {

		return orbitalPosition;
	}

	/**
	 * Sets the orbital position for the
	 * <code>SatelliteDeliveryDescriptor</code> object
	 *
	 * @param orbitalPosition
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input orbitalPosition is
	 *             < 0
	 */
	public void setOrbitalPosition(int orbitalPosition)
			throws IllegalArgumentException {
		if (orbitalPosition < 0) {
			throw new IllegalArgumentException();
		}
		this.orbitalPosition = orbitalPosition;
	}

	/**
	 * sets the Modulation scheme used
	 *
	 * @throws IllegalArgumentException
	 *             if invalid modulation type passed
	 * @see <code>com.nds.core.deliverydescriptor.ModulationType</code> for
	 *      modulation scheme values
	 */
	public void setModulationType(int modulationType)
			throws IllegalArgumentException {
		if ((modulationType < 0)
				|| (modulationType > SATELLITE_MAX_MODULATION_TYPE)) {
			throw new IllegalArgumentException();
		}
		this.modulationType = modulationType;
	}

	public byte getModType() {
		final int mask = 0x3;
		return (byte) ((this.modulationType) & mask);
	}

	/**
	 * sets the Mod type used
	 *
	 * @throws IllegalArgumentException
	 *             if invalid mod type passed
	 * @see <code>com.nds.core.deliverydescriptor.ModulationType</code> for
	 *      modulation scheme values
	 */
	public void setModType(byte modType) {
		if ((modType < ModulationType.SATELLITE_MOD_TYPE_AUTO)
				|| (modType > ModulationType.SATELLITE_MOD_TYPE_16QAM)) {
			throw new IllegalArgumentException();
		}

		this.modulationType &= 0x1C;
		this.modulationType |= (modType & 0x3);
	}

	public byte getModSystem() {
		final int mask = 0x1;
		return (byte) ((this.modulationType >> 2) & mask);
	}

	/**
	 * sets the Mod system used
	 *
	 * @throws IllegalArgumentException
	 *             if invalid mod system passed
	 * @see <code>com.nds.core.deliverydescriptor.ModulationType</code> for
	 *      modulation scheme values
	 */
	public void setModSystem(byte modSystem) {
		if ((modSystem < ModulationType.SATELLITE_MOD_SYSTEM_DVBS)
				|| (modSystem > ModulationType.SATELLITE_MOD_SYSTEM_DVBS2)) {
			throw new IllegalArgumentException();
		}
		this.modulationType &= 0x1B;
		this.modulationType |= ((modSystem & 0x1) << 2);
	}

	public byte getRolloffFactor() {
		final int mask = 0x3;
		return (byte) ((this.modulationType >> 3) & mask);
	}

	/**
	 * sets the rolloff factor used
	 *
	 * @throws IllegalArgumentException
	 *             if invalid rolloff factor passed
	 * @see <code>com.nds.core.deliverydescriptor.ModulationType</code> for
	 *      modulation scheme values
	 */
	public void setRolloffFactor(byte rolloff) {
		if ((rolloff < ModulationType.SATELLITE_ROLLOFF_FACTOR_35)
				|| (rolloff > ModulationType.SATELLITE_ROLLOFF_FACTOR_AUTO)) {
			throw new IllegalArgumentException();
		}
		this.modulationType &= 0x7;
		this.modulationType |= ((rolloff & 0x3) << 3);
	}
}
