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
 *  Task/Module Name    :  com.nds.epg.system.transportstream
 *  File Name           :  FECInnerRate.java
 *  Author              :  rakesh sethia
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
 * The FEC Rate field gives the Forward Error Correction (FEC) scheme used. Both
 * the FEC Inner Rate and FEC Outer Rate field values are defined in this
 * interface.The FEC value should not greater than  FEC_INNER_NO_CONV_CODING and
 *	FEC_INNER_AUTO is a special case.
 */

public interface FECRate

{
	/**
	 * Undefined FEC Inner Rate
	 */
	public static final byte FEC_INNER_NOT_DEFINED = 0;

	/**
	 * FEC Inner Rate 1/2
	 */
	public static final byte FEC_INNER_1_2 = 1;

	/**
	 * FEC Inner Rate 2/3
	 */
	public static final byte FEC_INNER_2_3 = 2;

	/**
	 * FEC Inner Rate 3/4
	 */
	public static final byte FEC_INNER_3_4 = 3;

	/**
	 * FEC Inner Rate 5/6
	 */
	public static final byte FEC_INNER_5_6 = 4;

	/**
	 * FEC Inner Rate 7/8
	 */
	public static final byte FEC_INNER_7_8 = 5;

	/**
	 * FEC Inner Rate 1/3
	 */
	public static final byte FEC_INNER_1_3 = 6;

	/**
	 * FEC Inner Rate 1/4
	 */
	public static final byte FEC_INNER_1_4 = 7;

	/**
	 * FEC Inner Rate 2/4
	 */
	public static final byte FEC_INNER_2_4 = 8;

	/**
	 * FEC Inner Rate 2/5
	 */
	public static final byte FEC_INNER_2_5 = 9;

	/**
	 * FEC Inner Rate 3/5
	 */
	public static final byte FEC_INNER_3_5 = 10;

	/**
	 * FEC Inner Rate 4/5
	 */
	public static final byte FEC_INNER_4_5 = 11;

	/**
	 * FEC Inner Rate 8/9
	 */
	public static final byte FEC_INNER_8_9 = 12;

	/**
	 * FEC Inner Rate 9/10
	 */
	public static final byte FEC_INNER_9_10 = 13;

	/**
	 * FEC Inner Rate AUTO
	 */
	public static final int FEC_INNER_AUTO = 255;

	/**
	 * FEC Inner Rate with no specific coding
	 */
	public static final byte FEC_INNER_NO_CONV_CODING = 15;

	/**
	 * Undefined FEC Outer Rate
	 */
	public static final byte FEC_OUTER_NOT_DEFINED = 0;

	/**
	 * Determines no FEC Outer Rate used
	 */
	public static final byte FEC_OUTER_NO_FEC = 1;

	/**
	 * FEC Outer Rate RS
	 */
	public static final byte FEC_OUTER_RS = 2;
}