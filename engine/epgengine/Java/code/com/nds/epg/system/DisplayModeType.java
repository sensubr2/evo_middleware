/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  DisplayModeType.java                    				*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Describe the display mode supported.					*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * /**
 * @deprecated Interface now replaced by DisplayFormatType <br>
 * Interface values describe the Display Mode.
 *
 * <TABLE border="1" summary="This table gives Valid applicable changes under
 * different TV display format and Input stream."> <CAPTION><EM>This table
 * gives Valid applicable changes under different TV display format and Input
 * stream.</EM></CAPTION>
 * <TR>
 * <TH>FormatOptions</TH>
 * <TH>16:9 TV display format<BR>
 * 4:3 Input Stream</TH>
 * <TH>4:3 TV display format<BR>
 * 16:9 Input Stream</TH>
 * <TR>
 * <TD>Stretch(FIT_TO_SCREEN)
 * <TD>Valid
 * <TD>Valid
 * <TR>
 * <TD>PillerBox
 * <TD>Valid
 * <TD>InValid
 * <TR>
 * <TD>LetterBox
 * <TD>InValid
 * <TD>Valid
 * <TR>
 * <TD>Pan Scan(CENTER_CUT)
 * <TD>Valid
 * <TD>Valid </TABLE> Stretch can be vertical stretch or horizontal stretch.
 * Middleware will decide on run time having the combination of TV display size
 * and the input video size. <br>
 * <br>
 * Options for Application to Display.
 * 
 * <br>
 * 1. In case of SD boxes <TABLE border="1" summary=""> <CAPTION><EM>For SD
 * boxes </EM></CAPTION>
 * <TR>
 * <TH>TV Type</TH>
 * <TH>SD</TH>
 * <TH></TH>
 * <TR>
 * <TH>TV Size </TH>
 * <TH>4:3 </TH>
 * <TH>16:9</TH>
 * <TH>All Ratios</TH>
 * <TR>
 * <TD>
 * <TD>Letter Box
 * <TD>Piller Box
 * <TD>
 * <TR>
 * <TD>
 * <TD>Stretch
 * <TD>Stretch
 * <TD>
 * <TR>
 * <TD>
 * <TD>Pan Scan
 * <TD>Pan Scan
 * <TD> </TABLE> <br>
 * <br>
 * 2. In case of HD boxes <TABLE border="1" summary=""> <CAPTION><EM>For HD
 * box</EM></CAPTION>
 * <TR>
 * <TH>TV Type</TH>
 * <TH>SD</TH>
 * <TH></TH>
 * <TH></TH>
 * <TH>HD</TH>
 * <TR>
 * <TH>TV Size </TH>
 * <TH>4:3 </TH>
 * <TH>16:9</TH>
 * <TH>All Ratios</TH>
 * <TH>16:9</TH>
 * <TR>
 * <TD>
 * <TD>Letter Box
 * <TD>Piller Box
 * <TD>
 * <TD>Piller
 * <TR>
 * <TD>
 * <TD>Stretch
 * <TD>Stretch
 * <TD>
 * <TD>Stretch
 * <TR>
 * <TD>
 * <TD>Pan Scan
 * <TD>Pan Scan
 * <TD>
 * <TD>Pan Scan </TABLE>
 */

public interface DisplayModeType {

	/**
	 * @deprecated Use DisplayModeType.FIT_TO_SCREEN.<br>
	 *             Application can set Display Mode according to Aspect Ratio.
	 */
	public static final int HORIZ_EXPANSION = 0;

	/**
	 * @deprecated Use DisplayModeType.PILLER_BOX. <br> 
	 * Application can set Display Mode according to Aspect Ratio.
	 */
	public static final int PILLARBOX = 1;

	/**
	 * @deprecated Use DisplayModeType.CENTER_CUT.<br>
	 *             Application can set Display Mode according to Aspect Ratio.
	 */
	public static final int VERT_PAN_SCAN = 2;

	/**
	 * @deprecated Use DisplayModeType.FIT_TO_SCREEN.<br>
	 *             Application can set Display Mode according to Aspect Ratio.
	 */
	public static final int HORIZ_COMPRESSION = 3;

	/**
	 * @deprecated Use DisplayModeType.LETTER_BOX.<br>
	 * Application can set Display Mode according to Aspect Ratio.
	 */
	public static final int LETTERBOX = 4;

	/**
	 * @deprecated Use DisplayModeType.CENTER_CUT.<br>
	 *             Application can set Display Mode according to Aspect Ratio.
	 */
	public static final int HORIZ_PAN_SCAN = 5;

	/**
	 * Application can set Display mode as pillar box based on TV display and
	 * input video size.
	 */
	public static final int PILLAR_BOX = 6;

	/**
	 * Application can set Display mode as letter box based on TV display and
	 * input video size.
	 */
	public static final int LETTER_BOX = 7;

	/**
	 * Application can set Display mode as center cut as a pan scan option.
	 * <p>
	 * When the application selects Pan scan, and if the driver supports
	 * automatic Pan scan, the middleware will directly pass this option to
	 * driver. Otherwise, the middeware handles it by itself and pass on
	 * appropriate values to driver.
	 * </p>
	 */
	public static final int CENTER_CUT = 8;

	/**
	 * Application can set Display mode as fit to screen as a stretch option.
	 * <p>
	 * When application selects Stretch option,the middleware shall provide the
	 * drivers input such that the output will be stretched.The middleware
	 * decides whether it is a vertical stretch or horizontal stretch based on
	 * the incoming video size and TV display size.
	 * </p>
	 */
	public static final int FIT_TO_SCREEN = 9;
}
