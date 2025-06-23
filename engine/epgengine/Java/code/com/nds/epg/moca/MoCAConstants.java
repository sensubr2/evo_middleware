package com.nds.epg.moca;

public interface MoCAConstants {

	/**
	 * Encryption Mode Disabled
	 */
	public static final int ENCRYPTION_MODE_DISABLED = 0;

	/**
	 * Encryption Mode enabled
	 */
	public static final int ENCRYPTION_MODE_ENABLED = 1;

	/**
	 * MoCA Standards minimum password length
	 */
	public static final int PASSWORD_MIN_LENGTH = 12;

	/**
	 * MoCA Standards maximum password length
	 */
	public static final int PASSWORD_MAX_LENGTH = 17;

	/**
	 * MoCA Interface Link is up state
	 */
	public static final byte INTERFACE_STATE_LINK_UP=1;

	/**
	 * MoCA Interface Link is down state
	 */
	public static final byte INTERFACE_STATE_LINK_DOWN=2;

	/**
	 * MoCA Interface Link is searching state
	 */
	public static final byte INTERFACE_STATE_LINK_SEARCHING=3;

	/**
	 * MoCA Interface Link is closing state
	 */
	public static final byte INTERFACE_STATE_LINK_CLOSING=4;

	/**
	 * MoCA Interface Link is resetting state
	 */
	public static final byte INTERFACE_STATE_LINK_RESETTING=5;

	/**
	 * MoCA Interface Link is idle state
	 */
	public static final byte INTERFACE_STATE_LINK_IDLE=6;

	/**
	 * MoCA Interface Link is standby state
	 */
	public static final byte INTERFACE_STATE_LINK_STANDBY=7;

	/**
	 * MoCA Interface Link is sleep state
	 */
	public static final byte INTERFACE_STATE_LINK_SLEEP=8;

	/**
	 * MoCA Specification version 1.0
	 */
	public final static int SPEC_VERSION_1_0=1;

	/**
	 * MoCA Specification version 1.1
	 */
	public final static int SPEC_VERSION_1_1=2;

	/**
	 * MoCA Specification version 2.0
	 */
	public final static int SPEC_VERSION_2_0=3;
}