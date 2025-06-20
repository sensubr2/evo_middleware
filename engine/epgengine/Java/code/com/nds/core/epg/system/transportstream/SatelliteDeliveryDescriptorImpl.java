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
 *  Project Name        :  VMENgine
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream
 *  File Name           :  SatelliteDeliveryDescriptorImpl.java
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

package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.transportstream.PolarisationType;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;
import com.nds.epg.system.transportstream.ModulationType;

/**
 * SatelliteDeliveryDescriptorImpl class implementation of the
 * DVBDeliveryDescriptor interface
 *
 */
public class SatelliteDeliveryDescriptorImpl extends DVBDeliveryDescriptorImpl
		implements SatelliteDeliveryDescriptor {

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
    * Modulation Type is supported up to 5 bits.
    * 5 bits - 2 for roll off factor, 1 for Modulation system and 2 for modulation type
    * this value is given by EPG and hence SATELLITE_MAX_MODULATION_TYPE is given as maximum
    * possibility value
    */
    private static int SATELLITE_MAX_MODULATION_TYPE = 31;

	private static int MAX_BYTE_VALUE	=	255;
	/**
	 * Type of polarisation used by <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @see com.nds.epg.system.TransportStream.ModulationType for the possible
	 *      values
	 */
	private int polarisationType;

	/**
	 * Constructs a <code>SatelliteDeliveryDescriptor</code>
	 */
	public SatelliteDeliveryDescriptorImpl() {
		orbitalPosition = JNI.ERROR;
		westEastFlag = JNI.ERROR;
		polarisationType = JNI.ERROR;
		modulationType = 0;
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
	 * Gets the westEast flag used by the
	 * <code>SatelliteDeliveryDescriptor</code> object
	 *
	 * @return westEastFlag
	 */
	public int getWestEastFlag() {

		return westEastFlag;
	}

	/**
	 * Sets the polarisation type used by the object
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
	 * @see com.nds.system.TransportStream.#PolarisationType for possible values
	 *      of the polarisationType
	 */
	public void setPolarisation(final int polarisationType)
			throws InvalidParameterException {
		if ((polarisationType < PolarisationType.HORIZONTAL)
				|| (polarisationType > PolarisationType.CIRCULAR_RIGHT)) {
			throw new InvalidParameterException(0, "Invalid PolarisationType");
		}
		this.polarisationType = polarisationType;
	}

	/**
	 * Sets the westEast flag for the <code>SatelliteDeliveryDescriptor</code>
	 * object.
	 *
	 * @param flag
	 */
	public void setWestEastFlag(final int westEastFlag)
			throws InvalidParameterException {
		// upper range of 255 because its the max positive value a byte can hold
		if ((westEastFlag < 0) || (westEastFlag > MAX_BYTE_VALUE)) {
			throw new InvalidParameterException(0, "Invalid westEastFlag");
		}
		this.westEastFlag = westEastFlag;
	}

	/**
	 * Sets the orbital position for the
	 * <code>SatelliteDeliveryDescriptor</code> object
	 *
	 * @param orbitalPosition
	 */
	public void setOrbitalPosition(final int orbitalPosition)
			throws InvalidParameterException {
		if (orbitalPosition < 0) {
			throw new InvalidParameterException(0, "Invalid orbitalPosition");
		}
		this.orbitalPosition = orbitalPosition;
	}

    public void setModulationType(final int modulationType)
			throws InvalidParameterException{
	    if ( (modulationType < 0) || (modulationType > SATELLITE_MAX_MODULATION_TYPE) ){
	        throw new InvalidParameterException(0, "Invalid Modulation type");
	    }
	    this.modulationType = modulationType;

    }

	public void setModType(final byte modType) {
	    if ((modType < ModulationType.SATELLITE_MOD_TYPE_AUTO) ||
	        (modType > ModulationType.SATELLITE_MOD_TYPE_16QAM)) {
	        throw new IllegalArgumentException("Invalid Modulation Type");
	    }

	    this.modulationType &= 0x1C;
	    this.modulationType |= (modType & 0x3);
	}

	public void setModSystem(final byte modSystem) {
	    if ((modSystem < ModulationType.SATELLITE_MOD_SYSTEM_DVBS) ||
	        (modSystem > ModulationType.SATELLITE_MOD_SYSTEM_DVBS2)) {
	        throw new IllegalArgumentException("Invalid Modulation System");
	    }
	    this.modulationType &= 0x1B;
	    this.modulationType |= ((modSystem & 0x1) << 2);
	}

	public void setRolloffFactor(final byte rolloff) {
	    if ((rolloff < ModulationType.SATELLITE_ROLLOFF_FACTOR_35) ||
	        (rolloff > ModulationType.SATELLITE_ROLLOFF_FACTOR_AUTO)) {
	        throw new IllegalArgumentException("Invalid Roll-off Factor");
	    }
	    this.modulationType &= 0x7;
	    this.modulationType |= ((rolloff & 0x3) << 3);
	}

	public byte getModType() {
		final int mask = 0x3;
		return (byte) ((this.modulationType) & mask);
	}

	public byte getModSystem() {
		final int mask = 0x1;
		return (byte) ((this.modulationType >> 2) & mask);
	}

	public byte getRolloffFactor() {
		final int mask = 0x3;
		return (byte) ((this.modulationType >> 3) & mask);
	}
}
