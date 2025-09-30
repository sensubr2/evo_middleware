/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  NetFront File
*  File Name           :  nftestsuite.h
*  Author              :  shivkumara
*
*  Description         :  used for netfront automation testing
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NF_TESTSUITE_H
#define _NF_TESTSUITE_H


/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteTextInfo
* Description   :   Interface for writing text details
*
* parameters    :   in_x
*                    Left x coordinate of string \n
*                    Negative number can be specified
*                   in_y
*                    y coordinate of ascender line of string \n
*                    Negative number can be specified
*                   in_text
*                    String to draw (substring)
*                   in_len
*                    Length of in_text (>=0) (bytes)
*                   in_color
*                    Drawing color (32-bit color)
*                   in_font
*                    Font ID of font to use
*                   in_clip
*                    Pointer to clipping rectangle \n
*                    (in_clip->fX, in_clip->fY) and (in_clip->fX + in_clip->fWidth, \n
*                    in_clip->fY + in_clip->fHeight) must be coordinates on screen.
*
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteTextInfo(slim_int in_x, slim_int in_y,
                               slim_char *in_text, slim_int in_len, TColor in_color,
                               slim_int charset, DavinciFont *df, TRect *in_clip);

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteRectInfo()
* Description   :   Interface for writing rect details
*
* parameters[in]:   in_rect
*                    Pointer to rectangle used to draw
*                   in_color
*                    Color for filling (32-bit color)
*
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteRectInfo(TRect *in_rect, TColor in_color);

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteArcInfo
* Description   :   Interface for writing arc details
*
* parameters    :   in_angle_from
*                    Angle from which drawing starts (0–360)
*                   in_angle_relative
*                    Angle at which drawing ends (angle relative to start angle)
*
* Returns       :   None
*****************************************************************************/
 void NFTESTSUITE_WriteArcInfo(TRect *in_rect, slim_int in_angle_from, slim_int in_angle_relative);

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteDataIntoXML
* Description   :   Interface for writing data into xml file for automation
*					testing.
* Parameters    :   _in_ UBYTE* msg - messages needs to write in XML file
* Changes       :
* Returns       :	void
*****************************************************************************/
void NFTESTSUITE_WriteDataIntoXML(UBYTE* msg);

/*****************************************************************************
* Function Name :   NFTESTSUITE_WriteByteDataInFile
* Description   :   This function creates the binary file with canvas information.
*
* Parameters    :
* Returns       :   None
*****************************************************************************/
void NFTESTSUITE_WriteByteDataInFile(void);

#endif _NF_TESTSUITE_H
