/*
	$Header: /home/archive/FontFusion/FontFusion/core/t1mmFont.h,v 1.9 2012/01/19 21:11:59 sflynn Exp $

 * t1mmFont.h
 * Font Fusion Copyright (c) 2010-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Himanshu Joshi
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
*/

#ifndef __T1_MM_FONT_HEADER__
#define __T1_MM_FONT_HEADER__

#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif /* FF_FFCONFIG_HEADER */

#include FF_T2K_HEADER

#include FF_SYSHEAD_HEADER
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#include FF_TRUETYPE_HEADER
#include FF_T1_HEADER
#include FF_T1ORDER_HEADER
#include FF_UTIL_HEADER

#ifdef ENABLE_MULTIMASTER_FONTS
#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*
 * API to user which calculates the metrics information of the glyph in context and returns the design width at
 * specified Width.
 *
 * @param scaler     - T2K object
 * @param unicode    - Unicode which is being rendered.
 * @param advWidth   - User defined advance width at which required metrics is needed.
 * @param weightAxis - Value of Weight axis, this will be used when calculation is done on MM font. MM font can have a 
 *	                   maximum of 3 dimentions (Weight, Width, Optical) based on which any desired font of specified
 *                     Weight, Width can be obtained.
 * @param isUnicode - Flag to check if given Glyph code is Unicode or GID.
 */
int T2K_GetGlyphWithUserAdvWidth(T2K * scaler, uint16 unicode, F16Dot16 advWidth, F16Dot16 weightAxis, uint8 isUnicode);

/*
 * API to user which sets T2K Scale and MM font metrics to desired Device Width given by user as input. 
 *
 * @param scaler         - T2K object
 * @param charCode       - Unicode which is being rendered.
 * @param greyScaleLevel - greyscaleLevel for rendering,
 * @param cmd            - Command used for rendering.
 * @param advWidthX      - User defined advance width in X direction at which required metrics is needed.
 * @param advWidthY      - User defined advance width in Y direction at which required metrics is needed.
 * @param weightAxis     - Value of Weight axis, this will be used when calculation is done on MM font. MM font can have a 
 *	                       maximum of 3 dimentions (Weight, Width, Optical) based on which any desired font of specified
 *                         Weight, Width can be obtained.
 * @param opticalAxis    - Value of Optical axis, this will be used when calculation is done on MM font. MM font can have a 
 *	                       maximum of 3 dimentions (Weight, Width, Optical) based on which any desired font of specified
 *                         Weight, Width can be obtained.
 *
 * @return - Method returns 0 on success and non-zero value in case of Error.
 */
int T2K_GetDeviceGlyphAdvWidth(T2K * scaler, uint16 charCode, uint8 greyScaleLevel, uint16 cmd, F16Dot16 advWidthX, F16Dot16 advWidthY, F16Dot16 weightAxis, F16Dot16 opticalAxis);

/* ---------- Private method begins ---------- */

/*
 * Method to get the number of masters present in MM font
 *
 * @param t1 - Pointer to T1Class (font->T1)
 *
 * @return Number of masters
 */
int tsi_T1GetNumMasters(T1Class * t1);

/*
 * Method to get the number of axis present in MM font
 *
 * @param t1 - Pointer to T1Class (font->T1)
 *
 * @return Number of axis
 */
int tsi_T1GetNumAxis(T1Class * t1);

/*
 * Following method is used to fill values for MM structure present in FF.
 */
void tsi_T1GetMMDoubleObjects(T1Class *t, const uint8 * param, int startOffset, int shiftFlag);

/*
 * Following method is used to fill values for MM structure present in FF.
 */
int tsi_T1PutStringAfterParam( T1Class *t, const uint8 *param );

/*
 * Method to check weather the given axis is available in MM Font or not.
 *
 * @param t1    - Pointer to T1Class (font->T1)
 * @param axis  - enum FF_MultipleMaster_Axis value which needs to be checked.
 *
 * @return 1 if MM font contains the given axis else 0.
 */
uint8 tsi_T1IsContainsAxis( T1Class *t, FF_MultipleMaster_Axis axis);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* ENABLE_MULTIMASTER_FONTS */

#endif /* __T1_MM_FONT_HEADER__ */

/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *     $Header: /home/archive/FontFusion/FontFusion/core/t1mmFont.h,v 1.9 2012/01/19 21:11:59 sflynn Exp $
 *                                                                           *
 *     $Log: t1mmFont.h,v $
 *     Revision 1.9  2012/01/19 21:11:59  sflynn
 *     Changed a Header macro in a Log comment
 *
 *     Revision 1.8  2012/01/19 16:44:42  sflynn
 *     Finalized corrections to initial Header and Copyright year and Author
 *
 *     Revision 1.7  2012/01/17 22:27:20  sflynn
 *     Updated files to correct the initial Header, exact filename and/or correct Copyright year.
 *
 *     Revision 1.6  2012/01/17 12:13:39  agupta
 *     Compiler Issues Fixed.
 *
 *     Revision 1.5  2011/10/20 11:07:43  mgupta
 *     Adding support for MM Font Optical Axis.
 *
 *     Revision 1.4  2011/08/16 05:02:24  himanshu
 *     Adding code to take X/Y advance width into calculation while advance width in MM font is calculated.
 *
 *     Revision 1.3  2011/08/10 03:10:25  himanshu
 *     Adding new API to MM font to help render at specified Device Width.
 *
 *     Revision 1.2  2011/07/28 11:18:49  himanshu
 *     Adding GID Support to MM Font API.
 *
 *     Revision 1.1  2010/08/31 05:21:49  himanshu
 *     Adding support for MM font.
 *
 *                                                                           *
******************************************************************************/

