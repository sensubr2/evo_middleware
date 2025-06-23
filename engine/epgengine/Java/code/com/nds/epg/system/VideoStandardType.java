package com.nds.epg.system;

/**
 * Interface values describe the Video Standards according to Line Standards.
 * There are to Type of Line standards. 1)525 Line Standard 2)625 Line Standard
 */
public interface VideoStandardType {

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * for Europe and Asia.
	 */
	public static final int PAL_BG = 0;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * for UK.
	 */
	public static final int PAL_I = 1;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * for Argentina.
	 */
	public static final int PAL_N = 2;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * for France and Russia.
	 */
	public static final int SECAM = 3;

	/**
	 * This video Standard is applicable for 625 Line standard.
	 */
	public static final int NTSC_625 = 4;

	/**
	 * This video Standard is applicable for 525 Line standard and commonly used
	 * for USA.
	 */
	public static final int NTSC_M = 5;

	/**
	 * This video Standard is applicable for 525 Line standard and commonly used
	 * for Brazil.
	 */
	public static final int PAL_M = 6;

	/**
	 * This video Standard is applicable for 525 Line standard.
	 */
	public static final int SECAM_M = 7;

	/**
	 * This video Standard is applicable for 525 Line standard.
	 */
	public static final int PAL_525 = 8;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * for China.
	 */
	public static final int PAL_DK = 9;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * for Belgium.
	 */
	public static final int PAL_H = 10;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * in Africa.
	 */
	public static final int SECAM_BG  = 11;

	/**
	 * This video Standard is applicable for 625 Line standard and commonly used
	 * in Africa.
	 */
	public static final int SECAM_DK  = 12;
}
