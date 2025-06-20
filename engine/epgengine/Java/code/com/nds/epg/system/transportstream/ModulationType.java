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
 *  File Name           :  ModulationType.java
 *  Author              :  raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Apr 13 2006 14:42:56  $
 *
 ******************************************************************************/

package com.nds.epg.system.transportstream;

/**
 * The ModulationType interface defines the different modulation types scheme
 * used for a satellite and a cable box.
 */

public interface ModulationType

{
	/**
	 * Cable Modulation scheme not defined
	 */
	public static final byte CABLE_NOT_DEFINED = 0;

	/**
	 * Cable Modulation scheme used, QAM 16
	 */
	public static final byte CABLE_QAM_16 = 1;

	/**
	 * Cable Modulation scheme used, QAM 32
	 */
	public static final byte CABLE_QAM_32 = 2;

	/**
	 * Cable Modulation scheme used, QAM 64
	 */
	public static final byte CABLE_QAM_64 = 3;

	/**
	 * Cable Modulation scheme used, QAM 128
	 */
	public static final byte CABLE_QAM_128 = 4;

	/**
	 * Cable Modulation scheme used, QAM 256
	 */
	public static final byte CABLE_QAM_256 = 5;

	/**
	 * Modulation scheme used in Satellite Box for DVB-S and QPSK(Quadrature
	 * Phase Shift Keying)
	 */
	public static final byte SATELLITE_QPSK = 1;

	/**
	 * Modulation scheme used in Satellite Box for DVB-S and BPSK(Binary Phase
	 * Shift Keying)
	 */
	public static final byte SATELLITE_BPSK = 2;

	/**
	 * Modulation scheme used in Satellite Box for DVB-S and BPSK_INV (BPSK
	 * spectrum inversion)
	 */
	public static final byte SATELLITE_BPSK_INV = 3;

	/**
	 * Modulation scheme used in Satellite Box for DVB-S2 and QPSK
	 */
	public static final byte SATELLITE_DVBS2_QPSK = 5;

	/**
	 * Modulation scheme used in Satellite Box for DVB-S2 and 8PSK
	 */
	public static final byte SATELLITE_DVBS2_8PSK = 6;

	/**
	 * Satellite Modulation Type - Auto
	 */
	public static final byte SATELLITE_MOD_TYPE_AUTO = 0;

	/**
	 * Satellite Modulation Type - QPSK
	 */
	public static final byte SATELLITE_MOD_TYPE_QPSK = 1;

	/**
	 * Satellite Modulation Type - 8PSK
	 */
	public static final byte SATELLITE_MOD_TYPE_8PSK = 2;

	/**
	 * Satellite Modulation Type - 16QAM
	 */
	public static final byte SATELLITE_MOD_TYPE_16QAM = 3;

	/**
	 * Satellite Modulation System - DVBS
	 */
	public static final byte SATELLITE_MOD_SYSTEM_DVBS = 0;

	/**
	 * Satellite Modulation System - DVBS2
	 */
	public static final byte SATELLITE_MOD_SYSTEM_DVBS2 = 1;

	/**
	 * Satellite Modulation Rolloff Factor - 0.35
	 */
	public static final byte SATELLITE_ROLLOFF_FACTOR_35 = 0;

	/**
	 * Satellite Modulation Rolloff Factor - 0.25
	 */
	public static final byte SATELLITE_ROLLOFF_FACTOR_25 = 1;

	/**
	 * Satellite Modulation Rolloff Factor - 0.20
	 */
	public static final byte SATELLITE_ROLLOFF_FACTOR_20 = 2;

	/**
	 * Satellite Modulation Rolloff Factor - Auto
	 */
	public static final byte SATELLITE_ROLLOFF_FACTOR_AUTO = 3;

	/**
	 * Terrestrial Modulation Type - Quadrature phase shift keying (QPSK)
	 */
	public static final byte TERRESTRIAL_QPSK = 0;

	/**
	 * Terrestrial Modulation Type - QAM 16
	 */
	public static final byte TERRESTRIAL_QAM_16 = 1;

	/**
	 * Terrestrial Modulation Type - QAM 64
	 */
	public static final byte TERRESTRIAL_QAM_64 = 2;

	/**
	 * Terrestrial Modulation Type - AUTO
	 */
	public static final byte TERRESTRIAL_AUTO = 3;
}
