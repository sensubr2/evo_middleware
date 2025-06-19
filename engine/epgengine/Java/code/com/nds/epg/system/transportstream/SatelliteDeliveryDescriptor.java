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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream
 *  File Name           :  SatelliteDeliveryDescriptor.java
 *  Author              :  sushovan sarkar
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.4  $$Author:   satisha  $$Date:   Apr 27 2007 18:25:14  $
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * <code>SatelliteDeliveryDescriptor</code> provides an interface to control
 * the entry point information for a satellite box.
 * </p>
 * <p>
 * ModulationType interface specifies the modulation scheme used
 * </p>
 * <p>
 * The FECRate interface provides the possible values of FEC Inner Rate.
 * </p>
 * <p>
 * The PolarisationType interface provides the possible values of Polarisation.
 * </p>
 *
 */

public interface SatelliteDeliveryDescriptor extends DVBDeliveryDescriptor {

	/**
	 * Gets the orbital position used by the
	 * <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @return orbitalPosition
	 */
	public int getOrbitalPosition();

	/**
	 * Gets the westEast flag used by the
	 * <code>SatelliteDeliveryDescriptor</code> object
	 *
	 * @return westEastFlag
	 */
	public int getWestEastFlag();

	/**
	 * Gets the polarisation type used by the object
	 * <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @return Returns the polarisation type used by the delivery descriptor
	 */
	public long getPolarisation();

	/**
	 * Sets the polarisation type for the object
	 * <code>SatelliteDeliveryDescriptor</code>
	 *
	 * @param polarisationType
	 * @see com.nds.system.TransportStream.#PolarisationType for possible values
	 *      of the polarisationType
	 *
	 * @throws InvalidParameterException
	 * 				Invalid PolarisationType
	 */
	public void setPolarisation(int polarisationType)
			throws InvalidParameterException;

	/**
	 * Sets the westEast flag for the <code>SatelliteDeliveryDescriptor</code>
	 * object
	 *
	 * @param flag
	 *
	 * @throws InvalidParameterException
	 * 			Invalid WestEastFlag
	 */
	public void setWestEastFlag(int westEastFlag)
			throws InvalidParameterException;

	/**
	 * Sets the orbital position for the
	 * <code>SatelliteDeliveryDescriptor</code> object
	 *
	 * @param orbitalPosition
	 *
	 * @throws InvalidParameterException
	 * 				Invalid Orbital Position
	 *
	 */
	public void setOrbitalPosition(int orbitalPosition)
			throws InvalidParameterException;

	/**
	 * Set the Modulation Type for the satellite delivery descriptor
	 *
	 * @param modType
	 *            Modulation Type
	 *
	 * @see ModulationType#SATELLITE_MOD_TYPE_AUTO
	 * @see ModulationType#SATELLITE_MOD_TYPE_QPSK
	 * @see ModulationType#SATELLITE_MOD_TYPE_8PSK
	 * @see ModulationType#SATELLITE_MOD_TYPE_16QAM
	 */
	public void setModType(byte modType);

	/**
	 * Set the Modulation System for the satellite delivery descriptor
	 *
	 * @param modType
	 *            Modulation System (DVBS or DVBS2)
	 *
	 * @see ModulationType#SATELLITE_MOD_SYSTEM_DVBS
	 * @see ModulationType#SATELLITE_MOD_SYSTEM_DVBS2
	 */
	public void setModSystem(byte modSystem);

	/**
	 * Set the Roll-off Factor for the satellite delivery descriptor
	 *
	 * @param rolloff
	 *            Roll-off Factor
	 *
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_35
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_25
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_20
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_AUTO
	 */
	public void setRolloffFactor(byte rolloff);

	/**
	 * Gets the Modulation Type for the satellite delivery descriptor
	 *
	 * @return Modulation Type
	 *
	 * @see ModulationType#SATELLITE_MOD_TYPE_AUTO
	 * @see ModulationType#SATELLITE_MOD_TYPE_QPSK
	 * @see ModulationType#SATELLITE_MOD_TYPE_8PSK
	 * @see ModulationType#SATELLITE_MOD_TYPE_16QAM
	 */
	public byte getModType();

	/**
	 * Gets the Modulation System for the satellite delivery descriptor
	 *
	 * @return Modulation System (DVBS or DVBS2)
	 *
	 * @see ModulationType#SATELLITE_MOD_SYSTEM_DVBS
	 * @see ModulationType#SATELLITE_MOD_SYSTEM_DVBS2s
	 */
	public byte getModSystem();

	/**
	 * Gets the Roll-off Factor for the satellite delivery descriptor
	 *
	 * @return Roll-off Factor
	 *
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_35
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_25
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_20
	 * @see ModulationType#SATELLITE_ROLLOFF_FACTOR_AUTO
	 */
	public byte getRolloffFactor();

}
