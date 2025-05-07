/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		Parser.h
Purpose:	Declaration of types and interfaces to the CC Stack Parser.

            The following classes are implemented by the CC Stack Parser.

            + CodingLayer
            + PresentationLayer

---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   parryr  $$Date:   Feb 06 2007 10:05:42  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCS_PARSER_H
#define CCS_PARSER_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/** \file */

/** 
 * \ingroup ClosedCaptionStack
 * \defgroup Parser Closed Caption Parser
 */
 
/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

/* CQ63251 Notes: some of the extended characters changed with the latest
 *         delivery of bitmap fonts from DirecTV 2005-07-29 */

/* These defines are chnaged as per the 708 standards
 * As per standard, If decoder doesn't support specified g2 and g3 char code
 * then those can be mapped to g0 and g1 char code.
 */
#define CCS_PARSER_EIA708_UNICODE_UNSUPPORTED_CHARACTER             0x005FU
#define CCS_PARSER_EIA708_UNICODE_CAPITAL_LIGATURE_OE               0x0152U
#define CCS_PARSER_EIA708_UNICODE_SMALL_LIGATURE_OE                 0x0153U
#define CCS_PARSER_EIA708_UNICODE_CAPITAL_S_WITH_CARON              0x0160U
#define CCS_PARSER_EIA708_UNICODE_SMALL_S_WITH_CARON                0x0161U
#define CCS_PARSER_EIA708_UNICODE_CAPITAL_Y_WITH_DIAERESIS          0x0178U /* CQ63251 */

#define CCS_PARSER_EIA708_UNICODE_OPEN_SINGLE_QUOTE                 0x0027U
#define CCS_PARSER_EIA708_UNICODE_CLOSE_SINGLE_QUOTE                0x0027U
#define CCS_PARSER_EIA708_UNICODE_OPEN_DOUBLE_QUOTE                 0x0022U
#define CCS_PARSER_EIA708_UNICODE_CLOSE_DOUBLE_QUOTE                0x0022U
#define CCS_PARSER_EIA708_UNICODE_BULLET                            0x2022U
#define CCS_PARSER_EIA708_UNICODE_HORIZONTAL_ELIPSIS                0x005FU
#define CCS_PARSER_EIA708_UNICODE_SM_SYMBOL                         0xF400U /* CQ63251 */

#define CCS_PARSER_EIA708_UNICODE_TM_SYMBOL                         0x2122U

#define CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_ONE_EIGHT         0x0025U
#define CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_THREE_EIGHTS      0x0025U
#define CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_FIVE_EIGHTS       0x0025U
#define CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_SEVEN_EIGHTS      0x0025U
#define CCS_PARSER_EIA708_UNICODE_RIGHT_SQUARE_BRACKET_UPPER_CORNER 0x002DU /* CQ63251 */
#define CCS_PARSER_EIA708_UNICODE_RIGHT_SQUARE_BRACKET_LOWER_CORNER 0x002DU /* CQ63251 */
#define CCS_PARSER_EIA708_UNICODE_LEFT_SQUARE_BRACKET_LOWER_CORNER  0x002DU /* CQ63251 */
#define CCS_PARSER_EIA708_UNICODE_LEFT_SQUARE_BRACKET_UPPER_CORNER  0x002DU /* CQ63251 */
#define CCS_PARSER_EIA708_UNICODE_BOX_DRAWING_HORIZONTAL_LINE       0x002DU
#define CCS_PARSER_EIA708_UNICODE_BOX_DRAWING_VERTICAL_LINE         0x007CU

#define CCS_PARSER_EIA708_UNICODE_SOLID_BLOCK                       0x2588U

#define CCS_PARSER_EIA708_UNICODE_MUSIC_EIGHTH_NOTE                 0x266AU
/* Spec says unsupported G3 characters are mapped to '_' (0x5F in G0) */
#define CCS_PARSER_EIA708_UNICODE_CC_SYMBOL                         0x005FU /* CQ63251 */
#define CCS_PARSER_EIA708_UNICODE_WINDOW_SPACE                      0x0020U /* CQ62907 */
#define CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE                 0x0020U

#define CCS_PARSER_EIA708_ASCII_UNSUPPORTED_CHARACTER               0x5FU

#define CCS_PARSER_RESET_COLD 0x00U
#define CCS_PARSER_RESET_WARM 0x01U

/*==========================================================================
Public macros.
=========================================================================*/

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*--------------------------------------------------------------------------
Public type definition.
*/

/** Parser caption attributes */
typedef struct CCS_ParserCaptionAttributes_tag
{
    CCS_CLIENTGRAPHICS_PenSizeT       tPenSize; /**< pen size */
    CCS_CLIENTGRAPHICS_PenFontStyleT  tPenFontStyle; /**< pen font style */
    CCS_CLIENTGRAPHICS_PenEdgeEffectT tPenEdgeType; /**< pen edge type */
    CCS_CLIENTGRAPHICS_PenColorT      tPenForegroundColour; /**< pen foreground colour */
    CCS_CLIENTGRAPHICS_PenColorT      tPenBackgroundColour; /**< pen background colour */
    CCS_CLIENTGRAPHICS_PenColorT      tPenEdgeColour; /**< pen edge colour */
    CCS_CLIENTGRAPHICS_WindowColorT   tWindowColour; /**< window fill colour */
    CCS_CLIENTGRAPHICS_PenOpacityT    tPenOpacity; /**< pen opacity */
    CCS_CLIENTGRAPHICS_PenOpacityT    tPenBackgroundOpacity; /**< pen background opacity */
    CCS_CLIENTGRAPHICS_WindowOpacityT tWindowOpacity;/**< window fill opacity */
    ULONG                                                   ulAttributeMask; /**< attribute override mask */
} CCS_ParserCaptionAttributesT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*--------------------------------------------------------------------------*/
/**
 * Initialises the CC Stack Parser to process DTV CC Service blocks.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserInitialise(void);

/*--------------------------------------------------------------------------*/
/**
 * Terminates the use of CC Stack Parser.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserTerminate(void);

/*-------------------------------------------------------------------------*/
/**
 * Terminates the use of CC Stack Parser.
 * @param ptAttributes         - Caption attributes.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserGetCaptionAttributes(CCS_ParserCaptionAttributesT *ptAttributes);

/*--------------------------------------------------------------------------*/
/**
 * Terminates the use of CC Stack Parser.
 * @param ptAttributes         - Caption attributes.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserSetCaptionAttributes(CCS_ParserCaptionAttributesT *ptAttributes);

/*-------------------------------------------------------------------------*/
/**
 * Process close caption data.
 * @param ptCCData             - Caption service data.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserProcessCaptionData(CC_PL_CODING_DATA_READY *ptCCData);

/*--------------------------------------------------------------------------*/
/**
 * Reset CC parser.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserReset(UBYTE ubResetType);

/*--------------------------------------------------------------------------*/
/**
 * Timer expired.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ParserTimerExpired(void);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/
#endif  /* CCS_PARSER_H */

/*==========================================================================
End of File.
=========================================================================*/

