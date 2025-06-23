package com.nds.epg.system.persistentstore;

/**
 * Class InstallationModeType. It provides different Installation modes SAT_IP
 * for hybrid, IP,TERRESTRIAL, IP, IPMC. <b>InstallationModeType</b> acts as a
 * data class for installation mode information.
 */

public class InstallationModeType {
	/* The Constant SATELLITE */
	public final static int SATELLITE = 0x00;

	/* The Constant CABLE */
	public final static int CABLE = 0x01;

	/* The Constant IP */
	public final static int IP = 0x02;

	/* The Constant TERRESTRIAL */
	public final static int TERRESTRIAL = 0x03;

	/* The Constant SAT_IP */
	public final static int SAT_IP = 0x04;

	/* The Constant IPMC */
	public final static int IPMC = 0x05;

	/* When the mode is not set, we return Invalid mode*/
    public final static int INVALID_MODE = 0xFF;

}
